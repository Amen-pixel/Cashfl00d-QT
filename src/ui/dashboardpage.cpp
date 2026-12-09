#include "dashboardpage.h"

#include "chartfactory.h"
#include "databasemanager.h"
#include "formatutils.h"
#include "statsengine.h"
#include "theme.h"
#include "transactiondialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
QFrame *makePanel(QWidget *parent, QVBoxLayout **innerLayout)
{
    QFrame *frame = new QFrame(parent);
    frame->setObjectName(QStringLiteral("panel"));
    QVBoxLayout *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(10, 10, 10, 10);
    *innerLayout = layout;
    return frame;
}
}

DashboardPage::DashboardPage(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    QPushButton *addButton = new QPushButton(tr("+  Ajouter une opération"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    connect(addButton, &QPushButton::clicked, this, &DashboardPage::addTransaction);

    QHBoxLayout *topRow = new QHBoxLayout;
    topRow->addWidget(addButton);
    topRow->addStretch();

    QVBoxLayout *donutOuter = nullptr;
    QFrame *donutPanel = makePanel(this, &donutOuter);
    m_donutLayout = new QVBoxLayout;
    donutOuter->addLayout(m_donutLayout);

    QVBoxLayout *barsOuter = nullptr;
    QFrame *barsPanel = makePanel(this, &barsOuter);
    m_barsLayout = new QVBoxLayout;
    barsOuter->addLayout(m_barsLayout);

    QHBoxLayout *chartsRow = new QHBoxLayout;
    chartsRow->addWidget(donutPanel, 1);
    chartsRow->addWidget(barsPanel, 1);

    QVBoxLayout *savingsInner = nullptr;
    QFrame *savingsPanel = makePanel(this, &savingsInner);
    QLabel *savingsTitle = new QLabel(tr("Taux d'épargne  (objectif recommandé : 20 % des revenus)"), savingsPanel);
    savingsTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_savingsBar = new QProgressBar(savingsPanel);
    m_savingsBar->setRange(0, 100);
    savingsInner->addWidget(savingsTitle);
    savingsInner->addWidget(m_savingsBar);

    QVBoxLayout *budgetInner = nullptr;
    QFrame *budgetPanel = makePanel(this, &budgetInner);
    m_budgetLabel = new QLabel(budgetPanel);
    m_budgetLabel->setObjectName(QStringLiteral("sectionTitle"));
    m_budgetBar = new QProgressBar(budgetPanel);
    m_budgetBar->setRange(0, 100);
    budgetInner->addWidget(m_budgetLabel);
    budgetInner->addWidget(m_budgetBar);

    QHBoxLayout *barsRow = new QHBoxLayout;
    barsRow->addWidget(savingsPanel, 1);
    barsRow->addWidget(budgetPanel, 1);

    QVBoxLayout *recentInner = nullptr;
    QFrame *recentPanel = makePanel(this, &recentInner);
    QLabel *recentTitle = new QLabel(tr("Dernières opérations"), recentPanel);
    recentTitle->setObjectName(QStringLiteral("sectionTitle"));
    m_recentList = new QListWidget(recentPanel);
    m_recentList->setMaximumHeight(170);
    m_recentList->setFocusPolicy(Qt::NoFocus);
    recentInner->addWidget(recentTitle);
    recentInner->addWidget(m_recentList);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->addLayout(topRow);
    main->addLayout(chartsRow, 3);
    main->addLayout(barsRow);
    main->addWidget(recentPanel);

    connect(m_db, &DatabaseManager::dataChanged, this, &DashboardPage::refresh);
    connect(&Theme::instance(), &Theme::changed, this, &DashboardPage::refresh);
    refresh();
}

void DashboardPage::refresh()
{
    const QList<Transaction> transactions = m_db->transactions();
    const QList<Category> categories = m_db->categories();
    const Stats stats = StatsEngine::compute(transactions, categories);

    ChartFactory::fill(m_donutLayout, ChartFactory::donut(stats.expenseByCategory,
                                                          tr("Dépenses par catégorie")));
    ChartFactory::fill(m_barsLayout, ChartFactory::monthlyBars(stats.byMonth,
                                                               tr("Comparaison mensuelle")));

    const int rate = qBound(0, stats.savingsRatePercent, 100);
    m_savingsBar->setValue(rate);
    m_savingsBar->setFormat(QString::number(stats.savingsRatePercent) + QStringLiteral(" % de vos revenus épargnés"));
    m_savingsBar->setStyleSheet(QStringLiteral("QProgressBar::chunk { background: %1; }")
        .arg((stats.savingsRatePercent >= 20 ? Theme::instance().green()
              : stats.savingsRatePercent >= 0 ? Theme::instance().orange()
                                              : Theme::instance().red()).name()));

    qint64 limit = 0;
    qint64 spent = 0;
    const QList<Budget> budgets = m_db->budgets();
    for (const Budget &b : budgets) {
        limit += b.limitFcfa;
        spent += b.spentFcfa;
    }
    if (limit > 0) {
        const int percent = int(spent * 100 / limit);
        m_budgetLabel->setText(tr("Budgets du mois en cours : %1 / %2")
                                   .arg(formatFcfa(spent), formatFcfa(limit)));
        m_budgetBar->setValue(qMin(100, percent));
        m_budgetBar->setFormat(QString::number(percent) + QStringLiteral(" % utilisé"));
        m_budgetBar->setStyleSheet(QStringLiteral("QProgressBar::chunk { background: %1; }")
            .arg((percent >= 100 ? Theme::instance().red()
                  : percent >= 80 ? Theme::instance().orange()
                                  : Theme::instance().green()).name()));
    } else {
        m_budgetLabel->setText(tr("Budgets du mois en cours : aucun budget défini"));
        m_budgetBar->setValue(0);
        m_budgetBar->setFormat(QStringLiteral("—"));
    }

    m_recentList->clear();
    int shown = 0;
    for (const Transaction &t : transactions) {
        if (++shown > 6)
            break;
        const bool income = t.type == TransactionType::Income;
        QListWidgetItem *item = new QListWidgetItem(
            QStringLiteral("%1   %2   %3%4")
                .arg(t.date.toString(QStringLiteral("dd/MM/yyyy")),
                     t.description.isEmpty() ? tr("(sans description)") : t.description,
                     income ? QStringLiteral("+ ") : QStringLiteral("- "),
                     formatFcfa(t.amountFcfa)),
            m_recentList);
        item->setForeground(income ? Theme::instance().green() : Theme::instance().red());
    }
}

void DashboardPage::addTransaction()
{
    if (m_db->accounts().isEmpty()) {
        QMessageBox::information(this, tr("Aucun compte"),
                                 tr("Créez d'abord un compte (menu « Comptes ») pour ajouter des opérations."));
        return;
    }
    TransactionDialog dialog(m_db, this);
    dialog.exec();
}
