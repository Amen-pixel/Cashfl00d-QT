#include "analysepage.h"

#include "databasemanager.h"
#include "formatutils.h"
#include "statsengine.h"
#include "theme.h"

#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QLayoutItem>
#include <QVBoxLayout>

AnalysePage::AnalysePage(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    m_grid = new QGridLayout;
    m_grid->setSpacing(12);

    m_adviceTitle = new QLabel(tr("Conseils automatiques"), this);
    m_adviceTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_adviceLabel = new QLabel(this);
    m_adviceLabel->setWordWrap(true);
    m_adviceLabel->setTextFormat(Qt::PlainText);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->addLayout(m_grid);
    main->addSpacing(8);
    main->addWidget(m_adviceTitle);
    main->addWidget(m_adviceLabel);
    main->addStretch();

    connect(m_db, &DatabaseManager::dataChanged, this, &AnalysePage::refresh);
    connect(&Theme::instance(), &Theme::changed, this, &AnalysePage::refresh);
    refresh();
}

void AnalysePage::refresh()
{
    Theme &theme = Theme::instance();
    const Stats s = StatsEngine::compute(m_db->transactions(), m_db->categories());

    while (QLayoutItem *item = m_grid->takeAt(0)) {
        if (QWidget *w = item->widget())
            w->deleteLater();
        delete item;
    }

    struct Card { QColor color; QString title; QString value; };
    QList<Card> cards;
    cards << Card{ theme.green(), tr("SCORE DE SANTÉ"),
                   QStringLiteral("%1 / 100 — %2").arg(s.healthScore).arg(s.healthLabel) };
    cards << Card{ theme.orange(), tr("DÉPENSE MOYENNE / JOUR"), formatFcfa(s.avgExpensePerDay) };
    cards << Card{ theme.blue(), tr("PRÉVISION DÉPENSES FIN DE MOIS"), formatFcfa(s.forecastMonthEnd) };
    cards << Card{ theme.red(), tr("PLUS GROSSE DÉPENSE"),
                   s.biggestExpense > 0
                       ? QStringLiteral("%1 · %2").arg(formatFcfa(s.biggestExpense), s.biggestExpenseLabel)
                       : QStringLiteral("—") };
    cards << Card{ theme.purple(), tr("CATÉGORIE DOMINANTE"),
                   s.dominantCategory.isEmpty() ? QStringLiteral("—")
                                                : QStringLiteral("%1 (%2 %)").arg(s.dominantCategory).arg(s.dominantPercent) };
    cards << Card{ theme.yellow(), tr("MOIS LE PLUS DÉPENSIER"),
                   s.priciestMonth.isEmpty() ? QStringLiteral("—")
                                             : QStringLiteral("%1 · %2").arg(s.priciestMonth, formatFcfa(s.priciestMonthTotal)) };

    for (int i = 0; i < cards.size(); ++i) {
        const Card &card = cards.at(i);
        QFrame *frame = new QFrame;
        frame->setObjectName(QStringLiteral("statCard"));
        frame->setStyleSheet(QStringLiteral("QFrame#statCard { background: %1; border: 2px solid %2; }")
                                 .arg(theme.color(QStringLiteral("panel")).name(), card.color.name()));
        QVBoxLayout *layout = new QVBoxLayout(frame);
        layout->setContentsMargins(16, 14, 16, 14);
        QLabel *title = new QLabel(card.title);
        title->setStyleSheet(QStringLiteral("color: %1; font-weight: 800; font-size: 9pt;").arg(card.color.name()));
        QLabel *value = new QLabel(card.value);
        value->setWordWrap(true);
        value->setStyleSheet(QStringLiteral("font-size: 15pt; font-weight: 800;"));
        layout->addWidget(title);
        layout->addWidget(value);
        layout->addStretch();
        frame->setMinimumHeight(110);
        m_grid->addWidget(frame, i / 3, i % 3);
    }

    QStringList lines;
    for (const QString &line : s.advice)
        lines << QStringLiteral("• ") + line;
    m_adviceLabel->setText(lines.join(QLatin1Char('\n')));
    m_adviceTitle->setStyleSheet(QStringLiteral("color: %1;").arg(theme.yellow().name()));
}
