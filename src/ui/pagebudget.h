#pragma once

#include <QWidget>

class DatabaseManager;
class QListWidget;
class QPushButton;

// Page des budgets : une barre de progression par budget.
class pagebudget : public QWidget
{
    Q_OBJECT

public:
    explicit pagebudget(DatabaseManager *gestionnaire, QWidget *parent = nullptr);

private slots:
    void recharger();
    void ajouter();
    void modifier();
    void supprimer();

private:
    DatabaseManager *gestionnaire_;
    QListWidget *liste_;
    QPushButton *ajouter_;
    QPushButton *modifier_;
    QPushButton *supprimer_;
};
