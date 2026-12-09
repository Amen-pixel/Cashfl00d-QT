#include "formatutils.h"
#include "formatage.h"

#include <QColor>
#include <QPixmap>

QString formatFcfa(qint64 montant)
{
    return mise_en_forme(montant);
}

QIcon colorIcon(const QString &color)
{
    QPixmap pastille(16, 16);
    pastille.fill(QColor(color));
    return QIcon(pastille);
}
