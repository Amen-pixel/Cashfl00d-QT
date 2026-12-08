#include "categorie.h"

#include <QColor>
#include <QColorDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>

categorie::categorie(QWidget *parent)
    : QDialog(parent), couleur_("#888888")
{
    setWindowTitle("Catégorie");

    nom_ = new QLineEdit(this);
    boutonCouleur_ = new QPushButton(this);

    QDialogButtonBox *boutons =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    QFormLayout *miseEnPage = new QFormLayout(this);
    miseEnPage->addRow("Nom :", nom_);
    miseEnPage->addRow("Couleur :", boutonCouleur_);
    miseEnPage->addRow(boutons);

    connect(boutonCouleur_, &QPushButton::clicked, this, &categorie::choisirCouleur);
    connect(boutons, &QDialogButtonBox::accepted, this, &categorie::validerSaisie);
    connect(boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    afficherCouleur();
}

QString categorie::nom() const
{
    return nom_->text().trimmed();
}

QString categorie::couleur() const
{
    return couleur_;
}

void categorie::setValeurs(const QString &nom, const QString &couleur)
{
    nom_->setText(nom);
    couleur_ = couleur;
    afficherCouleur();
}

// Le bouton prend la couleur choisie, avec un texte lisible dessus.
void categorie::afficherCouleur()
{
    const QColor c(couleur_);
    const QString texte = (c.lightness() > 128) ? "black" : "white";
    boutonCouleur_->setText(couleur_);
    boutonCouleur_->setStyleSheet(
        QString("background-color: %1; color: %2;").arg(couleur_, texte));
}

void categorie::choisirCouleur()
{
    const QColor choisie = QColorDialog::getColor(QColor(couleur_), this, "Choisir une couleur");
    if (choisie.isValid()) {
        couleur_ = choisie.name();   // donne "#rrggbb"
        afficherCouleur();
    }
}

void categorie::validerSaisie()
{
    if (nom().isEmpty()) {
        QMessageBox::warning(this, "Saisie invalide",
                             "Le nom de la catégorie ne peut pas être vide.");
        nom_->setFocus();
        return;
    }
    accept();
}
