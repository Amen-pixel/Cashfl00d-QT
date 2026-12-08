#include "pagecompte.h"

#include "database/databasemanager.h"
#include "ui/modificationcompte.h"
#include "utils/formatage.h"
#include <QTimer>

#include <QHBoxLayout>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

pagecompte::pagecompte(DatabaseManager *gestionnaire, QWidget *parent)
    : QWidget(parent), gestionnaire_(gestionnaire)
{
    // Création des widgets
    liste_ = new QListWidget(this);
    // Réorganisation des comptes par glisser-déposer
    liste_->setDragDropMode(QAbstractItemView::InternalMove);
    liste_->setDefaultDropAction(Qt::MoveAction);
    connect(liste_->model(), &QAbstractItemModel::rowsMoved,
            this, &pagecompte::enregistrerOrdre);
    ajouter_ = new QPushButton("Ajouter", this);
    modifier_ = new QPushButton("Modifier", this);
    supprimer_ = new QPushButton("Supprimer", this);

    // Mise en page : la liste en haut, les trois boutons en dessous
    QHBoxLayout *boutons = new QHBoxLayout;
    boutons->addWidget(ajouter_);
    boutons->addWidget(modifier_);
    boutons->addWidget(supprimer_);

    QVBoxLayout *miseEnPage = new QVBoxLayout(this);
    miseEnPage->addWidget(liste_);
    miseEnPage->addLayout(boutons);

    // Chaque bouton déclenche son slot
    connect(ajouter_, &QPushButton::clicked, this, &pagecompte::ajouter);
    connect(modifier_, &QPushButton::clicked, this, &pagecompte::modifier);
    connect(supprimer_, &QPushButton::clicked, this, &pagecompte::supprimer);

    // La liste se rafraîchit après toute modification des données,
    // y compris celles faites par les autres membres de l'équipe.
    connect(gestionnaire_, &DatabaseManager::dataChanged, this, &pagecompte::recharger);

    recharger();
}

void pagecompte::recharger()
{
    liste_->clear();

    const QList<Account> comptes = gestionnaire_->accounts();
    for (const Account &compte : comptes) {
        // Texte affiché : nom + solde actuel
        QListWidgetItem *element = new QListWidgetItem(
            compte.name + " - " + mise_en_forme(compte.balanceFcfa), liste_);
        // On range l'identifiant dans l'élément pour retrouver le compte au clic
        element->setData(Qt::UserRole, compte.id);
    }
}

void pagecompte::ajouter()
{
    modification dialogue(this);
    if (dialogue.exec() != QDialog::Accepted)
        return;

    if (gestionnaire_->addAccount(dialogue.nom(), dialogue.soldeInitial()) < 0)
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}

void pagecompte::modifier()
{
    QListWidgetItem *element = liste_->currentItem();
    if (!element) {
        QMessageBox::information(this, "Modifier", "Sélectionnez d'abord un compte.");
        return;
    }
    const qint64 id = element->data(Qt::UserRole).toLongLong();

    // On cherche le compte pour préremplir le dialogue avec ses valeurs
    modification dialogue(this);
    const QList<Account> comptes = gestionnaire_->accounts();
    for (const Account &compte : comptes) {
        if (compte.id == id) {
            dialogue.setValeurs(compte.name, compte.initialBalanceFcfa);
            break;
        }
    }

    if (dialogue.exec() != QDialog::Accepted)
        return;

    if (!gestionnaire_->updateAccount(id, dialogue.nom(), dialogue.soldeInitial()))
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}

void pagecompte::supprimer()
{
    QListWidgetItem *element = liste_->currentItem();
    if (!element) {
        QMessageBox::information(this, "Supprimer", "Sélectionnez d'abord un compte.");
        return;
    }
    const qint64 id = element->data(Qt::UserRole).toLongLong();

    const qint64 nombre = gestionnaire_->countTransactionsOfAccount(id);
    if (nombre < 0) {
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
        return;
    }

    // Le message de confirmation dépend de la présence de transactions
    QString question;
    if (nombre > 0)
        question = QString("Ce compte contient %1 transaction(s). "
                           "Elles seront supprimées avec lui. Continuer ?").arg(nombre);
    else
        question = QString("Supprimer ce compte ?");

    if (QMessageBox::question(this, "Supprimer", question) != QMessageBox::Yes)
        return;

    if (!gestionnaire_->deleteAccount(id, nombre > 0))
        QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
}
void pagecompte::enregistrerOrdre()
{
    // On relève l'ordre actuel de la liste (les ids sont rangés dans les éléments)
    QList<qint64> orderedIds;
    for (int i = 0; i < liste_->count(); ++i)
        orderedIds.append(liste_->item(i)->data(Qt::UserRole).toLongLong());

    // Envoi différé : reorderAccounts() émet dataChanged(), qui appelle recharger()
    // et vide la liste. Il faut donc attendre que le dépôt soit terminé.
    QTimer::singleShot(0, this, [this, orderedIds]() {
        if (!gestionnaire_->reorderAccounts(orderedIds))
            QMessageBox::warning(this, "Erreur", gestionnaire_->lastError());
    });
}
