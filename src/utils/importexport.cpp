#include "importexport.h"

#include "databasemanager.h"

#include <QDate>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QStandardPaths>

namespace ImportExport {

namespace {

QString csvField(const QString &text)
{
    if (text.contains(QLatin1Char(';')) || text.contains(QLatin1Char('"'))
            || text.contains(QLatin1Char('\n')) || text.contains(QLatin1Char('\r'))
            || text.contains(QLatin1Char(','))) {
        QString copy = text;
        copy.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QLatin1Char('"') + copy + QLatin1Char('"');
    }
    return text;
}

QList<QStringList> parseCsv(const QString &text, QChar separator)
{
    QList<QStringList> rows;
    QStringList row;
    QString field;
    bool inQuotes = false;
    bool fieldStarted = false;

    for (int i = 0; i < text.size(); ++i) {
        const QChar c = text.at(i);
        if (inQuotes) {
            if (c == QLatin1Char('"')) {
                if (i + 1 < text.size() && text.at(i + 1) == QLatin1Char('"')) {
                    field += QLatin1Char('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                field += c;
            }
        } else if (c == QLatin1Char('"')) {
            inQuotes = true;
            fieldStarted = true;
        } else if (c == separator) {
            row << field;
            field.clear();
            fieldStarted = true;
        } else if (c == QLatin1Char('\n') || c == QLatin1Char('\r')) {
            if (c == QLatin1Char('\r') && i + 1 < text.size() && text.at(i + 1) == QLatin1Char('\n'))
                ++i;
            if (fieldStarted || !field.isEmpty() || !row.isEmpty()) {
                row << field;
                rows.append(row);
            }
            row.clear();
            field.clear();
            fieldStarted = false;
        } else {
            field += c;
        }
    }
    if (fieldStarted || !field.isEmpty() || !row.isEmpty()) {
        row << field;
        rows.append(row);
    }
    return rows;
}

QString normalize(QString s)
{
    s = s.trimmed().toLower();
    s.replace(QChar(0x00E9), QLatin1Char('e'));
    s.replace(QChar(0x00E8), QLatin1Char('e'));
    s.replace(QChar(0x00EA), QLatin1Char('e'));
    s.replace(QChar(0x00E0), QLatin1Char('a'));
    return s;
}

int findColumn(const QStringList &header, const QStringList &names)
{
    for (int i = 0; i < header.size(); ++i) {
        if (names.contains(normalize(header.at(i))))
            return i;
    }
    return -1;
}

QDate parseDate(const QString &text)
{
    const QString t = text.trimmed();
    const QStringList formats = { QStringLiteral("yyyy-MM-dd"), QStringLiteral("dd/MM/yyyy"),
                                  QStringLiteral("dd-MM-yyyy"), QStringLiteral("d/M/yyyy") };
    for (const QString &format : formats) {
        const QDate d = QDate::fromString(t, format);
        if (d.isValid())
            return d;
    }
    return QDate();
}

bool parseType(const QString &text, TransactionType &type)
{
    const QString t = normalize(text);
    if (t.startsWith(QLatin1String("rev")) || t.startsWith(QLatin1String("inc"))
            || t.startsWith(QLatin1String("entr")) || t == QLatin1String("+")) {
        type = TransactionType::Income;
        return true;
    }
    if (t.startsWith(QLatin1String("dep")) || t.startsWith(QLatin1String("exp"))
            || t.startsWith(QLatin1String("sort")) || t == QLatin1String("-")) {
        type = TransactionType::Expense;
        return true;
    }
    return false;
}

qint64 parseAmount(const QString &text)
{
    QString digits;
    for (const QChar c : text) {
        if (c.isDigit())
            digits += c;
        else if (c == QLatin1Char('.') || c == QLatin1Char(','))
            break;
    }
    return digits.toLongLong();
}

class Importer
{
public:
    explicit Importer(DatabaseManager *db) : m_db(db)
    {
        const QList<Account> accounts = db->accounts();
        for (const Account &a : accounts)
            m_accounts.insert(a.name.toLower(), a.id);
        const QList<Category> categories = db->categories();
        for (const Category &c : categories)
            m_categories.insert(c.name.toLower(), c.id);
    }

    qint64 account(const QString &rawName, qint64 initialBalance = 0)
    {
        const QString name = rawName.trimmed().isEmpty() ? QStringLiteral("Importé") : rawName.trimmed();
        const QString key = name.toLower();
        if (m_accounts.contains(key))
            return m_accounts.value(key);
        const qint64 id = m_db->addAccount(name, initialBalance);
        if (id > 0)
            m_accounts.insert(key, id);
        return id;
    }

    qint64 category(const QString &rawName, const QString &color = QString())
    {
        const QString name = rawName.trimmed();
        if (name.isEmpty())
            return kNoId;
        const QString key = name.toLower();
        if (m_categories.contains(key))
            return m_categories.value(key);
        const qint64 id = color.isEmpty() ? m_db->addCategory(name) : m_db->addCategory(name, color);
        if (id > 0) {
            m_categories.insert(key, id);
            return id;
        }
        return kNoId;
    }

    bool addTransaction(const QDate &date, TransactionType type, qint64 amount,
                        const QString &accountName, const QString &categoryName,
                        const QString &description)
    {
        if (!date.isValid() || amount <= 0)
            return false;
        Transaction t;
        t.accountId = account(accountName);
        if (t.accountId <= 0)
            return false;
        t.categoryId = category(categoryName);
        t.type = type;
        t.amountFcfa = amount;
        t.date = date;
        t.description = description;
        return m_db->addTransaction(t) > 0;
    }

private:
    DatabaseManager *m_db;
    QHash<QString, qint64> m_accounts;
    QHash<QString, qint64> m_categories;
};

class SignalPause
{
public:
    explicit SignalPause(DatabaseManager *db) : m_db(db) { m_db->blockSignals(true); }
    ~SignalPause()
    {
        m_db->blockSignals(false);
        emit m_db->dataChanged();
    }
private:
    DatabaseManager *m_db;
};

bool writeFile(const QString &path, const QByteArray &data, QString &error)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        error = QStringLiteral("Impossible d'écrire le fichier : ") + file.errorString();
        return false;
    }
    file.write(data);
    return true;
}

bool readFile(const QString &path, QByteArray &data, QString &error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        error = QStringLiteral("Impossible de lire le fichier : ") + file.errorString();
        return false;
    }
    data = file.readAll();
    return true;
}

QString typeName(TransactionType type)
{
    return type == TransactionType::Income ? QStringLiteral("Revenu") : QStringLiteral("Dépense");
}

}

Result exportCsv(DatabaseManager *db, const QString &path)
{
    Result result;
    QHash<qint64, QString> accountNames;
    for (const Account &a : db->accounts())
        accountNames.insert(a.id, a.name);
    QHash<qint64, QString> categoryNames;
    for (const Category &c : db->categories())
        categoryNames.insert(c.id, c.name);

    QString text = QStringLiteral("date;type;montant;compte;categorie;description\r\n");
    const QList<Transaction> transactions = db->transactions();
    for (const Transaction &t : transactions) {
        text += t.date.toString(Qt::ISODate) + QLatin1Char(';')
              + typeName(t.type) + QLatin1Char(';')
              + QString::number(t.amountFcfa) + QLatin1Char(';')
              + csvField(accountNames.value(t.accountId)) + QLatin1Char(';')
              + csvField(categoryNames.value(t.categoryId)) + QLatin1Char(';')
              + csvField(t.description) + QStringLiteral("\r\n");
    }

    QByteArray bytes("\xEF\xBB\xBF");
    bytes += text.toUtf8();
    if (!writeFile(path, bytes, result.error))
        return result;
    result.ok = true;
    result.count = transactions.size();
    return result;
}

Result importCsv(DatabaseManager *db, const QString &path)
{
    Result result;
    QByteArray bytes;
    if (!readFile(path, bytes, result.error))
        return result;

    QString text = QString::fromUtf8(bytes);
    if (text.startsWith(QChar(0xFEFF)))
        text.remove(0, 1);

    const int firstLineEnd = text.indexOf(QLatin1Char('\n'));
    const QString firstLine = firstLineEnd >= 0 ? text.left(firstLineEnd) : text;
    const QChar separator = firstLine.contains(QLatin1Char(';')) ? QLatin1Char(';') : QLatin1Char(',');

    const QList<QStringList> rows = parseCsv(text, separator);
    if (rows.size() < 2) {
        result.error = QStringLiteral("Le fichier est vide ou ne contient pas de ligne de données.");
        return result;
    }

    const QStringList header = rows.first();
    const int colDate = findColumn(header, { QStringLiteral("date") });
    const int colType = findColumn(header, { QStringLiteral("type") });
    const int colAmount = findColumn(header, { QStringLiteral("montant"), QStringLiteral("amount") });
    const int colAccount = findColumn(header, { QStringLiteral("compte"), QStringLiteral("account") });
    const int colCategory = findColumn(header, { QStringLiteral("categorie"), QStringLiteral("category") });
    const int colDescription = findColumn(header, { QStringLiteral("description") });
    if (colDate < 0 || colType < 0 || colAmount < 0) {
        result.error = QStringLiteral("Colonnes obligatoires introuvables : date, type, montant "
                                      "(en-tête attendu : date;type;montant;compte;categorie;description).");
        return result;
    }

    SignalPause pause(db);
    Importer importer(db);
    for (int i = 1; i < rows.size(); ++i) {
        const QStringList &row = rows.at(i);
        auto cell = [&row](int column) {
            return column >= 0 && column < row.size() ? row.at(column) : QString();
        };
        TransactionType type = TransactionType::Expense;
        if (!parseType(cell(colType), type)) {
            ++result.skipped;
            continue;
        }
        if (importer.addTransaction(parseDate(cell(colDate)), type, parseAmount(cell(colAmount)),
                                    cell(colAccount), cell(colCategory), cell(colDescription).trimmed()))
            ++result.count;
        else
            ++result.skipped;
    }
    result.ok = true;
    return result;
}

Result exportJson(DatabaseManager *db, const QString &path)
{
    Result result;
    QHash<qint64, QString> accountNames;
    QJsonArray accountsArray;
    for (const Account &a : db->accounts()) {
        accountNames.insert(a.id, a.name);
        QJsonObject o;
        o.insert(QStringLiteral("name"), a.name);
        o.insert(QStringLiteral("initialBalance"), double(a.initialBalanceFcfa));
        accountsArray.append(o);
    }
    QHash<qint64, QString> categoryNames;
    QJsonArray categoriesArray;
    for (const Category &c : db->categories()) {
        categoryNames.insert(c.id, c.name);
        QJsonObject o;
        o.insert(QStringLiteral("name"), c.name);
        o.insert(QStringLiteral("color"), c.color);
        categoriesArray.append(o);
    }
    QJsonArray transactionsArray;
    const QList<Transaction> transactions = db->transactions();
    for (const Transaction &t : transactions) {
        QJsonObject o;
        o.insert(QStringLiteral("date"), t.date.toString(Qt::ISODate));
        o.insert(QStringLiteral("type"), t.type == TransactionType::Income ? QStringLiteral("income")
                                                                           : QStringLiteral("expense"));
        o.insert(QStringLiteral("amount"), double(t.amountFcfa));
        o.insert(QStringLiteral("account"), accountNames.value(t.accountId));
        o.insert(QStringLiteral("category"), categoryNames.value(t.categoryId));
        o.insert(QStringLiteral("description"), t.description);
        transactionsArray.append(o);
    }

    QJsonObject root;
    root.insert(QStringLiteral("app"), QStringLiteral("Cashfl00d"));
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("exportedAt"), QDateTime::currentDateTime().toString(Qt::ISODate));
    root.insert(QStringLiteral("accounts"), accountsArray);
    root.insert(QStringLiteral("categories"), categoriesArray);
    root.insert(QStringLiteral("transactions"), transactionsArray);

    if (!writeFile(path, QJsonDocument(root).toJson(QJsonDocument::Indented), result.error))
        return result;
    result.ok = true;
    result.count = transactions.size();
    return result;
}

Result importJson(DatabaseManager *db, const QString &path)
{
    Result result;
    QByteArray bytes;
    if (!readFile(path, bytes, result.error))
        return result;

    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &parseError);
    if (doc.isNull() || !doc.isObject()) {
        result.error = QStringLiteral("Fichier JSON invalide : ") + parseError.errorString();
        return result;
    }
    const QJsonObject root = doc.object();

    SignalPause pause(db);
    Importer importer(db);

    const QJsonArray accountsArray = root.value(QStringLiteral("accounts")).toArray();
    for (const QJsonValue &v : accountsArray) {
        const QJsonObject o = v.toObject();
        importer.account(o.value(QStringLiteral("name")).toString(),
                         qint64(o.value(QStringLiteral("initialBalance")).toDouble()));
    }
    const QJsonArray categoriesArray = root.value(QStringLiteral("categories")).toArray();
    for (const QJsonValue &v : categoriesArray) {
        const QJsonObject o = v.toObject();
        importer.category(o.value(QStringLiteral("name")).toString(),
                          o.value(QStringLiteral("color")).toString());
    }

    const QJsonArray transactionsArray = root.value(QStringLiteral("transactions")).toArray();
    for (const QJsonValue &v : transactionsArray) {
        const QJsonObject o = v.toObject();
        TransactionType type = TransactionType::Expense;
        if (!parseType(o.value(QStringLiteral("type")).toString(), type)) {
            ++result.skipped;
            continue;
        }
        if (importer.addTransaction(parseDate(o.value(QStringLiteral("date")).toString()), type,
                                    qint64(o.value(QStringLiteral("amount")).toDouble()),
                                    o.value(QStringLiteral("account")).toString(),
                                    o.value(QStringLiteral("category")).toString(),
                                    o.value(QStringLiteral("description")).toString()))
            ++result.count;
        else
            ++result.skipped;
    }
    result.ok = true;
    return result;
}

namespace {

QString defaultFolder()
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

void report(QWidget *parent, const Result &result, const QString &what, bool import)
{
    if (!result.ok) {
        QMessageBox::warning(parent, what, result.error);
        return;
    }
    QString message = import
        ? QStringLiteral("%1 transaction(s) importée(s).").arg(result.count)
        : QStringLiteral("%1 transaction(s) exportée(s).").arg(result.count);
    if (result.skipped > 0)
        message += QStringLiteral("\n%1 ligne(s) ignorée(s) (date, type ou montant invalide).").arg(result.skipped);
    QMessageBox::information(parent, what, message);
}

}

void exportCsvDialog(DatabaseManager *db, QWidget *parent)
{
    const QString path = QFileDialog::getSaveFileName(
        parent, QStringLiteral("Exporter en CSV"),
        defaultFolder() + QStringLiteral("/cashfl00d_transactions.csv"),
        QStringLiteral("Fichiers CSV (*.csv)"));
    if (!path.isEmpty())
        report(parent, exportCsv(db, path), QStringLiteral("Export CSV"), false);
}

void exportJsonDialog(DatabaseManager *db, QWidget *parent)
{
    const QString path = QFileDialog::getSaveFileName(
        parent, QStringLiteral("Exporter en JSON"),
        defaultFolder() + QStringLiteral("/cashfl00d_donnees.json"),
        QStringLiteral("Fichiers JSON (*.json)"));
    if (!path.isEmpty())
        report(parent, exportJson(db, path), QStringLiteral("Export JSON"), false);
}

void importCsvDialog(DatabaseManager *db, QWidget *parent)
{
    const QString path = QFileDialog::getOpenFileName(
        parent, QStringLiteral("Importer un fichier CSV"), defaultFolder(),
        QStringLiteral("Fichiers CSV (*.csv *.txt)"));
    if (!path.isEmpty())
        report(parent, importCsv(db, path), QStringLiteral("Import CSV"), true);
}

void importJsonDialog(DatabaseManager *db, QWidget *parent)
{
    const QString path = QFileDialog::getOpenFileName(
        parent, QStringLiteral("Importer un fichier JSON"), defaultFolder(),
        QStringLiteral("Fichiers JSON (*.json)"));
    if (!path.isEmpty())
        report(parent, importJson(db, path), QStringLiteral("Import JSON"), true);
}

}
