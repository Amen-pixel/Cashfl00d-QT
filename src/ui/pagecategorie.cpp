
#include "pagecategorie.h"

#include "categorie.h"
#include "database/databasemanager.h"

#include <QColor>
#include <QHBoxLayout>
#include <QIcon>
#include <QListWidget>
#include <QMessageBox>
#include <QPixmap>
#include <QPushButton>
#include <QVBoxLayout>

pagecategorie::pagecategorie(DatabaseManager *gestionnaire, QWidget *parent)
    : QWidget(parent), gestionnaire_(gestionnaire)
{
    liste_ = new QListWidget(this);
    ajouter_ = new QPushButton("Ajouter", this);
    modifier_ = new QPushButton("Modifier", this);
    supprimer_ = new QPushButton("Supprimer", this);

    QHBoxLayout *boutons = new QHBoxLayout;
    boutons->addWidget(ajouter_);
    boutons->addWidget(modifier_);
    boutons->addWidget(supprimer_);

    QVBoxLayout *miseEnPage = new QVBoxLayout(this);
    miseEnPage->addWidget(liste_);
    miseEnPage->addLayout(boutons);

    connect(ajouter_, &QPushButton::clicked, this, &pagecategorie::ajouter);
    connect(modifier_, &QPushButton::clicked, this, &pagecategorie::modifier);
    connect(supprimer_, &QPushButton::clicked, this, &pagecategorie::supprimer);
    connect(gestionnaire_, &DatabaseManager::dataChanged, this, &pagecategorie::recharger);

    recharger();
}

void pagecategorie::recharger()
{
    liste_->clear();

    const QList<Category> categories = gestionnaire_->categories();
    for (const Category &category : categories) {
        // Petite pastille de la couleur de la catégorie devant son nom
        QPixmap pastille(16, 16);
        pastille.fill(QColor(category.color));

        QListWidgetItem *element = new QListWidgetItem(QIcon(pastille), category.name, liste_);
        element->setData(Qt::UserRole, category.id);
    }
}

void pagecategorie::ajouter()
{
    categorie dialogue(this);
    if (dialogue.exec() != QDialog::Accepted)
        return;

    if (gestionnaire_->addCategory(dialogue.nom(), dialogue.couleur()) < 0)
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}

void pagecategorie::modifier()
{
    QListWidgetItem *element = liste_->currentItem();
    if (!element) {
        QMessageBox::information(this, "Modifier", "Sélectionnez d'abord une catégorie.");
        return;
    }
    const qint64 id = element->data(Qt::UserRole).toLongLong();

    categorie dialogue(this);
    const QList<Category> categories = gestionnaire_->categories();
    for (const Category &category : categories) {
        if (category.id == id) {
            dialogue.setValeurs(category.name, category.color);
            break;
        }
    }

    if (dialogue.exec() != QDialog::Accepted)
        return;

    if (!gestionnaire_->updateCategory(id, dialogue.nom(), dialogue.couleur()))
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}

void pagecategorie::supprimer()
{
    QListWidgetItem *element = liste_->currentItem();
    if (!element) {
        QMessageBox::information(this, "Supprimer", "Sélectionnez d'abord une catégorie.");
        return;
    }
    const qint64 id = element->data(Qt::UserRole).toLongLong();

    const QString question =
        "Supprimer cette catégorie ?\n"
        "Ses transactions seront conservées (sans catégorie) "
        "et elle sera retirée de ses budgets. La suppression sera refusée "
        "si elle est la dernière catégorie d'un budget.";
    if (QMessageBox::question(this, "Supprimer", question) != QMessageBox::Yes)
        return;

    if (!gestionnaire_->deleteCategory(id))
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}
