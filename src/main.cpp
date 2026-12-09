#include "database/databasemanager.h"
#include "ui/mainwindow.h"
#include "utils/alertebudget.h"
#include "utils/demodata.h"
#include "utils/theme.h"

#include <QApplication>
#include <QCoreApplication>
#include <QMessageBox>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication application(argc, argv);
    QCoreApplication::setApplicationName("Cashfl00d");
    QCoreApplication::setOrganizationName("Cashfl00d");

    // Apparence : style Fusion + thème (sombre par défaut, clair en option)
    QApplication::setStyle("Fusion");
    Theme::instance().apply();

    DatabaseManager gestionnaire;
    if (!gestionnaire.open()) {
        QMessageBox::critical(nullptr, "Erreur", gestionnaire.lastError());
        return 1;
    }

    DemoData::seedIfFirstLaunch(&gestionnaire);

    MainWindow fenetre(&gestionnaire);   // déclarée avant l'alerte (ordre de destruction)
    alertebudget alerte(&gestionnaire);
    QObject::connect(&alerte, &alertebudget::depassement, &fenetre,
                     [&fenetre](const QString &message) {
        QMessageBox::warning(&fenetre, "Budget dépassé", message);
    });
    fenetre.show();

    // Vérifie les budgets une première fois, juste après l'affichage.
    QTimer::singleShot(0, &alerte, &alertebudget::verifier);

    return application.exec();
}
