#pragma once
#include <QWidget>

class DatabaseManager;
class QLabel;
class QListWidget;
class QProgressBar;
class QVBoxLayout;

class DashboardPage : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardPage(DatabaseManager *db, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void addTransaction();

private:
    DatabaseManager *m_db;
    QVBoxLayout *m_donutLayout = nullptr;
    QVBoxLayout *m_barsLayout = nullptr;
    QProgressBar *m_savingsBar = nullptr;
    QProgressBar *m_budgetBar = nullptr;
    QLabel *m_budgetLabel = nullptr;
    QListWidget *m_recentList = nullptr;
};
