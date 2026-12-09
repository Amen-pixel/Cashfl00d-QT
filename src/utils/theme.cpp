#include "theme.h"

#include <QApplication>
#include <QFile>
#include <QMap>
#include <QSettings>

namespace {

QMap<QString, QString> darkColors()
{
    QMap<QString, QString> c;
    c.insert(QStringLiteral("bg"),        QStringLiteral("#07070F"));
    c.insert(QStringLiteral("panel"),     QStringLiteral("#10101C"));
    c.insert(QStringLiteral("panel2"),    QStringLiteral("#1B1B2D"));
    c.insert(QStringLiteral("border"),    QStringLiteral("#33335C"));
    c.insert(QStringLiteral("hover"),     QStringLiteral("#2A2A4E"));
    c.insert(QStringLiteral("selection"), QStringLiteral("#3B1B57"));
    c.insert(QStringLiteral("text"),      QStringLiteral("#F4F6FF"));
    c.insert(QStringLiteral("muted"),     QStringLiteral("#9CA3C7"));
    c.insert(QStringLiteral("onaccent"),  QStringLiteral("#000000"));
    c.insert(QStringLiteral("green"),     QStringLiteral("#00FF88"));
    c.insert(QStringLiteral("red"),       QStringLiteral("#FF2D6B"));
    c.insert(QStringLiteral("blue"),      QStringLiteral("#00B4FF"));
    c.insert(QStringLiteral("purple"),    QStringLiteral("#C23BFF"));
    c.insert(QStringLiteral("orange"),    QStringLiteral("#FF9500"));
    c.insert(QStringLiteral("yellow"),    QStringLiteral("#FFD60A"));
    return c;
}

QMap<QString, QString> lightColors()
{
    QMap<QString, QString> c;
    c.insert(QStringLiteral("bg"),        QStringLiteral("#EEF1F8"));
    c.insert(QStringLiteral("panel"),     QStringLiteral("#FFFFFF"));
    c.insert(QStringLiteral("panel2"),    QStringLiteral("#E3E8F4"));
    c.insert(QStringLiteral("border"),    QStringLiteral("#B3BCDA"));
    c.insert(QStringLiteral("hover"),     QStringLiteral("#D3DAEE"));
    c.insert(QStringLiteral("selection"), QStringLiteral("#E8D2FF"));
    c.insert(QStringLiteral("text"),      QStringLiteral("#0B0E1A"));
    c.insert(QStringLiteral("muted"),     QStringLiteral("#555C7A"));
    c.insert(QStringLiteral("onaccent"),  QStringLiteral("#FFFFFF"));
    c.insert(QStringLiteral("green"),     QStringLiteral("#00A650"));
    c.insert(QStringLiteral("red"),       QStringLiteral("#E0114F"));
    c.insert(QStringLiteral("blue"),      QStringLiteral("#0086D6"));
    c.insert(QStringLiteral("purple"),    QStringLiteral("#9B1FE0"));
    c.insert(QStringLiteral("orange"),    QStringLiteral("#E67600"));
    c.insert(QStringLiteral("yellow"),    QStringLiteral("#C79600"));
    return c;
}

}

Theme::Theme()
{
    QSettings settings(QStringLiteral("Cashfl00d"), QStringLiteral("Cashfl00d"));
    m_dark = settings.value(QStringLiteral("theme/dark"), true).toBool();
}

Theme &Theme::instance()
{
    static Theme theme;
    return theme;
}

void Theme::setDark(bool dark)
{
    if (dark == m_dark)
        return;
    m_dark = dark;
    QSettings settings(QStringLiteral("Cashfl00d"), QStringLiteral("Cashfl00d"));
    settings.setValue(QStringLiteral("theme/dark"), m_dark);
    apply();
    emit changed();
}

QColor Theme::color(const QString &name) const
{
    const QMap<QString, QString> colors = m_dark ? darkColors() : lightColors();
    return QColor(colors.value(name, QStringLiteral("#FF00FF")));
}

QList<QColor> Theme::chartPalette() const
{
    QList<QColor> list;
    list << green() << blue() << purple() << orange() << red() << yellow()
         << QColor(QStringLiteral("#00E5FF")) << QColor(QStringLiteral("#FF6BD6"));
    return list;
}

void Theme::apply()
{
    QFile file(QStringLiteral(":/ui/style.qss"));
    if (!file.open(QFile::ReadOnly | QFile::Text))
        return;
    QString qss = QString::fromUtf8(file.readAll());

    const QMap<QString, QString> colors = m_dark ? darkColors() : lightColors();
    for (auto it = colors.constBegin(); it != colors.constEnd(); ++it)
        qss.replace(QLatin1Char('@') + it.key() + QLatin1Char('@'), it.value());

    qApp->setStyleSheet(qss);
}
