#include "transactiontablemodel.h"

#include <QBrush>
#include <QColor>
#include <QVariant>

#include "formatutils.h"

TransactionTableModel::TransactionTableModel(DatabaseManager *db, QObject *parent)
    : QAbstractTableModel(parent)
    , m_db(db)
{
    reload();
}

int TransactionTableModel::rowCount(const QModelIndex &parent) const
{
    // Un tableau n'a pas de lignes "enfants" : si parent est valide, on répond 0.
    return parent.isValid() ? 0 : static_cast<int>(m_transactions.size());
}

int TransactionTableModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant TransactionTableModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_transactions.size())
        return QVariant();

    const Transaction &t = m_transactions.at(index.row());
    const bool isIncome = (t.type == TransactionType::Income);

    // --- Texte affiché ---
    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case DateColumn:        return t.date.toString(QStringLiteral("dd/MM/yyyy"));
        case DescriptionColumn: return t.description;
        case CategoryColumn:    return categoryName(t.categoryId);
        case AccountColumn:     return accountName(t.accountId);
        case TypeColumn:        return isIncome ? tr("Revenu") : tr("Dépense");
        case AmountColumn:
            // Le montant est stocké positif : le signe est ajouté seulement à l'affichage.
            return (isIncome ? QStringLiteral("+ ") : QStringLiteral("- ")) + formatFcfa(t.amountFcfa);
        default:                break;
        }
        return QVariant();
    }

    // --- Valeur utilisée pour trier ---
    if (role == SortRole) {
        if (index.column() == DateColumn)
            return t.date;                                   // tri par vraie date
        if (index.column() == AmountColumn)
            return static_cast<qlonglong>(t.amountFcfa);     // tri par vrai nombre
        return data(index, Qt::DisplayRole);                 // sinon : tri par texte
    }

    // --- Petit carré de couleur devant le nom de la catégorie ---
    if (role == Qt::DecorationRole && index.column() == CategoryColumn) {
        if (m_categories.contains(t.categoryId))
            return QVariant::fromValue(QColor(m_categories.value(t.categoryId).color));
        return QVariant();
    }

    // --- Vert pour les revenus, rouge pour les dépenses ---
    if (role == Qt::ForegroundRole
            && (index.column() == TypeColumn || index.column() == AmountColumn)) {
        const QColor color(isIncome ? QStringLiteral("#00E676") : QStringLiteral("#FF2D6B"));
        return QVariant::fromValue(QBrush(color));
    }

    // --- Montants alignés à droite ---
    if (role == Qt::TextAlignmentRole && index.column() == AmountColumn)
        return static_cast<int>(Qt::AlignRight | Qt::AlignVCenter);

    return QVariant();
}

QVariant TransactionTableModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QVariant();

    switch (section) {
    case DateColumn:        return tr("Date");
    case DescriptionColumn: return tr("Description");
    case CategoryColumn:    return tr("Catégorie");
    case AccountColumn:     return tr("Compte");
    case TypeColumn:        return tr("Type");
    case AmountColumn:      return tr("Montant");
    default:                break;
    }
    return QVariant();
}

void TransactionTableModel::setFilter(const TransactionFilter &filter)
{
    m_filter = filter;
    reload();
}

void TransactionTableModel::reload()
{
    // beginResetModel / endResetModel préviennent les tableaux branchés sur ce
    // modèle que TOUT le contenu change : ils se redessinent.
    beginResetModel();

    m_transactions = m_db->transactions(m_filter);

    m_categories.clear();
    const QList<Category> categories = m_db->categories();
    for (const Category &category : categories)
        m_categories.insert(category.id, category);

    m_accountNames.clear();
    const QList<Account> accounts = m_db->accounts();
    for (const Account &account : accounts)
        m_accountNames.insert(account.id, account.name);

    endResetModel();
}

Transaction TransactionTableModel::transactionAt(int row) const
{
    if (row < 0 || row >= m_transactions.size())
        return Transaction();   // transaction vide (id = -1)
    return m_transactions.at(row);
}

QString TransactionTableModel::categoryName(qint64 categoryId) const
{
    if (m_categories.contains(categoryId))
        return m_categories.value(categoryId).name;
    return tr("Sans catégorie");
}

QString TransactionTableModel::accountName(qint64 accountId) const
{
    return m_accountNames.value(accountId, tr("(compte inconnu)"));
}
