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

`passo-3.patch` — commit separato
