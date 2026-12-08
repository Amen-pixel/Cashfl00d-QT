#include "formatage.h"
#include <QLocale>

QLocale localeBenin("fr_BJ");

QString mise_en_forme(qint64 montant)
{
    return localeBenin.toString(montant) + " FCFA";
}
