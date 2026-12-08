#include "alertebudget.h"

#include "database/databasemanager.h"
#include "formatage.h"

#include <QStringList>

alertebudget::alertebudget(DatabaseManager *gestionnaire, QObject *parent)
    : QObject(parent), gestionnaire_(gestionnaire)
{
    connect(gestionnaire_, &DatabaseManager::dataChanged, this, &alertebudget::verifier);
}

void alertebudget::verifier()
{
    QSet<qint64> depasses;
    QStringList messages;

    const QList<Budget> budgets = gestionnaire_->budgets();
    for (const Budget &budget : budgets) {
        if (budget.spentFcfa > budget.limitFcfa) {
            depasses.insert(budget.id);
            if (!dejaSignales_.contains(budget.id)) {
                messages.append(QString("Le budget « %1 » est dépassé : %2 dépensés "
                                        "pour un plafond de %3.")
                                    .arg(budget.name,
                                         mise_en_forme(budget.spentFcfa),
                                         mise_en_forme(budget.limitFcfa)));
            }
        }
    }

    // On met l'état à jour AVANT d'émettre : une boîte de message ouverte
    // par le récepteur ne doit pas provoquer une seconde alerte identique.
    dejaSignales_ = depasses;

    for (const QString &message : messages)
        emit depassement(message);
}
