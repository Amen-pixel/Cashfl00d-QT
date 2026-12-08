#pragma once

#include <QWidget>

class DatabaseManager;
class QListWidget;
class QPushButton;

// Page d'affichage et de gestion des catégories.
class pagecategorie : public QWidget
{
    Q_OBJECT

public:
    explicit pagecategorie(DatabaseManager *gestionnaire, QWidget *parent = nullptr);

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
