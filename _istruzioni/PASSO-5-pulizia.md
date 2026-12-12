# Passo 5 — Rotazione per albero, pulizia e rapporto finale

Prima: `TASKS.md` e tutti i tuoi rapporti precedenti in `RAPPORTO.md`.

## 1. Una rotazione per albero, scelta in automatico

In `apl/mage.cpp` la funzione `mage( player_t* p )` deve scegliere la rotazione giusta in base ai talenti
presi (Arcano, Fuoco o Gelo), con un criterio chiaro e commentato (per esempio il talento «firma»
dell'albero: `talent.<...>->ok()`; guarda come fa il Druido con `apl_balance` / `default_->add_action(
"call_action_list,name=balance" )` in `apl/druid.cpp`). Se nessun albero domina, usa la rotazione più
semplice (Frostbolt/Fireball). La rotazione deve funzionare anche sotto il livello 60 (azioni non ancora
disponibili: `ready()` falso, il motore passa alla successiva, quindi nessun errore).

## 2. Pulizia del codice

- Rispetta lo stile (`.clang-format`; se non hai lo strumento, rispetta a mano: 2 spazi, `( x )`, righe
  < 120 colonne). Intestazioni come negli altri moduli.
- Elimina codice provvisorio, nomi di prova, commenti inutili. Lascia `// TODO: Ingame test needed -- <cosa>`
  dove una meccanica dipende da un comportamento non verificabile con i dati.
- Controlla che `git diff c9171bd..HEAD` tocchi SOLO i file ammessi (`sc_mage.cpp`, `apl/mage.cpp`,
  `apl/mage.hpp`, `profiles/Mage/*`).
- Nessun file temporaneo nel repo.

## 3. Verifica completa

1. `prova-mago.ps1`: Mago nudo lv10/20/40/60 e tutti i profili di `profiles\Mage\`: nessun rosso.
2. Una simulazione lunga per albero (`iterations=5000`, `max_time=300`) senza avvisi.
3. Controllo di regressione: lancia con `simc.exe` un Druido e uno Stregone per verificare che non
   sia cambiato nulla negli altri moduli (profili in `profiles\LowLevel\`): devono simulare come prima
   (non puoi aver toccato quei file, ma il controllo è comunque utile).

## 4. Rapporto finale

Scrivi `_istruzioni/RAPPORTO_FINALE.md`:

- tabella delle voci della lista (issue #43): fatto / non fatto / bloccato, con il motivo;
- elenco dei file e delle righe modificate, e dei commit;
- output di `prova-mago.ps1` finale;
- tutto ciò che hai dovuto supporre o lasciato con `TODO`;
- cosa resta aperto (per esempio Wand se non implementata).

Aggiorna `TASKS.md` (tutto spuntato o motivato), patch finale `_istruzioni\patch\finale.patch`,
commit finale se serve. **Poi fermati**: Claude rifà la prova indipendente (anche su Linux) e confronta i
numeri con WoWSims.
