#include "statsengine.h"

#include "formatutils.h"

#include <QHash>
#include <QMap>
#include <algorithm>

QList<CategoryTotal> StatsEngine::categoryTotals(const QList<Transaction> &transactions,
                                                 const QList<Category> &categories,
                                                 TransactionType type)
{
    QHash<qint64, Category> byId;
    for (const Category &c : categories)
        byId.insert(c.id, c);

    QMap<qint64, qint64> sums;
    for (const Transaction &t : transactions) {
        if (t.type == type)
            sums[t.categoryId] += t.amountFcfa;
    }

    QList<CategoryTotal> result;
    for (auto it = sums.constBegin(); it != sums.constEnd(); ++it) {
        CategoryTotal total;
        if (byId.contains(it.key())) {
            total.name = byId.value(it.key()).name;
            total.color = byId.value(it.key()).color;
        } else {
            total.name = QStringLiteral("Sans catégorie");
            total.color = QStringLiteral("#8890B5");
        }
        total.total = it.value();
        result.append(total);
    }
    std::sort(result.begin(), result.end(),
              [](const CategoryTotal &a, const CategoryTotal &b) { return a.total > b.total; });
    return result;
}

Stats StatsEngine::compute(const QList<Transaction> &transactions,
                           const QList<Category> &categories,
                           const QDate &today)
{
    Stats s;
    s.count = transactions.size();

    QMap<QString, MonthTotal> months;
    const QString currentMonth = today.toString(QStringLiteral("yyyy-MM"));
    qint64 currentMonthExpense = 0;

    for (const Transaction &t : transactions) {
        const QString month = t.date.toString(QStringLiteral("yyyy-MM"));
        MonthTotal &m = months[month];
        m.month = month;

        if (t.type == TransactionType::Income) {
            s.income += t.amountFcfa;
            m.income += t.amountFcfa;
        } else {
            s.expense += t.amountFcfa;
            m.expense += t.amountFcfa;
            if (month == currentMonth)
                currentMonthExpense += t.amountFcfa;
            if (t.amountFcfa > s.biggestExpense) {
                s.biggestExpense = t.amountFcfa;
                s.biggestExpenseLabel = t.description.isEmpty() ? QStringLiteral("(sans description)")
                                                                : t.description;
            }
        }
    }
    s.net = s.income - s.expense;

    const QList<MonthTotal> allMonths = months.values();
    const int start = qMax(0, allMonths.size() - 12);
    for (int i = start; i < allMonths.size(); ++i)
        s.byMonth.append(allMonths.at(i));

    qint64 netSum = 0;
    for (const MonthTotal &m : allMonths) {
        netSum += m.income - m.expense;
        if (m.expense > s.priciestMonthTotal) {
            s.priciestMonthTotal = m.expense;
            s.priciestMonth = m.month;
        }
    }
    if (!allMonths.isEmpty())
        s.avgMonthlyNet = netSum / allMonths.size();

    s.expenseByCategory = categoryTotals(transactions, categories, TransactionType::Expense);
    if (!s.expenseByCategory.isEmpty() && s.expense > 0) {
        s.dominantCategory = s.expenseByCategory.first().name;
        s.dominantPercent = int(s.expenseByCategory.first().total * 100 / s.expense);
    }

    if (s.income > 0)
        s.savingsRatePercent = int((s.income - s.expense) * 100 / s.income);
    else if (s.expense > 0)
        s.savingsRatePercent = -100;

    if (s.count == 0) {
        s.healthScore = 50;
        s.healthLabel = QStringLiteral("—");
    } else {
        int score = 40 + int(s.savingsRatePercent * 1.5);
        s.healthScore = qBound(5, score, 100);
        if (s.healthScore >= 80)      s.healthLabel = QStringLiteral("Excellent");
        else if (s.healthScore >= 60) s.healthLabel = QStringLiteral("Bon");
        else if (s.healthScore >= 40) s.healthLabel = QStringLiteral("Moyen");
        else                          s.healthLabel = QStringLiteral("Fragile");
    }

    s.avgExpensePerDay = currentMonthExpense / qMax(1, today.day());
    s.forecastMonthEnd = s.avgExpensePerDay * today.daysInMonth();

    if (s.count == 0) {
        s.advice << QStringLiteral("Ajoutez vos premières transactions pour obtenir des conseils personnalisés.");
    } else {
        if (s.income > 0 && s.savingsRatePercent < 10)
            s.advice << QStringLiteral("Votre taux d'épargne est de %1 % : visez au moins 10 à 20 % de vos revenus.")
                            .arg(s.savingsRatePercent);
        else if (s.income > 0)
            s.advice << QStringLiteral("Bravo : vous épargnez %1 % de vos revenus.").arg(s.savingsRatePercent);
        if (s.expense > s.income)
            s.advice << QStringLiteral("Vos dépenses dépassent vos revenus de %1.")
                            .arg(formatFcfa(s.expense - s.income));
        if (s.dominantPercent >= 40)
            s.advice << QStringLiteral("La catégorie « %1 » pèse %2 % de vos dépenses : c'est là qu'il y a le plus à gagner.")
                            .arg(s.dominantCategory).arg(s.dominantPercent);
        if (s.avgMonthlyNet > 0)
            s.advice << QStringLiteral("Au rythme actuel, vous mettez de côté environ %1 par mois.")
                            .arg(formatFcfa(s.avgMonthlyNet));
        if (currentMonthExpense > 0)
            s.advice << QStringLiteral("Prévision : environ %1 de dépenses d'ici la fin du mois.")
                            .arg(formatFcfa(s.forecastMonthEnd));
    }
    return s;
}
