#include "settingspage.h"

#include "databasemanager.h"
#include "demodata.h"
#include "importexport.h"
#include "reportexporter.h"
#include "theme.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QVBoxLayout>

SettingsPage::SettingsPage(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    QGroupBox *themeBox = new QGroupBox(tr("Apparence"), this);
    m_darkCheck = new QCheckBox(tr("Thème sombre (décocher pour le thème clair)"), themeBox);
    m_darkCheck->setChecked(Theme::instance().isDark());
    QVBoxLayout *themeLayout = new QVBoxLayout(themeBox);
    themeLayout->addWidget(m_darkCheck);
    connect(m_darkCheck, &QCheckBox::toggled, this, [](bool dark) { Theme::instance().setDark(dark); });
    connect(&Theme::instance(), &Theme::changed, this, [this]() {
        QSignalBlocker blocker(m_darkCheck);
        m_darkCheck->setChecked(Theme::instance().isDark());
    });

    QGroupBox *dataBox = new QGroupBox(tr("Import / export et rapport"), this);
    QPushButton *exportCsv = new QPushButton(tr("Exporter en CSV"), dataBox);
    QPushButton *importCsv = new QPushButton(tr("Importer un CSV"), dataBox);
    QPushButton *exportJson = new QPushButton(tr("Exporter en JSON"), dataBox);
    QPushButton *importJson = new QPushButton(tr("Importer un JSON"), dataBox);
    QPushButton *report = new QPushButton(tr("Générer le rapport PDF"), dataBox);
    QPushButton *demo = new QPushButton(tr("Charger les données de démonstration"), dataBox);
    demo->setObjectName(QStringLiteral("warnButton"));
    exportCsv->setObjectName(QStringLiteral("infoButton"));
    exportJson->setObjectName(QStringLiteral("infoButton"));
    importCsv->setObjectName(QStringLiteral("violetButton"));
    importJson->setObjectName(QStringLiteral("violetButton"));
    report->setObjectName(QStringLiteral("primaryButton"));

    QHBoxLayout *row1 = new QHBoxLayout;
    row1->addWidget(exportCsv);
    row1->addWidget(importCsv);
    row1->addWidget(exportJson);
    row1->addWidget(importJson);
    row1->addStretch();
    QHBoxLayout *row2 = new QHBoxLayout;
    row2->addWidget(report);
    row2->addWidget(demo);
    row2->addStretch();
    QLabel *hint = new QLabel(
        tr("Le CSV (séparateur « ; ») s'ouvre dans Excel. À l'import, les comptes et catégories "
           "absents sont créés automatiquement."), dataBox);
    hint->setObjectName(QStringLiteral("muted"));
    hint->setWordWrap(true);
    QVBoxLayout *dataLayout = new QVBoxLayout(dataBox);
    dataLayout->addLayout(row1);
    dataLayout->addLayout(row2);
    dataLayout->addWidget(hint);

    connect(exportCsv, &QPushButton::clicked, this, [this]() { ImportExport::exportCsvDialog(m_db, this); });
    connect(importCsv, &QPushButton::clicked, this, [this]() { ImportExport::importCsvDialog(m_db, this); });
    connect(exportJson, &QPushButton::clicked, this, [this]() { ImportExport::exportJsonDialog(m_db, this); });
    connect(importJson, &QPushButton::clicked, this, [this]() { ImportExport::importJsonDialog(m_db, this); });
    connect(demo, &QPushButton::clicked, this, [this]() {
        if (DemoData::seed(m_db))
            QMessageBox::information(this, tr("Démonstration"), tr("Les données de démonstration ont été chargées."));
        else
            QMessageBox::information(this, tr("Démonstration"),
                                     tr("Des comptes existent déjà. Utilisez d'abord « Réinitialiser toutes les données »."));
    });
    connect(report, &QPushButton::clicked, this, [this]() { ReportExporter::exportPdfDialog(m_db, this); });

    QGroupBox *dangerBox = new QGroupBox(tr("Zone dangereuse"), this);
    QPushButton *reset = new QPushButton(tr("Réinitialiser toutes les données"), dangerBox);
    reset->setObjectName(QStringLiteral("dangerButton"));
    QLabel *dangerHint = new QLabel(
        tr("Efface définitivement comptes, transactions, budgets, catégories et modèles récurrents. "
           "Pensez à exporter vos données avant."), dangerBox);
    dangerHint->setObjectName(QStringLiteral("muted"));
    dangerHint->setWordWrap(true);
    QHBoxLayout *resetRow = new QHBoxLayout;
    resetRow->addWidget(reset);
    resetRow->addStretch();
    QVBoxLayout *dangerLayout = new QVBoxLayout(dangerBox);
    dangerLayout->addLayout(resetRow);
    dangerLayout->addWidget(dangerHint);
    connect(reset, &QPushButton::clicked, this, &SettingsPage::resetData);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->setContentsMargins(0, 0, 0, 0);
    main->addWidget(themeBox);
    main->addWidget(dataBox);
    main->addWidget(dangerBox);
    main->addStretch();
}

void SettingsPage::resetData()
{
    QMessageBox box(QMessageBox::Warning, tr("Réinitialiser les données"),
                    tr("Toutes les données seront effacées définitivement.\nCette action est irréversible. Continuer ?"),
                    QMessageBox::NoButton, this);
    QPushButton *confirm = box.addButton(tr("Tout effacer"), QMessageBox::DestructiveRole);
    box.addButton(tr("Annuler"), QMessageBox::RejectRole);
    box.exec();
    if (box.clickedButton() != confirm)
        return;

    if (m_db->resetAllData())
        QMessageBox::information(this, tr("Réinitialisation"),
                                 tr("Les données ont été réinitialisées : l'application est vide, prête à être testée depuis zéro."));
    else
        QMessageBox::warning(this, tr("Réinitialisation impossible"), m_db->lastError());
}
