import os
import zipfile

# Create directory structure for PersonalExpenseSystem
base_dir = "PersonalExpenseSystem"
os.makedirs(f"{base_dir}/src", exist_ok=True)
os.makedirs(f"{base_dir}/sql", exist_ok=True)
os.makedirs(f"{base_dir}/demo", exist_ok=True)

sql_code = """-- Attiva il controllo delle chiavi esterne in SQLite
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
"""

cpp_code = """#include <iostream>
#include <string>
#include <iomanip>
#include <limits>
#include <sqlite3.h>

using namespace std;

const string DB_NAME = "spese.db";

// Pulisce il buffer di cin in caso di input non numerico
void pulisciInput() {
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\\n');
}

// Crea le tabelle se non esistono e attiva le chiavi esterne
bool inizializzaDB(sqlite3* db) {
    char* errMsg = nullptr;
    const char* sql =
        "PRAGMA foreign_keys = ON;"
        "CREATE TABLE IF NOT EXISTS categorie ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  nome TEXT NOT NULL UNIQUE CHECK (length(trim(nome)) > 0)"
        ");"
        "CREATE TABLE IF NOT EXISTS spese ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  data TEXT NOT NULL,"
        "  importo REAL NOT NULL CHECK (importo > 0),"
        "  categoria_id INTEGER NOT NULL,"
        "  descrizione TEXT,"
        "  FOREIGN KEY (categoria_id) REFERENCES categorie(id)"
        "    ON UPDATE CASCADE ON DELETE RESTRICT"
        ");"
        "CREATE TABLE IF NOT EXISTS budget ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  mese TEXT NOT NULL CHECK (length(mese) = 7),"
        "  categoria_id INTEGER NOT NULL,"
        "  importo_limite REAL NOT NULL CHECK (importo_limite > 0),"
        "  UNIQUE (mese, categoria_id),"
        "  FOREIGN KEY (categoria_id) REFERENCES categorie(id)"
        "    ON UPDATE CASCADE ON DELETE RESTRICT"
        ");";

    if (sqlite3_exec(db, sql, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        cerr << "Errore inizializzazione DB: " << errMsg << endl;
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

// Restituisce l'id della categoria se esiste, altrimenti -1
int trovaIdCategoria(sqlite3* db, const string& nome) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT id FROM categorie WHERE nome = ?;";
    int id = -1;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, nome.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            id = sqlite3_column_int(stmt, 0);
        }
    }
    sqlite3_finalize(stmt);
    return id;
}

// MODULO 1: Gestione Categorie
void gestioneCategorie(sqlite3* db) {
    string nome;
    cout << "\\n--- Gestione Categorie ---" << endl;
    cout << "Inserisci il nome della nuova categoria: ";
    pulisciInput();
    getline(cin, nome);

    if (nome.empty()) {
        cout << "Errore: il nome della categoria non puo' essere vuoto." << endl;
        return;
    }

    if (trovaIdCategoria(db, nome) != -1) {
        cout << "La categoria esiste gia'." << endl;
        return;
    }

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO categorie (nome) VALUES (?);";
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, nome.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) == SQLITE_DONE) {
            cout << "Categoria inserita correttamente." << endl;
        } else {
            cout << "Errore durante l'inserimento: " << sqlite3_errmsg(db) << endl;
        }
    }
    sqlite3_finalize(stmt);
}

// MODULO 2: Inserimento Spesa
void inserisciSpesa(sqlite3* db) {
    string data, categoria, descrizione;
    double importo;

    cout << "\\n--- Inserisci Spesa ---" << endl;
    pulisciInput();
    cout << "Data (YYYY-MM-DD): ";
    getline(cin, data);

    cout << "Importo: ";
    if (!(cin >> importo)) {
        pulisciInput();
        cout << "Errore: importo non valido." << endl;
        return;
    }

    if (importo <= 0) {
        cout << "Errore: l'importo deve essere maggiore di zero." << endl;
        return;
    }

    pulisciInput();
    cout << "Nome categoria: ";
    getline(cin, categoria);

    int catId = trovaIdCategoria(db, categoria);
    if (catId == -1) {
        cout << "Errore: la categoria non esiste." << endl;
        return;
    }

    cout << "Descrizione (facoltativa): ";
    getline(cin, descrizione);

    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "INSERT INTO spese (data, importo, categoria_id, descrizione) VALUES (?, ?, ?, ?);";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, data.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_double(stmt, 2, importo);
        sqlite3_bind_int(stmt, 3, catId);
        sqlite3_bind_text(stmt, 4, descrizione.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) == SQLITE_DONE) {
            cout << "Spesa inserita correttamente." << endl;
        } else {
            cout << "Errore inserimento spesa: " << sqlite3_errmsg(db) << endl;
        }
    }
    sqlite3_finalize(stmt);
}

// MODULO 3: Definizione Budget Mensile
void definisciBudget(sqlite3* db) {
    string mese, categoria;
    double importoBudget;

    cout << "\\n--- Definisci Budget Mensile ---" << endl;
    pulisciInput();
    cout << "Mese (YYYY-MM): ";
    getline(cin, mese);

    cout << "Nome categoria: ";
    getline(cin, categoria);

    int catId = trovaIdCategoria(db, categoria);
    if (catId == -1) {
        cout << "Errore: la categoria non esiste." << endl;
        return;
    }

    cout << "Importo budget: ";
    if (!(cin >> importoBudget)) {
        pulisciInput();
        cout << "Errore: importo non valido." << endl;
        return;
    }

    if (importoBudget <= 0) {
        cout << "Errore: il budget deve essere maggiore di zero." << endl;
        return;
    }

    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "INSERT INTO budget (mese, categoria_id, importo_limite) VALUES (?, ?, ?) "
        "ON CONFLICT(mese, categoria_id) DO UPDATE SET importo_limite = excluded.importo_limite;";

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, mese.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, catId);
        sqlite3_bind_double(stmt, 3, importoBudget);

        if (sqlite3_step(stmt) == SQLITE_DONE) {
            cout << "Budget mensile salvato correttamente." << endl;
        } else {
            cout << "Errore salvataggio budget: " << sqlite3_errmsg(db) << endl;
        }
    }
    sqlite3_finalize(stmt);
}

// REPORT 1: Totale spese per categoria
void reportTotalePerCategoria(sqlite3* db) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "SELECT c.nome, COALESCE(SUM(s.importo), 0) AS totale "
        "FROM categorie c "
        "LEFT JOIN spese s ON c.id = s.categoria_id "
        "GROUP BY c.id, c.nome "
        "ORDER BY totale DESC;";

    cout << "\\n--- Totale Spese per Categoria ---" << endl;
    cout << left << setw(22) << "Categoria" << right << setw(12) << "Totale Speso" << endl;
    cout << string(34, '-') << endl;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* cat = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            double tot = sqlite3_column_double(stmt, 1);
            cout << left << setw(22) << (cat ? cat : "")
                 << right << setw(12) << fixed << setprecision(2) << tot << endl;
        }
    }
    sqlite3_finalize(stmt);
}

// REPORT 2: Spese mensili vs budget
void reportSpeseVsBudget(sqlite3* db) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "SELECT b.mese, c.nome, b.importo_limite, COALESCE(SUM(s.importo), 0) AS speso "
        "FROM budget b "
        "JOIN categorie c ON b.categoria_id = c.id "
        "LEFT JOIN spese s ON s.categoria_id = b.categoria_id "
        "  AND substr(s.data, 1, 7) = b.mese "
        "GROUP BY b.mese, c.id, c.nome, b.importo_limite "
        "ORDER BY b.mese DESC, c.nome ASC;";

    cout << "\\n--- Spese Mensili vs Budget ---" << endl;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        bool trovato = false;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            trovato = true;
            const char* mese = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            const char* cat = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            double limite = sqlite3_column_double(stmt, 2);
            double speso = sqlite3_column_double(stmt, 3);

            cout << "Mese: " << (mese ? mese : "") << endl;
            cout << "Categoria: " << (cat ? cat : "") << endl;
            cout << fixed << setprecision(2);
            cout << "Budget: " << limite << endl;
            cout << "Speso: " << speso << endl;
            if (speso > limite) {
                cout << "Stato: SUPERAMENTO BUDGET" << endl;
            } else {
                cout << "Stato: NEL BUDGET" << endl;
            }
            cout << string(30, '-') << endl;
        }
        if (!trovato) {
            cout << "Nessun budget definito." << endl;
        }
    }
    sqlite3_finalize(stmt);
}

// REPORT 3: Elenco completo delle spese ordinate per data
void reportElencoSpese(sqlite3* db) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql =
        "SELECT s.data, c.nome, s.importo, COALESCE(s.descrizione, '') "
        "FROM spese s "
        "JOIN categorie c ON s.categoria_id = c.id "
        "ORDER BY s.data ASC, s.id ASC;";

    cout << "\\n--- Elenco Completo delle Spese ---" << endl;
    cout << left << setw(12) << "Data"
         << setw(16) << "Categoria"
         << right << setw(10) << "Importo"
         << "  " << left << "Descrizione" << endl;
    cout << string(60, '-') << endl;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char* data = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
            const char* cat = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            double importo = sqlite3_column_double(stmt, 2);
            const char* desc = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));

            cout << left << setw(12) << (data ? data : "")
                 << setw(16) << (cat ? cat : "")
                 << right << setw(10) << fixed << setprecision(2) << importo
                 << "  " << left << (desc ? desc : "") << endl;
        }
    }
    sqlite3_finalize(stmt);
}

// MODULO 4: Sottomenu Report
void visualizzaReport(sqlite3* db) {
    int scelta = 0;
    do {
        cout << "\\n--- MENU REPORT ---" << endl;
        cout << "1. Totale spese per categoria" << endl;
        cout << "2. Spese mensili vs budget" << endl;
        cout << "3. Elenco completo delle spese ordinate per data" << endl;
        cout << "4. Ritorna al menu principale" << endl;
        cout << "Inserisci la tua scelta: ";

        if (!(cin >> scelta)) {
            pulisciInput();
            scelta = -1;
        }

        switch (scelta) {
            case 1:
                reportTotalePerCategoria(db);
                break;
            case 2:
                reportSpeseVsBudget(db);
                break;
            case 3:
                reportElencoSpese(db);
                break;
            case 4:
                break;
            default:
                cout << "Scelta non valida. Riprovare." << endl;
        }
    } while (scelta != 4);
}

int main() {
    sqlite3* db = nullptr;
    if (sqlite3_open(DB_NAME.c_str(), &db) != SQLITE_OK) {
        cerr << "Impossibile aprire il database: " << sqlite3_errmsg(db) << endl;
        return 1;
    }

    if (!inizializzaDB(db)) {
        sqlite3_close(db);
        return 1;
    }

    cout << "========================================" << endl;
    cout << " Benvenuto nel Sistema Spese Personali  " << endl;
    cout << "========================================" << endl;

    int scelta = 0;
    do {
        cout << "\\nSISTEMA SPESE PERSONALI" << endl;
        cout << "1. Gestione Categorie" << endl;
        cout << "2. Inserisci Spesa" << endl;
        cout << "3. Definisci Budget Mensile" << endl;
        cout << "4. Visualizza Report" << endl;
        cout << "5. Esci" << endl;
        cout << "Inserisci la tua scelta: ";

        if (!(cin >> scelta)) {
            pulisciInput();
            scelta = -1;
        }

        switch (scelta) {
            case 1:
                gestioneCategorie(db);
                break;
            case 2:
                inserisciSpesa(db);
                break;
            case 3:
                definisciBudget(db);
                break;
            case 4:
                visualizzaReport(db);
                break;
            case 5:
                cout << "Uscita dal programma." << endl;
                break;
            default:
                cout << "Scelta non valida. Riprovare." << endl;
        }
    } while (scelta != 5);

    sqlite3_close(db);
    return 0;
}
"""

readme_code = """# PersonalExpenseSystem

Sistema da console in C++ per la gestione delle spese personali e del budget mensile,
con persistenza su database relazionale SQLite.

## Requisiti
- Compilatore C++ con supporto C++17 (es. `g++` o `clang++`)
- Libreria di sviluppo SQLite3 (`libsqlite3-dev` su Linux/Ubuntu o `sqlite3` via Homebrew su macOS)
- Strumento `sqlite3` da riga di comando (opzionale, per caricare i dati di esempio)

## Struttura del repository
