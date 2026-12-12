# Passo 1 — Scheletro del Mago e primi incantesimi

Prima: leggi `00-LEGGIMI.md`, `TASKS.md`, `RIFERIMENTO-codice.md` (sezioni 1-3) e il tuo `ANALISI_mago.md`.

## Obiettivo

Un Mago che esiste davvero nel programma, lancia **Fireball, Frostbolt e Scorch** e fa danno a livello
10, 20, 40 e 60.

## Cosa fare (in `sc_mage.cpp` e `apl/mage.cpp`)

1. Riscrivi `mage_t` sul modello di `warlock_t` (namespace `mage`, come gli altri moduli): `primary_resource`
   = mana, `default_potion/flask/food` che usano le funzioni di `mage_apl`, `create_action`,
   `init_action_list`, `init_base_stats`, `init_spells`.
2. `init_base_stats`: critico base del Mago. **Non inventarlo**: leggilo dai dati (passivo di classe
   con `spell_query`) o da `mage.go` di WoWSims; se non lo trovi, lascia il valore del motore e scrivi un
   `// TODO` e una nota nel rapporto.
3. Struttura `rank` con `spell_ranks_t fireball, frostbolt, scorch` e riempi i gradi in `init_spells()` con
   `set_spell( id )` dal più basso al più alto, usando gli id che hai scelto in `ANALISI_mago.md` (verifica
   quelli con due id per grado). Chiudi `init_spells()` con `parse_all_class_passives();` e
   `parse_all_passive_talents();` come fanno Stregone e Druido.
4. Classe base delle azioni (`mage_action_t` / `mage_spell_t`) e le tre azioni semplici (5 righe l'una).
   `create_action` le registra con i nomi `fireball`, `frostbolt`, `scorch`.
5. `mage_module_t` e la funzione `module_t::mage()` restano come ora; aggiungi `register_actor_initializers`
   solo se serve.
6. `apl/mage.hpp` / `apl/mage.cpp`: aggiungi `void mage( player_t* p )` con una rotazione minima (per ora
   `frostbolt`); collegala in `init_action_list` come nello Stregone.
7. Crea la cartella `profiles/Mage/` con 4 profili nudi: `mage-lv10.simc`, `mage-lv20.simc`, `mage-lv40.simc`,
   `mage-lv60.simc` (righe: `mage="Prova"`, `level=<N>`, `race=human`).

## Prove (con `prova-mago.ps1`)

- Il Mago nudo a lv10/20/40/60 e i 4 profili fanno DPS > 0 (giallo accettabile per il mana).
- Una prova per azione: `simc.exe profiles\Mage\mage-lv60.simc actions=fireball iterations=500 threads=4`,
  lo stesso con `frostbolt` e `scorch`: ognuno deve lanciare incantesimi e fare danno.
- Nessun avviso «Unknown action» né «can't find» nell'output.

## Fine del passo

Aggiorna `TASKS.md`, commit `mage: add skeleton, Fireball, Frostbolt, Scorch`, patch `passo-1.patch`,
aggiungi il rapporto in `RAPPORTO.md` e **vai al passo 2**.
