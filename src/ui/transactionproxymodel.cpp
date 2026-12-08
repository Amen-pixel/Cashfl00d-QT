#include "transactionproxymodel.h"

#include <QChar>

#include "transactiontablemodel.h"   // pour les numéros de colonnes

// Transforme un texte pour pouvoir le comparer sans se soucier des accents
// ni des majuscules : "Épicerie" -> "epicerie".
// Principe : on "décompose" chaque lettre accentuée en lettre + accent séparé
// (é devient e + ´), on jette les accents, puis on passe en minuscules.
static QString normalize(const QString &text)
{
    const QString decomposed = text.normalized(QString::NormalizationForm_D);

    QString result;
    result.reserve(decomposed.size());
    for (const QChar &ch : decomposed) {
        if (ch.category() != QChar::Mark_NonSpacing)   // Mark_NonSpacing = les accents seuls
            result.append(ch);
    }
    return result.toLower();
}

TransactionProxyModel::TransactionProxyModel(QObject *parent)
    : QSortFilterProxyModel(parent)
{
}

void TransactionProxyModel::setSearchText(const QString &text)
{
    m_searchText = normalize(text.trimmed());
    invalidateFilter();   // demande à Qt de ré-évaluer toutes les lignes
}

bool TransactionProxyModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    if (m_searchText.isEmpty())
        return true;   // aucun texte : on garde tout

    const QAbstractItemModel *source = sourceModel();
    if (source == nullptr)
        return true;

    // On cherche dans la description ET dans le nom de la catégorie.
    const QString description = source->index(sourceRow, TransactionTableModel::DescriptionColumn, sourceParent)
                                    .data(Qt::DisplayRole).toString();
    const QString category = source->index(sourceRow, TransactionTableModel::CategoryColumn, sourceParent)
                                 .data(Qt::DisplayRole).toString();

    return normalize(description).contains(m_searchText)
        || normalize(category).contains(m_searchText);
}
