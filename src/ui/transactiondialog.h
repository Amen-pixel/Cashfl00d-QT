// =====================================================================
//  transactiondialog.h : fenêtre pour créer ou modifier une transaction
// =====================================================================
//  Utilisation :
//      TransactionDialog dialog(&db, this);      // création
//      dialog.exec();
//
//      TransactionDialog dialog(&db, this);      // modification
//      dialog.setTransaction(uneTransaction);
//      dialog.exec();
//
//  Le dialogue vérifie les champs, enregistre lui-même dans la base
//  (via le DatabaseManager) et affiche l'erreur si la base refuse.
//  Il ne se ferme que si tout s'est bien passé.
// =====================================================================
#ifndef TRANSACTIONDIALOG_H
#define TRANSACTIONDIALOG_H

#include <QDialog>
#include <QWidget>

#include "databasemanager.h"

class QComboBox;
class QDateEdit;
class QLineEdit;

class TransactionDialog : public QDialog
{
    Q_OBJECT

public:
    explicit TransactionDialog(DatabaseManager *db, QWidget *parent = nullptr);

    // Passe en mode "modification" et pré-remplit le formulaire.
    void setTransaction(const Transaction &transaction);

    // Appelée quand l'utilisateur clique sur "Enregistrer".
    void accept() override;

private:
    // Lit le formulaire et le vérifie. Renvoie false (avec un message) si un champ est invalide.
    bool readForm(Transaction &result);
    void showProblem(const QString &message);

    DatabaseManager *m_db;
    bool m_editMode = false;
    qint64 m_editedId = -1;

    QComboBox *m_accountCombo;
    QComboBox *m_typeCombo;
    QLineEdit *m_amountEdit;
    QDateEdit *m_dateEdit;
    QComboBox *m_categoryCombo;
    QLineEdit *m_descriptionEdit;
};

#endif // TRANSACTIONDIALOG_H
