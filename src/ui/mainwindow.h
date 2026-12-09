#pragma once
#include <QMainWindow>

class DatabaseManager;
class GaugeWidget;
class QLabel;
class QPushButton;
class QStackedWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(DatabaseManager *db, QWidget *parent = nullptr);

private slots:
    void showPage(int index);
    void refreshSummary();

private:
    QWidget *wrap(const QString &title, QWidget *body);
    QWidget *makeKpi(const QString &objectName, const QString &title, QLabel **valueLabel);

    DatabaseManager *m_db;
    QStackedWidget *m_stack = nullptr;
    QList<QPushButton *> m_navButtons;
    QLabel *m_incomeLabel = nullptr;
    QLabel *m_expenseLabel = nullptr;
    QLabel *m_balanceLabel = nullptr;
    QLabel *m_leftLabel = nullptr;
    GaugeWidget *m_gauge = nullptr;
};
