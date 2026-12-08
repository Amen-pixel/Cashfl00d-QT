#pragma once

#include <QDialog>
#include <QString>

class QLineEdit;
class QSpinBox;
class modification : public QDialog{
    Q_OBJECT

  public:
    explicit modification(QWidget *parent = nullptr);
    QString nom() const;
    qint64 soldeInitial() const;
    void setValeurs(const QString & nom, qint64 soldeInitial);

  private slots:
    void validerSaisie();
  private:
        QLineEdit *nom_;
        QSpinBox *solde_;
};
