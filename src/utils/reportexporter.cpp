#include "reportexporter.h"

#include "databasemanager.h"
#include "formatutils.h"
#include "statsengine.h"

#include <QDate>
#include <QFile>
#include <QFileDialog>
#include <QHash>
#include <QMarginsF>
#include <QMessageBox>
#include <QPageLayout>
#include <QPageSize>
#include <QPdfWriter>
#include <QStandardPaths>
#include <QTextDocument>

namespace ReportExporter {

namespace {

QString h(const QString &text) { return text.toHtmlEscaped(); }

QString row(const QString &a, const QString &b)
{
    return QStringLiteral("<tr><td>%1</td><td align=\"right\"><b>%2</b></td></tr>").arg(h(a), h(b));
}

QString buildHtml(DatabaseManager *db)
{
    const QList<Transaction> transactions = db->transactions();
    const QList<Category> categories = db->categories();
    const QList<Account> accounts = db->accounts();
    const QList<Budget> budgets = db->budgets();
    const Stats stats = StatsEngine::compute(transactions, categories);

    QHash<qint64, QString> accountNames;
    qint64 totalBalance = 0;
    for (const Account &a : accounts) {
        accountNames.insert(a.id, a.name);
        totalBalance += a.balanceFcfa;
    }
    QHash<qint64, QString> categoryNames;
    for (const Category &c : categories)
        categoryNames.insert(c.id, c.name);

    QString html;
    html += QStringLiteral(
        "<html><body style=\"font-family: Arial; font-size: 10pt; color: #111;\">"
        "<h1 style=\"color:#7A1FB0;\">Ca$hfl00d — Rapport financier</h1>"
        "<p>Généré le %1</p>").arg(QDate::currentDate().toString(QStringLiteral("dd/MM/yyyy")));

    html += QStringLiteral("<h2>Résumé</h2><table width=\"100%\" cellpadding=\"4\" border=\"1\" "
                           "style=\"border-collapse:collapse;\">");
    html += row(QStringLiteral("Revenus totaux"), formatFcfa(stats.income));
    html += row(QStringLiteral("Dépenses totales"), formatFcfa(stats.expense));
    html += row(QStringLiteral("Reste à vivre (revenus - dépenses)"), formatFcfa(stats.net));
    html += row(QStringLiteral("Solde total des comptes"), formatFcfa(totalBalance));
    html += row(QStringLiteral("Taux d'épargne"), QString::number(stats.savingsRatePercent) + QStringLiteral(" %"));
    html += row(QStringLiteral("Score de santé financière"),
                QString::number(stats.healthScore) + QStringLiteral(" / 100 — ") + stats.healthLabel);
    html += row(QStringLiteral("Nombre de transactions"), QString::number(stats.count));
    html += QStringLiteral("</table>");

    html += QStringLiteral("<h2>Comptes</h2><table width=\"100%\" cellpadding=\"4\" border=\"1\" "
                           "style=\"border-collapse:collapse;\">");
    for (const Account &a : accounts)
        html += row(a.name, formatFcfa(a.balanceFcfa));
    html += QStringLiteral("</table>");

    html += QStringLiteral("<h2>Dépenses par catégorie</h2><table width=\"100%\" cellpadding=\"4\" "
                           "border=\"1\" style=\"border-collapse:collapse;\">");
    for (const CategoryTotal &c : stats.expenseByCategory) {
        const int percent = stats.expense > 0 ? int(c.total * 100 / stats.expense) : 0;
        html += QStringLiteral(
            "<tr><td width=\"25%\">%1</td><td width=\"45%\">"
            "<table width=\"%2%\" bgcolor=\"%3\"><tr><td>&nbsp;</td></tr></table></td>"
            "<td align=\"right\" width=\"30%\">%4 (%5 %)</td></tr>")
            .arg(h(c.name)).arg(qMax(1, percent)).arg(c.color, h(formatFcfa(c.total))).arg(percent);
    }
    html += QStringLiteral("</table>");

    html += QStringLiteral("<h2>Évolution mensuelle</h2><table width=\"100%\" cellpadding=\"4\" "
                           "border=\"1\" style=\"border-collapse:collapse;\">"
                           "<tr bgcolor=\"#E8E8F0\"><th>Mois</th><th>Revenus</th><th>Dépenses</th><th>Net</th></tr>");
    for (const MonthTotal &m : stats.byMonth) {
        html += QStringLiteral("<tr><td>%1</td><td align=\"right\">%2</td><td align=\"right\">%3</td>"
                               "<td align=\"right\"><b>%4</b></td></tr>")
                    .arg(h(m.month), h(formatFcfa(m.income)), h(formatFcfa(m.expense)),
                         h(formatFcfa(m.income - m.expense)));
    }
    html += QStringLiteral("</table>");

    if (!budgets.isEmpty()) {
        html += QStringLiteral("<h2>Budgets du mois</h2><table width=\"100%\" cellpadding=\"4\" border=\"1\" "
                               "style=\"border-collapse:collapse;\">"
                               "<tr bgcolor=\"#E8E8F0\"><th>Budget</th><th>Dépensé</th><th>Plafond</th><th>Utilisé</th></tr>");
        for (const Budget &b : budgets) {
            const int percent = b.limitFcfa > 0 ? int(b.spentFcfa * 100 / b.limitFcfa) : 0;
            html += QStringLiteral("<tr><td>%1</td><td align=\"right\">%2</td><td align=\"right\">%3</td>"
                                   "<td align=\"right\"><b>%4 %</b></td></tr>")
                        .arg(h(b.name), h(formatFcfa(b.spentFcfa)), h(formatFcfa(b.limitFcfa))).arg(percent);
        }
        html += QStringLiteral("</table>");
    }

    html += QStringLiteral("<h2>Dernières transactions</h2><table width=\"100%\" cellpadding=\"3\" "
                           "border=\"1\" style=\"border-collapse:collapse;\">"
                           "<tr bgcolor=\"#E8E8F0\"><th>Date</th><th>Description</th><th>Catégorie</th>"
                           "<th>Compte</th><th>Montant</th></tr>");
    int shown = 0;
    for (const Transaction &t : transactions) {
        if (++shown > 50)
            break;
        const QString sign = t.type == TransactionType::Income ? QStringLiteral("+ ") : QStringLiteral("- ");
        const QString color = t.type == TransactionType::Income ? QStringLiteral("#007A3D") : QStringLiteral("#C0103F");
        html += QStringLiteral("<tr><td>%1</td><td>%2</td><td>%3</td><td>%4</td>"
                               "<td align=\"right\"><font color=\"%5\"><b>%6</b></font></td></tr>")
                    .arg(t.date.toString(QStringLiteral("dd/MM/yyyy")), h(t.description),
                         h(categoryNames.value(t.categoryId)), h(accountNames.value(t.accountId)),
                         color, h(sign + formatFcfa(t.amountFcfa)));
    }
    html += QStringLiteral("</table>");

    html += QStringLiteral("<h2>Conseils</h2><ul>");
    for (const QString &advice : stats.advice)
        html += QStringLiteral("<li>%1</li>").arg(h(advice));
    html += QStringLiteral("</ul></body></html>");
    return html;
}

}

bool exportPdf(DatabaseManager *db, const QString &path, QString *error)
{
    QPdfWriter writer(path);
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(15, 15, 15, 15), QPageLayout::Millimeter);
#else
    writer.setPageSize(QPagedPaintDevice::A4);
    writer.setPageMargins(QMarginsF(15, 15, 15, 15));
#endif
    writer.setTitle(QStringLiteral("Ca$hfl00d — Rapport financier"));

    QTextDocument document;
    document.setHtml(buildHtml(db));
    document.print(&writer);

    QFile check(path);
    if (!check.exists() || check.size() == 0) {
        if (error)
            *error = QStringLiteral("Le fichier PDF n'a pas pu être créé (dossier protégé ou fichier ouvert ailleurs ?).");
        return false;
    }
    return true;
}

void exportPdfDialog(DatabaseManager *db, QWidget *parent)
{
    const QString path = QFileDialog::getSaveFileName(
        parent, QStringLiteral("Enregistrer le rapport PDF"),
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation)
            + QStringLiteral("/cashfl00d_rapport.pdf"),
        QStringLiteral("Fichiers PDF (*.pdf)"));
    if (path.isEmpty())
        return;
    QString error;
    if (exportPdf(db, path, &error))
        QMessageBox::information(parent, QStringLiteral("Rapport PDF"),
                                 QStringLiteral("Rapport enregistré :\n") + path);
    else
        QMessageBox::warning(parent, QStringLiteral("Rapport PDF"), error);
}

}
