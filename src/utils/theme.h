#pragma once
#include <QColor>
#include <QObject>
#include <QStringList>

class Theme : public QObject
{
    Q_OBJECT

public:
    static Theme &instance();

    bool isDark() const { return m_dark; }
    void setDark(bool dark);
    void apply();

    QColor color(const QString &name) const;
    QColor green() const  { return color(QStringLiteral("green")); }
    QColor red() const    { return color(QStringLiteral("red")); }
    QColor blue() const   { return color(QStringLiteral("blue")); }
    QColor purple() const { return color(QStringLiteral("purple")); }
    QColor orange() const { return color(QStringLiteral("orange")); }
    QColor yellow() const { return color(QStringLiteral("yellow")); }

    QList<QColor> chartPalette() const;

signals:
    void changed();

private:
    Theme();
    bool m_dark = true;
};
