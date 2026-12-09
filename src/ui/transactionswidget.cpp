#include "transactionswidget.h"

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSignalBlocker>
#include <QTableView>
#include <QVBoxLayout>
#include <QVariant>

#include "formatutils.h"
#include "transactiondialog.h"
#include "importexport.h"
#include "transactionproxymodel.h"
#include "transactiontablemodel.h"

TransactionsWidget::TransactionsWidget(DatabaseManager *db, QWidget *parent)
    : QWidget(parent)
    , m_db(db)
{
    m_model = new TransactionTableModel(m_db, this);
    m_proxy = new TransactionProxyModel(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setSortRole(TransactionTableModel::SortRole);   // tri sur les vraies valeurs

    buildUi();

    // Dès que la base change (ajout, modification, suppression, réinitialisation...),
    // on se rafraîchit. Cela marche aussi quand un AUTRE écran modifie les données.
    connect(m_db, &DatabaseManager::dataChanged, this, &TransactionsWidget::onDataChanged);

    applyFilters();
    updateAddState();
}

// ---------------------------------------------------------------------
//  Construction de l'interface
// ---------------------------------------------------------------------
void TransactionsWidget::buildUi()
{
    // --- Boutons d'action ---
    m_addButton = new QPushButton(tr("Ajouter"), this);
    m_addButton->setObjectName(QStringLiteral("primaryButton"));
    m_addButton->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    m_editButton = new QPushButton(tr("Modifier"), this);
    m_editButton->setObjectName(QStringLiteral("infoButton"));
    m_deleteButton = new QPushButton(tr("Supprimer"), this);
    m_deleteButton->setObjectName(QStringLiteral("dangerButton"));
    m_undoButton = new QPushButton(tr("Annuler (Ctrl+Z)"), this);
    m_undoButton->setObjectName(QStringLiteral("warnButton"));
    m_undoButton->setShortcut(QKeySequence(QStringLiteral("Ctrl+Z")));
    m_undoButton->setEnabled(false);
    QPushButton *exportCsvButton = new QPushButton(tr("Exporter CSV"), this);
    exportCsvButton->setObjectName(QStringLiteral("violetButton"));
    QPushButton *importCsvButton = new QPushButton(tr("Importer CSV"), this);

    QHBoxLayout *actionsLayout = new QHBoxLayout;
    actionsLayout->addWidget(m_addButton);
    actionsLayout->addWidget(m_editButton);
    actionsLayout->addWidget(m_deleteButton);
    actionsLayout->addWidget(m_undoButton);
    actionsLayout->addWidget(exportCsvButton);
    actionsLayout->addWidget(importCsvButton);
    actionsLayout->addStretch();

    connect(m_undoButton, &QPushButton::clicked, this, [this]() {
        while (!m_lastDeleted.isEmpty()) {
            const Transaction t = m_lastDeleted.takeLast();
            if (m_db->addTransaction(t) < 0) {
                QMessageBox::warning(this, tr("Annulation impossible"), m_db->lastError());
                break;
            }
        }
        m_undoButton->setEnabled(false);
    });
    connect(exportCsvButton, &QPushButton::clicked, this, [this]() { ImportExport::exportCsvDialog(m_db, this); });
    connect(importCsvButton, &QPushButton::clicked, this, [this]() { ImportExport::importCsvDialog(m_db, this); });

    // --- Bandeau d'avertissement (visible seulement s'il n'y a aucun compte) ---
    m_warningLabel = new QLabel(
        tr("Aucun compte n'existe encore : créez d'abord un compte pour pouvoir ajouter des transactions."), this);
    m_warningLabel->setWordWrap(true);
    m_warningLabel->setStyleSheet(QStringLiteral("color: #FF9500; font-weight: 700;"));
    m_warningLabel->hide();

    // --- Panneau de recherche et de filtres ---
    QGroupBox *filterBox = new QGroupBox(tr("Recherche et filtres"), this);

    m_searchEdit = new QLineEdit(filterBox);
    m_searchEdit->setPlaceholderText(tr("Rechercher dans la description ou la catégorie…"));
    m_searchEdit->setClearButtonEnabled(true);

    m_accountCombo = new QComboBox(filterBox);
    m_categoryCombo = new QComboBox(filterBox);
    m_typeCombo = new QComboBox(filterBox);
    m_typeCombo->addItem(tr("Tous les types"));
    m_typeCombo->addItem(tr("Revenus"));
    m_typeCombo->addItem(tr("Dépenses"));

    // Les dates sont facultatives : une case à cocher active le champ date.
    m_fromCheck = new QCheckBox(tr("À partir du"), filterBox);
    m_fromEdit = new QDateEdit(QDate::currentDate(), filterBox);
    m_toCheck = new QCheckBox(tr("Jusqu'au"), filterBox);
    m_toEdit = new QDateEdit(QDate::currentDate(), filterBox);
    for (QDateEdit *edit : {m_fromEdit, m_toEdit}) {
        edit->setCalendarPopup(true);
        edit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));
        edit->setEnabled(false);
    }

    // Montants : uniquement des chiffres.
    m_minEdit = new QLineEdit(filterBox);
    m_maxEdit = new QLineEdit(filterBox);
    for (QLineEdit *edit : {m_minEdit, m_maxEdit}) {
        edit->setPlaceholderText(tr("Ex. : 1000"));
        edit->setValidator(new QRegularExpressionValidator(
            QRegularExpression(QStringLiteral("[0-9]{0,13}")), edit));
    }

    m_resetButton = new QPushButton(tr("Réinitialiser les filtres"), filterBox);

    QGridLayout *grid = new QGridLayout(filterBox);
    grid->addWidget(new QLabel(tr("Texte :"), filterBox), 0, 0);
    grid->addWidget(m_searchEdit, 0, 1, 1, 5);
    grid->addWidget(new QLabel(tr("Compte :"), filterBox), 1, 0);
    grid->addWidget(m_accountCombo, 1, 1);
    grid->addWidget(new QLabel(tr("Catégorie :"), filterBox), 1, 2);
    grid->addWidget(m_categoryCombo, 1, 3);
    grid->addWidget(new QLabel(tr("Type :"), filterBox), 1, 4);
    grid->addWidget(m_typeCombo, 1, 5);
    grid->addWidget(m_fromCheck, 2, 0);
    grid->addWidget(m_fromEdit, 2, 1);
    grid->addWidget(m_toCheck, 2, 2);
    grid->addWidget(m_toEdit, 2, 3);
    grid->addWidget(new QLabel(tr("Montant min. :"), filterBox), 3, 0);
    grid->addWidget(m_minEdit, 3, 1);
    grid->addWidget(new QLabel(tr("Montant max. :"), filterBox), 3, 2);
    grid->addWidget(m_maxEdit, 3, 3);
    grid->addWidget(m_resetButton, 3, 5);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(3, 1);
    grid->setColumnStretch(5, 1);

    fillFilterCombos();

    // --- Tableau ---
    m_table = new QTableView(this);
    m_table->setModel(m_proxy);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);   // plusieurs lignes possibles
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);       // on modifie via le dialogue
    m_table->setAlternatingRowColors(false);
    m_table->setShowGrid(false);
    m_table->setFocusPolicy(Qt::StrongFocus);
    m_table->verticalHeader()->hide();
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_table->horizontalHeader()->setSectionResizeMode(TransactionTableModel::DescriptionColumn, QHeaderView::Stretch);
    m_table->setSortingEnabled(true);   // clic sur un en-tête = tri
    m_table->sortByColumn(TransactionTableModel::DateColumn, Qt::DescendingOrder);

    // Actions du clic droit (et touche Suppr quand le tableau a le focus).
    m_editAction = new QAction(tr("Modifier"), this);
    m_deleteAction = new QAction(tr("Supprimer"), this);
    m_deleteAction->setShortcut(QKeySequence::Delete);
    m_deleteAction->setShortcutContext(Qt::WidgetShortcut);   // seulement si le tableau a le focus
    m_table->addAction(m_editAction);
    m_table->addAction(m_deleteAction);
    m_table->setContextMenuPolicy(Qt::ActionsContextMenu);

    // --- Résumé en bas ---
    m_summaryLabel = new QLabel(this);
    m_summaryLabel->setStyleSheet(QStringLiteral("font-weight: 700;"));

    // --- Assemblage de la page ---
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->addLayout(actionsLayout);
    mainLayout->addWidget(m_warningLabel);
    mainLayout->addWidget(filterBox);
    mainLayout->addWidget(m_table, 1);   // le tableau prend toute la place restante
    mainLayout->addWidget(m_summaryLabel);

    // --- Connexions (faites en dernier : tous les widgets existent) ---
    connect(m_addButton, &QPushButton::clicked, this, &TransactionsWidget::onAdd);
    connect(m_editButton, &QPushButton::clicked, this, &TransactionsWidget::onEdit);
    connect(m_deleteButton, &QPushButton::clicked, this, &TransactionsWidget::onDelete);
    connect(m_editAction, &QAction::triggered, this, &TransactionsWidget::onEdit);
    connect(m_deleteAction, &QAction::triggered, this, &TransactionsWidget::onDelete);
    connect(m_table, &QTableView::doubleClicked, this, &TransactionsWidget::onEdit);

    connect(m_table->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &TransactionsWidget::updateInfo);
    connect(m_proxy, &QAbstractItemModel::modelReset, this, &TransactionsWidget::updateInfo);
    connect(m_proxy, &QAbstractItemModel::rowsInserted, this, &TransactionsWidget::updateInfo);
    connect(m_proxy, &QAbstractItemModel::rowsRemoved, this, &TransactionsWidget::updateInfo);

    // La recherche de texte ne relit pas la base : le proxy filtre directement.
    connect(m_searchEdit, &QLineEdit::textChanged, this, &TransactionsWidget::applyTextFilter);

    // Les autres filtres relisent la base avec de nouveaux critères.
    connect(m_accountCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &TransactionsWidget::applyFilters);
    connect(m_categoryCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &TransactionsWidget::applyFilters);
    connect(m_typeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &TransactionsWidget::applyFilters);
    connect(m_fromCheck, &QCheckBox::toggled, m_fromEdit, &QWidget::setEnabled);
    connect(m_toCheck, &QCheckBox::toggled, m_toEdit, &QWidget::setEnabled);
    connect(m_fromCheck, &QCheckBox::toggled, this, &TransactionsWidget::applyFilters);
    connect(m_toCheck, &QCheckBox::toggled, this, &TransactionsWidget::applyFilters);
    connect(m_fromEdit, &QDateEdit::dateChanged, this, &TransactionsWidget::applyFilters);
    connect(m_toEdit, &QDateEdit::dateChanged, this, &TransactionsWidget::applyFilters);
    connect(m_minEdit, &QLineEdit::textChanged, this, &TransactionsWidget::applyFilters);
    connect(m_maxEdit, &QLineEdit::textChanged, this, &TransactionsWidget::applyFilters);
    connect(m_resetButton, &QPushButton::clicked, this, &TransactionsWidget::resetFilters);
}

// Remplit les listes "Compte" et "Catégorie" du panneau de filtres,
// en conservant le choix actuel de l'utilisateur s'il existe toujours.
void TransactionsWidget::fillFilterCombos()
{
    const qint64 previousAccount = m_accountCombo->currentData().toLongLong();
    const qint64 previousCategory = m_categoryCombo->currentData().toLongLong();

    // On coupe les signaux pendant le remplissage : sinon chaque ajout
    // d'élément déclencherait une recherche dans la base.
    const QSignalBlocker accountBlocker(m_accountCombo);
    const QSignalBlocker categoryBlocker(m_categoryCombo);

    m_accountCombo->clear();
    m_accountCombo->addItem(tr("Tous les comptes"), QVariant::fromValue(kNoId));
    const QList<Account> accounts = m_db->accounts();
    for (const Account &account : accounts)
        m_accountCombo->addItem(account.name, QVariant::fromValue(account.id));

    m_categoryCombo->clear();
    m_categoryCombo->addItem(tr("Toutes les catégories"), QVariant::fromValue(kNoId));
    const QList<Category> categories = m_db->categories();
    for (const Category &category : categories)
        m_categoryCombo->addItem(colorIcon(category.color), category.name, QVariant::fromValue(category.id));

    int index = m_accountCombo->findData(QVariant::fromValue(previousAccount));
    m_accountCombo->setCurrentIndex(index >= 0 ? index : 0);
    index = m_categoryCombo->findData(QVariant::fromValue(previousCategory));
    m_categoryCombo->setCurrentIndex(index >= 0 ? index : 0);
}

// Le bouton "Ajouter" n'a de sens que s'il existe au moins un compte.
void TransactionsWidget::updateAddState()
{
    const bool hasAccount = !m_db->accounts().isEmpty();
    m_addButton->setEnabled(hasAccount);
    m_warningLabel->setVisible(!hasAccount);
}

// ---------------------------------------------------------------------
//  Filtres
// ---------------------------------------------------------------------
TransactionFilter TransactionsWidget::currentFilter() const
{
    TransactionFilter filter;

    filter.accountId = m_accountCombo->currentData().toLongLong();     // kNoId = tous
    filter.categoryId = m_categoryCombo->currentData().toLongLong();

    if (m_typeCombo->currentIndex() > 0) {
        filter.filterByType = true;
        filter.type = (m_typeCombo->currentIndex() == 1) ? TransactionType::Income
                                                         : TransactionType::Expense;
    }

    if (m_fromCheck->isChecked())
        filter.dateFrom = m_fromEdit->date();
    if (m_toCheck->isChecked())
        filter.dateTo = m_toEdit->date();

    // toLongLong() renvoie ok = false quand le champ est vide : pas de borne dans ce cas.
    bool ok = false;
    const qint64 minAmount = m_minEdit->text().toLongLong(&ok);
    if (ok)
        filter.minAmountFcfa = minAmount;
    const qint64 maxAmount = m_maxEdit->text().toLongLong(&ok);
    if (ok)
        filter.maxAmountFcfa = maxAmount;

    // Le texte n'est PAS transmis à la base : il est traité par le proxy (voir applyTextFilter).
    return filter;
}

void TransactionsWidget::applyFilters()
{
    m_model->setFilter(currentFilter());
    updateInfo();
}

void TransactionsWidget::applyTextFilter()
{
    m_proxy->setSearchText(m_searchEdit->text());
    updateInfo();
}

void TransactionsWidget::resetFilters()
{
    // On coupe les signaux le temps de tout remettre à zéro, puis on relit la base UNE seule fois.
    const QList<QWidget *> controls = {m_searchEdit, m_accountCombo, m_categoryCombo, m_typeCombo,
                                       m_fromCheck, m_fromEdit, m_toCheck, m_toEdit, m_minEdit, m_maxEdit};
    for (QWidget *control : controls)
        control->blockSignals(true);

    m_searchEdit->clear();
    m_accountCombo->setCurrentIndex(0);
    m_categoryCombo->setCurrentIndex(0);
    m_typeCombo->setCurrentIndex(0);
    m_fromCheck->setChecked(false);
    m_toCheck->setChecked(false);
    m_minEdit->clear();
    m_maxEdit->clear();
    m_fromEdit->setEnabled(false);   // le signal toggled était coupé : on le fait à la main
    m_toEdit->setEnabled(false);

    for (QWidget *control : controls)
        control->blockSignals(false);

    applyTextFilter();
    applyFilters();
}

// ---------------------------------------------------------------------
//  Résumé et état des boutons
// ---------------------------------------------------------------------
void TransactionsWidget::updateInfo()
{
    // --- Boutons : Modifier = 1 ligne sélectionnée ; Supprimer = 1 ou plusieurs ---
    const int selectedCount = static_cast<int>(m_table->selectionModel()->selectedRows().size());
    m_editButton->setEnabled(selectedCount == 1);
    m_editAction->setEnabled(selectedCount == 1);
    m_deleteButton->setEnabled(selectedCount >= 1);
    m_deleteAction->setEnabled(selectedCount >= 1);

    // --- Résumé ---
    const TransactionFilter filter = currentFilter();
    if (filter.dateFrom.isValid() && filter.dateTo.isValid() && filter.dateFrom > filter.dateTo) {
        m_summaryLabel->setText(tr("Attention : la date de début est postérieure à la date de fin."));
        return;
    }
    if (filter.minAmountFcfa >= 0 && filter.maxAmountFcfa >= 0 && filter.minAmountFcfa > filter.maxAmountFcfa) {
        m_summaryLabel->setText(tr("Attention : le montant minimum dépasse le montant maximum."));
        return;
    }

    const int count = m_proxy->rowCount();
    if (count == 0) {
        m_summaryLabel->setText(tr("Aucune transaction à afficher."));
        return;
    }

    // On additionne seulement les lignes VISIBLES (après filtres et recherche).
    qint64 income = 0;
    qint64 expense = 0;
    for (int row = 0; row < count; ++row) {
        const QModelIndex sourceIndex = m_proxy->mapToSource(m_proxy->index(row, 0));
        const Transaction transaction = m_model->transactionAt(sourceIndex.row());
        if (transaction.type == TransactionType::Income)
            income += transaction.amountFcfa;
        else
            expense += transaction.amountFcfa;
    }

    m_summaryLabel->setText(
        tr("%1 transaction(s)   |   Revenus : %2   |   Dépenses : %3   |   Solde : %4")
            .arg(count)
            .arg(formatFcfa(income), formatFcfa(expense), formatFcfa(income - expense)));
}

// ---------------------------------------------------------------------
//  Actions
// ---------------------------------------------------------------------
QList<qint64> TransactionsWidget::selectedIds() const
{
    // Les lignes du tableau sont celles du PROXY (triées/filtrées) : on les
    // convertit en lignes du modèle source pour retrouver la bonne transaction.
    QList<qint64> ids;
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    for (const QModelIndex &proxyIndex : rows) {
        const QModelIndex sourceIndex = m_proxy->mapToSource(proxyIndex);
        ids.append(m_model->transactionAt(sourceIndex.row()).id);
    }
    return ids;
}

void TransactionsWidget::onAdd()
{
    if (m_db->accounts().isEmpty()) {   // cas limite : aucun compte
        updateAddState();
        return;
    }
    TransactionDialog dialog(m_db, this);
    dialog.exec();   // le dialogue enregistre lui-même ; la base émet dataChanged()
}

void TransactionsWidget::onEdit()
{
    const QModelIndexList rows = m_table->selectionModel()->selectedRows();
    if (rows.size() != 1)
        return;   // on ne modifie qu'une transaction à la fois

    const QModelIndex sourceIndex = m_proxy->mapToSource(rows.first());
    TransactionDialog dialog(m_db, this);
    dialog.setTransaction(m_model->transactionAt(sourceIndex.row()));
    dialog.exec();
}

void TransactionsWidget::onDelete()
{
    const QList<qint64> ids = selectedIds();
    if (ids.isEmpty())
        return;

    // Confirmation : la suppression est définitive.
    QMessageBox box(QMessageBox::Question, tr("Supprimer"),
                    tr("Supprimer %1 transaction(s) ?\nCette action est définitive.").arg(ids.size()),
                    QMessageBox::NoButton, this);
    QPushButton *confirmButton = box.addButton(tr("Supprimer"), QMessageBox::DestructiveRole);
    box.addButton(tr("Annuler"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() != confirmButton)
        return;

    // Copie des transactions à supprimer, pour pouvoir les restaurer (Ctrl+Z).
    QList<Transaction> backup;
    const QList<Transaction> all = m_db->transactions();
    for (const Transaction &t : all) {
        if (ids.contains(t.id))
            backup.append(t);
    }

    QList<Transaction> deleted;
    for (const Transaction &t : backup) {
        if (!m_db->deleteTransaction(t.id)) {
            QMessageBox::warning(this, tr("Suppression impossible"), m_db->lastError());
            break;
        }
        deleted.append(t);
    }
    m_lastDeleted = deleted;
    m_undoButton->setEnabled(!deleted.isEmpty());
}

// La base a changé : on recharge les listes de filtres, puis le tableau.
void TransactionsWidget::onDataChanged()
{
    fillFilterCombos();   // un compte ou une catégorie a peut-être été ajouté / supprimé
    applyFilters();       // relit les transactions
    updateAddState();
}
