#pragma once
#include <QString>

class DatabaseManager;
class QWidget;

namespace ReportExporter {

bool exportPdf(DatabaseManager *db, const QString &path, QString *error);

void exportPdfDialog(DatabaseManager *db, QWidget *parent);

}
