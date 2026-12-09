#pragma once
#include <QDate>
#include <QList>
#include <QPair>
#include <QString>

#include "statsengine.h"

class QLayout;
class QWidget;

class ChartFactory
{
public:
    static QWidget *donut(const QList<CategoryTotal> &data, const QString &title);

    static QWidget *monthlyBars(const QList<MonthTotal> &months, const QString &title);

    static QWidget *timeline(const QList<QPair<QDate, qint64>> &points, bool income,
                             const QString &title);

    static void fill(QLayout *layout, QWidget *chart);
};
