#pragma once
#include <QWidget>

class DatabaseManager;
class QCheckBox;

class SettingsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SettingsPage(DatabaseManager *db, QWidget *parent = nullptr);

private slots:
    void resetData();

private:
    DatabaseManager *m_db;
    QCheckBox *m_darkCheck = nullptr;
};
