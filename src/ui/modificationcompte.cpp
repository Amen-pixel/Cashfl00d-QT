#include "modificationcompte.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

modification::modification(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Mon compte");
    nom_ = new QLineEdit(this);
    solde_ = new QLineEdit(this);
    solde_->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("-?[0-9]{0,19}")), solde_));

    QDialogButtonBox *boutons =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QFormLayout *miseEnPage = new QFormLayout(this);
    miseEnPage->addRow("Nom :", nom_);
    miseEnPage->addRow("Solde initial (FCFA) :", solde_);
    miseEnPage->addRow(boutons);
    connect(boutons, &QDialogButtonBox::accepted, this, &modification::validerSaisie);
    connect(boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}
QString modification::nom() const
{
    return nom_->text().trimmed();
}
qint64 modification::soldeInitial() const
{
    return solde_->text().toLongLong();
}
void modification::setValeurs(const QString &nom, qint64 soldeInitial)
{
    nom_->setText(nom);
    solde_->setText(QString::number(soldeInitial));
}
void modification::validerSaisie()
{
    if (nom().isEmpty()) {
        QMessageBox::warning(this, "Saisie invalide",
                             "Le nom du compte ne peut pas être vide.");
        nom_->setFocus();
        return;
    }
    bool montantValide = false;
    solde_->text().toLongLong(&montantValide);
    if (!montantValide) {
        QMessageBox::warning(this, "Saisie invalide",
                             "Le solde doit être un entier compris entre -9223372036854775808 et 9223372036854775807.");
        solde_->setFocus();
        return;
    }
    accept();
}
