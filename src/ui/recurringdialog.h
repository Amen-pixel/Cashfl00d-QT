#pragma once
#include <QDialog>

class DatabaseManager;
class QComboBox;
class QLineEdit;
class QSpinBox;

class RecurringDialog : public QDialog
{
    Q_OBJECT

public:
    explicit RecurringDialog(DatabaseManager *db, QWidget *parent = nullptr);

private slots:
    void save();

private:
    DatabaseManager *m_db;
    QComboBox *m_accountCombo = nullptr;
    QComboBox *m_typeCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QLineEdit *m_amountEdit = nullptr;
    QSpinBox *m_daySpin = nullptr;
    QLineEdit *m_descriptionEdit = nullptr;
};
