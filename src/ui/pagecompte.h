#pragma once
#include <QWidget>

class QPushButton;
class QListWidget;
class DatabaseManager;
class pagecompte : public QWidget
{
    Q_OBJECT

public:
    explicit pagecompte(DatabaseManager *gestionnaire, QWidget *parent = nullptr);

private slots:
    void recharger();
    void ajouter();
    void supprimer();
    void modifier();
    void enregistrerOrdre();

private:
    DatabaseManager *gestionnaire_;
    QListWidget  *liste_;
    QPushButton *ajouter_;
    QPushButton *modifier_;
    QPushButton *supprimer_;
};
