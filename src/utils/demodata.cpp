#include "demodata.h"

#include "databasemanager.h"

#include <QDate>
#include <QHash>
#include <QSettings>

namespace {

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

}

namespace DemoData {

bool seed(DatabaseManager *db)
{
    if (!db->accounts().isEmpty())
        return false;

    SignalPause pause(db);

    QHash<QString, qint64> categories;
    const QList<Category> existing = db->categories();
    for (const Category &c : existing)
        categories.insert(c.name, c.id);
    auto category = [&](const QString &name) {
        if (!categories.contains(name))
            categories.insert(name, db->addCategory(name));
        return categories.value(name);
    };

    const qint64 accounts[3] = {
        db->addAccount(QString::fromUtf8("Compte courant"), 100000),
        db->addAccount(QString::fromUtf8("Mobile Money"), 25000),
        db->addAccount(QString::fromUtf8("Épargne"), 200000)
    };
    for (qint64 id : accounts) {
        if (id <= 0)
            return false;
    }

    const QDate today = QDate::currentDate();
    for (int m = 3; m >= 0; --m) {
        const QDate first = QDate(today.year(), today.month(), 1).addMonths(-m);
        auto add = [&](int day, qint64 amount, const char *cat, int account, bool income, const char *label) {
            const QDate date = first.addDays(qMin(day, first.daysInMonth()) - 1);
            if (date > today)
                return;
            Transaction t;
            t.accountId = accounts[account];
            t.categoryId = category(QString::fromUtf8(cat));
            t.type = income ? TransactionType::Income : TransactionType::Expense;
            t.amountFcfa = amount;
            t.date = date;
            t.description = QString::fromUtf8(label);
            db->addTransaction(t);
        };

        if (m > 0) {
            add(5, 400000, "Salaire", 0, true, "Salaire mensuel");
            add(3, 120000, "Logement", 0, false, "Loyer");
        }
        add(8, 25000, "Logement", 1, false, "Internet et électricité");
        add(6, 18000 + m * 1700, "Alimentation", 1, false, "Courses au marché");
        add(14, 22500 - m * 900, "Alimentation", 1, false, "Supermarché");
        add(21, 15000 + m * 1200, "Alimentation", 1, false, "Restaurant");
        add(27, 19800, "Alimentation", 1, false, "Courses de fin de mois");
        add(4, 7500 + m * 500, "Transport", 1, false, "Taxi et zem");
        add(18, 12000, "Transport", 1, false, "Carburant");
        add(12, 15000, "Loisirs", 1, false, "Sortie entre amis");
        if (m % 2 == 0)
            add(24, 9000, "Loisirs", 1, false, "Cinéma");
        if (m == 3 || m == 1)
            add(16, 8500, "Santé", 1, false, "Pharmacie");
        if (m == 2 || m == 0)
            add(10, 35000, "Autre", 0, true, "Mission freelance");
        add(28, 5000, "Autre", 2, true, "Intérêts du compte épargne");
    }

    db->addBudget(QString::fromUtf8("Alimentation mensuelle"), 80000, { category(QString::fromUtf8("Alimentation")) });
    db->addBudget(QString::fromUtf8("Transport mensuel"), 35000, { category(QString::fromUtf8("Transport")) });
    db->addBudget(QString::fromUtf8("Loisirs"), 25000, { category(QString::fromUtf8("Loisirs")) });

    RecurringTransaction salary;
    salary.accountId = accounts[0];
    salary.categoryId = category(QString::fromUtf8("Salaire"));
    salary.type = TransactionType::Income;
    salary.amountFcfa = 400000;
    salary.dayOfMonth = 5;
    salary.description = QString::fromUtf8("Salaire mensuel");
    db->addRecurring(salary);

    RecurringTransaction rent;
    rent.accountId = accounts[0];
    rent.categoryId = category(QString::fromUtf8("Logement"));
    rent.type = TransactionType::Expense;
    rent.amountFcfa = 120000;
    rent.dayOfMonth = 3;
    rent.description = QString::fromUtf8("Loyer");
    db->addRecurring(rent);

    return true;
}

void seedIfFirstLaunch(DatabaseManager *db)
{
    QSettings settings(QStringLiteral("Cashfl00d"), QStringLiteral("Cashfl00d"));
    if (settings.value(QStringLiteral("demo/seeded"), false).toBool())
        return;
    seed(db);
    settings.setValue(QStringLiteral("demo/seeded"), true);
}

}
