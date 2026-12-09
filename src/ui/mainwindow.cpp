#include "mainwindow.h"

#include "analysepage.h"
#include "chartspage.h"
#include "dashboardpage.h"
#include "databasemanager.h"
#include "formatutils.h"
#include "gaugewidget.h"
#include "goalspage.h"
#include "pagebudget.h"
#include "pagecategorie.h"
#include "pagecompte.h"
#include "recurringpage.h"
#include "reportexporter.h"
#include "settingspage.h"
#include "statsengine.h"
#include "theme.h"
#include "transactionswidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>
#include <QVBoxLayout>

MainWindow::MainWindow(DatabaseManager *db, QWidget *parent)
    : QMainWindow(parent), m_db(db)
{
    setWindowTitle(QStringLiteral("Ca$hfl00d — Gestion financière"));
    resize(1320, 800);
    setMinimumSize(1050, 720);

    m_stack = new QStackedWidget(this);
    struct Entry { QString name; QWidget *page; };
    const QList<Entry> entries = {
        { tr("Tableau de bord"), new DashboardPage(m_db) },
        { tr("Transactions"),    new TransactionsWidget(m_db) },
        { tr("Comptes"),         new pagecompte(m_db) },
        { tr("Catégories"),      new pagecategorie(m_db) },
        { tr("Budgets"),         new pagebudget(m_db) },
        { tr("Graphiques"),      new ChartsPage(m_db) },
        { tr("Analyse"),         new AnalysePage(m_db) },
        { tr("Récurrentes"),     new RecurringPage(m_db) },
        { tr("Objectifs"),       new GoalsPage(m_db) },
        { tr("Réglages"),        new SettingsPage(m_db) }
    };
    for (const Entry &e : entries)
        m_stack->addWidget(wrap(e.name, e.page));

    QFrame *sidebar = new QFrame(this);
    sidebar->setObjectName(QStringLiteral("sidebar"));
    sidebar->setFixedWidth(240);
    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);
    sideLayout->setContentsMargins(0, 14, 0, 10);
    sideLayout->setSpacing(2);

    QLabel *brand = new QLabel(QStringLiteral("Ca$hfl00d"), sidebar);
    brand->setObjectName(QStringLiteral("brand"));
    brand->setContentsMargins(16, 0, 0, 8);
    sideLayout->addWidget(brand);

    for (int i = 0; i < entries.size(); ++i) {
        QPushButton *button = new QPushButton(entries.at(i).name, sidebar);
        button->setObjectName(QStringLiteral("navButton"));
        button->setCheckable(true);
        button->setCursor(Qt::PointingHandCursor);
        if (i < 9) {
            button->setToolTip(QStringLiteral("Ctrl+%1").arg(i + 1));
            QShortcut *shortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+%1").arg(i + 1)), this);
            connect(shortcut, &QShortcut::activated, this, [this, i]() { showPage(i); });
        }
        connect(button, &QPushButton::clicked, this, [this, i]() { showPage(i); });
        sideLayout->addWidget(button);
        m_navButtons.append(button);
    }

    QPushButton *reportButton = new QPushButton(tr("Rapport (PDF)"), sidebar);
    reportButton->setObjectName(QStringLiteral("navAction"));
    reportButton->setCursor(Qt::PointingHandCursor);
    connect(reportButton, &QPushButton::clicked, this, [this]() { ReportExporter::exportPdfDialog(m_db, this); });
    sideLayout->addSpacing(6);
    sideLayout->addWidget(reportButton);

    sideLayout->addStretch();

    QPushButton *themeButton = new QPushButton(sidebar);
    themeButton->setObjectName(QStringLiteral("navButton"));
    themeButton->setCursor(Qt::PointingHandCursor);
    themeButton->setToolTip(QStringLiteral("Ctrl+T"));
    auto updateThemeText = [themeButton]() {
        themeButton->setText(Theme::instance().isDark() ? QStringLiteral("Passer au thème clair")
                                                        : QStringLiteral("Passer au thème sombre"));
    };
    updateThemeText();
    auto toggleTheme = []() { Theme::instance().setDark(!Theme::instance().isDark()); };
    connect(themeButton, &QPushButton::clicked, this, toggleTheme);
    connect(&Theme::instance(), &Theme::changed, themeButton, updateThemeText);
    connect(new QShortcut(QKeySequence(QStringLiteral("Ctrl+T")), this), &QShortcut::activated, this, toggleTheme);
    sideLayout->addWidget(themeButton);
    sideLayout->addSpacing(6);

    m_gauge = new GaugeWidget(sidebar);
    sideLayout->addWidget(m_gauge);

    QHBoxLayout *kpiRow = new QHBoxLayout;
    kpiRow->setSpacing(12);
    kpiRow->addWidget(makeKpi(QStringLiteral("kpiGreen"), tr("REVENUS TOTAUX (+)"), &m_incomeLabel));
    kpiRow->addWidget(makeKpi(QStringLiteral("kpiRed"), tr("DÉPENSES TOTALES (-)"), &m_expenseLabel));
    kpiRow->addWidget(makeKpi(QStringLiteral("kpiBlue"), tr("SOLDE DES COMPTES"), &m_balanceLabel));
    kpiRow->addWidget(makeKpi(QStringLiteral("kpiPurple"), tr("RESTE À VIVRE"), &m_leftLabel));

    QVBoxLayout *rightLayout = new QVBoxLayout;
    rightLayout->setContentsMargins(14, 14, 14, 10);
    rightLayout->setSpacing(12);
    rightLayout->addLayout(kpiRow);
    rightLayout->addWidget(m_stack, 1);

    QWidget *central = new QWidget(this);
    QHBoxLayout *mainLayout = new QHBoxLayout(central);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);
    mainLayout->addWidget(sidebar);
    mainLayout->addLayout(rightLayout, 1);
    setCentralWidget(central);

    statusBar()->showMessage(tr("Base de données : %1").arg(DatabaseManager::defaultDatabasePath()));

    connect(m_db, &DatabaseManager::dataChanged, this, &MainWindow::refreshSummary);
    refreshSummary();
    showPage(0);

    const int created = m_db->applyRecurring(QDate::currentDate(), true);
    if (created > 0)
        statusBar()->showMessage(tr("%1 transaction(s) récurrente(s) créée(s) automatiquement.").arg(created), 8000);
}

QWidget *MainWindow::wrap(const QString &title, QWidget *body)
{
    QWidget *container = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(container);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);
    QLabel *label = new QLabel(title, container);
    label->setObjectName(QStringLiteral("pageTitle"));
    layout->addWidget(label);

    QScrollArea *scroll = new QScrollArea(container);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    body->setParent(scroll);
    scroll->setWidget(body);
    layout->addWidget(scroll, 1);
    return container;
}

QWidget *MainWindow::makeKpi(const QString &objectName, const QString &title, QLabel **valueLabel)
{
    QFrame *frame = new QFrame;
    frame->setObjectName(objectName);
    QVBoxLayout *layout = new QVBoxLayout(frame);
    layout->setContentsMargins(16, 10, 16, 10);
    layout->setSpacing(2);
    QLabel *titleLabel = new QLabel(title, frame);
    titleLabel->setObjectName(QStringLiteral("kpiTitle"));
    *valueLabel = new QLabel(QStringLiteral("0 FCFA"), frame);
    (*valueLabel)->setObjectName(QStringLiteral("kpiValue"));
    layout->addWidget(titleLabel);
    layout->addWidget(*valueLabel);
    return frame;
}

void MainWindow::showPage(int index)
{
    m_stack->setCurrentIndex(index);
    for (int i = 0; i < m_navButtons.size(); ++i)
        m_navButtons.at(i)->setChecked(i == index);
}

void MainWindow::refreshSummary()
{
    const Stats stats = StatsEngine::compute(m_db->transactions(), m_db->categories());
    qint64 balance = 0;
    const QList<Account> accounts = m_db->accounts();
    for (const Account &a : accounts)
        balance += a.balanceFcfa;

    m_incomeLabel->setText(formatFcfa(stats.income));
    m_expenseLabel->setText(formatFcfa(stats.expense));
    m_balanceLabel->setText(formatFcfa(balance));
    m_leftLabel->setText(formatFcfa(stats.net));
    m_gauge->setScore(stats.healthScore, stats.healthLabel);
}
