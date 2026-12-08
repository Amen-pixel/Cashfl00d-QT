#ifndef CATEGORIE_H
#define CATEGORIE_H

#include <QDialog>
#include <QString>

class QLineEdit;
class QPushButton;

class categorie : public QDialog
{
    Q_OBJECT

public:
    explicit categorie(QWidget *parent = nullptr);

    QString nom() const;
    QString couleur() const;
    void setValeurs(const QString &nom, const QString &couleur);

private slots:
    void choisirCouleur();
    void validerSaisie();

private:
    void afficherCouleur();

    QLineEdit *nom_;
    QPushButton *boutonCouleur_;
    QString couleur_;
};

#endif // CATEGORIE_H