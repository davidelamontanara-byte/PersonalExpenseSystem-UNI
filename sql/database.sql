-- Attiva il controllo delle chiavi esterne in SQLite
PRAGMA foreign_keys = ON;

-- 1. Tabella categorie
CREATE TABLE IF NOT EXISTS categorie (
    id   INTEGER PRIMARY KEY AUTOINCREMENT,
    nome TEXT    NOT NULL UNIQUE CHECK (length(trim(nome)) > 0)
);

-- 2. Tabella spese
CREATE TABLE IF NOT EXISTS spese (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    data         TEXT    NOT NULL,
    importo      REAL    NOT NULL CHECK (importo > 0),
    categoria_id INTEGER NOT NULL,
    descrizione  TEXT,
    FOREIGN KEY (categoria_id) REFERENCES categorie(id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT
);

-- 3. Tabella budget
CREATE TABLE IF NOT EXISTS budget (
    id             INTEGER PRIMARY KEY AUTOINCREMENT,
    mese           TEXT    NOT NULL CHECK (length(mese) = 7),
    categoria_id   INTEGER NOT NULL,
    importo_limite REAL    NOT NULL CHECK (importo_limite > 0),
    UNIQUE (mese, categoria_id),
    FOREIGN KEY (categoria_id) REFERENCES categorie(id)
        ON UPDATE CASCADE
        ON DELETE RESTRICT
);

-- Dati di esempio: categorie
INSERT OR IGNORE INTO categorie (nome) VALUES ('Alimentari');
INSERT OR IGNORE INTO categorie (nome) VALUES ('Trasporti');
INSERT OR IGNORE INTO categorie (nome) VALUES ('Casa');
INSERT OR IGNORE INTO categorie (nome) VALUES ('Svago');

-- Dati di esempio: budget mensili (YYYY-MM)
INSERT OR REPLACE INTO budget (mese, categoria_id, importo_limite)
VALUES ('2025-01', (SELECT id FROM categorie WHERE nome = 'Alimentari'), 300.00);

INSERT OR REPLACE INTO budget (mese, categoria_id, importo_limite)
VALUES ('2025-01', (SELECT id FROM categorie WHERE nome = 'Trasporti'), 150.00);

INSERT OR REPLACE INTO budget (mese, categoria_id, importo_limite)
VALUES ('2025-01', (SELECT id FROM categorie WHERE nome = 'Svago'), 100.00);

-- Dati di esempio: spese (YYYY-MM-DD)
INSERT INTO spese (data, importo, categoria_id, descrizione)
VALUES ('2025-01-05', 85.40, (SELECT id FROM categorie WHERE nome = 'Alimentari'), 'Spesa settimanale');

INSERT INTO spese (data, importo, categoria_id, descrizione)
VALUES ('2025-01-12', 120.00, (SELECT id FROM categorie WHERE nome = 'Trasporti'), 'Abbonamento e carburante');

INSERT INTO spese (data, importo, categoria_id, descrizione)
VALUES ('2025-01-15', 25.00, (SELECT id FROM categorie WHERE nome = 'Alimentari'), 'Pranzo');

INSERT INTO spese (data, importo, categoria_id, descrizione)
VALUES ('2025-01-20', 210.10, (SELECT id FROM categorie WHERE nome = 'Alimentari'), 'Spesa mensile');

INSERT INTO spese (data, importo, categoria_id, descrizione)
VALUES ('2025-01-22', 45.00, (SELECT id FROM categorie WHERE nome = 'Svago'), 'Cinema e cena');
```[cite: 15]
