#include "goalspage.h"

#include "databasemanager.h"
#include "formatutils.h"
#include "statsengine.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSettings>
#include <QSpinBox>
#include <QVBoxLayout>
#include <QtMath>

GoalsPage::GoalsPage(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    QLabel *title = new QLabel(tr("Simulateur d'objectifs & projection"), this);
    title->setObjectName(QStringLiteral("sectionTitle"));

    m_progress = new QProgressBar(this);
    m_progress->setRange(0, 100);

    m_targetEdit = new QLineEdit(this);
    m_targetEdit->setPlaceholderText(tr("Ex. : 2000000"));
    m_targetEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{1,13}")), m_targetEdit));
    QSettings settings(QStringLiteral("Cashfl00d"), QStringLiteral("Cashfl00d"));
    m_targetEdit->setText(QString::number(settings.value(QStringLiteral("goal/target"), 0).toLongLong()));

    m_currentLabel = new QLabel(this);

    QPushButton *durationButton = new QPushButton(tr("Calculer le temps nécessaire selon mon rythme d'épargne"), this);
    durationButton->setObjectName(QStringLiteral("violetButton"));
    m_durationResult = new QLabel(this);
    m_durationResult->setWordWrap(true);

    m_monthsSpin = new QSpinBox(this);
    m_monthsSpin->setRange(1, 600);
    m_monthsSpin->setValue(12);
    QPushButton *monthlyButton = new QPushButton(tr("Calculer l'épargne nécessaire"), this);
    monthlyButton->setObjectName(QStringLiteral("infoButton"));
    m_monthlyResult = new QLabel(this);
    m_monthlyResult->setWordWrap(true);

    QHBoxLayout *monthsRow = new QHBoxLayout;
    monthsRow->addWidget(m_monthsSpin);
    monthsRow->addWidget(monthlyButton);
    monthsRow->addStretch();

    QFrame *panel = new QFrame(this);
    panel->setObjectName(QStringLiteral("panel"));
    QVBoxLayout *inner = new QVBoxLayout(panel);
    inner->setContentsMargins(16, 14, 16, 14);
    inner->setSpacing(8);
    inner->addWidget(title);
    inner->addWidget(m_progress);
    inner->addWidget(new QLabel(tr("Montant cible du projet (FCFA) :"), panel));
    inner->addWidget(m_targetEdit);
    inner->addWidget(m_currentLabel);
    inner->addWidget(durationButton, 0, Qt::AlignLeft);
    inner->addWidget(m_durationResult);
    inner->addSpacing(10);
    inner->addWidget(new QLabel(tr("En combien de mois voulez-vous y arriver ?"), panel));
    inner->addLayout(monthsRow);
    inner->addWidget(m_monthlyResult);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->addWidget(panel);
    main->addStretch();

    connect(m_targetEdit, &QLineEdit::editingFinished, this, [this]() {
        QSettings s(QStringLiteral("Cashfl00d"), QStringLiteral("Cashfl00d"));
        s.setValue(QStringLiteral("goal/target"), target());
        refresh();
    });
    connect(durationButton, &QPushButton::clicked, this, &GoalsPage::computeDuration);
    connect(monthlyButton, &QPushButton::clicked, this, &GoalsPage::computeMonthly);
    connect(m_db, &DatabaseManager::dataChanged, this, &GoalsPage::refresh);
    refresh();
}

qint64 GoalsPage::target() const
{
    return m_targetEdit->text().toLongLong();
}

qint64 GoalsPage::currentSavings() const
{
    qint64 total = 0;
    const QList<Account> accounts = m_db->accounts();
    for (const Account &a : accounts)
        total += a.balanceFcfa;
    return total;
}

void GoalsPage::refresh()
{
    const qint64 goal = target();
    const qint64 current = currentSavings();
    int percent = 0;
    if (goal > 0)
        percent = int(qBound<qint64>(0, current * 100 / goal, 100));
    m_progress->setValue(percent);
    m_progress->setFormat(goal > 0
        ? tr("%1 % de l'objectif  (%2 / %3)").arg(percent).arg(formatFcfa(current), formatFcfa(goal))
        : tr("Définissez un montant cible"));
    m_currentLabel->setText(tr("Épargne actuelle (somme des soldes de vos comptes) : %1")
                                .arg(formatFcfa(current)));
}

void GoalsPage::computeDuration()
{
    const qint64 goal = target();
    if (goal <= 0) {
        m_durationResult->setText(tr("Saisissez d'abord un montant cible."));
        return;
    }
    const qint64 remaining = goal - currentSavings();
    if (remaining <= 0) {
        m_durationResult->setText(tr("Objectif atteint, félicitations !"));
        return;
    }
    const Stats stats = StatsEngine::compute(m_db->transactions(), m_db->categories());
    if (stats.avgMonthlyNet <= 0) {
        m_durationResult->setText(tr("Votre rythme d'épargne actuel est nul ou négatif : "
                                     "réduisez vos dépenses ou augmentez vos revenus pour progresser."));
        return;
    }
    const int months = int(qCeil(double(remaining) / double(stats.avgMonthlyNet)));
    m_durationResult->setText(tr("Il vous reste %1 à épargner. Au rythme de %2 par mois, "
                                 "il faut environ %3 mois (%4 ans et %5 mois).")
                                  .arg(formatFcfa(remaining), formatFcfa(stats.avgMonthlyNet))
                                  .arg(months).arg(months / 12).arg(months % 12));
}

void GoalsPage::computeMonthly()
{
    const qint64 goal = target();
    if (goal <= 0) {
        m_monthlyResult->setText(tr("Saisissez d'abord un montant cible."));
        return;
    }
    const qint64 remaining = goal - currentSavings();
    if (remaining <= 0) {
        m_monthlyResult->setText(tr("Objectif déjà atteint."));
        return;
    }
    const int months = m_monthsSpin->value();
    const double days = months * 30.4375;
    const qint64 perMonth = qint64(qCeil(double(remaining) / months));
    const qint64 perDay = qint64(qCeil(double(remaining) / days));
    const qint64 perWeek = qint64(qCeil(double(remaining) / (days / 7.0)));
    const qint64 perYear = qint64(qCeil(double(remaining) / (months / 12.0)));
    m_monthlyResult->setText(tr("Pour mettre %1 de côté en %2 mois, cotisez :\n"
                                "•  par jour : %3\n•  par semaine : %4\n•  par mois : %5\n•  par an : %6")
                                 .arg(formatFcfa(remaining)).arg(months)
                                 .arg(formatFcfa(perDay), formatFcfa(perWeek), formatFcfa(perMonth),
                                      formatFcfa(perYear)));
}
