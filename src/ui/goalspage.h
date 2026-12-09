#pragma once
#include <QWidget>

class DatabaseManager;
class QLabel;
class QLineEdit;
class QProgressBar;
class QSpinBox;

class GoalsPage : public QWidget
{
    Q_OBJECT

public:
    explicit GoalsPage(DatabaseManager *db, QWidget *parent = nullptr);

public slots:
    void refresh();

private slots:
    void computeDuration();
    void computeMonthly();

private:
    qint64 target() const;
    qint64 currentSavings() const;

    DatabaseManager *m_db;
    QProgressBar *m_progress = nullptr;
    QLineEdit *m_targetEdit = nullptr;
    QLabel *m_currentLabel = nullptr;
    QLabel *m_durationResult = nullptr;
    QSpinBox *m_monthsSpin = nullptr;
    QLabel *m_monthlyResult = nullptr;
};
