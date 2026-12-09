#include "recurringdialog.h"

#include "databasemanager.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QSpinBox>
#include <QVBoxLayout>

RecurringDialog::RecurringDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent), m_db(db)
{
    setWindowTitle(tr("Nouveau modèle récurrent"));
    setMinimumWidth(420);

    m_accountCombo = new QComboBox(this);
    const QList<Account> accounts = m_db->accounts();
    for (const Account &a : accounts)
        m_accountCombo->addItem(a.name, QVariant::fromValue(a.id));

    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem(tr("Dépense"), 0);
    m_typeCombo->addItem(tr("Revenu"), 1);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItem(tr("(sans catégorie)"), QVariant::fromValue(kNoId));
    const QList<Category> categories = m_db->categories();
    for (const Category &c : categories)
        m_categoryCombo->addItem(c.name, QVariant::fromValue(c.id));

    m_amountEdit = new QLineEdit(this);
    m_amountEdit->setPlaceholderText(tr("Ex. : 75000"));
    m_amountEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{1,13}")), m_amountEdit));

    m_daySpin = new QSpinBox(this);
    m_daySpin->setRange(1, 31);
    m_daySpin->setValue(1);

    m_descriptionEdit = new QLineEdit(this);
    m_descriptionEdit->setPlaceholderText(tr("Ex. : Loyer, Salaire, Abonnement internet…"));

    QFormLayout *form = new QFormLayout;
    form->addRow(tr("Compte :"), m_accountCombo);
    form->addRow(tr("Type :"), m_typeCombo);
    form->addRow(tr("Catégorie :"), m_categoryCombo);
    form->addRow(tr("Montant (FCFA) :"), m_amountEdit);
    form->addRow(tr("Jour du mois :"), m_daySpin);
    form->addRow(tr("Description :"), m_descriptionEdit);

    QDialogButtonBox *buttons = new QDialogButtonBox(this);
    QPushButton *saveButton = buttons->addButton(tr("Enregistrer"), QDialogButtonBox::AcceptRole);
    saveButton->setObjectName(QStringLiteral("primaryButton"));
    buttons->addButton(tr("Annuler"), QDialogButtonBox::RejectRole);
    connect(buttons, &QDialogButtonBox::accepted, this, &RecurringDialog::save);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *main = new QVBoxLayout(this);
    main->addLayout(form);
    main->addWidget(buttons);
}

void RecurringDialog::save()
{
    if (m_accountCombo->count() == 0) {
        QMessageBox::warning(this, tr("Compte manquant"), tr("Créez d'abord un compte."));
        return;
    }
    RecurringTransaction r;
    r.accountId = m_accountCombo->currentData().toLongLong();
    r.categoryId = m_categoryCombo->currentData().toLongLong();
    r.type = m_typeCombo->currentData().toInt() == 1 ? TransactionType::Income : TransactionType::Expense;
    r.amountFcfa = m_amountEdit->text().toLongLong();
    r.dayOfMonth = m_daySpin->value();
    r.description = m_descriptionEdit->text().trimmed();

    if (m_db->addRecurring(r) < 0) {
        QMessageBox::warning(this, tr("Enregistrement impossible"), m_db->lastError());
        return;
    }
    accept();
}
