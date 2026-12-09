// =====================================================================
//  databasemanager.h : accès à la base de données de Ca$hfl00d
// =====================================================================
//  Cette classe est le SEUL endroit du projet qui contient du SQL.
//  Les autres membres de l'équipe l'utilisent ainsi :
//
//      DatabaseManager db;
//      db.open();                                   // ouvre / crée la base
//      qint64 id = db.addAccount("Mobile money", 0);
//      if (id < 0) qDebug() << db.lastError();      // message prêt à afficher
//
//  RÈGLES D'UTILISATION
//  - Tous les montants sont en FCFA, en nombres ENTIERS (qint64).
//    Jamais de double, jamais de centimes.
//  - Les fonctions "add..." renvoient l'identifiant créé, ou -1 si échec.
//  - Les autres fonctions d'écriture renvoient true si tout s'est bien
//    passé, false sinon.
//  - Les fonctions de lecture renvoient une liste vide en cas d'erreur.
//  - En cas d'échec, lastError() contient un message lisible en français,
//    que l'interface peut afficher directement à l'utilisateur
//    (par exemple dans un QMessageBox).
//  - Après CHAQUE modification réussie, le signal dataChanged() est émis :
//    les écrans n'ont qu'à s'y connecter pour se rafraîchir.
//  - Un seul DatabaseManager doit exister dans l'application. Créez-le
//    dans main() et passez-le (par pointeur ou par référence) aux fenêtres.
// =====================================================================

#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QDate>
#include <QList>
#include <QObject>
#include <QString>

// Déclarations anticipées : évite d'inclure les en-têtes SQL de Qt ici,
// ce qui garde les autres fichiers du projet plus légers.
class QSqlDatabase;
class QSqlQuery;


// ---------------------------------------------------------------------
//  Types de données échangés avec le reste de l'application
// ---------------------------------------------------------------------

// Valeur "pas d'identifiant" : veut dire "sans catégorie" dans une
// transaction, et "pas de filtre" dans un TransactionFilter.
// (Les vrais identifiants de la base commencent à 1.)
const qint64 kNoId = -1;

// Sens d'une transaction : entrée ou sortie d'argent.
enum class TransactionType { Income, Expense };

// Un compte financier (Mobile money, Épargne, Portefeuille...).
struct Account
{
    qint64  id = -1;
    QString name;
    qint64  initialBalanceFcfa = 0;   // solde au moment de la création
    int     position = 0;             // ordre d'affichage (glisser-déposer)
    qint64  balanceFcfa = 0;          // solde actuel : CALCULÉ, lecture seule
};

// Une catégorie de transactions.
struct Category
{
    qint64  id = -1;
    QString name;
    QString color = QStringLiteral("#888888");   // format '#RRGGBB'
};

// Une transaction (revenu ou dépense).
struct Transaction
{
    qint64                id = -1;
    qint64                accountId = -1;
    qint64                categoryId = kNoId;           // kNoId = "sans catégorie"
    TransactionType       type = TransactionType::Expense;
    qint64                amountFcfa = 0;               // toujours POSITIF
    QDate                 date;
    QString               description;
};

// Critères de recherche. Un critère laissé à sa valeur par défaut est ignoré.
struct TransactionFilter
{
    qint64          accountId = kNoId;          // kNoId = tous les comptes
    qint64          categoryId = kNoId;         // kNoId = toutes les catégories
    bool            filterByType = false;       // true : ne garder que le type ci-dessous
    TransactionType type = TransactionType::Expense;
    QDate           dateFrom;                   // date nulle = pas de borne
    QDate           dateTo;                     // bornes incluses
    QString         text;                       // cherché dans la description
    qint64          minAmountFcfa = -1;         // -1 = pas de minimum
    qint64          maxAmountFcfa = -1;         // -1 = pas de maximum
};

// Un modèle de transaction récurrente (loyer, salaire, abonnement...).
struct RecurringTransaction
{
    qint64          id = -1;
    qint64          accountId = -1;
    qint64          categoryId = kNoId;
    TransactionType type = TransactionType::Expense;
    qint64          amountFcfa = 0;          // toujours POSITIF
    int             dayOfMonth = 1;          // 1 à 31 (ramené au dernier jour du mois si besoin)
    QString         description;
    QString         lastAppliedMonth;        // 'AAAA-MM' ou vide : lecture seule
};

// Un budget : un plafond mensuel pour UNE ou PLUSIEURS catégories.
struct Budget
{
    qint64          id = -1;
    QString         name;
    qint64          limitFcfa = 0;
    QList<qint64>   categoryIds;     // au moins une catégorie
    qint64          spentFcfa = 0;   // dépensé CE MOIS-CI : calculé, lecture seule
};


// ---------------------------------------------------------------------
//  Classe DatabaseManager
// ---------------------------------------------------------------------
class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager() override;

    // ----- Connexion -------------------------------------------------

    // Chemin par défaut du fichier de base de données (dossier de données
    // de l'application). Pensez à appeler QCoreApplication::setApplicationName()
    // dans main() pour que ce dossier ait un nom propre.
    static QString defaultDatabasePath();

    // Ouvre la base (la crée si elle n'existe pas) et prépare les tables.
    // Passer ":memory:" donne une base temporaire, utile pour les tests.
    bool open(const QString &path = defaultDatabasePath());
    void close();
    bool isOpen() const;

    // Dernier message d'erreur (vide si la dernière opération a réussi).
    QString lastError() const;

    // ----- Comptes ---------------------------------------------------
    QList<Account> accounts();                           // triés par position
    qint64 addAccount(const QString &name, qint64 initialBalanceFcfa = 0);
    bool   updateAccount(qint64 id, const QString &name, qint64 initialBalanceFcfa);

    // Nombre de transactions d'un compte (-1 si erreur). Utile pour
    // demander confirmation avant une suppression.
    qint64 countTransactionsOfAccount(qint64 accountId);

    // Supprime un compte. S'il contient des transactions, la suppression
    // est REFUSÉE sauf si alsoDeleteTransactions vaut true.
    bool   deleteAccount(qint64 accountId, bool alsoDeleteTransactions = false);

    // Réorganisation (glisser-déposer) : on passe la liste COMPLÈTE des
    // identifiants de comptes dans le nouvel ordre d'affichage.
    bool   reorderAccounts(const QList<qint64> &orderedIds);

    // ----- Catégories ------------------------------------------------
    QList<Category> categories();                        // triées par nom
    qint64 addCategory(const QString &name, const QString &color = QStringLiteral("#888888"));
    bool   updateCategory(qint64 id, const QString &name, const QString &color);

    // Supprime une catégorie. Ses transactions sont conservées (elles
    // deviennent "sans catégorie") et elle est retirée de ses budgets.
    // Refuse la suppression si un budget ne contient que cette catégorie.
    bool   deleteCategory(qint64 id);

    // ----- Transactions ----------------------------------------------
    QList<Transaction> transactions(const TransactionFilter &filter = TransactionFilter());   // plus récentes d'abord
    qint64 addTransaction(const Transaction &transaction);       // l'id de l'objet est ignoré
    bool   updateTransaction(const Transaction &transaction);    // utilise transaction.id
    bool   deleteTransaction(qint64 id);

    // ----- Transactions récurrentes ----------------------------------
    QList<RecurringTransaction> recurringTransactions();
    qint64 addRecurring(const RecurringTransaction &recurring);   // l'id de l'objet est ignoré
    bool   deleteRecurring(qint64 id);

    // Crée, pour le mois de "today", les transactions des modèles qui n'ont
    // pas encore été appliqués ce mois-ci. Si onlyDue vaut true, seuls les
    // modèles dont le jour est déjà arrivé sont appliqués.
    // Renvoie le nombre de transactions créées, ou -1 en cas d'erreur.
    int    applyRecurring(const QDate &today, bool onlyDue);

    // ----- Budgets ---------------------------------------------------
    QList<Budget> budgets();                             // triés par nom
    qint64 addBudget(const QString &name, qint64 limitFcfa, const QList<qint64> &categoryIds);
    bool   updateBudget(const Budget &budget);           // utilise budget.id
    bool   deleteBudget(qint64 id);

    // ----- Réinitialisation ------------------------------------------

    // Efface TOUTES les données (comptes, transactions, budgets, catégories)
    // et remet la base dans son état initial (catégories par défaut).
    // IRRÉVERSIBLE : l'interface doit demander une confirmation avant.
    bool resetAllData();

signals:
    // Émis après chaque modification réussie des données.
    void dataChanged();

private:
    // ----- Outils internes -------------------------------------------
    QSqlDatabase db() const;
    bool prepareOperation();                    // efface l'erreur + vérifie que la base est ouverte
    bool fail(const QString &message);          // mémorise l'erreur, renvoie false
    bool failQuery(const QSqlQuery &query);     // idem, depuis une requête SQL échouée
    bool failTransaction();                     // échec du démarrage d'une transaction
    bool failCommit();                          // échec de l'enregistrement final
    void notifyChanged();                       // émet dataChanged()

    bool enableForeignKeys();
    bool loadSchemaScript(QString &script);
    bool runScript(const QString &script);      // exécute les instructions SQL une par une
    bool initializeSchema();

    // Exécute une requête d'écriture et vérifie qu'elle a touché une ligne.
    bool execExpectingOneRow(QSqlQuery &query, const QString &notFoundMessage);

    qint64 countTransactions(qint64 accountId);
    bool validateTransaction(const Transaction &transaction);
    bool validateBudgetFields(const QString &name, qint64 limitFcfa, const QList<qint64> &categoryIds);
    bool insertBudgetLinks(qint64 budgetId, const QList<qint64> &categoryIds);

    QString m_connectionName;   // nom unique de la connexion Qt
    QString m_lastError;
};

#endif // DATABASEMANAGER_H
