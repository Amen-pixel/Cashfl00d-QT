// =====================================================================
//  databasemanager.cpp : implémentation (voir databasemanager.h)
// =====================================================================

#include "databasemanager.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QRegularExpression>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QVariant>

namespace {

// ---------------------------------------------------------------------
//  DbTransaction : "garde" de transaction SQL
//
//  Une transaction regroupe plusieurs requêtes : soit TOUTES réussissent
//  (commit), soit AUCUNE n'est appliquée (rollback). Ce petit objet
//  annule automatiquement tout ce qui a été fait si on quitte la fonction
//  sans avoir appelé commit() (par exemple sur un "return false" après
//  une erreur). On ne peut donc pas oublier le rollback.
//
//  ATTENTION : SQLite ne gère pas les transactions imbriquées. Une
//  fonction qui utilise DbTransaction ne doit jamais appeler une autre
//  fonction publique qui en utilise aussi.
// ---------------------------------------------------------------------
class DbTransaction
{
public:
    explicit DbTransaction(const QSqlDatabase &database)
        : m_db(database)
    {
        m_active = m_db.transaction();
    }

    ~DbTransaction()
    {
        if (m_active)
            m_db.rollback();
    }

    bool isActive() const { return m_active; }

    bool commit()
    {
        if (!m_active)
            return false;
        if (!m_db.commit())
            return false;
        m_active = false;
        return true;
    }

private:
    QSqlDatabase m_db;
    bool m_active = false;
};

// Conversion TransactionType <-> texte stocké dans la base.
QString typeToDb(TransactionType type)
{
    return type == TransactionType::Income ? QStringLiteral("income")
                                           : QStringLiteral("expense");
}

TransactionType typeFromDb(const QString &text)
{
    return text == QLatin1String("income") ? TransactionType::Income
                                           : TransactionType::Expense;
}

// Dans un LIKE, les caractères % et _ sont des jokers. On les "échappe"
// pour qu'une recherche de "100%" cherche vraiment le texte "100%".
QString escapeLike(QString text)
{
    text.replace(QLatin1Char('\\'), QStringLiteral("\\\\"));
    text.replace(QLatin1Char('%'), QStringLiteral("\\%"));
    text.replace(QLatin1Char('_'), QStringLiteral("\\_"));
    return text;
}

// Supprime les doublons en gardant l'ordre.
QList<qint64> uniqueIds(const QList<qint64> &ids)
{
    QList<qint64> result;
    for (qint64 id : ids) {
        if (!result.contains(id))
            result.append(id);
    }
    return result;
}

// Lit une colonne entière qui peut valoir NULL (NULL devient kNoId).
qint64 idFromVariant(const QVariant &value)
{
    return value.isNull() ? kNoId : value.toLongLong();
}

} // namespace


// =====================================================================
//  Construction / connexion
// =====================================================================

DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
    // Nom de connexion unique : évite les conflits si deux instances existent.
    , m_connectionName(QStringLiteral("cashfl00d_")
                       + QString::number(reinterpret_cast<quintptr>(this), 16))
{
}

DatabaseManager::~DatabaseManager()
{
    close();
}

QString DatabaseManager::defaultDatabasePath()
{
    const QString folder =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return QDir(folder).filePath(QStringLiteral("cashfl00d.db"));
}

bool DatabaseManager::open(const QString &path)
{
    close();   // repart d'une situation propre
    m_lastError.clear();

    // Crée le dossier du fichier s'il n'existe pas (sauf base en mémoire).
    if (path != QLatin1String(":memory:")) {
        const QString folder = QFileInfo(path).absolutePath();
        if (!QDir().mkpath(folder))
            return fail(QStringLiteral("Impossible de créer le dossier de la base : %1").arg(folder));
    }

    bool opened = false;
    QString openError;
    {
        // L'objet "database" est détruit à la fin de ce bloc. C'est
        // indispensable : Qt affiche un avertissement si on supprime une
        // connexion alors qu'un objet QSqlDatabase la référence encore.
        QSqlDatabase database =
            QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connectionName);
        database.setDatabaseName(path);
        opened = database.open();
        if (!opened)
            openError = database.lastError().text();
    }

    if (!opened) {
        close();
        return fail(QStringLiteral("Impossible d'ouvrir la base de données : %1").arg(openError));
    }

    if (!enableForeignKeys() || !initializeSchema()) {
        close();            // close() ne touche pas à m_lastError
        return false;
    }
    return true;
}

void DatabaseManager::close()
{
    if (!QSqlDatabase::contains(m_connectionName))
        return;
    {
        QSqlDatabase database = QSqlDatabase::database(m_connectionName, false);
        if (database.isOpen())
            database.close();
    }   // "database" détruit ici, avant removeDatabase()
    QSqlDatabase::removeDatabase(m_connectionName);
}

bool DatabaseManager::isOpen() const
{
    return QSqlDatabase::contains(m_connectionName)
           && QSqlDatabase::database(m_connectionName, false).isOpen();
}

QString DatabaseManager::lastError() const
{
    return m_lastError;
}


// =====================================================================
//  Outils internes
// =====================================================================

QSqlDatabase DatabaseManager::db() const
{
    // Le 2e paramètre "false" : ne pas tenter de rouvrir automatiquement.
    return QSqlDatabase::database(m_connectionName, false);
}

bool DatabaseManager::prepareOperation()
{
    m_lastError.clear();
    if (!isOpen())
        return fail(QStringLiteral("La base de données n'est pas ouverte."));
    return true;
}

bool DatabaseManager::fail(const QString &message)
{
    m_lastError = message;
    qWarning().noquote() << "[DatabaseManager]" << message;
    return false;
}

bool DatabaseManager::failQuery(const QSqlQuery &query)
{
    const QString technical = query.lastError().text();
    QString message = technical;

    // On traduit les erreurs SQLite les plus courantes en message clair.
    if (technical.contains(QLatin1String("UNIQUE constraint failed")))
        message = QStringLiteral("Cet élément existe déjà (nom déjà utilisé).");
    else if (technical.contains(QLatin1String("FOREIGN KEY constraint failed")))
        message = QStringLiteral("Opération refusée : élément lié introuvable ou encore utilisé ailleurs.");
    else if (technical.contains(QLatin1String("CHECK constraint failed")))
        message = QStringLiteral("Valeur refusée par la base de données (format ou valeur invalide).");

    // On garde le détail technique entre crochets pour le débogage.
    if (message != technical)
        message += QStringLiteral(" [%1]").arg(technical);

    return fail(message);
}

bool DatabaseManager::failTransaction()
{
    return fail(QStringLiteral("Impossible de démarrer l'opération : %1")
                    .arg(db().lastError().text()));
}

bool DatabaseManager::failCommit()
{
    return fail(QStringLiteral("Impossible d'enregistrer les modifications : %1")
                    .arg(db().lastError().text()));
}

void DatabaseManager::notifyChanged()
{
    emit dataChanged();
}

bool DatabaseManager::execExpectingOneRow(QSqlQuery &query, const QString &notFoundMessage)
{
    if (!query.exec())
        return failQuery(query);
    if (query.numRowsAffected() == 0)
        return fail(notFoundMessage);
    return true;
}


// =====================================================================
//  Préparation de la base (clés étrangères + schéma)
// =====================================================================

bool DatabaseManager::enableForeignKeys()
{
    // SQLite ignore les clés étrangères tant qu'on ne les active pas, et
    // ce réglage est PROPRE À CHAQUE CONNEXION : il faut le refaire à
    // chaque ouverture (c'est ce que fait open()).
    QSqlQuery enable(db());
    if (!enable.exec(QStringLiteral("PRAGMA foreign_keys = ON")))
        return failQuery(enable);

    // Vérification : on relit la valeur pour être sûr que ça a marché.
    QSqlQuery check(db());
    if (!check.exec(QStringLiteral("PRAGMA foreign_keys")) || !check.next()
        || check.value(0).toInt() != 1) {
        return fail(QStringLiteral("Impossible d'activer les clés étrangères de SQLite."));
    }
    return true;
}

bool DatabaseManager::loadSchemaScript(QString &script)
{
    // schema.sql est embarqué dans l'exécutable via ressources.qrc
    // (préfixe "/database", fichier "schema.sql").
    QFile file(QStringLiteral(":/database/schema.sql"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return fail(QStringLiteral("schema.sql introuvable dans les ressources "
                                   "(vérifiez ressources.qrc)."));
    }
    script = QString::fromUtf8(file.readAll());
    return true;
}

bool DatabaseManager::runScript(const QString &script)
{
    // QSqlQuery::exec() n'exécute QU'UNE SEULE instruction à la fois.
    // On découpe donc le script en instructions, séparées par des ';'.
    //
    // Limites de ce découpage (le schéma actuel les respecte) :
    //  - pas de "--" ni de ';' à l'intérieur d'un texte entre apostrophes ;
    //  - pas de TRIGGER (leur corps contient des ';').

    // 1) On retire les commentaires "-- ..." (jusqu'à la fin de la ligne).
    QStringList cleanedLines;
    const QStringList lines = script.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const int commentStart = line.indexOf(QStringLiteral("--"));
        cleanedLines.append(commentStart >= 0 ? line.left(commentStart) : line);
    }

    // 2) On découpe en instructions et on les exécute une par une.
    const QStringList statements =
        cleanedLines.join(QLatin1Char('\n')).split(QLatin1Char(';'));

    for (const QString &rawStatement : statements) {
        const QString statement = rawStatement.trimmed();
        if (statement.isEmpty())   // parties vides entre deux ';' ou après le dernier
            continue;

        // Le PRAGMA est déjà traité par enableForeignKeys() : dans une
        // transaction, il n'aurait de toute façon aucun effet.
        if (statement.startsWith(QLatin1String("PRAGMA"), Qt::CaseInsensitive))
            continue;

        QSqlQuery query(db());
        if (!query.exec(statement)) {
            return fail(QStringLiteral("Erreur dans le schéma SQL : %1\nInstruction : %2")
                            .arg(query.lastError().text(), statement));
        }
    }
    return true;
}

bool DatabaseManager::initializeSchema()
{
    QString script;
    if (!loadSchemaScript(script))
        return false;

    // Toute la création dans UNE transaction : si une instruction échoue,
    // rien n'est créé (pas de base à moitié construite).
    DbTransaction transaction(db());
    if (!transaction.isActive())
        return failTransaction();

    // Le script est rejouable sans risque (CREATE ... IF NOT EXISTS et
    // INSERT OR IGNORE) : on peut donc le lancer à chaque démarrage.
    if (!runScript(script))
        return false;

    if (!transaction.commit())
        return failCommit();
    return true;
}


// =====================================================================
//  Comptes
// =====================================================================

QList<Account> DatabaseManager::accounts()
{
    QList<Account> result;
    if (!prepareOperation())
        return result;

    // v_account_balances calcule le solde actuel de chaque compte.
    QSqlQuery query(db());
    const QString sql = QStringLiteral(
        "SELECT a.id, a.name, a.initial_balance_fcfa, a.position, v.balance_fcfa "
        "FROM accounts a "
        "JOIN v_account_balances v ON v.id = a.id "
        "ORDER BY a.position, a.id");
    if (!query.exec(sql)) {
        failQuery(query);
        return result;
    }

    while (query.next()) {
        Account account;
        account.id                 = query.value(0).toLongLong();
        account.name               = query.value(1).toString();
        account.initialBalanceFcfa = query.value(2).toLongLong();
        account.position           = query.value(3).toInt();
        account.balanceFcfa        = query.value(4).toLongLong();
        result.append(account);
    }
    return result;
}

qint64 DatabaseManager::addAccount(const QString &name, qint64 initialBalanceFcfa)
{
    if (!prepareOperation())
        return -1;

    const QString cleanName = name.trimmed();
    if (cleanName.isEmpty()) {
        fail(QStringLiteral("Le nom du compte ne peut pas être vide."));
        return -1;
    }

    // Le nouveau compte se place à la fin de la liste : position = max + 1
    // (ou 0 s'il n'y a encore aucun compte).
    QSqlQuery query(db());
    query.prepare(QStringLiteral(
        "INSERT INTO accounts (name, initial_balance_fcfa, position) "
        "VALUES (?, ?, (SELECT COALESCE(MAX(position), -1) + 1 FROM accounts))"));
    query.addBindValue(cleanName);
    query.addBindValue(initialBalanceFcfa);
    if (!query.exec()) {
        failQuery(query);
        return -1;
    }

    const qint64 newId = query.lastInsertId().toLongLong();
    notifyChanged();
    return newId;
}

bool DatabaseManager::updateAccount(qint64 id, const QString &name, qint64 initialBalanceFcfa)
{
    if (!prepareOperation())
        return false;

    const QString cleanName = name.trimmed();
    if (cleanName.isEmpty())
        return fail(QStringLiteral("Le nom du compte ne peut pas être vide."));

    QSqlQuery query(db());
    query.prepare(QStringLiteral(
        "UPDATE accounts SET name = ?, initial_balance_fcfa = ? WHERE id = ?"));
    query.addBindValue(cleanName);
    query.addBindValue(initialBalanceFcfa);
    query.addBindValue(id);
    if (!execExpectingOneRow(query, QStringLiteral("Compte introuvable.")))
        return false;

    notifyChanged();
    return true;
}

qint64 DatabaseManager::countTransactions(qint64 accountId)
{
    QSqlQuery query(db());
    query.prepare(QStringLiteral("SELECT COUNT(*) FROM transactions WHERE account_id = ?"));
    query.addBindValue(accountId);
    if (!query.exec() || !query.next()) {
        failQuery(query);
        return -1;
    }
    return query.value(0).toLongLong();
}

qint64 DatabaseManager::countTransactionsOfAccount(qint64 accountId)
{
    if (!prepareOperation())
        return -1;
    return countTransactions(accountId);
}

bool DatabaseManager::deleteAccount(qint64 accountId, bool alsoDeleteTransactions)
{
    if (!prepareOperation())
        return false;

    // Transaction : on supprime les transactions ET le compte, ou rien.
    DbTransaction transaction(db());
    if (!transaction.isActive())
        return failTransaction();

    const qint64 count = countTransactions(accountId);
    if (count < 0)
        return false;

    // Le schéma interdit (ON DELETE RESTRICT) de supprimer un compte qui
    // contient des transactions : on prévient avant, avec un message clair.
    if (count > 0 && !alsoDeleteTransactions) {
        return fail(QStringLiteral("Ce compte contient %1 transaction(s). "
                                   "Confirmez leur suppression pour supprimer le compte.")
                        .arg(count));
    }

    if (count > 0) {
        QSqlQuery deleteTransactions(db());
        deleteTransactions.prepare(QStringLiteral("DELETE FROM transactions WHERE account_id = ?"));
        deleteTransactions.addBindValue(accountId);
        if (!deleteTransactions.exec())
            return failQuery(deleteTransactions);
    }

    QSqlQuery deleteAccountQuery(db());
    deleteAccountQuery.prepare(QStringLiteral("DELETE FROM accounts WHERE id = ?"));
    deleteAccountQuery.addBindValue(accountId);
    if (!execExpectingOneRow(deleteAccountQuery, QStringLiteral("Compte introuvable.")))
        return false;

    if (!transaction.commit())
        return failCommit();
    notifyChanged();
    return true;
}

bool DatabaseManager::reorderAccounts(const QList<qint64> &orderedIds)
{
    if (!prepareOperation())
        return false;

    // Vérifications : pas de doublon, et la liste doit contenir TOUS les comptes.
    if (uniqueIds(orderedIds).size() != orderedIds.size())
        return fail(QStringLiteral("Réorganisation impossible : un compte apparaît deux fois."));

    DbTransaction transaction(db());
    if (!transaction.isActive())
        return failTransaction();

    QSqlQuery countQuery(db());
    if (!countQuery.exec(QStringLiteral("SELECT COUNT(*) FROM accounts")) || !countQuery.next())
        return failQuery(countQuery);
    if (countQuery.value(0).toLongLong() != orderedIds.size())
        return fail(QStringLiteral("Réorganisation impossible : la liste ne contient pas tous les comptes."));

    // Chaque compte reçoit pour position son rang dans la liste (0, 1, 2...).
    for (int rank = 0; rank < orderedIds.size(); ++rank) {
        QSqlQuery update(db());
        update.prepare(QStringLiteral("UPDATE accounts SET position = ? WHERE id = ?"));
        update.addBindValue(rank);
        update.addBindValue(orderedIds.at(rank));
        if (!execExpectingOneRow(update,
                QStringLiteral("Réorganisation impossible : compte introuvable (id %1).")
                    .arg(orderedIds.at(rank))))
            return false;
    }

    if (!transaction.commit())
        return failCommit();
    notifyChanged();
    return true;
}


// =====================================================================
//  Catégories
// =====================================================================

QList<Category> DatabaseManager::categories()
{
    QList<Category> result;
    if (!prepareOperation())
        return result;

    QSqlQuery query(db());
    if (!query.exec(QStringLiteral(
            "SELECT id, name, color FROM categories ORDER BY name COLLATE NOCASE"))) {
        failQuery(query);
        return result;
    }

    while (query.next()) {
        Category category;
        category.id    = query.value(0).toLongLong();
        category.name  = query.value(1).toString();
        category.color = query.value(2).toString();
        result.append(category);
    }
    return result;
}

qint64 DatabaseManager::addCategory(const QString &name, const QString &color)
{
    if (!prepareOperation())
        return -1;

    const QString cleanName = name.trimmed();
    if (cleanName.isEmpty()) {
        fail(QStringLiteral("Le nom de la catégorie ne peut pas être vide."));
        return -1;
    }

    // La couleur doit être au format '#RRGGBB' (ex. '#FF8800').
    static const QRegularExpression colorFormat(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
    if (!colorFormat.match(color).hasMatch()) {
        fail(QStringLiteral("Couleur invalide : utilisez le format #RRGGBB (ex. #FF8800)."));
        return -1;
    }

    QSqlQuery query(db());
    query.prepare(QStringLiteral("INSERT INTO categories (name, color) VALUES (?, ?)"));
    query.addBindValue(cleanName);
    query.addBindValue(color);
    if (!query.exec()) {
        failQuery(query);
        return -1;
    }

    const qint64 newId = query.lastInsertId().toLongLong();
    notifyChanged();
    return newId;
}

bool DatabaseManager::updateCategory(qint64 id, const QString &name, const QString &color)
{
    if (!prepareOperation())
        return false;

    const QString cleanName = name.trimmed();
    if (cleanName.isEmpty())
        return fail(QStringLiteral("Le nom de la catégorie ne peut pas être vide."));

    static const QRegularExpression colorFormat(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
    if (!colorFormat.match(color).hasMatch())
        return fail(QStringLiteral("Couleur invalide : utilisez le format #RRGGBB (ex. #FF8800)."));

    QSqlQuery query(db());
    query.prepare(QStringLiteral("UPDATE categories SET name = ?, color = ? WHERE id = ?"));
    query.addBindValue(cleanName);
    query.addBindValue(color);
    query.addBindValue(id);
    if (!execExpectingOneRow(query, QStringLiteral("Catégorie introuvable.")))
        return false;

    notifyChanged();
    return true;
}

bool DatabaseManager::deleteCategory(qint64 id)
{
    if (!prepareOperation())
        return false;

    DbTransaction transaction(db());
    if (!transaction.isActive())
        return failTransaction();

    QSqlQuery lastCategoryQuery(db());
    lastCategoryQuery.prepare(QStringLiteral(
        "SELECT COUNT(*) FROM budget_categories bc "
        "WHERE bc.category_id = ? "
        "AND (SELECT COUNT(*) FROM budget_categories linked "
        "     WHERE linked.budget_id = bc.budget_id) = 1"));
    lastCategoryQuery.addBindValue(id);
    if (!lastCategoryQuery.exec() || !lastCategoryQuery.next())
        return failQuery(lastCategoryQuery);
    if (lastCategoryQuery.value(0).toLongLong() > 0) {
        return fail(QStringLiteral(
            "Cette catégorie est la seule d'un budget. Supprimez ou modifiez "
            "ce budget avant de supprimer la catégorie."));
    }
    lastCategoryQuery.finish();

    // Les clés étrangères du schéma font le reste : les transactions de
    // cette catégorie passent à "sans catégorie" (SET NULL) et la
    // catégorie disparaît de ses budgets (CASCADE). La vérification
    // ci-dessus garantit qu'aucun budget ne devient vide.
    QSqlQuery query(db());
    query.prepare(QStringLiteral("DELETE FROM categories WHERE id = ?"));
    query.addBindValue(id);
    if (!execExpectingOneRow(query, QStringLiteral("Catégorie introuvable.")))
        return false;

    if (!transaction.commit())
        return failCommit();
    notifyChanged();
    return true;
}


// =====================================================================
//  Transactions
// =====================================================================

bool DatabaseManager::validateTransaction(const Transaction &transaction)
{
    if (transaction.amountFcfa <= 0)
        return fail(QStringLiteral("Le montant doit être un entier strictement positif (en FCFA)."));
    if (!transaction.date.isValid())
        return fail(QStringLiteral("La date de la transaction est invalide."));
    if (transaction.categoryId != kNoId && transaction.categoryId <= 0)
        return fail(QStringLiteral("L'identifiant de catégorie est invalide."));
    return true;
}

QList<Transaction> DatabaseManager::transactions(const TransactionFilter &filter)
{
    QList<Transaction> result;
    if (!prepareOperation())
        return result;

    // On construit la clause WHERE critère par critère. Les valeurs ne
    // sont JAMAIS collées dans le texte SQL : elles passent par des "?"
    // (paramètres liés), ce qui évite les erreurs et les injections SQL.
    QStringList conditions;
    QVariantList parameters;

    if (filter.accountId > 0) {
        conditions << QStringLiteral("account_id = ?");
        parameters << filter.accountId;
    }
    if (filter.categoryId > 0) {
        conditions << QStringLiteral("category_id = ?");
        parameters << filter.categoryId;
    }
    if (filter.filterByType) {
        conditions << QStringLiteral("type = ?");
        parameters << typeToDb(filter.type);
    }
    if (filter.dateFrom.isValid()) {
        conditions << QStringLiteral("transaction_date >= ?");
        parameters << filter.dateFrom.toString(Qt::ISODate);
    }
    if (filter.dateTo.isValid()) {
        conditions << QStringLiteral("transaction_date <= ?");
        parameters << filter.dateTo.toString(Qt::ISODate);
    }
    if (filter.minAmountFcfa >= 0) {
        conditions << QStringLiteral("amount_fcfa >= ?");
        parameters << filter.minAmountFcfa;
    }
    if (filter.maxAmountFcfa >= 0) {
        conditions << QStringLiteral("amount_fcfa <= ?");
        parameters << filter.maxAmountFcfa;
    }
    const QString searchedText = filter.text.trimmed();
    if (!searchedText.isEmpty()) {
        // ESCAPE '\' : voir escapeLike(). (SQLite ignore la casse pour les
        // lettres sans accent seulement.)
        conditions << QStringLiteral("description LIKE ? ESCAPE '\\'");
        parameters << QStringLiteral("%") + escapeLike(searchedText) + QStringLiteral("%");
    }

    QString sql = QStringLiteral(
        "SELECT id, account_id, category_id, type, amount_fcfa, transaction_date, description "
        "FROM transactions");
    if (!conditions.isEmpty())
        sql += QStringLiteral(" WHERE ") + conditions.join(QStringLiteral(" AND "));
    sql += QStringLiteral(" ORDER BY transaction_date DESC, id DESC");

    QSqlQuery query(db());
    query.prepare(sql);
    for (const QVariant &parameter : parameters)
        query.addBindValue(parameter);
    if (!query.exec()) {
        failQuery(query);
        return result;
    }

    while (query.next()) {
        Transaction transaction;
        transaction.id          = query.value(0).toLongLong();
        transaction.accountId   = query.value(1).toLongLong();
        transaction.categoryId  = idFromVariant(query.value(2));
        transaction.type        = typeFromDb(query.value(3).toString());
        transaction.amountFcfa  = query.value(4).toLongLong();
        transaction.date        = QDate::fromString(query.value(5).toString(), Qt::ISODate);
        transaction.description = query.value(6).toString();
        result.append(transaction);
    }
    return result;
}

qint64 DatabaseManager::addTransaction(const Transaction &transaction)
{
    if (!prepareOperation())
        return -1;
    if (!validateTransaction(transaction))
        return -1;

    QSqlQuery query(db());
    query.prepare(QStringLiteral(
        "INSERT INTO transactions "
        "(account_id, category_id, type, amount_fcfa, transaction_date, description) "
        "VALUES (?, ?, ?, ?, ?, ?)"));
    query.addBindValue(transaction.accountId);
    // QVariant() "vide" est enregistré comme NULL (= sans catégorie).
    query.addBindValue(transaction.categoryId > 0 ? QVariant(transaction.categoryId) : QVariant());
    query.addBindValue(typeToDb(transaction.type));
    query.addBindValue(transaction.amountFcfa);
    query.addBindValue(transaction.date.toString(Qt::ISODate));
    query.addBindValue(transaction.description);
    if (!query.exec()) {
        failQuery(query);
        return -1;
    }

    const qint64 newId = query.lastInsertId().toLongLong();
    notifyChanged();
    return newId;
}

bool DatabaseManager::updateTransaction(const Transaction &transaction)
{
    if (!prepareOperation())
        return false;
    if (!validateTransaction(transaction))
        return false;

    QSqlQuery query(db());
    query.prepare(QStringLiteral(
        "UPDATE transactions SET "
        "account_id = ?, category_id = ?, type = ?, amount_fcfa = ?, "
        "transaction_date = ?, description = ? "
        "WHERE id = ?"));
    query.addBindValue(transaction.accountId);
    query.addBindValue(transaction.categoryId > 0 ? QVariant(transaction.categoryId) : QVariant());
    query.addBindValue(typeToDb(transaction.type));
    query.addBindValue(transaction.amountFcfa);
    query.addBindValue(transaction.date.toString(Qt::ISODate));
    query.addBindValue(transaction.description);
    query.addBindValue(transaction.id);
    if (!execExpectingOneRow(query, QStringLiteral("Transaction introuvable.")))
        return false;

    notifyChanged();
    return true;
}

bool DatabaseManager::deleteTransaction(qint64 id)
{
    if (!prepareOperation())
        return false;

    QSqlQuery query(db());
    query.prepare(QStringLiteral("DELETE FROM transactions WHERE id = ?"));
    query.addBindValue(id);
    if (!execExpectingOneRow(query, QStringLiteral("Transaction introuvable.")))
        return false;

    notifyChanged();
    return true;
}


// =====================================================================
//  Transactions récurrentes
// =====================================================================

QList<RecurringTransaction> DatabaseManager::recurringTransactions()
{
    QList<RecurringTransaction> result;
    if (!prepareOperation())
        return result;

    QSqlQuery query(db());
    if (!query.exec(QStringLiteral(
            "SELECT id, account_id, category_id, type, amount_fcfa, day_of_month, "
            "description, last_applied_month "
            "FROM recurring_transactions ORDER BY day_of_month, id"))) {
        failQuery(query);
        return result;
    }
    while (query.next()) {
        RecurringTransaction r;
        r.id = query.value(0).toLongLong();
        r.accountId = query.value(1).toLongLong();
        r.categoryId = idFromVariant(query.value(2));
        r.type = typeFromDb(query.value(3).toString());
        r.amountFcfa = query.value(4).toLongLong();
        r.dayOfMonth = query.value(5).toInt();
        r.description = query.value(6).toString();
        r.lastAppliedMonth = query.value(7).toString();
        result.append(r);
    }
    return result;
}

qint64 DatabaseManager::addRecurring(const RecurringTransaction &recurring)
{
    if (!prepareOperation())
        return -1;
    if (recurring.amountFcfa <= 0) {
        fail(QStringLiteral("Le montant doit être un entier strictement positif (en FCFA)."));
        return -1;
    }
    if (recurring.accountId <= 0) {
        fail(QStringLiteral("Choisissez un compte."));
        return -1;
    }
    if (recurring.dayOfMonth < 1 || recurring.dayOfMonth > 31) {
        fail(QStringLiteral("Le jour du mois doit être compris entre 1 et 31."));
        return -1;
    }

    QSqlQuery query(db());
    query.prepare(QStringLiteral(
        "INSERT INTO recurring_transactions "
        "(account_id, category_id, type, amount_fcfa, day_of_month, description) "
        "VALUES (?, ?, ?, ?, ?, ?)"));
    query.addBindValue(recurring.accountId);
    query.addBindValue(recurring.categoryId > 0 ? QVariant(recurring.categoryId) : QVariant());
    query.addBindValue(typeToDb(recurring.type));
    query.addBindValue(recurring.amountFcfa);
    query.addBindValue(recurring.dayOfMonth);
    query.addBindValue(recurring.description);
    if (!query.exec()) {
        failQuery(query);
        return -1;
    }
    const qint64 newId = query.lastInsertId().toLongLong();
    notifyChanged();
    return newId;
}

bool DatabaseManager::deleteRecurring(qint64 id)
{
    if (!prepareOperation())
        return false;
    QSqlQuery query(db());
    query.prepare(QStringLiteral("DELETE FROM recurring_transactions WHERE id = ?"));
    query.addBindValue(id);
    if (!execExpectingOneRow(query, QStringLiteral("Modèle récurrent introuvable.")))
        return false;
    notifyChanged();
    return true;
}

int DatabaseManager::applyRecurring(const QDate &today, bool onlyDue)
{
    if (!prepareOperation())
        return -1;

    const QString month = today.toString(QStringLiteral("yyyy-MM"));
    const QList<RecurringTransaction> templates = recurringTransactions();
    if (templates.isEmpty())
        return 0;

    DbTransaction transaction(db());
    if (!transaction.isActive()) {
        failTransaction();
        return -1;
    }

    int created = 0;
    for (const RecurringTransaction &r : templates) {
        if (r.lastAppliedMonth == month)
            continue;                                   // déjà fait ce mois-ci
        const int day = qMin(r.dayOfMonth, today.daysInMonth());
        if (onlyDue && day > today.day())
            continue;                                   // pas encore le jour

        QSqlQuery insert(db());
        insert.prepare(QStringLiteral(
            "INSERT INTO transactions "
            "(account_id, category_id, type, amount_fcfa, transaction_date, description) "
            "VALUES (?, ?, ?, ?, ?, ?)"));
        insert.addBindValue(r.accountId);
        insert.addBindValue(r.categoryId > 0 ? QVariant(r.categoryId) : QVariant());
        insert.addBindValue(typeToDb(r.type));
        insert.addBindValue(r.amountFcfa);
        insert.addBindValue(QDate(today.year(), today.month(), day).toString(Qt::ISODate));
        insert.addBindValue(r.description);
        if (!insert.exec()) {
            failQuery(insert);
            return -1;
        }

        QSqlQuery mark(db());
        mark.prepare(QStringLiteral(
            "UPDATE recurring_transactions SET last_applied_month = ? WHERE id = ?"));
        mark.addBindValue(month);
        mark.addBindValue(r.id);
        if (!mark.exec()) {
            failQuery(mark);
            return -1;
        }
        ++created;
    }

    if (!transaction.commit()) {
        failCommit();
        return -1;
    }
    if (created > 0)
        notifyChanged();
    return created;
}


// =====================================================================
//  Budgets
// =====================================================================

bool DatabaseManager::validateBudgetFields(const QString &name, qint64 limitFcfa,
                                           const QList<qint64> &categoryIds)
{
    if (name.trimmed().isEmpty())
        return fail(QStringLiteral("Le nom du budget ne peut pas être vide."));
    if (limitFcfa <= 0)
        return fail(QStringLiteral("Le plafond doit être un entier strictement positif (en FCFA)."));
    if (categoryIds.isEmpty())
        return fail(QStringLiteral("Un budget doit contenir au moins une catégorie."));
    for (qint64 categoryId : categoryIds) {
        if (categoryId <= 0)
            return fail(QStringLiteral("L'identifiant de catégorie du budget est invalide."));
    }
    return true;
}

bool DatabaseManager::insertBudgetLinks(qint64 budgetId, const QList<qint64> &categoryIds)
{
    for (qint64 categoryId : categoryIds) {
        QSqlQuery query(db());
        query.prepare(QStringLiteral(
            "INSERT INTO budget_categories (budget_id, category_id) VALUES (?, ?)"));
        query.addBindValue(budgetId);
        query.addBindValue(categoryId);
        if (!query.exec())
            return failQuery(query);
    }
    return true;
}

QList<Budget> DatabaseManager::budgets()
{
    QList<Budget> result;
    if (!prepareOperation())
        return result;

    // 1) Les catégories de chaque budget, regroupées par identifiant de budget.
    QHash<qint64, QList<qint64>> categoriesByBudget;
    QSqlQuery linksQuery(db());
    if (!linksQuery.exec(QStringLiteral(
            "SELECT budget_id, category_id FROM budget_categories "
            "ORDER BY budget_id, category_id"))) {
        failQuery(linksQuery);
        return result;
    }
    while (linksQuery.next())
        categoriesByBudget[linksQuery.value(0).toLongLong()].append(linksQuery.value(1).toLongLong());

    // 2) Les budgets, avec le montant déjà dépensé ce mois-ci
    //    (calculé par la vue v_budget_progress).
    QSqlQuery budgetsQuery(db());
    if (!budgetsQuery.exec(QStringLiteral(
            "SELECT budget_id, budget_name, limit_fcfa, spent_fcfa "
            "FROM v_budget_progress ORDER BY budget_name COLLATE NOCASE"))) {
        failQuery(budgetsQuery);
        return result;
    }
    while (budgetsQuery.next()) {
        Budget budget;
        budget.id          = budgetsQuery.value(0).toLongLong();
        budget.name        = budgetsQuery.value(1).toString();
        budget.limitFcfa   = budgetsQuery.value(2).toLongLong();
        budget.spentFcfa   = budgetsQuery.value(3).toLongLong();
        budget.categoryIds = categoriesByBudget.value(budget.id);
        result.append(budget);
    }
    return result;
}

qint64 DatabaseManager::addBudget(const QString &name, qint64 limitFcfa,
                                  const QList<qint64> &categoryIds)
{
    if (!prepareOperation())
        return -1;

    const QList<qint64> distinctCategories = uniqueIds(categoryIds);
    if (!validateBudgetFields(name, limitFcfa, distinctCategories))
        return -1;

    // Transaction : le budget et ses liens avec les catégories sont créés
    // ensemble, ou pas du tout.
    DbTransaction transaction(db());
    if (!transaction.isActive()) {
        failTransaction();
        return -1;
    }

    QSqlQuery query(db());
    query.prepare(QStringLiteral("INSERT INTO budgets (name, limit_fcfa) VALUES (?, ?)"));
    query.addBindValue(name.trimmed());
    query.addBindValue(limitFcfa);
    if (!query.exec()) {
        failQuery(query);
        return -1;
    }
    const qint64 newId = query.lastInsertId().toLongLong();

    if (!insertBudgetLinks(newId, distinctCategories))
        return -1;

    if (!transaction.commit()) {
        failCommit();
        return -1;
    }
    notifyChanged();
    return newId;
}

bool DatabaseManager::updateBudget(const Budget &budget)
{
    if (!prepareOperation())
        return false;

    const QList<qint64> distinctCategories = uniqueIds(budget.categoryIds);
    if (!validateBudgetFields(budget.name, budget.limitFcfa, distinctCategories))
        return false;

    DbTransaction transaction(db());
    if (!transaction.isActive())
        return failTransaction();

    QSqlQuery update(db());
    update.prepare(QStringLiteral("UPDATE budgets SET name = ?, limit_fcfa = ? WHERE id = ?"));
    update.addBindValue(budget.name.trimmed());
    update.addBindValue(budget.limitFcfa);
    update.addBindValue(budget.id);
    if (!execExpectingOneRow(update, QStringLiteral("Budget introuvable.")))
        return false;

    // Les catégories sont remplacées en bloc : on efface les anciens liens
    // puis on recrée les nouveaux.
    QSqlQuery clearLinks(db());
    clearLinks.prepare(QStringLiteral("DELETE FROM budget_categories WHERE budget_id = ?"));
    clearLinks.addBindValue(budget.id);
    if (!clearLinks.exec())
        return failQuery(clearLinks);

    if (!insertBudgetLinks(budget.id, distinctCategories))
        return false;

    if (!transaction.commit())
        return failCommit();
    notifyChanged();
    return true;
}

bool DatabaseManager::deleteBudget(qint64 id)
{
    if (!prepareOperation())
        return false;

    // Les liens budget <-> catégories disparaissent automatiquement (CASCADE).
    QSqlQuery query(db());
    query.prepare(QStringLiteral("DELETE FROM budgets WHERE id = ?"));
    query.addBindValue(id);
    if (!execExpectingOneRow(query, QStringLiteral("Budget introuvable.")))
        return false;

    notifyChanged();
    return true;
}


// =====================================================================
//  Réinitialisation
// =====================================================================

bool DatabaseManager::resetAllData()
{
    if (!prepareOperation())
        return false;

    QString schemaScript;
    if (!loadSchemaScript(schemaScript))
        return false;

    // Tout dans une transaction : si une étape échoue, rien n'est effacé.
    DbTransaction transaction(db());
    if (!transaction.isActive())
        return failTransaction();

    // L'ordre compte : on efface d'abord les tables qui DÉPENDENT des autres
    // (transactions et liens), puis celles dont elles dépendent.
    // sqlite_sequence remet les compteurs d'identifiants à zéro.
    const QStringList deletions = {
        QStringLiteral("DELETE FROM transactions"),
        QStringLiteral("DELETE FROM recurring_transactions"),
        QStringLiteral("DELETE FROM budget_categories"),
        QStringLiteral("DELETE FROM budgets"),
        QStringLiteral("DELETE FROM accounts"),
        QStringLiteral("DELETE FROM categories"),
        QStringLiteral("DELETE FROM sqlite_sequence")
    };
    for (const QString &sql : deletions) {
        QSqlQuery query(db());
        if (!query.exec(sql))
            return failQuery(query);
    }

    // Rejoue le schéma : les tables existent déjà (rien ne change), et les
    // catégories par défaut sont réinsérées.
    if (!runScript(schemaScript))
        return false;

    if (!transaction.commit())
        return failCommit();
    notifyChanged();
    return true;
}
