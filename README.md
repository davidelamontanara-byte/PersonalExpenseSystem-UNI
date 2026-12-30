PersonalExpenseSystem-UNI

Sistema da console in C++ per la gestione delle spese personali e del budget mensile,
con persistenza su database relazionale SQLite.

Requisiti
- Compilatore C++ con supporto C++17 (es. `g++` o `clang++`)
- Libreria di sviluppo SQLite3 (`libsqlite3-dev` su Linux/Ubuntu o `sqlite3` via Homebrew su macOS)
- Strumento `sqlite3` da riga di comando (opzionale, per caricare i dati di esempio)

Struttura del repository
PersonalExpenseSystem/
├── src/
│   └── main.cpp
├── sql/
│   └── database.sql
├── demo/
│   └── demo_video.mp4
└── README.md

Compilazione ed esecuzione

1. (Opzionale) Creazione e popolamento del database con i dati di esempio:
`sqlite3 spese.db < sql/database.sql`

2. Compilazione del sorgente C++:
`g++ -std=c++17 src/main.cpp -lsqlite3 -o spese_app`

3. Avvio del programma:
`./spese_app`

Funzionalita'
- Gestione delle categorie di spesa (inserimento con controllo duplicati)
- Registrazione di una spesa con validazione importo e categoria
- Definizione o aggiornamento del budget mensile per categoria
- Report riepilogativi:
  1. Totale spese per categoria
  2. Confronto spese mensili vs budget
  3. Elenco completo delle spese ordinate per data
