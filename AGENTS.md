# Istruzioni per l'agente (OpenCode) — modulo Mago di SimC Forever

Questo repo è `simc-forever` (SimulationCraft per World of Warcraft Forever, GPL-3.0). Branch di lavoro:
`mage-module`. Il tuo compito è scrivere il **modulo Mago** (`engine/class_modules/sc_mage.cpp`), oggi vuoto.

**Prima di fare qualsiasi cosa leggi, in questo ordine:**
1. `_istruzioni/00-LEGGIMI.md` (regole, ordine dei passi, come compilare e provare, quando fermarsi);
2. `TASKS.md` (avanzamento: riprendi dalla prima voce non completata);
3. il file del passo corrente, `_istruzioni/PASSO-<N>-*.md`.

Lavori da solo e in sequenza, senza chiedere conferme tra un passo e l'altro. Compili e provi con
`powershell -NoProfile -ExecutionPolicy Bypass -File _istruzioni\prova-mago.ps1`. Puoi modificare solo i file indicati nel
LEGGIMI. Non inventare mai dati di gioco: si leggono da `simc.exe "spell_query=..."`.

REGOLA GIT: questo file, `TASKS.md` e la cartella `_istruzioni/` sono di servizio e NON vanno mai
committati. Usa sempre `git add <file>` con i nomi esatti dei file che hai modificato; mai `git add .`
né `git add -A`.
