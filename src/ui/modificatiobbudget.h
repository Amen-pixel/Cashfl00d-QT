
#pragma once

#include "database/databasemanager.h"   // pour le type Category

#include <QDialog>
#include <QList>
#include <QString>

class QLineEdit;
class QListWidget;
class QSpinBox;

// Fenêtre de saisie d'un budget : nom, plafond mensuel, catégories concernées.
class modificationbudget : public QDialog
{
    Q_OBJECT

public:
    // La liste des catégories disponibles est fournie par la page.
    explicit modificationbudget(const QList<Category> &categories, QWidget *parent = nullptr);

    QString nom() const;
    qint64 plafond() const;
    QList<qint64> categoriesChoisies() const;

    // Préremplit les champs (modification d'un budget existant).
    void setValeurs(const QString &nom, qint64 plafond, const QList<qint64> &categoriesCochees);

private slots:
    void validerSaisie();

private:
    QLineEdit *nom_;
    QSpinBox *plafond_;
    QListWidget *liste_;
};
