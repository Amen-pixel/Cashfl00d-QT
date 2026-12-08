// =====================================================================
//  transactionproxymodel.h : recherche de texte dans la liste
// =====================================================================
//  Ce "proxy" se place ENTRE le modèle (TransactionTableModel) et le
//  tableau. Il cache les lignes qui ne correspondent pas au texte tapé,
//  et il permet le tri en cliquant sur les en-têtes de colonnes.
//
//  Pourquoi ne pas chercher le texte dans la base de données ?
//  Parce que le LIKE de SQLite ne gère pas les majuscules accentuées :
//  chercher "épicerie" ne retrouverait pas "Épicerie". Ici, on ignore
//  les accents ET la casse.
// =====================================================================
#ifndef TRANSACTIONPROXYMODEL_H
#define TRANSACTIONPROXYMODEL_H

#include <QSortFilterProxyModel>
#include <QString>

class TransactionProxyModel : public QSortFilterProxyModel
{
    Q_OBJECT

public:
    explicit TransactionProxyModel(QObject *parent = nullptr);

    // Définit le texte cherché (une chaîne vide = tout afficher).
    void setSearchText(const QString &text);

protected:
    // Appelée par Qt pour CHAQUE ligne : renvoie true si la ligne doit rester visible.
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    QString m_searchText;   // texte déjà "normalisé" (sans accents, en minuscules)
};

#endif // TRANSACTIONPROXYMODEL_H
