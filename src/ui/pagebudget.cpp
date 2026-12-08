#include "pagebudget.h"

#include "database/databasemanager.h"
#include "modificatiobbudget.h"
#include "utils/formatage.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

pagebudget::pagebudget(DatabaseManager *gestionnaire, QWidget *parent)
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

    connect(ajouter_, &QPushButton::clicked, this, &pagebudget::ajouter);
    connect(modifier_, &QPushButton::clicked, this, &pagebudget::modifier);
    connect(supprimer_, &QPushButton::clicked, this, &pagebudget::supprimer);
    connect(gestionnaire_, &DatabaseManager::dataChanged, this, &pagebudget::recharger);

    recharger();
}

void pagebudget::recharger()
{
    liste_->clear();

    const QList<Budget> budgets = gestionnaire_->budgets();
    for (const Budget &budget : budgets) {
        // Pourcentage réel (peut dépasser 100 si le budget est dépassé)
        const qreal pourcentage = (budget.limitFcfa > 0)
                                      ? static_cast<qreal>(budget.spentFcfa)
                                            / budget.limitFcfa * 100
                                      : 0;

        // Vert sous 80 %, orange de 80 à 99 %, rouge à partir de 100 %
        QString couleur = "#43A047";
        if (pourcentage >= 100)
            couleur = "#E53935";
        else if (pourcentage >= 80)
            couleur = "#FB8C00";

        QLabel *titre = new QLabel(QString("%1 : %2 / %3")
                                       .arg(budget.name,
                                            mise_en_forme(budget.spentFcfa),
                                            mise_en_forme(budget.limitFcfa)));

        QProgressBar *barre = new QProgressBar;
        barre->setRange(0, 100);
        barre->setValue(pourcentage >= 100 ? 100 : static_cast<int>(pourcentage));
        barre->setFormat(QString::number(pourcentage, 'f', 0) + " %");
        barre->setStyleSheet(
            QString("QProgressBar::chunk { background-color: %1; }").arg(couleur));

        // Une ligne = le titre au-dessus de la barre
        QWidget *ligne = new QWidget;
        QVBoxLayout *miseEnPageLigne = new QVBoxLayout(ligne);
        miseEnPageLigne->addWidget(titre);
        miseEnPageLigne->addWidget(barre);

        QListWidgetItem *element = new QListWidgetItem(liste_);
        element->setData(Qt::UserRole, budget.id);
        element->setSizeHint(ligne->sizeHint());
        liste_->setItemWidget(element, ligne);
    }
}

void pagebudget::ajouter()
{
    const QList<Category> categories = gestionnaire_->categories();
    if (categories.isEmpty()) {
        QMessageBox::information(this, "Ajouter", "Créez d'abord au moins une catégorie.");
        return;
    }

    modificationbudget dialogue(categories, this);
    if (dialogue.exec() != QDialog::Accepted)
        return;

    if (gestionnaire_->addBudget(dialogue.nom(), dialogue.plafond(),
                                 dialogue.categoriesChoisies()) < 0)
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}

void pagebudget::modifier()
{
    QListWidgetItem *element = liste_->currentItem();
    if (!element) {
        QMessageBox::information(this, "Modifier", "Sélectionnez d'abord un budget.");
        return;
    }
    const qint64 id = element->data(Qt::UserRole).toLongLong();

    // On retrouve le budget pour préremplir le dialogue
    Budget budget;
    bool trouve = false;
    const QList<Budget> budgets = gestionnaire_->budgets();
    for (const Budget &candidate : budgets) {
        if (candidate.id == id) {
            budget = candidate;
            trouve = true;
            break;
        }
    }
    if (!trouve)
        return;

    modificationbudget dialogue(gestionnaire_->categories(), this);
    dialogue.setValeurs(budget.name, budget.limitFcfa, budget.categoryIds);
    if (dialogue.exec() != QDialog::Accepted)
        return;

    budget.name = dialogue.nom();
    budget.limitFcfa = dialogue.plafond();
    budget.categoryIds = dialogue.categoriesChoisies();

    if (!gestionnaire_->updateBudget(budget))
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}

void pagebudget::supprimer()
{
    QListWidgetItem *element = liste_->currentItem();
    if (!element) {
        QMessageBox::information(this, "Supprimer", "Sélectionnez d'abord un budget.");
        return;
    }
    const qint64 id = element->data(Qt::UserRole).toLongLong();

    if (QMessageBox::question(this, "Supprimer", "Supprimer ce budget ?") != QMessageBox::Yes)
        return;

    if (!gestionnaire_->deleteBudget(id))
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}
