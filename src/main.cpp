#include "database/databasemanager.h"
#include "ui/pagebudget.h"
#include "ui/pagecategorie.h"
#include "ui/pagecompte.h"
#include "utils/alertebudget.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>
#include <QTabWidget>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setApplicationName("Cashfl00d");

    DatabaseManager gestionnaire;
    if (!gestionnaire.open()) {
        QMessageBox::critical(nullptr, "Erreur", gestionnaire.lastError());
        return 1;
    }

    QTabWidget fenetre;   // déclarée avant les pages (ordre de destruction)
    pagecompte comptes(&gestionnaire);
    pagecategorie categories(&gestionnaire);
    pagebudget budgets(&gestionnaire);

    fenetre.addTab(&comptes, "Comptes");
    fenetre.addTab(&categories, "Catégories");
    fenetre.addTab(&budgets, "Budgets");
    fenetre.setWindowTitle("Ca$hfl00d - Partie 3");
    fenetre.resize(600, 450);

    // Alerte : un message s'affiche quand un budget dépasse son plafond
    alertebudget alerte(&gestionnaire);
    QObject::connect(&alerte, &alertebudget::depassement, &fenetre,
                    &fenetre](const QString &message) {
                        QMessageBox::warning(&fenetre, "Budget dépassé", message);
                    });
    fenetre.show();
    QTimer::singleShot(0, &alerte, &alertebudget::verifier);

    return application.exec();
}
