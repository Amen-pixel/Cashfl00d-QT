#pragma once
#include <QString>

class DatabaseManager;
class QWidget;

namespace ImportExport {

struct Result
{
    bool    ok = false;
    int     count = 0;
    int     skipped = 0;
    QString error;
};

Result exportCsv(DatabaseManager *db, const QString &path);
Result exportJson(DatabaseManager *db, const QString &path);
Result importCsv(DatabaseManager *db, const QString &path);
Result importJson(DatabaseManager *db, const QString &path);

void exportCsvDialog(DatabaseManager *db, QWidget *parent);
void exportJsonDialog(DatabaseManager *db, QWidget *parent);
void importCsvDialog(DatabaseManager *db, QWidget *parent);
void importJsonDialog(DatabaseManager *db, QWidget *parent);

}
