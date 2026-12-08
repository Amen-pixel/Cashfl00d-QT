#include "modificatiobbudget.h"

#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QRegularExpression>
#include <QRegularExpressionValidator>

modificationbudget::modificationbudget(const QList<Category> &categories, QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("Budget");

    nom_ = new QLineEdit(this);


    plafond_ = new QLineEdit(this);
    plafond_->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{0,19}")), plafond_));


    liste_ = new QListWidget(this);
    for (const Category &category : categories) {
        QListWidgetItem *element = new QListWidgetItem(category.name, liste_);
        element->setFlags(element->flags() | Qt::ItemIsUserCheckable);
        element->setCheckState(Qt::Unchecked);
        element->setData(Qt::UserRole, category.id);
    }

    QDialogButtonBox *boutons =
        new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);

    QFormLayout *miseEnPage = new QFormLayout(this);
    miseEnPage->addRow("Nom :", nom_);
    miseEnPage->addRow("Plafond mensuel (FCFA) :", plafond_);
    miseEnPage->addRow("Catégories :", liste_);
    miseEnPage->addRow(boutons);

    connect(boutons, &QDialogButtonBox::accepted, this, &modificationbudget::validerSaisie);
    connect(boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

QString modificationbudget::nom() const
{
    return nom_->text().trimmed();
}

qint64 modificationbudget::plafond() const
{
    return plafond_->text().toLongLong();
}

QList<qint64> modificationbudget::categoriesChoisies() const
{
    QList<qint64> ids;
    for (int i = 0; i < liste_->count(); ++i) {
        const QListWidgetItem *element = liste_->item(i);
        if (element->checkState() == Qt::Checked)
            ids.append(element->data(Qt::UserRole).toLongLong());
    }
    return ids;
}

void modificationbudget::setValeurs(const QString &nom, qint64 plafond,
                                    const QList<qint64> &categoriesCochees)
{
    nom_->setText(nom);
    plafond_->setText(QString::number(plafond));

    for (int i = 0; i < liste_->count(); ++i) {
        QListWidgetItem *element = liste_->item(i);
        const qint64 id = element->data(Qt::UserRole).toLongLong();
        element->setCheckState(categoriesCochees.contains(id) ? Qt::Checked : Qt::Unchecked);
    }
}

void modificationbudget::validerSaisie()
{
    if (nom().isEmpty()) {
        QMessageBox::warning(this, "Saisie invalide", "Le nom du budget ne peut pas être vide.");
        nom_->setFocus();
        return;
    }
    bool plafondValide = false;
    const qint64 montant = plafond_->text().toLongLong(&plafondValide);
    if (!plafondValide || montant <= 0) {
        QMessageBox::warning(this, "Saisie invalide",
                             "Le plafond doit être un entier strictement positif ne dépassant pas 9223372036854775807.");
        plafond_->setFocus();
        return;
    }
    if (categoriesChoisies().isEmpty()) {
        QMessageBox::warning(this, "Saisie invalide", "Cochez au moins une catégorie.");
        return;
    }
    accept();
}
