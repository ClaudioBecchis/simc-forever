# Passo 0 — Analisi (nessun codice del modulo)

**Prima di tutto**: leggi `00-LEGGIMI.md` (regole) e `TASKS.md`. Poi fai questo passo e **continui subito con il
passo 1**, senza aspettare conferme.

## Obiettivo

Capire il codice e i dati prima di scrivere, e lasciare un documento che ti guidi nei passi successivi.

## Cosa fare

1. **Leggi** per intero `engine/class_modules/sc_warlock.cpp` e `apl/warlock.cpp`; poi le parti di
   `sc_druid.cpp` indicate in `RIFERIMENTO-codice.md` (talenti, buff, canalizzati) e `sc_priest.cpp` (Penance).
2. **Leggi** `RIFERIMENTO-incantesimi-mago.md` e `RIFERIMENTO-talenti-mago.md` (dati estratti dal programma).
3. **Compila una volta** con `powershell -NoProfile -ExecutionPolicy Bypass -File _istruzioni\prova-mago.ps1` per verificare che
   gli strumenti funzionino. Atteso: «NESSUN DANNO» per il Mago a tutti i livelli (lo stub è vuoto).
4. **Verifica con `spell_query`** gli incantesimi di dubbia esistenza, per non scrivere codice inutile:
   `Arcane Blast`, `Arcane Wrath`, `Frost Blast`, `Frostfire Bolt`, `Hot Streak`, `Fingers of Frost`,
   `Clearcasting`, `Shoot`, `Arcane Brilliance`. (Dalle tabelle risulta che **Arcane Charge non esiste** nei dati.)
5. **Per ogni voce** della lista (Fireball, Frostbolt, Scorch, Fire Blast, Frost Nova, Cone of Cold,
   Blast Wave, Arcane Explosion, Flamestrike, Blizzard, Arcane Missiles, Pyroblast, Frostfire Bolt, Ice Lance,
   Arcane Blast, Arcane Power, Presence of Mind, Combustion, Cold Snap, Ice Barrier, Evocation, mana gems,
   Arcane Intellect, Clearcasting, Wand) scrivi in `_istruzioni/ANALISI_mago.md` una riga con:
   - gradi (rango:id) **scelti**, specificando quale id è l'incantesimo lanciato quando un grado ha due id;
   - livello, costo, tempo di lancio, scuola, coefficienti (da `spell_query`);
   - se è un incantesimo semplice, a tempo, canalizzato, a bersagli multipli o legato a un talento;
   - quale modulo e quale riga userai come modello.
6. **Classifica i talenti** (`RIFERIMENTO-talenti-mago.md`, 53 righe): per ognuno scrivi se è PASSIVO (basta
   `parse_all_passive_talents()`), se attiva un PROC/buff (serve codice) o se è un'AZIONE (serve una azione).
   Usa `talents_arcane.go`, `talents_fire.go`, `talents_frost.go` di WoWSims per sapere a che albero appartiene
   ciascun talento (le colonne 1-4 / 5-8 / 9-12 circa corrispondono ai tre alberi: verificalo).
7. **Scrivi l'ordine di lavoro** che seguirai per i passi 1-5 se diverge da quello dei file, motivando.

## Criteri di fine

`ANALISI_mago.md` esiste, copre ogni voce della lista e ogni talento, e dichiara cosa ti manca (se qualcosa
manca, vedi la regola dei blocchi nel LEGGIMI). Aggiorna `TASKS.md` (Passo 0 completato) e **vai al passo 1**.
Nessun commit: `ANALISI_mago.md` non fa parte del repo.
