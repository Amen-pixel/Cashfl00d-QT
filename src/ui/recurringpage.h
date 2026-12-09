#pragma once
#include <QWidget>

class DatabaseManager;
class QLabel;
class QPushButton;
class QTableWidget;

class RecurringPage : public QWidget
{
    Q_OBJECT

public:
    explicit RecurringPage(DatabaseManager *db, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void addTemplate();
    void deleteTemplate();
    void applyThisMonth();

private:
    DatabaseManager *m_db;
    QTableWidget *m_table = nullptr;
    QPushButton *m_deleteButton = nullptr;
    QLabel *m_infoLabel = nullptr;
};
