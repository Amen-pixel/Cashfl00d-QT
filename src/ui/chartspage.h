#pragma once
#include <QWidget>

class DatabaseManager;
class QCheckBox;
class QComboBox;
class QLabel;
class QVBoxLayout;

class ChartsPage : public QWidget
{
    Q_OBJECT

public:
    explicit ChartsPage(DatabaseManager *db, QWidget *parent = nullptr);

public slots:
    void refresh();

private:
    void fillCategoryCombo();

    DatabaseManager *m_db;
    QComboBox *m_typeCombo = nullptr;
    QComboBox *m_categoryCombo = nullptr;
    QComboBox *m_periodCombo = nullptr;
    QCheckBox *m_cumulCheck = nullptr;
    QLabel *m_statsLabel = nullptr;
    QVBoxLayout *m_lineLayout = nullptr;
    QVBoxLayout *m_donutLayout = nullptr;
    QVBoxLayout *m_barsLayout = nullptr;
    bool m_loading = false;
};
