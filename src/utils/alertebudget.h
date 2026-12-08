
#pragma once

#include <QObject>
#include <QSet>
#include <QString>

class DatabaseManager;

// Surveille les budgets et signale ceux qui dépassent leur plafond.
class alertebudget : public QObject
{
    Q_OBJECT

public:
    explicit alertebudget(DatabaseManager *gestionnaire, QObject *parent = nullptr);

public slots:
    // Appelée automatiquement après chaque modification des données.
    void verifier();

signals:
    // Émis une fois par budget nouvellement dépassé.
    void depassement(const QString &message);

private:
    DatabaseManager *gestionnaire_;
    QSet<qint64> dejaSignales_;   // budgets déjà signalés comme dépassés
};
