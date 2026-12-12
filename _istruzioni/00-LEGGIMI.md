# Modulo Mago di SimC Forever — LEGGIMI (indice e regole)

Lavoro richiesto da Claudio (10/12/2026). **Il lavoro lo fai TU, da solo, dall'inizio alla fine.**
Claude ha solo preparato queste istruzioni e controllerà il risultato alla fine. Non aspettare permessi
per procedere da un passo al successivo: **vai avanti in sequenza**. Ti fermi solo nei casi del punto 4.

## 1. Cosa devi ottenere

Il Mago di `simc-forever` (SimulationCraft per World of Warcraft Forever) oggi è uno stub vuoto
(`engine/class_modules/sc_mage.cpp`, 47 righe): un Mago non fa danno. Devi scrivere il modulo, ricavandolo
dalla lista del progetto originale (issue #43): incantesimi di danno dei tre alberi (Fuoco, Gelo, Arcano),
meccaniche (Clearcasting, Evocation, mana gems, Wand), buff, talenti e una rotazione predefinita sensata.

Alla fine un Mago di qualsiasi livello da 1 a 60 fa danno con la rotazione predefinita, senza avvisi di
«Unknown action» e senza errori, e il suo danno cambia ragionevolmente con livello, equipaggiamento e talenti.

## 2. Ordine di lavoro (un file per passo, in questa cartella)

| Passo | File | Contenuto |
|---|---|---|
| 0 | `PASSO-0-analisi.md` | Capire il codice e i dati, scrivere `ANALISI_mago.md` |
| 1 | `PASSO-1-scheletro.md` | `mage_t`, gradi, Fireball/Frostbolt/Scorch, APL minima |
| 2 | `PASSO-2-incantesimi.md` | Fire Blast, Frost Nova, Cone of Cold, Blast Wave, Arcane Explosion, Flamestrike, Blizzard, Arcane Missiles |
| 3 | `PASSO-3-meccaniche.md` | Clearcasting, Evocation, mana gems, Arcane Intellect, Wand |
| 4A | `PASSO-4A-arcano.md` | Talenti e cooldown Arcano |
| 4B | `PASSO-4B-fuoco.md` | Talenti e cooldown Fuoco |
| 4C | `PASSO-4C-gelo.md` | Talenti e cooldown Gelo |
| 5 | `PASSO-5-pulizia.md` | Rotazione per albero, pulizia, rapporto finale |

Riferimenti (da consultare, non da modificare): `RIFERIMENTO-codice.md` (esempi veri dagli altri moduli),
`RIFERIMENTO-incantesimi-mago.md` e `RIFERIMENTO-talenti-mago.md` (dati estratti dal programma),
`RIFERIMENTO-wowsims.md` (dove sta il Mago già scritto di WoWSims, solo per capire le meccaniche).
L'avanzamento si tiene in `TASKS.md` nella radice del repo: aggiornalo a ogni voce completata.

## 3. Regole ferree

- Lavori SOLO in `D:\simc-forever-mage` (branch `mage-module`). Niente `git push`, niente cambio di branch,
  niente `git reset --hard`, niente cancellazioni di file del repo.
- File che puoi modificare: `engine/class_modules/sc_mage.cpp`, `engine/class_modules/apl/mage.cpp`,
  `engine/class_modules/apl/mage.hpp`, `TASKS.md`, e file NUOVI in `profiles/Mage/`.
  **Nient'altro**: né il motore (`engine/` fuori da quei file), né `engine/dbc/generated`, né altri moduli.
  Se serve un cambiamento al motore, scrivilo in `BLOCCO.md` (punto 4): non farlo.
- Non toccare nulla fuori dal repo (né `D:\wowsim-forever-*`, né CT109/CT153/CT154, né Aruba). Non installare
  nulla. Non creare script né attività pianificate. Non modificare `build-mago-win.cmd` e `prova-mago.ps1`.
- **Non inventare dati.** ID di spell, costi, tempi, coefficienti, nomi dei talenti: solo dai dati che SimC
  contiene (`simc.exe "spell_query=..."`, file `RIFERIMENTO-*`) o dal codice esistente. Se un dato non c'è
  o è ambiguo, vedi il punto 4.
- Non copiare il Mago di SimC per Midnight né codice di altri progetti: meccaniche e ID sono diversi. Prendi i
  *pattern* dai moduli di Forever (Stregone, Druido, Sacerdote). Il codice di WoWSims serve solo a capire
  COME funziona una meccanica; i numeri vengono sempre da `spell_query`.
- Stile: `.clang-format` del repo (basato su Google), parentesi con spazi `( x )`, 2 spazi, commenti come
  negli altri moduli. Dettagli da verificare in gioco: `// TODO: Ingame test needed -- <cosa>`.

## 4. Quando ti fermi (e solo allora)

Ti fermi e scrivi `BLOCCO.md` (cartella `_istruzioni`) se:
1. un dato necessario non è nei dati di SimC né chiaro in WoWSims (non lo inventi);
2. un comando o un test fallisce 2 volte di fila e non sai perché;
3. servirebbe modificare un file che non sei autorizzato a toccare;
4. gli strumenti di compilazione non funzionano.

In `BLOCCO.md` scrivi: cosa stavi facendo, cosa manca, cosa hai provato. **Poi passa alla voce successiva
che non dipende dal blocco** e continua. Non fermarti per altri motivi: niente richieste di conferma.

## 5. Come compili e provi (un solo comando)

```
powershell -NoProfile -ExecutionPolicy Bypass -File _istruzioni\prova-mago.ps1
```

Compila (pochi secondi, build incrementale) e prova il Mago a livello 10/20/40/60 più tutti i profili in
`profiles\Mage\`. Con `-SoloProve` salta la compilazione. Verde = fa danno e agisce; giallo = fermo oltre il
40% o avvisi (con personaggio nudo il mana finisce presto: spiegalo nel rapporto); rosso = nessun danno o
errore. Il programma è `build-win\simc.exe`. Per provare una sola azione:
`simc.exe profiles\Mage\<profilo>.simc actions=fire_blast iterations=500 threads=4`.
Per leggere i dati di un incantesimo: `simc.exe "spell_query=spell.name=fireball"`,
`simc.exe "spell_query=spell.id=133"`, `simc.exe "spell_query=talent.class=mage"`.

Non dire mai «funziona» se `prova-mago.ps1` non lo conferma.

## 6. Commit

Alla fine di ogni passo: `git add <nome esatto del file>` SOLO per i file che hai toccato (mai `git add .` né `git add -A`;
mai `_istruzioni/`, `AGENTS.md`, `TASKS.md`, `build-win/`: file di servizio), un commit con messaggio in inglese `mage: <cosa>`, nessun push. Poi:
`git diff c9171bd..HEAD > _istruzioni\patch\passo-<N>.patch` (crea la cartella se manca).

## 7. Rapporto (alla fine di OGNI passo, in `RAPPORTO.md` — aggiungi in coda, non sovrascrivere)

Per ogni passo: cosa hai fatto (file e righe), l'output di `prova-mago.ps1`, cosa hai dovuto supporre, cosa
resta aperto. Se qualcosa non torna con i dati, scrivilo: meglio una nota che un numero inventato.

## 8. Fine del lavoro

Dopo il passo 5 scrivi `RAPPORTO_FINALE.md` e fermati: Claude rifà la prova indipendente su Linux e
confronta i numeri con WoWSims.
