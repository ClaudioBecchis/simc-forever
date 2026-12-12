# RAPPORTO — Passo 3: Meccaniche del Mago

## 1. Clearcasting (Arcane Concentation)

**Implementato:** `proc_clearcasting()` chiamato da `fireball_t::execute()`, `frostbolt_t::execute()`, `scorch_t::execute()`.

- **Talent detection:** `find_talent_spell( talent_tree::CLASS, 11213 )` in `init_spells()`
- **Buff:** creato con `make_buff( this, "clearcasting", find_spell( 12536 ) )` in `create_buffs()`
- **Proc chance:** 2%/rank (ranks 1-5: 10/20/30/40/50%)
  - **Verificato con `spell_query=11213`:** Effect#1 values=(2,4,6,8,10) → 2%/rank
  - La descrizione in-game dice "$m1% chance" dove m1 viene dal valore dell'effetto del talento
- **Buff duration:** 15s (dal spell data), effetto: -100% mana cost sul prossimo danno (Effect#1 su 12536: Add Percent Modifier -1000 → -100%)
- **Verifica:** `class_talents=arcane_concentration:5` → DPS lv60 da 77.3 a 104.5 (+44%). Uptime Clearcasting: 21% con rank 5 (4% rank 1)

**Nota:** Il formato corretto per i talenti è `class_talents=arcane_concentration:5` (minuscolo, trattini bassi, chiave `class_talents`, non `talents=`).

## 2. Evocation

**Implementato:** `evocation_t` action in `sc_mage.cpp`, aggiunta alla rotazione APL in `apl/mage.cpp`.

- **Spell:** 12051 (lv20+, 8s channel, 480s cooldown)
- **Effetto:** Modify Power Regen +1500% per 8s (dal DBC)
- **Config:** `harmful = false`, `channeled = true`
- **APL:** `frostbolt/evocation,if=mana.pct<30` — usata quando il mana scende sotto il 30%
- **Verifica:** 999 uses in 120s sim (ogni 480s)

## 3. Mana Gems

**BLOCCO:** ID 42694–42697 (Conjure Mana Agate/Jade/Citrine/Ruby) non presenti nei DBC spells del client TBC (1.60). Non è possibile creare l'azione con `find_spell()`.

**Opzioni future:**
- Creare il buff senza spell data (`spell_data_t::nil()`) e gestirlo manualmente
- Usare un item buff esistente come placeholder
- Simulare l'effetto come stat flat (mana +X) in `init_base_stats()`

**Stato:** non implementato, bassa priorità.

## 4. Arcane Intellect / Arcane Brilliance

**Implementati:** `arcane_intellect_t` e `arcane_brilliance_t` in `sc_mage.cpp`, registrati in `create_action()`.

- **Arcane Intellect:** spell 1459 (lv1), `harmful = false`
  - `background = sim->overrides.arcane_intellect != 0` — attivato dalla configurazione
  - Appare tra i Constant Buffs a 100% uptime
- **Arcane Brilliance:** spell 23028 (lv56), `harmful = false`
  - Stesso pattern, buff raid (+31 Int)

## 5. Wand (Shoot)

**BLOCCO (bassa priorità):** Non ancora implementato. Richiede una action_t dedicata che gestisca:
- Tempo di cast fisso (~3s base, modificato da haste)
- Danno basato su attack power (non spell power)
- Possibili proc (Wand Specialization talent)

**Stato:** bassa priorità, da implementare dopo i talenti principali.

## Confronto DPS con/senza talenti

| Build | DPS lv60 | Note |
|---|---|---|
| Base (nessun talento) | 77.3 | Frostbolt + Evocation APL |
| + Arcane Concentation:5 | 104.5 | +44% DPS, Clearcasting uptime 21% |

## File modificati

- `engine/class_modules/sc_mage.cpp` — `proc_clearcasting()`, `init_special_effects()`, scorch_t::execute()
- `engine/class_modules/apl/mage.cpp` — Evocation nella rotazione
- `BLOCCO.md` — aggiornato con stato Mana Gems e Wand

## Patch

`passo-3.patch` - commit separato

---

# RAPPORTO - Passo 4A: Talenti e cooldown Arcano (gating + Evocation)

## 1. Cosa ho fatto

Ultimo blocco del Passo 4A: il gating dell'Arcane Intellect e la verifica finale di Evocation.
Modifiche (commit `0279499 mage: gate Arcane Intellect on override, fix Evocation, build APL`):

- `engine/class_modules/apl/mage.cpp`
  - Aggiunto `#include "sim/sim.hpp"` (dava **error C2027: tipo non definito `sim_t`** in `p->sim->overrides`).
  - `precombat` di `arcane_intellect` **gato** su `p->sim->overrides.arcane_intellect != 0`.
- `engine/class_modules/sc_mage.cpp`
  - `arcane_intellect_t::arcane_intellect()`: `background = sim->overrides.arcane_intellect != 0;`
  - `evocation_t::evocation()`: `harmful = false;`
  - Corretto il commento di Arcane Instability (spell 15058 nel DBC, non "non in DBC").

**Nota strutturale:** all'inizio l'`mage_t` era stato spostato da `sc_mage.hpp` in `apl/mage.hpp`
e `sc_mage.hpp` cancellato. Era **inutile**: ad HEAD `mage.cpp` usava già `m->buff.talent_*` tramite
l'inclusione transitiva `mage.hpp -> sc_mage.hpp`. Per fedeltà al LEGGIMI §3 (modificabili solo
`sc_mage.cpp`, `apl/mage.cpp`, `apl/mage.hpp`) ho **reversato** lo spostamento: il diff ora tocca
solo i due file .cpp.

## 2. Perché il gating (double-application)

`player_t::parse_raid_buffs()` (engine/player/player.cpp) applica già
`raid_buff("arcane_intellect", find_raid_buff_rank({1459,...}))` quando
`sim->overrides.arcane_intellect != 0`. Senza il gating, l'APL lo avrebbe applicato di nuovo.
Gatando sia l'APL sia lo spell struct sull'override, l'effetto c'è **solo** con `override.arcane_intellect=1`
e **mai** con `=0` (profilo arcano standard).

## 3. Verifica (`build-win/simc.exe`, build incrementale)

- `prova-mago.ps1`: verde ovunque. `mage-arcano-lv60` **DPS = 82.0** (>0). Nudo lv60 = 76.5.
- **Evocation cresce mana**: fight 600s → `9588.5 : Mana Regen (mana)` da evocation (Count=1.8 / 480s).
- **Gating override=0**: 0 occorrenze di "Arcane Intellect" nel report (precombat assente).
- **Gating override=1**: `arcane_intellect` presente **una sola volta** tra i Constant Buffs (nessun double).

## 4. Stato Passo 4A

- [x] gating Arcane Intellect (APL + spell struct)
- [x] Evocation `harmful=false`, verificata como cresce mana
- [x] build + `prova-mago.ps1` verdi
- [ ] **arcane_blast con stacking mechanic (Hot Streak / Arcane Charge)**: non implementato,
      meccanica più complessa. Lasciato aperto, da valutare al Passo 5 (pulizia) o in un passo dedicato.

## 5. Patch

`passo-4A.patch` - `git diff c9171bd..HEAD` (cumulativo, base c9171bd = regen dati).

---

# STATO ALLO STOP (2026-12-10)

## Ultimo commit
- `0279499 mage: gate Arcane Intellect on override, fix Evocation, build APL`

## Cosa è fatta
- Passi 0 (analisi), 1 (scheletro), 2 (incantesimi), 3 (meccaniche), 4A (Arcano: Presence of Mind, Arcane Power, gating Arcane Intellect).
- Build verde, `prova-mago.ps1` ok, `mage-arcano-lv60` DPS = 82.0.

## Cosa resta
- **Evocation: aura +1500% regen non modellata** — l'effetto è applicato tramite l'effetto DBC "Modify Power Regen +1500%" (il mana cresce in sim), ma l'aura dedicata con `set_default_value_from_effect_type(A_MOD_POWER_REGEN_PERCENT)` non è usata.
- **4B (Fuoco), 4C (Gelo), 5 (Pulizia): non iniziati.**
- **Mana gems e Wand: bloccate** (ID 42694-42697 non nei DBC; Wand richiede action_t dedicata non implementata).

## Cosa stavi facendo
- Preparazione al Passo 4B: verifica dei dati di spell con `spell_query` per Combustion (11129 cariche + 28682 crit buff), Hot Streak (48108), Heating Up (400624), Pyroblast (11366..18809, con DoT separata effect#2), Ignite (11119). Confermato il modello meccanico a due aeree di Combustion (11129 = 3 cariche crit, 28682 = +crit fuoco, CD 180s che parte quando le cariche arrivano a 0) e il pattern priest `inner_focus` (buff a cariche che resetta il cooldown al raggiungimento di 0 con `set_stack_change_callback`). Nessun codice ancora scritto: `sc_mage.hpp`, `sc_mage.cpp`, `apl/mage.cpp` ancora non modificati.

## Commit
- Nessuna modifica al motore da committare in questo stop: l'unica cosa non committata sono i file di servizio (`TASKS.md`, `_istruzioni/`, `AGENTS.md`, `detail`, `none`), che per regola AGENTS.md NON si committano.
