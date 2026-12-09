#include "chartfactory.h"

#include "formatutils.h"
#include "theme.h"

#include <QtCharts/QAreaSeries>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLegend>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QValueAxis>

#include <QDateTime>
#include <QLayout>
#include <QLayoutItem>
#include <QPainter>
#include <QPen>
#include <QWidget>

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
QT_CHARTS_USE_NAMESPACE
#endif

namespace {

void styleChart(QChart *chart, const QString &title)
{
    Theme &theme = Theme::instance();
    chart->setBackgroundVisible(false);
    chart->setTitle(title);
    chart->setTitleBrush(QBrush(theme.color(QStringLiteral("text"))));
    QFont titleFont = chart->titleFont();
    titleFont.setBold(true);
    titleFont.setPointSize(11);
    chart->setTitleFont(titleFont);
    chart->setMargins(QMargins(4, 4, 4, 4));
    chart->legend()->setLabelColor(theme.color(QStringLiteral("text")));
    chart->legend()->setFont(QFont(chart->legend()->font().family(), 9));
    chart->setAnimationOptions(QChart::NoAnimation);
}

void styleAxis(QAbstractAxis *axis)
{
    Theme &theme = Theme::instance();
    axis->setLabelsColor(theme.color(QStringLiteral("muted")));
    axis->setGridLineColor(theme.color(QStringLiteral("border")));
    axis->setLinePenColor(theme.color(QStringLiteral("border")));
}

QChartView *makeView(QChart *chart)
{
    QChartView *view = new QChartView(chart);
    view->setRenderHint(QPainter::Antialiasing);
    view->setMinimumHeight(260);
    view->setFrameShape(QFrame::NoFrame);
    view->setStyleSheet(QStringLiteral("background: transparent;"));
    return view;
}

QChartView *emptyChart(const QString &title)
{
    QChart *chart = new QChart;
    styleChart(chart, title + QStringLiteral("  —  aucune donnée"));
    chart->legend()->hide();
    return makeView(chart);
}

}

QWidget *ChartFactory::donut(const QList<CategoryTotal> &data, const QString &title)
{
    if (data.isEmpty())
        return emptyChart(title);

    Theme &theme = Theme::instance();
    const QList<QColor> palette = theme.chartPalette();

    qint64 total = 0;
    for (const CategoryTotal &c : data)
        total += c.total;

    QPieSeries *series = new QPieSeries;
    series->setHoleSize(0.5);
    series->setPieSize(0.92);
    int index = 0;
    for (const CategoryTotal &c : data) {
        const int percent = total > 0 ? int(c.total * 100 / total) : 0;
        QPieSlice *slice = series->append(
            QStringLiteral("%1 — %2 (%3 %)").arg(c.name, formatFcfa(c.total)).arg(percent),
            double(c.total));
        QColor color(c.color);
        if (!color.isValid() || c.color.compare(QLatin1String("#8890B5"), Qt::CaseInsensitive) == 0)
            color = palette.at(index % palette.size());
        slice->setBrush(color);
        slice->setPen(QPen(theme.color(QStringLiteral("bg")), 2));
        slice->setLabelVisible(false);
        ++index;
    }

    QChart *chart = new QChart;
    chart->addSeries(series);
    styleChart(chart, title);
    chart->legend()->setAlignment(Qt::AlignRight);
    return makeView(chart);
}

QWidget *ChartFactory::monthlyBars(const QList<MonthTotal> &months, const QString &title)
{
    if (months.isEmpty())
        return emptyChart(title);

    Theme &theme = Theme::instance();
    QBarSet *income = new QBarSet(QStringLiteral("Revenus"));
    QBarSet *expense = new QBarSet(QStringLiteral("Dépenses"));
    QBarSet *saving = new QBarSet(QStringLiteral("Épargne"));
    income->setColor(theme.green());
    expense->setColor(theme.red());
    saving->setColor(theme.blue());

    QStringList categories;
    qint64 maxValue = 1;
    for (const MonthTotal &m : months) {
        const qint64 saved = qMax<qint64>(0, m.income - m.expense);
        *income << double(m.income);
        *expense << double(m.expense);
        *saving << double(saved);
        maxValue = qMax(maxValue, qMax(m.income, qMax(m.expense, saved)));
        const QDate d = QDate::fromString(m.month + QStringLiteral("-01"), Qt::ISODate);
        categories << d.toString(QStringLiteral("MM/yy"));
    }

    QBarSeries *series = new QBarSeries;
    series->append(income);
    series->append(expense);
    series->append(saving);
    series->setBarWidth(0.8);

    QChart *chart = new QChart;
    chart->addSeries(series);
    styleChart(chart, title);
    chart->legend()->setAlignment(Qt::AlignBottom);

    QBarCategoryAxis *axisX = new QBarCategoryAxis;
    axisX->append(categories);
    styleAxis(axisX);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis;
    axisY->setRange(0, double(maxValue) * 1.1);
    axisY->setLabelFormat(QStringLiteral("%.0f"));
    axisY->setTickCount(6);
    styleAxis(axisY);
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    return makeView(chart);
}

QWidget *ChartFactory::timeline(const QList<QPair<QDate, qint64>> &points, bool income,
                                const QString &title)
{
    if (points.isEmpty())
        return emptyChart(title);

    Theme &theme = Theme::instance();
    const QColor lineColor = income ? theme.green() : theme.red();

    QLineSeries *line = new QLineSeries;
    line->setPen(QPen(lineColor, 3));
    line->setPointsVisible(true);
    qint64 maxValue = 1;
    for (const QPair<QDate, qint64> &p : points) {
        line->append(double(QDateTime(p.first, QTime(12, 0)).toMSecsSinceEpoch()), double(p.second));
        maxValue = qMax(maxValue, p.second);
    }
    if (points.size() == 1) {
        line->append(double(QDateTime(points.first().first.addDays(1), QTime(12, 0)).toMSecsSinceEpoch()),
                     double(points.first().second));
    }

    QLineSeries *base = new QLineSeries;
    base->append(line->at(0).x(), 0);
    base->append(line->at(line->count() - 1).x(), 0);

    QAreaSeries *area = new QAreaSeries(line, base);
    QColor fill = lineColor;
    fill.setAlpha(60);
    area->setBrush(fill);
    area->setPen(QPen(lineColor, 3));
    area->setPointsVisible(true);

    QChart *chart = new QChart;
    chart->addSeries(area);
    styleChart(chart, title);
    chart->legend()->hide();

    QDateTimeAxis *axisX = new QDateTimeAxis;
    axisX->setFormat(QStringLiteral("dd/MM"));
    axisX->setTickCount(qMin(8, qMax(2, int(points.size()) + 1)));
    styleAxis(axisX);
    chart->addAxis(axisX, Qt::AlignBottom);
    area->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis;
    axisY->setRange(0, double(maxValue) * 1.15);
    axisY->setLabelFormat(QStringLiteral("%.0f"));
    axisY->setTickCount(6);
    styleAxis(axisY);
    chart->addAxis(axisY, Qt::AlignLeft);
    area->attachAxis(axisY);

    return makeView(chart);
}

void ChartFactory::fill(QLayout *layout, QWidget *chart)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }
    layout->addWidget(chart);
}
