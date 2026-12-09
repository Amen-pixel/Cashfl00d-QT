-- =====================================================================
--  Ca$hfl00d : schéma de la base de données (SQLite)
-- =====================================================================
--  Tables : accounts, categories, transactions, budgets, budget_categories
--  Vues   : v_account_balances, v_budget_progress
--
--  RÈGLES DE CONCEPTION (à lire avant de modifier quoi que ce soit)
--  1. Tous les montants sont en FRANCS CFA (FCFA, code XOF), et UNIQUEMENT
--     dans cette devise : il n'y a donc aucune colonne "devise".
--     Les montants sont stockés en nombres ENTIERS (INTEGER), jamais en
--     REAL. Le franc CFA n'a pas de centimes en usage courant, donc
--     5 000 FCFA  ->  5000, sans aucune conversion à faire.
--     Pourquoi des entiers : les nombres à virgule donnent des erreurs
--     d'arrondi (0.1 + 0.2 != 0.3). Les entiers sont exacts.
--     Côté C++, utiliser qint64 (et non double) pour manipuler les
--     montants, et n'accepter que des montants entiers dans les champs
--     de saisie (ex. QSpinBox / QIntValidator, pas de virgule).
--  2. Le montant d'une transaction est toujours POSITIF.
--     Le sens (entrée ou sortie d'argent) est donné par la colonne "type".
--  3. Le solde d'un compte n'est PAS stocké : il est calculé par la vue
--     v_account_balances. Ainsi il ne peut jamais être désynchronisé.
--  4. Les dates sont stockées en texte au format ISO 'AAAA-MM-JJ'.
--     C'est le format que SQLite sait comparer et trier correctement.
--  5. Les contraintes (CHECK, NOT NULL, UNIQUE, FOREIGN KEY) rejettent
--     les données invalides dès l'insertion : moins de bugs côté C++.
-- =====================================================================


-- ---------------------------------------------------------------------
--  ATTENTION : SQLite désactive les clés étrangères par défaut.
--  Cette ligne doit être exécutée à CHAQUE ouverture de connexion
--  (donc dans DatabaseManager, pas seulement une fois à la création).
-- ---------------------------------------------------------------------
PRAGMA foreign_keys = ON;


-- =====================================================================
--  TABLE accounts : les comptes (ex. : Espèces, Banque, Mobile Money)
-- =====================================================================
CREATE TABLE IF NOT EXISTS accounts (
    id                    INTEGER PRIMARY KEY AUTOINCREMENT,

    -- Nom du compte. Unique pour éviter deux comptes identiques.
    -- La vérification "pas seulement des espaces" se fait côté C++.
    name                  TEXT    NOT NULL UNIQUE
                                  CHECK (length(trim(name)) > 0),

    -- Solde au moment de la création du compte (en FCFA).
    -- Peut être négatif (ex. : un compte à découvert).
    initial_balance_fcfa INTEGER NOT NULL DEFAULT 0,

    -- Ordre d'affichage dans la liste (pour le glisser-déposer).
    -- Volontairement SANS contrainte UNIQUE : lors d'un échange de deux
    -- positions, il y aurait un doublon temporaire qui ferait échouer
    -- la requête.
    position              INTEGER NOT NULL DEFAULT 0,

    created_at            TEXT    NOT NULL DEFAULT (datetime('now'))
);


-- =====================================================================
--  TABLE categories : catégories de transactions (ex. : Nourriture)
-- =====================================================================
CREATE TABLE IF NOT EXISTS categories (
    id         INTEGER PRIMARY KEY AUTOINCREMENT,

    name       TEXT    NOT NULL UNIQUE
                       CHECK (length(trim(name)) > 0),

    -- Couleur d'affichage, format '#RRGGBB' (ex. '#FF8800').
    -- Utile pour les graphiques. Valeur par défaut : gris.
    color      TEXT    NOT NULL DEFAULT '#888888'
                       CHECK (color GLOB '#[0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f]'),

    created_at TEXT    NOT NULL DEFAULT (datetime('now'))
);


-- =====================================================================
--  TABLE transactions : chaque entrée ou sortie d'argent
-- =====================================================================
CREATE TABLE IF NOT EXISTS transactions (
    id               INTEGER PRIMARY KEY AUTOINCREMENT,

    -- Compte concerné.
    -- ON DELETE RESTRICT : on ne peut PAS supprimer un compte qui
    -- contient encore des transactions. C'est le choix le plus sûr
    -- (aucune perte de données par accident). L'interface devra donc
    -- demander confirmation puis supprimer les transactions d'abord.
    -- Alternative : remplacer par ON DELETE CASCADE pour que la
    -- suppression du compte supprime aussi ses transactions.
    account_id       INTEGER NOT NULL
                             REFERENCES accounts(id)
                             ON DELETE RESTRICT,

    -- Catégorie (facultative).
    -- ON DELETE SET NULL : si on supprime une catégorie, ses
    -- transactions restent, mais deviennent "sans catégorie".
    category_id      INTEGER REFERENCES categories(id)
                             ON DELETE SET NULL,

    -- Sens de la transaction : 'income' = entrée, 'expense' = sortie.
    type             TEXT    NOT NULL
                             CHECK (type IN ('income', 'expense')),

    -- Montant en FCFA (entier), toujours strictement positif.
    amount_fcfa     INTEGER NOT NULL
                             CHECK (amount_fcfa > 0),

    -- Date au format 'AAAA-MM-JJ'.
    -- date(x) renvoie NULL si x n'est pas une vraie date (ex. le 30
    -- février) ou n'est pas au bon format. "IS" (et non "=") est
    -- indispensable : "NULL = NULL" ne vaut pas vrai en SQL, et la
    -- contrainte laisserait alors passer une date invalide.
    transaction_date TEXT    NOT NULL
                             CHECK (date(transaction_date) IS transaction_date),

    -- Description libre (peut être vide, jamais NULL).
    description      TEXT    NOT NULL DEFAULT '',

    created_at       TEXT    NOT NULL DEFAULT (datetime('now'))
);

-- Index : accélèrent les recherches et les filtres de l'interface
-- (par compte, par catégorie, par date). Sans eux, SQLite relit toute
-- la table à chaque requête.
CREATE INDEX IF NOT EXISTS idx_transactions_account  ON transactions(account_id);
CREATE INDEX IF NOT EXISTS idx_transactions_category ON transactions(category_id);
CREATE INDEX IF NOT EXISTS idx_transactions_date     ON transactions(transaction_date);


-- =====================================================================
--  TABLE budgets : une limite de dépenses mensuelle
--  Selon l'énoncé, un budget peut s'appliquer à UNE ou PLUSIEURS
--  catégories. Les catégories concernées sont listées dans la table
--  budget_categories (ci-dessous).
--  Un plafond "par catégorie" = un budget qui ne contient qu'une
--  seule catégorie.
-- =====================================================================
CREATE TABLE IF NOT EXISTS budgets (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,

    -- Nom du budget (ex. : "Vie courante", "Sorties").
    name        TEXT    NOT NULL UNIQUE
                        CHECK (length(trim(name)) > 0),

    -- Plafond mensuel en FCFA (entier), strictement positif.
    limit_fcfa  INTEGER NOT NULL
                        CHECK (limit_fcfa > 0),

    created_at  TEXT    NOT NULL DEFAULT (datetime('now'))
);


-- =====================================================================
--  TABLE budget_categories : lien entre budgets et catégories
--  Une ligne = "cette catégorie fait partie de ce budget".
--  (table d'association pour une relation plusieurs-à-plusieurs)
-- =====================================================================
CREATE TABLE IF NOT EXISTS budget_categories (
    -- ON DELETE CASCADE des deux côtés : si le budget ou la catégorie
    -- est supprimé, le lien disparaît avec lui (sinon il pointerait
    -- vers rien).
    budget_id   INTEGER NOT NULL
                        REFERENCES budgets(id)    ON DELETE CASCADE,
    category_id INTEGER NOT NULL
                        REFERENCES categories(id) ON DELETE CASCADE,

    -- Clé primaire sur le couple : impossible d'ajouter deux fois la
    -- même catégorie au même budget.
    PRIMARY KEY (budget_id, category_id)
);

-- Index sur category_id : le PRIMARY KEY ne sert que pour les
-- recherches par budget_id. Celui-ci accélère "quels budgets
-- contiennent cette catégorie ?".
CREATE INDEX IF NOT EXISTS idx_budget_categories_category
    ON budget_categories(category_id);


-- =====================================================================
--  VUE v_account_balances : solde actuel de chaque compte
--  Solde = solde initial + total des entrées - total des sorties
--  Le LEFT JOIN garde aussi les comptes sans aucune transaction, et
--  COALESCE remplace le NULL (aucune transaction) par 0.
-- =====================================================================
CREATE VIEW IF NOT EXISTS v_account_balances AS
SELECT
    a.id,
    a.name,
    a.position,
    a.initial_balance_fcfa
      + COALESCE(SUM(CASE t.type
                         WHEN 'income'  THEN  t.amount_fcfa
                         WHEN 'expense' THEN -t.amount_fcfa
                     END), 0) AS balance_fcfa
FROM accounts a
LEFT JOIN transactions t ON t.account_id = a.id
GROUP BY a.id;


-- =====================================================================
--  VUE v_budget_progress : dépenses du MOIS EN COURS par budget
--  Sert aux barres de progression et aux alertes de dépassement.
--  spent_fcfa > limit_fcfa  =>  budget dépassé.
--  Seules les dépenses ('expense') des catégories du budget comptent.
--  La somme est faite dans une sous-requête pour ne pas compter deux
--  fois une transaction quand un budget contient plusieurs catégories.
-- =====================================================================
CREATE VIEW IF NOT EXISTS v_budget_progress AS
SELECT
    b.id         AS budget_id,
    b.name       AS budget_name,
    b.limit_fcfa,
    COALESCE((
        SELECT SUM(t.amount_fcfa)
        FROM transactions t
        WHERE t.type = 'expense'
          -- strftime('%Y-%m', ...) extrait 'AAAA-MM' : on compare le mois.
          -- 'localtime' : le "mois en cours" suit l'heure de l'ordinateur
          -- (Bénin : UTC+1). Sans cela, SQLite utilise l'heure UTC et le
          -- dernier soir du mois (23h-minuit) compterait déjà le mois
          -- suivant.
          AND strftime('%Y-%m', t.transaction_date) = strftime('%Y-%m', 'now', 'localtime')
          AND t.category_id IN (SELECT bc.category_id
                                FROM budget_categories bc
                                WHERE bc.budget_id = b.id)
    ), 0)        AS spent_fcfa
FROM budgets b;


-- =====================================================================
--  TABLE recurring_transactions : modèles de transactions récurrentes
--  (loyer, salaire, abonnement...). Une fois par mois, l'application
--  crée la vraie transaction à partir du modèle. last_applied_month
--  ('AAAA-MM') empêche de la créer deux fois pour le même mois.
-- =====================================================================
CREATE TABLE IF NOT EXISTS recurring_transactions (
    id                 INTEGER PRIMARY KEY AUTOINCREMENT,
    account_id         INTEGER NOT NULL
                               REFERENCES accounts(id)
                               ON DELETE CASCADE,
    category_id        INTEGER REFERENCES categories(id)
                               ON DELETE SET NULL,
    type               TEXT    NOT NULL
                               CHECK (type IN ('income', 'expense')),
    amount_fcfa        INTEGER NOT NULL
                               CHECK (amount_fcfa > 0),
    day_of_month       INTEGER NOT NULL
                               CHECK (day_of_month BETWEEN 1 AND 31),
    description        TEXT    NOT NULL DEFAULT '',
    last_applied_month TEXT    NOT NULL DEFAULT ''
);


-- =====================================================================
--  DONNÉES PAR DÉFAUT : quelques catégories de départ
--  INSERT OR IGNORE : si la catégorie existe déjà (nom UNIQUE), la
--  ligne est ignorée au lieu de provoquer une erreur. Le script peut
--  donc être relancé sans risque.
-- =====================================================================
INSERT OR IGNORE INTO categories (name, color) VALUES
    ('Alimentation', '#00E676'),
    ('Transport',    '#00B4FF'),
    ('Logement',     '#C23BFF'),
    ('Loisirs',      '#FF9500'),
    ('Santé',        '#FF2D6B'),
    ('Salaire',      '#FFD60A'),
    ('Autre',        '#8890B5');
