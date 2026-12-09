#pragma once
#include <QWidget>

class DatabaseManager;
class QGridLayout;
class QLabel;

class AnalysePage : public QWidget
{
    Q_OBJECT

public:
    explicit AnalysePage(DatabaseManager *db, QWidget *parent = nullptr);

public slots:
    void refresh();

private:
    DatabaseManager *m_db;
    QGridLayout *m_grid = nullptr;
    QLabel *m_adviceTitle = nullptr;
    QLabel *m_adviceLabel = nullptr;
};
