#include "transactiondialog.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>
#include <QVariant>

#include "formatutils.h"

TransactionDialog::TransactionDialog(DatabaseManager *db, QWidget *parent)
    : QDialog(parent)
    , m_db(db)
{
    setWindowTitle(tr("Nouvelle transaction"));
    setModal(true);

    // --- Compte : la liste vient de la base ---
    m_accountCombo = new QComboBox(this);
    const QList<Account> accounts = m_db->accounts();
    for (const Account &account : accounts)
        m_accountCombo->addItem(account.name, QVariant::fromValue(account.id));

    // --- Type : on range le type dans la donnée cachée de chaque ligne ---
    m_typeCombo = new QComboBox(this);
    m_typeCombo->addItem(tr("Dépense"), static_cast<int>(TransactionType::Expense));
    m_typeCombo->addItem(tr("Revenu"), static_cast<int>(TransactionType::Income));

    // --- Montant : uniquement des chiffres (le FCFA n'a pas de centimes) ---
    m_amountEdit = new QLineEdit(this);
    m_amountEdit->setPlaceholderText(tr("Ex. : 5000"));
    m_amountEdit->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{1,13}")), m_amountEdit));

    // --- Date : calendrier déroulant, aujourd'hui par défaut ---
    m_dateEdit = new QDateEdit(QDate::currentDate(), this);
    m_dateEdit->setCalendarPopup(true);
    m_dateEdit->setDisplayFormat(QStringLiteral("dd/MM/yyyy"));

    // --- Catégorie : facultative, avec une pastille de couleur ---
    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItem(tr("(Sans catégorie)"), QVariant::fromValue(kNoId));
    const QList<Category> categories = m_db->categories();
    for (const Category &category : categories)
        m_categoryCombo->addItem(colorIcon(category.color), category.name, QVariant::fromValue(category.id));

    // --- Description ---
    m_descriptionEdit = new QLineEdit(this);
    m_descriptionEdit->setMaxLength(200);
    m_descriptionEdit->setPlaceholderText(tr("Ex. : Courses au marché"));

    // --- Mise en page : un formulaire (libellé à gauche, champ à droite) ---
    QFormLayout *form = new QFormLayout;
    form->addRow(tr("Compte :"), m_accountCombo);
    form->addRow(tr("Type :"), m_typeCombo);
    form->addRow(tr("Montant (FCFA) :"), m_amountEdit);
    form->addRow(tr("Date :"), m_dateEdit);
    form->addRow(tr("Catégorie :"), m_categoryCombo);
    form->addRow(tr("Description :"), m_descriptionEdit);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Enregistrer"));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("Annuler"));
    connect(buttons, &QDialogButtonBox::accepted, this, &TransactionDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(form);
    layout->addWidget(buttons);

    setMinimumWidth(420);
    m_amountEdit->setFocus();
}

void TransactionDialog::setTransaction(const Transaction &transaction)
{
    m_editMode = true;
    m_editedId = transaction.id;
    setWindowTitle(tr("Modifier la transaction"));

    int index = m_accountCombo->findData(QVariant::fromValue(transaction.accountId));
    if (index >= 0)
        m_accountCombo->setCurrentIndex(index);

    index = m_typeCombo->findData(static_cast<int>(transaction.type));
    if (index >= 0)
        m_typeCombo->setCurrentIndex(index);

    m_amountEdit->setText(QString::number(transaction.amountFcfa));
    m_dateEdit->setDate(transaction.date);

    index = m_categoryCombo->findData(QVariant::fromValue(transaction.categoryId));
    m_categoryCombo->setCurrentIndex(index >= 0 ? index : 0);   // 0 = "(Sans catégorie)"

    m_descriptionEdit->setText(transaction.description);
}

void TransactionDialog::showProblem(const QString &message)
{
    QMessageBox::warning(this, tr("Champ à corriger"), message);
}

bool TransactionDialog::readForm(Transaction &result)
{
    // Cas limite : aucun compte (la colonne account_id est obligatoire).
    if (m_accountCombo->currentIndex() < 0) {
        showProblem(tr("Aucun compte n'existe : créez d'abord un compte."));
        return false;
    }

    // Le validateur n'autorise que des chiffres ; il reste à vérifier "non vide" et "> 0".
    bool amountOk = false;
    const qint64 amount = m_amountEdit->text().trimmed().toLongLong(&amountOk);
    if (!amountOk || amount <= 0) {
        showProblem(tr("Le montant doit être un nombre entier supérieur à 0."));
        m_amountEdit->setFocus();
        return false;
    }

    const QString description = m_descriptionEdit->text().trimmed();
    if (description.isEmpty()) {
        showProblem(tr("Veuillez saisir une description."));
        m_descriptionEdit->setFocus();
        return false;
    }

    result.id = m_editMode ? m_editedId : -1;
    result.accountId = m_accountCombo->currentData().toLongLong();
    result.categoryId = m_categoryCombo->currentData().toLongLong();
    result.type = static_cast<TransactionType>(m_typeCombo->currentData().toInt());
    result.amountFcfa = amount;
    result.date = m_dateEdit->date();
    result.description = description;
    return true;
}

void TransactionDialog::accept()
{
    Transaction transaction;
    if (!readForm(transaction))
        return;   // on reste dans la fenêtre pour laisser corriger

    bool saved = false;
    if (m_editMode)
        saved = m_db->updateTransaction(transaction);
    else
        saved = (m_db->addTransaction(transaction) >= 0);

    if (!saved) {
        // lastError() contient un message déjà lisible, prévu pour l'utilisateur.
        QMessageBox::warning(this, tr("Enregistrement impossible"), m_db->lastError());
        return;
    }

    QDialog::accept();   // tout est bon : on ferme la fenêtre
}
