#include <QApplication>
#include <QMainWindow>
#include <QStackedWidget>
#include <QButtonGroup>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QTableWidget>
#include <QHeaderView>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QDateEdit>
#include <QCheckBox>
#include <QProgressBar>
#include <QDialog>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QInputDialog>
#include <QDoubleValidator>
#include <QAbstractItemView>
#include <QStandardPaths>
#include <QDate>
#include <QVector>
#include <QStringList>
#include <QVariant>
#include <QLocale>
#include <QtGlobal>

struct Account {
    int id;
    QString name;
    QString type;
};

struct Category {
    int id;
    QString name;
    double monthlyLimit;
};

struct Transaction {
    int id;
    QString type;
    double amount;
    QDate date;
    int categoryId;
    int accountId;
    QString description;
};

class CashFloodWindow final : public QMainWindow {
public:
    CashFloodWindow() {
        setWindowTitle(QStringLiteral("Ca$hfl00d — Gestion financière"));
        resize(1100, 740);
        setMinimumSize(360, 520);
        setStyleSheet(QStringLiteral(
            "QMainWindow,QWidget{background:#f5f7fb;color:#172033;font-family:'Segoe UI',Arial;font-size:14px;}"
            "QWidget#sidebar{background:white;border-right:1px solid #e1e6ef;}"
            "QPushButton[navButton=true]{background:transparent;color:#31415c;text-align:left;padding:12px;border-radius:8px;}"
            "QPushButton[navButton=true]:hover{background:#eef3f8;color:#173f5f;}"
            "QPushButton[navButton=true]:checked{background:#e1eef3;color:#173f5f;}"
            "QPushButton{background:#176b87;color:white;border:0;border-radius:8px;padding:9px 12px;font-weight:600;}"
            "QPushButton:hover{background:#10546d;}"
            "QPushButton[danger=true]{background:#b83b4b;}"
            "QLineEdit,QComboBox,QDateEdit{background:white;border:1px solid #d7deea;border-radius:6px;padding:7px;}"
            "QTableWidget{background:white;border:1px solid #e1e6ef;border-radius:8px;gridline-color:#edf0f5;}"
            "QHeaderView::section{background:#edf2f7;padding:8px;border:0;font-weight:700;}"
            "QProgressBar{background:#e8edf4;border:0;border-radius:5px;text-align:center;min-height:18px;}"
            "QProgressBar::chunk{background:#20a27b;border-radius:5px;}"
        ));

        seedExamples();
        buildUi();
        refreshAll();
    }

private:
    QVector<Account> accounts;
    QVector<Category> categories;
    QVector<Transaction> transactions;
    int nextAccountId = 1;
    int nextCategoryId = 1;
    int nextTransactionId = 1;

    QStackedWidget *pages = nullptr;
    QButtonGroup *navigationGroup = nullptr;
    QTableWidget *transactionsTable = nullptr;
    QTableWidget *accountsTable = nullptr;
    QTableWidget *budgetsTable = nullptr;
    QLabel *balanceValue = nullptr;
    QLabel *incomeValue = nullptr;
    QLabel *expenseValue = nullptr;
    QLabel *budgetOverview = nullptr;
    QLineEdit *searchField = nullptr;
    QLineEdit *minimumAmount = nullptr;
    QLineEdit *maximumAmount = nullptr;
    QComboBox *categoryFilter = nullptr;
    QCheckBox *useStartDate = nullptr;
    QCheckBox *useEndDate = nullptr;
    QDateEdit *startDate = nullptr;
    QDateEdit *endDate = nullptr;

    void seedExamples() {
        const QDate today = QDate::currentDate();
        const QDate day1 = today.addDays(-qMin(1, today.day() - 1));
        const QDate day2 = today.addDays(-qMin(2, today.day() - 1));
        const QDate day3 = today.addDays(-qMin(3, today.day() - 1));
        const QDate day4 = today.addDays(-qMin(4, today.day() - 1));

        accounts.append({nextAccountId++, QStringLiteral("Portefeuille"), QStringLiteral("Espèces")});
        accounts.append({nextAccountId++, QStringLiteral("Compte principal"), QStringLiteral("Banque")});
        accounts.append({nextAccountId++, QStringLiteral("Mobile money"), QStringLiteral("Mobile money")});

        categories.append({nextCategoryId++, QStringLiteral("Alimentation"), 50000});
        categories.append({nextCategoryId++, QStringLiteral("Transport"), 25000});
        categories.append({nextCategoryId++, QStringLiteral("Logement"), 120000});
        categories.append({nextCategoryId++, QStringLiteral("Loisirs"), 30000});
        categories.append({nextCategoryId++, QStringLiteral("Salaire"), 0});
        categories.append({nextCategoryId++, QStringLiteral("Autre"), 0});

        transactions.append({nextTransactionId++, QStringLiteral("Revenu"), 350000, day1,
                             categories[4].id, accounts[1].id, QStringLiteral("Salaire du mois")});
        transactions.append({nextTransactionId++, QStringLiteral("Dépense"), 12500, day1,
                             categories[0].id, accounts[0].id, QStringLiteral("Courses au marché")});
        transactions.append({nextTransactionId++, QStringLiteral("Dépense"), 3000, day2,
                             categories[1].id, accounts[2].id, QStringLiteral("Transport en ville")});
        transactions.append({nextTransactionId++, QStringLiteral("Dépense"), 75000, day2,
                             categories[2].id, accounts[1].id, QStringLiteral("Loyer")});
        transactions.append({nextTransactionId++, QStringLiteral("Dépense"), 6500, day3,
                             categories[3].id, accounts[0].id, QStringLiteral("Sortie du week-end")});
        transactions.append({nextTransactionId++, QStringLiteral("Revenu"), 25000, day4,
                             categories[5].id, accounts[1].id, QStringLiteral("Petite mission")});
    }

    void buildUi() {
        auto *central = new QWidget;
        auto *root = new QHBoxLayout(central);
        root->setContentsMargins(0, 0, 0, 0);
        root->setSpacing(0);

        auto *sidebar = new QWidget;
        sidebar->setObjectName(QStringLiteral("sidebar"));
        sidebar->setMinimumWidth(155);
        sidebar->setMaximumWidth(205);
        auto *sideLayout = new QVBoxLayout(sidebar);
        sideLayout->setContentsMargins(12, 18, 12, 16);
        sideLayout->setSpacing(8);

        auto *brand = new QLabel(QStringLiteral("Ca$hfl00d"));
        brand->setWordWrap(true);
        brand->setStyleSheet(QStringLiteral("font-size:22px;font-weight:800;color:#173f5f;padding:8px 6px 16px 6px;"));
        sideLayout->addWidget(brand);

        navigationGroup = new QButtonGroup(this);
        navigationGroup->setExclusive(true);
        QPushButton *homeNav = createNavigationButton(QStringLiteral("⌂  Tableau de bord"));
        QPushButton *transactionsNav = createNavigationButton(QStringLiteral("↔  Transactions"));
        QPushButton *accountsNav = createNavigationButton(QStringLiteral("▣  Comptes"));
        QPushButton *budgetsNav = createNavigationButton(QStringLiteral("◷  Budgets"));
        sideLayout->addWidget(homeNav);
        sideLayout->addWidget(transactionsNav);
        sideLayout->addWidget(accountsNav);
        sideLayout->addWidget(budgetsNav);
        sideLayout->addStretch();

        auto *offline = new QLabel(QStringLiteral("Données téléchargées"));
        offline->setWordWrap(true);
        offline->setStyleSheet(QStringLiteral("color:#64748b;font-size:12px;padding:6px;"));
        sideLayout->addWidget(offline);

        auto *content = new QWidget;
        auto *contentLayout = new QVBoxLayout(content);
        contentLayout->setContentsMargins(8, 8, 8, 8);
        pages = new QStackedWidget;
        contentLayout->addWidget(pages);
        root->addWidget(sidebar);
        root->addWidget(content, 1);
        setCentralWidget(central);

        pages->addWidget(createHomePage());
        pages->addWidget(createTransactionsPage());
        pages->addWidget(createAccountsPage());
        pages->addWidget(createBudgetsPage());
        pages->setCurrentIndex(0);
        homeNav->setChecked(true);

        connect(homeNav, &QPushButton::clicked, this, [this] { pages->setCurrentIndex(0); });
        connect(transactionsNav, &QPushButton::clicked, this, [this] { pages->setCurrentIndex(1); });
        connect(accountsNav, &QPushButton::clicked, this, [this] { pages->setCurrentIndex(2); });
        connect(budgetsNav, &QPushButton::clicked, this, [this] { pages->setCurrentIndex(3); });
    }

    QPushButton *createNavigationButton(const QString &text) {
        auto *button = new QPushButton(text);
        button->setCheckable(true);
        button->setProperty("navButton", true);
        button->setMinimumHeight(42);
        navigationGroup->addButton(button);
        return button;
    }

    QWidget *newPage(QVBoxLayout *&layout) {
        auto *page = new QWidget;
        layout = new QVBoxLayout(page);
        layout->setContentsMargins(16, 14, 16, 16);
        layout->setSpacing(12);
        return page;
    }

    QTableWidget *makeTable(const QStringList &headers) {
        auto *view = new QTableWidget(0, headers.size() + 1);
        QStringList allHeaders;
        allHeaders << QStringLiteral("ID") << headers;
        view->setHorizontalHeaderLabels(allHeaders);
        view->setColumnHidden(0, true);
        view->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        view->verticalHeader()->setVisible(false);
        view->setSelectionBehavior(QAbstractItemView::SelectRows);
        view->setSelectionMode(QAbstractItemView::SingleSelection);
        view->setEditTriggers(QAbstractItemView::NoEditTriggers);
        view->setAlternatingRowColors(true);
        return view;
    }

    QPushButton *makeButton(const QString &text, bool danger = false) {
        auto *button = new QPushButton(text);
        if (danger) button->setProperty("danger", true);
        return button;
    }

    QWidget *metricCard(const QString &title, QLabel *&valueLabel) {
        auto *card = new QWidget;
        card->setStyleSheet(QStringLiteral("background:white;border-radius:10px;"));
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(14, 12, 14, 12);
        auto *heading = new QLabel(title);
        heading->setStyleSheet(QStringLiteral("color:#64748b;font-weight:600;"));
        valueLabel = new QLabel(QStringLiteral("0 F CFA"));
        valueLabel->setWordWrap(true);
        valueLabel->setStyleSheet(QStringLiteral("font-size:21px;font-weight:800;color:#173f5f;"));
        layout->addWidget(heading);
        layout->addWidget(valueLabel);
        return card;
    }

    QWidget *createHomePage() {
        QVBoxLayout *layout;
        QWidget *page = newPage(layout);
        auto *cards = new QGridLayout;
        cards->addWidget(metricCard(QStringLiteral("Solde total"), balanceValue), 0, 0);
        cards->addWidget(metricCard(QStringLiteral("Revenus du mois"), incomeValue), 0, 1);
        cards->addWidget(metricCard(QStringLiteral("Dépenses du mois"), expenseValue), 0, 2);
        layout->addLayout(cards);

        auto *panel = new QWidget;
        panel->setStyleSheet(QStringLiteral("background:white;border-radius:10px;"));
        auto *panelLayout = new QVBoxLayout(panel);
        panelLayout->addWidget(new QLabel(QStringLiteral("Budgets du mois")));
        budgetOverview = new QLabel;
        budgetOverview->setWordWrap(true);
        panelLayout->addWidget(budgetOverview);
        layout->addWidget(panel);

        auto *actionsTitle = new QLabel(QStringLiteral("Actions rapides"));
        actionsTitle->setStyleSheet(QStringLiteral("font-size:17px;font-weight:700;color:#173f5f;"));
        layout->addWidget(actionsTitle);
        auto *actions = new QGridLayout;
        auto *transactionsAction = makeButton(QStringLiteral("Transactions →"));
        auto *accountsAction = makeButton(QStringLiteral("Comptes →"));
        auto *categoriesAction = makeButton(QStringLiteral("Catégories →"));
        auto *budgetsAction = makeButton(QStringLiteral("Budgets →"));
        actions->addWidget(transactionsAction, 0, 0);
        actions->addWidget(accountsAction, 0, 1);
        actions->addWidget(categoriesAction, 1, 0);
        actions->addWidget(budgetsAction, 1, 1);
        layout->addLayout(actions);
        connect(transactionsAction, &QPushButton::clicked, this, [this] { pages->setCurrentIndex(1); });
        connect(accountsAction, &QPushButton::clicked, this, [this] { pages->setCurrentIndex(2); });
        connect(categoriesAction, &QPushButton::clicked, this, [this] { pages->setCurrentIndex(3); });
        connect(budgetsAction, &QPushButton::clicked, this, [this] { pages->setCurrentIndex(3); });
        layout->addStretch();
        return page;
    }

    QWidget *createTransactionsPage() {
        QVBoxLayout *layout;
        QWidget *page = newPage(layout);

        searchField = new QLineEdit;
        searchField->setPlaceholderText(QStringLiteral("Rechercher dans les descriptions…"));
        layout->addWidget(searchField);

        auto *filters = new QGridLayout;
        categoryFilter = new QComboBox;
        categoryFilter->addItem(QStringLiteral("Toutes les catégories"), 0);
        useStartDate = new QCheckBox(QStringLiteral("Du"));
        startDate = new QDateEdit(QDate::currentDate().addMonths(-1));
        startDate->setCalendarPopup(true);
        useEndDate = new QCheckBox(QStringLiteral("Au"));
        endDate = new QDateEdit(QDate::currentDate());
        endDate->setCalendarPopup(true);
        minimumAmount = new QLineEdit;
        minimumAmount->setPlaceholderText(QStringLiteral("Montant min"));
        maximumAmount = new QLineEdit;
        maximumAmount->setPlaceholderText(QStringLiteral("Montant max"));
        filters->addWidget(categoryFilter, 0, 0, 1, 4);
        filters->addWidget(useStartDate, 1, 0);
        filters->addWidget(startDate, 1, 1);
        filters->addWidget(useEndDate, 1, 2);
        filters->addWidget(endDate, 1, 3);
        filters->addWidget(minimumAmount, 2, 0, 1, 2);
        filters->addWidget(maximumAmount, 2, 2, 1, 2);
        layout->addLayout(filters);

        transactionsTable = makeTable({QStringLiteral("Date"), QStringLiteral("Type"),
                                       QStringLiteral("Description"), QStringLiteral("Catégorie"),
                                       QStringLiteral("Compte"), QStringLiteral("Montant")});
        layout->addWidget(transactionsTable, 1);

        auto *buttons = new QGridLayout;
        auto *add = makeButton(QStringLiteral("＋ Nouvelle opération"));
        auto *edit = makeButton(QStringLiteral("Modifier"));
        auto *remove = makeButton(QStringLiteral("Supprimer"), true);
        auto *clear = makeButton(QStringLiteral("Effacer les filtres"));
        buttons->addWidget(add, 0, 0);
        buttons->addWidget(edit, 0, 1);
        buttons->addWidget(remove, 0, 2);
        buttons->addWidget(clear, 1, 0, 1, 3);
        layout->addLayout(buttons);

        connect(add, &QPushButton::clicked, this, [this] { editTransaction(); });
        connect(edit, &QPushButton::clicked, this, [this] { editTransaction(selectedId(transactionsTable)); });
        connect(remove, &QPushButton::clicked, this, [this] { deleteTransaction(); });
        connect(clear, &QPushButton::clicked, this, [this] {
            searchField->clear();
            minimumAmount->clear();
            maximumAmount->clear();
            useStartDate->setChecked(false);
            useEndDate->setChecked(false);
            categoryFilter->setCurrentIndex(0);
        });
        connect(searchField, &QLineEdit::textChanged, this, [this] { refreshTransactions(); });
        connect(minimumAmount, &QLineEdit::textChanged, this, [this] { refreshTransactions(); });
        connect(maximumAmount, &QLineEdit::textChanged, this, [this] { refreshTransactions(); });
        connect(useStartDate, &QCheckBox::toggled, this, [this] { refreshTransactions(); });
        connect(useEndDate, &QCheckBox::toggled, this, [this] { refreshTransactions(); });
        connect(startDate, &QDateEdit::dateChanged, this, [this] { refreshTransactions(); });
        connect(endDate, &QDateEdit::dateChanged, this, [this] { refreshTransactions(); });
        connect(categoryFilter, static_cast<void (QComboBox::*)(int)>(&QComboBox::currentIndexChanged),
                this, [this] { refreshTransactions(); });
        return page;
    }

    QWidget *createAccountsPage() {
        QVBoxLayout *layout;
        QWidget *page = newPage(layout);
        layout->addWidget(new QLabel(QStringLiteral("Comptes financiers")));
        accountsTable = makeTable({QStringLiteral("Nom du compte"), QStringLiteral("Type"), QStringLiteral("Solde")});
        layout->addWidget(accountsTable, 1);

        auto *buttons = new QGridLayout;
        auto *add = makeButton(QStringLiteral("＋ Nouveau compte"));
        auto *edit = makeButton(QStringLiteral("Modifier"));
        auto *remove = makeButton(QStringLiteral("Supprimer"), true);
        auto *up = makeButton(QStringLiteral("Monter ↑"));
        auto *down = makeButton(QStringLiteral("Descendre ↓"));
        buttons->addWidget(add, 0, 0);
        buttons->addWidget(edit, 0, 1);
        buttons->addWidget(remove, 0, 2);
        buttons->addWidget(up, 1, 0);
        buttons->addWidget(down, 1, 1);
        layout->addLayout(buttons);

        connect(add, &QPushButton::clicked, this, [this] { editAccount(); });
        connect(edit, &QPushButton::clicked, this, [this] { editAccount(selectedId(accountsTable)); });
        connect(remove, &QPushButton::clicked, this, [this] { deleteAccount(); });
        connect(up, &QPushButton::clicked, this, [this] { moveAccount(-1); });
        connect(down, &QPushButton::clicked, this, [this] { moveAccount(1); });
        return page;
    }

    QWidget *createBudgetsPage() {
        QVBoxLayout *layout;
        QWidget *page = newPage(layout);
        auto *intro = new QLabel(QStringLiteral("Définis un plafond mensuel par catégorie. Les alertes s'affichent à 80 % et au dépassement."));
        intro->setWordWrap(true);
        layout->addWidget(intro);
        budgetsTable = makeTable({QStringLiteral("Catégorie"), QStringLiteral("Plafond"),
                                  QStringLiteral("Dépensé ce mois"), QStringLiteral("Progression")});
        layout->addWidget(budgetsTable, 1);

        auto *buttons = new QGridLayout;
        auto *setLimit = makeButton(QStringLiteral("Définir / modifier le plafond"));
        auto *addCategory = makeButton(QStringLiteral("＋ Catégorie"));
        auto *editCategory = makeButton(QStringLiteral("Modifier catégorie"));
        auto *deleteCategoryButton = makeButton(QStringLiteral("Supprimer catégorie"), true);
        auto *reset = makeButton(QStringLiteral("Réinitialiser les données"), true);
        buttons->addWidget(setLimit, 0, 0, 1, 2);
        buttons->addWidget(addCategory, 1, 0, 1, 2);
        buttons->addWidget(editCategory, 2, 0);
        buttons->addWidget(deleteCategoryButton, 2, 1);
        buttons->addWidget(reset, 3, 0, 1, 2);
        layout->addLayout(buttons);

        connect(setLimit, &QPushButton::clicked, this, [this] { this->editBudget(); });
        connect(addCategory, &QPushButton::clicked, this, [this] { this->addCategoryDialog(); });
        connect(editCategory, &QPushButton::clicked, this, [this] { this->editCategoryDialog(); });
        connect(deleteCategoryButton, &QPushButton::clicked, this, [this] { this->removeCategory(); });
        connect(reset, &QPushButton::clicked, this, [this] { this->resetData(); });
        return page;
    }

    int selectedId(QTableWidget *table) const {
        if (!table || table->currentRow() < 0 || !table->item(table->currentRow(), 0))
            return -1;
        return table->item(table->currentRow(), 0)->data(Qt::DisplayRole).toInt();
    }

    QString money(double amount) const {
        return QStringLiteral("%1 F CFA").arg(QLocale().toString(amount, 'f', 0));
    }

    QString accountName(int id) const {
        for (const Account &account : accounts)
            if (account.id == id) return account.name;
        return QStringLiteral("Sans compte");
    }

    QString categoryName(int id) const {
        for (const Category &category : categories)
            if (category.id == id) return category.name;
        return QStringLiteral("Sans catégorie");
    }

    double accountBalance(int id) const {
        double total = 0;
        for (const Transaction &transaction : transactions) {
            if (transaction.accountId == id)
                total += transaction.type == QStringLiteral("Revenu") ? transaction.amount : -transaction.amount;
        }
        return total;
    }

    double spentThisMonth(int categoryId) const {
        double total = 0;
        const QString month = QDate::currentDate().toString(QStringLiteral("yyyy-MM"));
        for (const Transaction &transaction : transactions) {
            if (transaction.categoryId == categoryId && transaction.type == QStringLiteral("Dépense")
                && transaction.date.toString(QStringLiteral("yyyy-MM")) == month)
                total += transaction.amount;
        }
        return total;
    }

    void refreshAll() {
        refreshCategoryFilter();
        refreshTransactions();
        refreshAccounts();
        refreshBudgets();
        refreshHome();
    }

    void refreshCategoryFilter() {
        if (!categoryFilter) return;
        const int selected = categoryFilter->currentData().toInt();
        categoryFilter->blockSignals(true);
        categoryFilter->clear();
        categoryFilter->addItem(QStringLiteral("Toutes les catégories"), 0);
        for (const Category &category : categories)
            categoryFilter->addItem(category.name, category.id);
        const int index = categoryFilter->findData(selected);
        categoryFilter->setCurrentIndex(index < 0 ? 0 : index);
        categoryFilter->blockSignals(false);
    }

    void refreshTransactions() {
        if (!transactionsTable) return;
        transactionsTable->setSortingEnabled(false);
        transactionsTable->setRowCount(0);
        const QString search = searchField->text().trimmed();
        bool minOk = false, maxOk = false;
        const double min = minimumAmount->text().trimmed().replace(',', '.').toDouble(&minOk);
        const double max = maximumAmount->text().trimmed().replace(',', '.').toDouble(&maxOk);
        const int selectedCategory = categoryFilter->currentData().toInt();

        for (const Transaction &transaction : transactions) {
            if (selectedCategory > 0 && transaction.categoryId != selectedCategory) continue;
            if (!search.isEmpty() && !transaction.description.contains(search, Qt::CaseInsensitive)
                && !categoryName(transaction.categoryId).contains(search, Qt::CaseInsensitive)
                && !accountName(transaction.accountId).contains(search, Qt::CaseInsensitive)) continue;
            if (useStartDate->isChecked() && transaction.date < startDate->date()) continue;
            if (useEndDate->isChecked() && transaction.date > endDate->date()) continue;
            if (minOk && transaction.amount < min) continue;
            if (maxOk && transaction.amount > max) continue;

            const int row = transactionsTable->rowCount();
            transactionsTable->insertRow(row);
            auto *id = new QTableWidgetItem(QString::number(transaction.id));
            transactionsTable->setItem(row, 0, id);
            transactionsTable->setItem(row, 1, new QTableWidgetItem(transaction.date.toString(Qt::ISODate)));
            transactionsTable->setItem(row, 2, new QTableWidgetItem(transaction.type));
            transactionsTable->setItem(row, 3, new QTableWidgetItem(transaction.description));
            transactionsTable->setItem(row, 4, new QTableWidgetItem(categoryName(transaction.categoryId)));
            transactionsTable->setItem(row, 5, new QTableWidgetItem(accountName(transaction.accountId)));
            auto *amount = new QTableWidgetItem(money(transaction.amount));
            amount->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            transactionsTable->setItem(row, 6, amount);
        }
        transactionsTable->setSortingEnabled(true);
        transactionsTable->sortItems(1, Qt::DescendingOrder);
    }

    void refreshAccounts() {
        if (!accountsTable) return;
        accountsTable->setRowCount(0);
        for (const Account &account : accounts) {
            const int row = accountsTable->rowCount();
            accountsTable->insertRow(row);
            accountsTable->setItem(row, 0, new QTableWidgetItem(QString::number(account.id)));
            accountsTable->setItem(row, 1, new QTableWidgetItem(account.name));
            accountsTable->setItem(row, 2, new QTableWidgetItem(account.type));
            accountsTable->setItem(row, 3, new QTableWidgetItem(money(accountBalance(account.id))));
        }
    }

    void refreshBudgets() {
        if (!budgetsTable) return;
        budgetsTable->setRowCount(0);
        for (const Category &category : categories) {
            const int row = budgetsTable->rowCount();
            budgetsTable->insertRow(row);
            const double spent = spentThisMonth(category.id);
            const int percent = category.monthlyLimit > 0
                ? qBound(0, qRound(spent * 100.0 / category.monthlyLimit), 100) : 0;
            const QString status = category.monthlyLimit <= 0 ? QStringLiteral("Pas de plafond")
                : spent >= category.monthlyLimit ? QStringLiteral("DÉPASSÉ")
                : spent >= category.monthlyLimit * 0.8 ? QStringLiteral("À surveiller")
                : QStringLiteral("Dans la limite");

            budgetsTable->setItem(row, 0, new QTableWidgetItem(QString::number(category.id)));
            budgetsTable->setItem(row, 1, new QTableWidgetItem(category.name));
            budgetsTable->setItem(row, 2, new QTableWidgetItem(category.monthlyLimit > 0 ? money(category.monthlyLimit) : QStringLiteral("—")));
            budgetsTable->setItem(row, 3, new QTableWidgetItem(money(spent) + QStringLiteral(" · ") + status));
            auto *bar = new QProgressBar;
            bar->setRange(0, 100);
            bar->setValue(percent);
            bar->setFormat(category.monthlyLimit > 0 ? QStringLiteral("%p%") : QStringLiteral("—"));
            if (spent >= category.monthlyLimit && category.monthlyLimit > 0)
                bar->setStyleSheet(QStringLiteral("QProgressBar::chunk{background:#d64550;border-radius:5px;}"));
            else if (spent >= category.monthlyLimit * 0.8 && category.monthlyLimit > 0)
                bar->setStyleSheet(QStringLiteral("QProgressBar::chunk{background:#e6a23c;border-radius:5px;}"));
            budgetsTable->setCellWidget(row, 4, bar);
        }
    }

    void refreshHome() {
        double balance = 0, income = 0, expense = 0;
        const QString month = QDate::currentDate().toString(QStringLiteral("yyyy-MM"));
        for (const Transaction &transaction : transactions) {
            balance += transaction.type == QStringLiteral("Revenu") ? transaction.amount : -transaction.amount;
            if (transaction.date.toString(QStringLiteral("yyyy-MM")) == month) {
                if (transaction.type == QStringLiteral("Revenu")) income += transaction.amount;
                else expense += transaction.amount;
            }
        }
        balanceValue->setText(money(balance));
        incomeValue->setText(money(income));
        expenseValue->setText(money(expense));

        QStringList lines;
        for (const Category &category : categories) {
            if (category.monthlyLimit <= 0) continue;
            const double spent = spentThisMonth(category.id);
            const QString alert = spent >= category.monthlyLimit ? QStringLiteral("  ⚠ DÉPASSÉ")
                : spent >= category.monthlyLimit * 0.8 ? QStringLiteral("  · proche du plafond") : QString();
            lines << QStringLiteral("• %1 : %2 / %3%4")
                         .arg(category.name, money(spent), money(category.monthlyLimit), alert);
        }
        budgetOverview->setText(lines.isEmpty() ? QStringLiteral("Aucun plafond défini.") : lines.join(QLatin1Char('\n')));
    }

    void editTransaction(int id = -1) {
        if (accounts.isEmpty() || categories.isEmpty()) {
            QMessageBox::information(this, QStringLiteral("Comptes et catégories requis"),
                                     QStringLiteral("Crée d'abord un compte et une catégorie."));
            return;
        }
        Transaction existing{};
        bool found = false;
        if (id >= 0) {
            for (const Transaction &transaction : transactions)
                if (transaction.id == id) { existing = transaction; found = true; break; }
            if (!found) return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle(id < 0 ? QStringLiteral("Nouvelle opération") : QStringLiteral("Modifier l'opération"));
        auto *form = new QFormLayout(&dialog);
        auto *type = new QComboBox;
        type->addItems({QStringLiteral("Dépense"), QStringLiteral("Revenu")});
        auto *amount = new QLineEdit;
        amount->setPlaceholderText(QStringLiteral("Ex. 12500"));
        auto *amountValidator = new QDoubleValidator(0, 1e12, 2, amount);
        amountValidator->setLocale(QLocale::c());
        amount->setValidator(amountValidator);
        auto *date = new QDateEdit(QDate::currentDate());
        date->setCalendarPopup(true);
        auto *category = new QComboBox;
        for (const Category &item : categories) category->addItem(item.name, item.id);
        auto *account = new QComboBox;
        for (const Account &item : accounts) account->addItem(item.name, item.id);
        auto *description = new QLineEdit;
        description->setPlaceholderText(QStringLiteral("Ex. Courses du marché"));

        form->addRow(QStringLiteral("Type"), type);
        form->addRow(QStringLiteral("Montant (F CFA)"), amount);
        form->addRow(QStringLiteral("Date"), date);
        form->addRow(QStringLiteral("Catégorie"), category);
        form->addRow(QStringLiteral("Compte"), account);
        form->addRow(QStringLiteral("Description"), description);

        if (found) {
            type->setCurrentText(existing.type);
            amount->setText(QString::number(existing.amount));
            date->setDate(existing.date);
            category->setCurrentIndex(category->findData(existing.categoryId));
            account->setCurrentIndex(account->findData(existing.accountId));
            description->setText(existing.description);
        }

        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, [&dialog, amount] {
            bool ok = false;
            const double value = amount->text().trimmed().replace(',', '.').toDouble(&ok);
            if (!ok || value <= 0) {
                QMessageBox::warning(&dialog, QStringLiteral("Montant incorrect"),
                                     QStringLiteral("Saisis un montant supérieur à zéro."));
                return;
            }
            dialog.accept();
        });
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() != QDialog::Accepted) return;

        bool ok = false;
        const double value = amount->text().trimmed().replace(',', '.').toDouble(&ok);
        if (!ok || value <= 0) {
            QMessageBox::warning(this, QStringLiteral("Montant incorrect"),
                                 QStringLiteral("Saisis un montant supérieur à zéro."));
            return;
        }

        Transaction updated;
        updated.id = id < 0 ? nextTransactionId++ : id;
        updated.type = type->currentText();
        updated.amount = value;
        updated.date = date->date();
        updated.categoryId = category->currentData().toInt();
        updated.accountId = account->currentData().toInt();
        updated.description = description->text().trimmed();
        if (id < 0) transactions.append(updated);
        else {
            for (Transaction &transaction : transactions)
                if (transaction.id == id) { transaction = updated; break; }
        }
        refreshAll();
    }

    void deleteTransaction() {
        const int id = selectedId(transactionsTable);
        if (id < 0) {
            QMessageBox::information(this, QStringLiteral("Sélection requise"), QStringLiteral("Sélectionne une opération à supprimer."));
            return;
        }
        if (QMessageBox::question(this, QStringLiteral("Supprimer l'opération"),
                                  QStringLiteral("Supprimer cette opération ?")) != QMessageBox::Yes) return;
        for (int i = 0; i < transactions.size(); ++i)
            if (transactions[i].id == id) { transactions.remove(i); break; }
        refreshAll();
    }

    void editAccount(int id = -1) {
        QString oldName, oldType = QStringLiteral("Banque");
        if (id >= 0) {
            bool found = false;
            for (const Account &account : accounts)
                if (account.id == id) { oldName = account.name; oldType = account.type; found = true; break; }
            if (!found) return;
        }

        QDialog dialog(this);
        dialog.setWindowTitle(id < 0 ? QStringLiteral("Nouveau compte") : QStringLiteral("Modifier le compte"));
        auto *form = new QFormLayout(&dialog);
        auto *name = new QLineEdit(oldName);
        auto *type = new QComboBox;
        type->addItems({QStringLiteral("Banque"), QStringLiteral("Espèces"), QStringLiteral("Mobile money"), QStringLiteral("Épargne"), QStringLiteral("Autre")});
        type->setCurrentText(oldType);
        form->addRow(QStringLiteral("Nom du compte"), name);
        form->addRow(QStringLiteral("Type"), type);
        auto *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
        form->addRow(buttons);
        connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
        if (dialog.exec() != QDialog::Accepted) return;
        if (name->text().trimmed().isEmpty()) {
            QMessageBox::warning(this, QStringLiteral("Nom manquant"), QStringLiteral("Saisis un nom pour le compte."));
            return;
        }
        for (const Account &account : accounts)
            if (account.name.compare(name->text().trimmed(), Qt::CaseInsensitive) == 0 && account.id != id) {
                QMessageBox::warning(this, QStringLiteral("Nom déjà utilisé"), QStringLiteral("Un compte porte déjà ce nom."));
                return;
            }
        if (id < 0) accounts.append({nextAccountId++, name->text().trimmed(), type->currentText()});
        else for (Account &account : accounts)
            if (account.id == id) { account.name = name->text().trimmed(); account.type = type->currentText(); break; }
        refreshAll();
    }

    void deleteAccount() {
        const int id = selectedId(accountsTable);
        if (id < 0) {
            QMessageBox::information(this, QStringLiteral("Sélection requise"), QStringLiteral("Sélectionne un compte à supprimer."));
            return;
        }
        if (QMessageBox::question(this, QStringLiteral("Supprimer le compte"),
                                  QStringLiteral("Les opérations liées seront conservées sans compte associé. Continuer ?")) != QMessageBox::Yes) return;
        int replacement = -1;
        for (const Account &account : accounts) if (account.id != id) { replacement = account.id; break; }
        for (Transaction &transaction : transactions) if (transaction.accountId == id) transaction.accountId = replacement;
        for (int i = 0; i < accounts.size(); ++i) if (accounts[i].id == id) { accounts.remove(i); break; }
        refreshAll();
    }

    void moveAccount(int direction) {
        const int id = selectedId(accountsTable);
        if (id < 0) return;
        int index = -1;
        for (int i = 0; i < accounts.size(); ++i) if (accounts[i].id == id) { index = i; break; }
        const int target = index + direction;
        if (index < 0 || target < 0 || target >= accounts.size()) return;
        const Account temporary = accounts[index];
        accounts[index] = accounts[target];
        accounts[target] = temporary;
        refreshAccounts();
        accountsTable->selectRow(target);
    }

    void editBudget() {
        const int id = selectedId(budgetsTable);
        if (id < 0) {
            QMessageBox::information(this, QStringLiteral("Sélection requise"), QStringLiteral("Sélectionne une catégorie pour définir son plafond."));
            return;
        }
        for (Category &category : categories) if (category.id == id) {
            bool ok = false;
            const double amount = QInputDialog::getDouble(this, QStringLiteral("Plafond mensuel"),
                QStringLiteral("Plafond pour %1 (F CFA, 0 = aucun plafond) :").arg(category.name),
                category.monthlyLimit, 0, 1e12, 0, &ok);
            if (ok) category.monthlyLimit = amount;
            break;
        }
        refreshAll();
    }

    void addCategoryDialog() {
        bool ok = false;
        const QString name = QInputDialog::getText(this, QStringLiteral("Nouvelle catégorie"),
            QStringLiteral("Nom de la catégorie :"), QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || name.isEmpty()) return;
        for (const Category &category : categories)
            if (category.name.compare(name, Qt::CaseInsensitive) == 0) {
                QMessageBox::warning(this, QStringLiteral("Catégorie existante"), QStringLiteral("Cette catégorie existe déjà."));
                return;
            }
        categories.append({nextCategoryId++, name, 0});
        refreshAll();
    }

    void editCategoryDialog() {
        const int id = selectedId(budgetsTable);
        if (id < 0) {
            QMessageBox::information(this, QStringLiteral("Sélection requise"),
                                     QStringLiteral("Sélectionne une catégorie à modifier."));
            return;
        }
        for (Category &category : categories) {
            if (category.id != id) continue;
            bool ok = false;
            const QString name = QInputDialog::getText(this, QStringLiteral("Modifier la catégorie"),
                QStringLiteral("Nom de la catégorie :"), QLineEdit::Normal, category.name, &ok).trimmed();
            if (!ok || name.isEmpty()) return;
            for (const Category &other : categories) {
                if (other.id != id && other.name.compare(name, Qt::CaseInsensitive) == 0) {
                    QMessageBox::warning(this, QStringLiteral("Catégorie existante"),
                                         QStringLiteral("Cette catégorie existe déjà."));
                    return;
                }
            }
            category.name = name;
            break;
        }
        refreshAll();
    }

    void removeCategory() {
        const int id = selectedId(budgetsTable);
        if (id < 0) {
            QMessageBox::information(this, QStringLiteral("Sélection requise"), QStringLiteral("Sélectionne une catégorie à supprimer."));
            return;
        }
        if (QMessageBox::question(this, QStringLiteral("Supprimer la catégorie"),
                                  QStringLiteral("Les opérations liées seront conservées sans catégorie. Continuer ?")) != QMessageBox::Yes) return;
        int replacement = -1;
        for (const Category &category : categories) if (category.id != id) { replacement = category.id; break; }
        for (Transaction &transaction : transactions) if (transaction.categoryId == id) transaction.categoryId = replacement;
        for (int i = 0; i < categories.size(); ++i) if (categories[i].id == id) { categories.remove(i); break; }
        refreshAll();
    }

    void resetData() {
        if (QMessageBox::warning(this, QStringLiteral("Réinitialiser"),
            QStringLiteral("Toutes les opérations, catégories et comptes seront supprimés."),
            QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel) != QMessageBox::Yes) return;
        accounts.clear();
        categories.clear();
        transactions.clear();
        nextAccountId = nextCategoryId = nextTransactionId = 1;
        refreshAll();
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Ca$hfl00d"));
    CashFloodWindow window;
    window.show();
    return app.exec();
}
