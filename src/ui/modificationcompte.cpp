#include "modificationcompte.h"
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QSpinBox>

modification::modification(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Mon compte");
    nom_ = new QLineEdit(this);
    solde_ = new QSpinBox(this);
    solde_->setRange(0, 20000000);
    solde_->setSuffix(" FCFA");
    solde_->setGroupSeparatorShown(true);

    QDialogButtonBox *boutons =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    QFormLayout *miseEnPage = new QFormLayout(this);
    miseEnPage->addRow("Nom :", nom_);
    miseEnPage->addRow("Solde initial :", solde_);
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
    return solde_->value();
}
void modification::setValeurs(const QString &nom, qint64 soldeInitial)
{
    nom_->setText(nom);
    solde_->setValue(static_cast<int>(soldeInitial));
}
void modification::validerSaisie()
{
    if (nom().isEmpty()) {
        QMessageBox::warning(this, "Saisie invalide",
                             "Le nom du compte ne peut pas être vide.");
        nom_->setFocus();
        return;
    }
    accept();
}
