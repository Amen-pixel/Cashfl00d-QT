// =====================================================================
//  transactiontablemodel.h : le "modèle" qui alimente le tableau
//  des transactions (architecture Modèle / Vue de Qt).
// =====================================================================
//  Le QTableView ne sait pas lire la base de données. Ce modèle fait
//  le lien : il demande les transactions au DatabaseManager, puis
//  répond aux questions du tableau ("que dois-je afficher dans la
//  ligne 3, colonne 5 ?").
// =====================================================================
#ifndef TRANSACTIONTABLEMODEL_H
#define TRANSACTIONTABLEMODEL_H

#include <QAbstractTableModel>
#include <QHash>
#include <QList>
#include <QVariant>

#include "databasemanager.h"   // Transaction, TransactionFilter, Account, Category

class TransactionTableModel : public QAbstractTableModel
{
    Q_OBJECT

public:
    // Les colonnes du tableau, dans l'ordre d'affichage.
    enum Column {
        DateColumn = 0,
        DescriptionColumn,
        CategoryColumn,
        AccountColumn,
        TypeColumn,
        AmountColumn,
        ColumnCount          // pas une vraie colonne : sert à compter
    };

    // Rôle personnalisé : valeur "brute" utilisée pour TRIER
    // (une vraie date, un vrai nombre) au lieu du texte affiché.
    enum Role { SortRole = Qt::UserRole + 1 };

    explicit TransactionTableModel(DatabaseManager *db, QObject *parent = nullptr);

    // --- Fonctions imposées par QAbstractTableModel -----------------
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    // --- Fonctions propres à notre modèle ---------------------------

    // Change les critères de recherche (base de données) puis recharge.
    void setFilter(const TransactionFilter &filter);

    // Relit la base de données (transactions, noms des comptes et des catégories).
    void reload();

    // Renvoie la transaction affichée à la ligne donnée (ligne du modèle SOURCE).
    Transaction transactionAt(int row) const;

private:
    QString categoryName(qint64 categoryId) const;
    QString accountName(qint64 accountId) const;

    DatabaseManager *m_db;                       // non possédé : créé dans main()
    TransactionFilter m_filter;
    QList<Transaction> m_transactions;
    QHash<qint64, Category> m_categories;        // id -> catégorie (pour nom et couleur)
    QHash<qint64, QString> m_accountNames;       // id -> nom du compte
};

#endif // TRANSACTIONTABLEMODEL_H
