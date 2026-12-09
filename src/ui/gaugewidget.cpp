#include "gaugewidget.h"

#include "theme.h"

#include <QFont>
#include <QPainter>
#include <QPen>

GaugeWidget::GaugeWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(180);
}

void GaugeWidget::setScore(int score, const QString &label)
{
    m_score = qBound(0, score, 100);
    m_label = label;
    update();
}

void GaugeWidget::paintEvent(QPaintEvent *)
{
    Theme &theme = Theme::instance();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const int size = qMin(width() - 24, height() - 46);
    const QRectF ring((width() - size) / 2.0, 8, size, size);
    const QRectF arcRect = ring.adjusted(8, 8, -8, -8);

    QColor scoreColor = theme.green();
    if (m_score < 40)      scoreColor = theme.red();
    else if (m_score < 60) scoreColor = theme.orange();

    QPen back(theme.color(QStringLiteral("border")), 10);
    p.setPen(back);
    p.drawArc(arcRect, 0, 360 * 16);

    QPen front(scoreColor, 10);
    front.setCapStyle(Qt::RoundCap);
    p.setPen(front);
    p.drawArc(arcRect, 90 * 16, -int(360.0 * 16 * m_score / 100.0));

    p.setPen(theme.color(QStringLiteral("text")));
    QFont big = font();
    big.setPointSize(26);
    big.setBold(true);
    p.setFont(big);
    p.drawText(ring.adjusted(0, -8, 0, -8), Qt::AlignCenter, QString::number(m_score));

    QFont small = font();
    small.setPointSize(8);
    p.setFont(small);
    p.setPen(theme.color(QStringLiteral("muted")));
    p.drawText(ring.adjusted(0, 38, 0, 38), Qt::AlignCenter, QStringLiteral("/ 100"));

    QFont title = font();
    title.setPointSize(8);
    title.setBold(true);
    p.setFont(title);
    p.setPen(theme.color(QStringLiteral("text")));
    const QRectF below(0, ring.bottom() + 2, width(), 16);
    p.drawText(below, Qt::AlignCenter, QStringLiteral("SANTÉ FINANCIÈRE"));
    p.setPen(scoreColor);
    p.drawText(QRectF(0, below.bottom(), width(), 16), Qt::AlignCenter, m_label);
}
