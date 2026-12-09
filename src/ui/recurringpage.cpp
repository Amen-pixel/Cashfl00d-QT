#include "recurringpage.h"

#include "databasemanager.h"
#include "formatutils.h"
#include "recurringdialog.h"
#include "theme.h"

#include <QHash>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

RecurringPage::RecurringPage(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    m_infoLabel = new QLabel(
        tr("Modèles d'opérations qui reviennent chaque mois (loyer, abonnement, salaire…). "
           "Au lancement, ceux dont le jour est arrivé sont créés automatiquement ; "
           "« Appliquer pour ce mois » crée tous les modèles du mois en cours, sans doublon."), this);
    m_infoLabel->setWordWrap(true);
    m_infoLabel->setObjectName(QStringLiteral("muted"));

    QPushButton *addButton = new QPushButton(tr("+  Ajouter un modèle"), this);
    addButton->setObjectName(QStringLiteral("primaryButton"));
    m_deleteButton = new QPushButton(tr("Supprimer"), this);
    m_deleteButton->setObjectName(QStringLiteral("dangerButton"));
    QPushButton *applyButton = new QPushButton(tr("Appliquer pour ce mois"), this);
    applyButton->setObjectName(QStringLiteral("violetButton"));

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->addWidget(addButton);
    buttons->addWidget(m_deleteButton);
    buttons->addWidget(applyButton);
    buttons->addStretch();

    m_table = new QTableWidget(this);
    m_table->setColumnCount(7);
    m_table->setHorizontalHeaderLabels({ tr("Jour"), tr("Description"), tr("Catégorie"), tr("Compte"),
                                         tr("Type"), tr("Montant"), tr("Dernier mois appliqué") });
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_table->setShowGrid(false);
    m_table->verticalHeader()->hide();
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->addWidget(m_infoLabel);
    main->addLayout(buttons);
    main->addWidget(m_table, 1);

    connect(addButton, &QPushButton::clicked, this, &RecurringPage::addTemplate);
    connect(m_deleteButton, &QPushButton::clicked, this, &RecurringPage::deleteTemplate);
    connect(applyButton, &QPushButton::clicked, this, &RecurringPage::applyThisMonth);
    connect(m_table, &QTableWidget::itemSelectionChanged, this, [this]() {
        m_deleteButton->setEnabled(m_table->currentRow() >= 0);
    });
    connect(m_db, &DatabaseManager::dataChanged, this, &RecurringPage::refresh);
    refresh();
}

void RecurringPage::refresh()
{
    const QList<RecurringTransaction> list = m_db->recurringTransactions();
    QHash<qint64, QString> accountNames;
    for (const Account &a : m_db->accounts())
        accountNames.insert(a.id, a.name);
    QHash<qint64, QString> categoryNames;
    for (const Category &c : m_db->categories())
        categoryNames.insert(c.id, c.name);

    m_table->setRowCount(0);
    m_table->setRowCount(list.size());
    for (int row = 0; row < list.size(); ++row) {
        const RecurringTransaction &r = list.at(row);
        const bool income = r.type == TransactionType::Income;
        QTableWidgetItem *dayItem = new QTableWidgetItem(QString::number(r.dayOfMonth));
        dayItem->setData(Qt::UserRole, r.id);
        m_table->setItem(row, 0, dayItem);
        m_table->setItem(row, 1, new QTableWidgetItem(r.description));
        m_table->setItem(row, 2, new QTableWidgetItem(categoryNames.value(r.categoryId)));
        m_table->setItem(row, 3, new QTableWidgetItem(accountNames.value(r.accountId)));
        QTableWidgetItem *typeItem = new QTableWidgetItem(income ? tr("Revenu") : tr("Dépense"));
        typeItem->setForeground(income ? Theme::instance().green() : Theme::instance().red());
        m_table->setItem(row, 4, typeItem);
        QTableWidgetItem *amountItem = new QTableWidgetItem(formatFcfa(r.amountFcfa));
        amountItem->setForeground(income ? Theme::instance().green() : Theme::instance().red());
        amountItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
        m_table->setItem(row, 5, amountItem);
        m_table->setItem(row, 6, new QTableWidgetItem(r.lastAppliedMonth.isEmpty() ? QStringLiteral("—")
                                                                                   : r.lastAppliedMonth));
    }
    m_deleteButton->setEnabled(false);
}

void RecurringPage::addTemplate()
{
    if (m_db->accounts().isEmpty()) {
        QMessageBox::information(this, tr("Aucun compte"), tr("Créez d'abord un compte."));
        return;
    }
    RecurringDialog dialog(m_db, this);
    dialog.exec();
}

void RecurringPage::deleteTemplate()
{
    const int row = m_table->currentRow();
    if (row < 0)
        return;
    const qint64 id = m_table->item(row, 0)->data(Qt::UserRole).toLongLong();
    if (QMessageBox::question(this, tr("Supprimer"),
                              tr("Supprimer ce modèle ? Les transactions déjà créées sont conservées."))
            != QMessageBox::Yes)
        return;
    if (!m_db->deleteRecurring(id))
        QMessageBox::warning(this, tr("Suppression impossible"), m_db->lastError());
}

void RecurringPage::applyThisMonth()
{
    const int created = m_db->applyRecurring(QDate::currentDate(), false);
    if (created < 0)
        QMessageBox::warning(this, tr("Application impossible"), m_db->lastError());
    else if (created == 0)
        QMessageBox::information(this, tr("Récurrentes"), tr("Rien à créer : tout est déjà appliqué pour ce mois."));
    else
        QMessageBox::information(this, tr("Récurrentes"), tr("%1 transaction(s) créée(s) pour ce mois.").arg(created));
}
