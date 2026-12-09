// =====================================================================
//  transactionswidget.h : l'écran "Transactions" complet
// =====================================================================
//  Contient : les boutons Ajouter / Modifier / Supprimer, le panneau de
//  recherche et de filtres, le tableau des transactions et un résumé
//  (nombre, revenus, dépenses, solde des lignes affichées).
//
//  Pour l'intégrer dans la fenêtre principale (membre 1) :
//      TransactionsWidget *page = new TransactionsWidget(&db, this);
//      // puis l'ajouter dans un QTabWidget, un QStackedWidget, etc.
// =====================================================================
#ifndef TRANSACTIONSWIDGET_H
#define TRANSACTIONSWIDGET_H

#include <QList>
#include <QWidget>

#include "databasemanager.h"

class QAction;
class QCheckBox;
class QComboBox;
class QDateEdit;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableView;
class TransactionProxyModel;
class TransactionTableModel;

class TransactionsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TransactionsWidget(DatabaseManager *db, QWidget *parent = nullptr);

private slots:
    void onAdd();
    void onEdit();
    void onDelete();

    void onDataChanged();     // la base a changé : on met tout à jour
    void applyFilters();      // filtres traités par la base (compte, catégorie, type, dates, montants)
    void applyTextFilter();   // recherche de texte (traitée par le proxy)
    void resetFilters();

    void updateInfo();        // met à jour le résumé ET l'état des boutons

private:
    void buildUi();
    void fillFilterCombos();
    void updateAddState();
    TransactionFilter currentFilter() const;
    QList<qint64> selectedIds() const;

    DatabaseManager *m_db;
    TransactionTableModel *m_model;
    TransactionProxyModel *m_proxy;

    QPushButton *m_addButton;
    QPushButton *m_editButton;
    QPushButton *m_undoButton = nullptr;
    QList<Transaction> m_lastDeleted;   // pour « Annuler » après une suppression
    QPushButton *m_deleteButton;
    QAction *m_editAction;
    QAction *m_deleteAction;

    QLabel *m_warningLabel;
    QLineEdit *m_searchEdit;
    QComboBox *m_accountCombo;
    QComboBox *m_categoryCombo;
    QComboBox *m_typeCombo;
    QCheckBox *m_fromCheck;
    QDateEdit *m_fromEdit;
    QCheckBox *m_toCheck;
    QDateEdit *m_toEdit;
    QLineEdit *m_minEdit;
    QLineEdit *m_maxEdit;
    QPushButton *m_resetButton;

    QTableView *m_table;
    QLabel *m_summaryLabel;
};

#endif // TRANSACTIONSWIDGET_H
