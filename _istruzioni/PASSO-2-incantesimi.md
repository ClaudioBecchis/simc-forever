# Passo 2 — Incantesimi di danno diretti, a tempo e di zona

Prima: `TASKS.md` e `RIFERIMENTO-codice.md` (sezioni 1, 6). Riprendi dal tuo `ANALISI_mago.md`.

## Obiettivo

Aggiungere gli altri incantesimi di danno della lista, uno per volta, ciascuno verificato da solo.

## Elenco (in quest'ordine)

| # | Azione (nome SimC) | Tipo | Note |
|---|---|---|---|
| 1 | `fire_blast` | istantaneo, ricarica | cooldown dai dati dello spell |
| 2 | `frost_nova` | istantaneo, zona intorno al mago, ricarica | danno + radice se c'è un modello (vedi `entangling_roots` del Druido) |
| 3 | `cone_of_cold` | istantaneo, cono, ricarica | danno; effetto di rallentamento solo se già modellato altrove |
| 4 | `blast_wave` | istantaneo, zona, ricarica | è anche un talento: controlla in `RIFERIMENTO-talenti-mago.md` |
| 5 | `arcane_explosion` | istantaneo, zona intorno al mago | `aoe = -1` come i tick di Hurricane |
| 6 | `flamestrike` | cast + danno a tempo (DoT) a terra | guarda come SimC gestisce un dot (`parse_effects`, Corruption/Immolate dello Stregone) |
| 7 | `blizzard` | canalizzato, zona | modello: Hurricane del Druido (`channeled = true; tick_action = ...`) |
| 8 | `arcane_missiles` | canalizzato, bersaglio singolo | modello: Hurricane / Penance; i gradi hanno due id: scegli quello lanciato |
| 9 | `frostfire_bolt` | cast, due scuole | controlla con `spell_query` che esista (esiste come spell, non come talento) |
| 10 | `arcane_blast` e `arcane_wrath` | solo se esistono nei dati e non sono già coperti | verifica con `spell_query` prima di scrivere |

`Frost Blast` compare 3 volte nei dati ma non nella lista dei talenti: verifica con `spell_query` cosa sia
(un effetto di un talento o uno spell vero) prima di fare qualsiasi cosa; se non è un incantesimo lanciabile,
non scriverlo.

## Per ogni azione

1. Gradi in `init_spells()` (id verificati), struttura dell'azione, registrazione in `create_action`.
2. Prova isolata: `simc.exe profiles\Mage\mage-lv60.simc actions=<nome> iterations=500 threads=4` — deve
   lanciare l'azione (Count > 0) e fare danno. Per gli incantesimi a tempo guarda i tick; per i canalizzati
   il numero di tick per lancio.
3. Se un'azione ha un cooldown/ricarica, controlla che compaia nel rapporto di SimC con l'intervallo atteso.
4. Un commit per azione o per gruppo piccolo: `mage: add <nome>`.

## Prove finali del passo

`prova-mago.ps1` ancora verde/giallo. Aggiungi alla rotazione predefinita **solo** ciò che è sensato in questa
fase (per esempio `fire_blast` quando pronto, `arcane_missiles`), senza rompere i profili. Aggiorna `TASKS.md`,
patch `passo-2.patch`, rapporto e **vai al passo 3**.
