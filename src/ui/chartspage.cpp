#include "chartspage.h"

#include "chartfactory.h"
#include "databasemanager.h"
#include "formatutils.h"
#include "statsengine.h"
#include "theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMap>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QVBoxLayout>

ChartsPage::ChartsPage(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem(tr("Dépenses"), 0);
    m_typeCombo->addItem(tr("Revenus"), 1);

    m_categoryCombo = new QComboBox(this);

    m_periodCombo = new QComboBox(this);
    m_periodCombo->addItems({ tr("Toutes les périodes"), tr("Ce mois"), tr("3 derniers mois"),
                              tr("12 derniers mois"), tr("Cette année") });

    m_cumulCheck = new QCheckBox(tr("Cumulé"), this);

    QHBoxLayout *filters = new QHBoxLayout;
    QLabel *filterLabel = new QLabel(tr("Filtrer :"), this);
    filterLabel->setObjectName(QStringLiteral("sectionTitle"));
    filters->addWidget(filterLabel);
    filters->addWidget(m_typeCombo);
    filters->addWidget(m_categoryCombo, 1);
    filters->addWidget(m_periodCombo);
    filters->addWidget(m_cumulCheck);

    QTabWidget *tabs = new QTabWidget(this);
    tabs->setElideMode(Qt::ElideNone);
    tabs->setUsesScrollButtons(false);
    const QStringList names = { tr("Courbe"), tr("Répartition"), tr("Mensuel") };
    QVBoxLayout **layouts[3] = { &m_lineLayout, &m_donutLayout, &m_barsLayout };
    for (int i = 0; i < 3; ++i) {
        QWidget *tab = new QWidget(tabs);
        QVBoxLayout *outer = new QVBoxLayout(tab);
        outer->setContentsMargins(8, 8, 8, 8);
        *layouts[i] = new QVBoxLayout;
        outer->addLayout(*layouts[i]);
        tabs->addTab(tab, names.at(i));
    }

    m_statsLabel = new QLabel(this);
    m_statsLabel->setObjectName(QStringLiteral("sectionTitle"));

    QVBoxLayout *main = new QVBoxLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->addLayout(filters);
    main->addWidget(tabs, 1);
    main->addWidget(m_statsLabel);

    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { refresh(); });
    connect(m_categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { refresh(); });
    connect(m_periodCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() { refresh(); });
    connect(m_cumulCheck, &QCheckBox::toggled, this, [this]() { refresh(); });
    connect(m_db, &DatabaseManager::dataChanged, this, &ChartsPage::refresh);
    connect(&Theme::instance(), &Theme::changed, this, &ChartsPage::refresh);

    fillCategoryCombo();
    refresh();
}

void ChartsPage::fillCategoryCombo()
{
    const qint64 previous = m_categoryCombo->currentData().isValid()
                                ? m_categoryCombo->currentData().toLongLong() : kNoId;
    QSignalBlocker blocker(m_categoryCombo);
    m_categoryCombo->clear();
    m_categoryCombo->addItem(tr("Toutes catégories"), QVariant::fromValue(kNoId));
    const QList<Category> categories = m_db->categories();
    for (const Category &c : categories)
        m_categoryCombo->addItem(c.name, QVariant::fromValue(c.id));
    const int index = m_categoryCombo->findData(QVariant::fromValue(previous));
    m_categoryCombo->setCurrentIndex(index >= 0 ? index : 0);
}

void ChartsPage::refresh()
{
    if (m_loading)
        return;
    m_loading = true;
    fillCategoryCombo();

    const QDate today = QDate::currentDate();
    QDate from;
    switch (m_periodCombo->currentIndex()) {
    case 1: from = QDate(today.year(), today.month(), 1); break;
    case 2: from = today.addMonths(-3); break;
    case 3: from = today.addMonths(-12); break;
    case 4: from = QDate(today.year(), 1, 1); break;
    default: break;
    }

    const bool income = m_typeCombo->currentData().toInt() == 1;
    const TransactionType type = income ? TransactionType::Income : TransactionType::Expense;
    const qint64 categoryId = m_categoryCombo->currentData().isValid()
                                  ? m_categoryCombo->currentData().toLongLong() : kNoId;

    const QList<Transaction> all = m_db->transactions();
    const QList<Category> categories = m_db->categories();

    QList<Transaction> inPeriod;
    for (const Transaction &t : all) {
        if (!from.isValid() || t.date >= from)
            inPeriod.append(t);
    }

    QMap<QDate, qint64> perDay;
    qint64 total = 0;
    int count = 0;
    for (const Transaction &t : inPeriod) {
        if (t.type != type || (categoryId > 0 && t.categoryId != categoryId))
            continue;
        perDay[t.date] += t.amountFcfa;
        total += t.amountFcfa;
        ++count;
    }
    QList<QPair<QDate, qint64>> points;
    qint64 running = 0;
    for (auto it = perDay.constBegin(); it != perDay.constEnd(); ++it) {
        running += it.value();
        points.append(qMakePair(it.key(), m_cumulCheck->isChecked() ? running : it.value()));
    }
    const QString kind = income ? tr("Revenus") : tr("Dépenses");
    ChartFactory::fill(m_lineLayout, ChartFactory::timeline(
        points, income, tr("Évolution chronologique — %1").arg(kind)));

    ChartFactory::fill(m_donutLayout, ChartFactory::donut(
        StatsEngine::categoryTotals(inPeriod, categories, type),
        tr("Répartition par catégorie — %1").arg(kind)));

    const Stats monthly = StatsEngine::compute(inPeriod, categories);
    ChartFactory::fill(m_barsLayout, ChartFactory::monthlyBars(
        monthly.byMonth, tr("Comparaison mensuelle (12 derniers mois)")));

    const qint64 average = perDay.isEmpty() ? 0 : total / perDay.size();
    m_statsLabel->setText(tr("Total : %1   |   Moyenne par jour actif : %2   |   Opérations : %3")
                              .arg(formatFcfa(total), formatFcfa(average)).arg(count));
    m_loading = false;
}
