#pragma once
#include <QDate>
#include <QList>
#include <QString>
#include <QStringList>

#include "databasemanager.h"

struct CategoryTotal
{
    QString name;
    QString color;
    qint64  total = 0;
};

struct MonthTotal
{
    QString month;
    qint64  income = 0;
    qint64  expense = 0;
};

struct Stats
{
    int     count = 0;
    qint64  income = 0;
    qint64  expense = 0;
    qint64  net = 0;

    int     savingsRatePercent = 0;
    int     healthScore = 0;
    QString healthLabel;

    qint64  avgExpensePerDay = 0;
    qint64  forecastMonthEnd = 0;

    qint64  biggestExpense = 0;
    QString biggestExpenseLabel;
    QString dominantCategory;
    int     dominantPercent = 0;
    QString priciestMonth;
    qint64  priciestMonthTotal = 0;
    qint64  avgMonthlyNet = 0;

    QList<CategoryTotal> expenseByCategory;
    QList<MonthTotal>    byMonth;
    QStringList          advice;
};

class StatsEngine
{
public:
    static Stats compute(const QList<Transaction> &transactions,
                         const QList<Category> &categories,
                         const QDate &today = QDate::currentDate());

    static QList<CategoryTotal> categoryTotals(const QList<Transaction> &transactions,
                                               const QList<Category> &categories,
                                               TransactionType type);
};
