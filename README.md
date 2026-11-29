# Trivia Quiz - Progetto di Reti Informatiche

Progetto realizzato in linguaggio **C** per il corso di **Reti Informatiche** (Laurea Triennale in Ingegneria Informatica).

L'applicazione implementa un gioco a quiz multiplayer basato sul paradigma **client-server**, in cui più utenti possono collegarsi contemporaneamente tramite terminale per sfidarsi su diversi temi e consultare le classifiche in tempo reale.

---

## Caratteristiche principali

- **Comunicazione via Socket TCP**: garantisce l'integrità e l'ordine dei pacchetti scambiati tra client e server attraverso un protocollo applicativo custom (invio della dimensione seguito dal payload testuale o binario).
- **Server Multithread**: sviluppato con la libreria `pthread.h` per gestire ogni connessione client su un thread dedicato.
- **Sincronizzazione e Thread Safety**: accesso concorrente alle strutture dati condivise (liste dei giocatori online/offline e punteggi) protetto tramite semafori mutex (`pthread_mutex_t`).
- **Interfaccia da linea di comando (CLI)**:
  - Lato **Server**: dashboard aggiornata in tempo reale con l'elenco dei temi, giocatori connessi, punteggi per categoria e quiz completati.
  - Lato **Client**: menù interattivo per registrare il proprio nickname, scegliere i temi disponibili, rispondere alle domande e usare comandi speciali (`show score` per vedere la classifica attuale, `endquiz` per terminare la sessione).

---

## Struttura del progetto

```text
├── client.c                # Logica principale dell'applicazione client
├── server.c                # Logica principale del server multithread
├── modclient/              # Libreria di supporto per il client (gestione socket e input)
├── modserver/              # Libreria di supporto per il server (gestione giocatori, quiz e thread-safety)
├── modshared/              # Costanti e definizioni condivise tra client e server
├── quiz/                   # File di testo contenenti i temi, le domande e le risposte
├── Makefile                # Script per la compilazione automatica
└── Documentazione.pdf      # Relazione tecnica sulle scelte progettuali
```

---

## Compilazione ed Esecuzione

Il progetto è pensato per ambiente **Linux**.

### 1. Compilazione
Per compilare sia il client che il server, esegui nella cartella principale:
```bash
make
```
*(Per rimuovere gli eseguibili e i file oggetto generati, puoi usare `make clean`)*

### 2. Avvio del Server
Avvia il server (di default si mette in ascolto sulla porta `5678`):
```bash
./server
```

### 3. Avvio del Client
In un altro terminale, avvia il client specificando la porta del server:
```bash
./client 5678
```

---

## Comandi di gioco

Durante lo svolgimento di un quiz, oltre a inserire la risposta alla domanda corrente, il giocatore può digitare:
- `show score`: mostra la classifica aggiornata per tutti i temi disponibili senza perdere la domanda attuale.
- `endquiz`: interrompe la partita in corso, disconnette l'utente e riporta il client al menù iniziale.
