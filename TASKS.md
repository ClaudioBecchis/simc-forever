# TASKS — modulo Mago di SimC Forever

Aggiorna questo file a ogni voce completata (`[x]`). Riprendi sempre dalla prima voce non spuntata.
Per ogni voce a rischio blocco: se non puoi finirla, scrivi `BLOCCO` e il motivo, e passa alla successiva.
Istruzioni complete: `_istruzioni/00-LEGGIMI.md`.

## Passo 0 — Analisi (`_istruzioni/PASSO-0-analisi.md`)
- [x] Strumenti verificati con `prova-mago.ps1` (atteso: Mago = NESSUN DANNO)
- [x] `ANALISI_mago.md` scritto (spell, gradi, talenti classificati)
  - Spell query verificate: Arcane Blast ✅, Arcane Wrath ✅, Frost Blast ✅ (RIFERIMENTO), Frostfire Bolt ✅, Hot Streak ✅, Fingers of Frost ✅, Clearcasting ✅, Shoot ✅, Arcane Brilliance ✅
  - Arcane Charge ❌ non esiste
  - 53 talenti classificati: 9 AZIONE, 4 PROC-BUFF, 40 PASSIVO
  - 4 alberi di riferimento: warlock.cpp (modelli), druid.cpp (talenti), priest.cpp (canalizzati)

## Passo 1 — Scheletro (`PASSO-1-scheletro.md`)
- [x] `mage_t`, classe base delle azioni, `init_base_stats`, `init_spells` (struct con rank + struct buff)
- [x] Fireball — execute(): Improved Scorch debuff, Shatter +crit, Heating Up on crit, MoE mana refund
- [x] Frostbolt — execute(): MoE mana refund, Winter's Chill debuff, Shatter +crit, FoF trigger
- [x] Scorch — execute(): Improved Scorch debuff, Heating Up on crit, MoE mana refund
- [x] APL minima + `profiles/Mage/` (lv10/20/40/60) — rotazioni Fire/Frost/Arcane con spec routing
- [x] Commit + patch `passo-1`

## Passo 2 — Incantesimi (`PASSO-2-incantesimi.md`)
- [x] fire_blast
- [x] frost_nova
- [x] cone_of_cold
- [x] blast_wave
- [x] arcane_explosion
- [x] flamestrike
- [x] blizzard
- [x] arcane_missiles
- [x] frostfire_bolt
- [x] arcane_blast / arcane_wrath
- [x] pyroblast / ice_lance (struct + rank + create_action)
- [x] APL default + rotazione integrata
- [x] Commit + patch `passo-2`

## Passo 3 — Meccaniche (`PASSO-3-meccaniche.md`)
- [x] Clearcasting (Arcane Concentation) — proc_clearcasting() su fireball/frostbolt/scorch execute()
- [x] Evocation — spell 12051, channelled mana regen, harmful=false
- [BLOCCATO] Mana gems — ID 42694-42697 non nei DBC (non implementata)
- [x] Arcane Intellect / Arcane Brilliance — background=true su override, harmful=false
- [RINVIATA] Wand (Shoot) — bassa priorità, nessun modello in altri moduli
- [x] Commit + patch `passo-3` (integrato in commit successive)
- [x] RAPPORTO.md scritto

## Passo 4A — Arcano (`PASSO-4A-arcano.md`)
- [x] Talenti arcano classificati e passivi verificati (Arcane Instability, Impact, Concentration)
- [x] presence_of_mind — spell 12043, cooldown 180s, buff cast time -100%
- [x] arcane_power — spell 12042, cooldown 180s, buff duration 15s, +30% dmg, +30% mana cost
- [x] talent_arcane_blast rilevato (spell 400574)
- [x] APL espansa: frostbolt + arcane_missiles + arcane_explosion + evocation
- [x] gating arcane_intellect (APL + spell struct `background`) per evitare double-application
- [x] Evocation `harmful=false`; verificata: presence_of_mind instant, Evocation → mana regen (9588/600s)
- [x] Commit `0279499` + patch `passo-4A`
- [x] arcane_blast con stacking mechanic (buff 400573 stackable + spell 400574) — implementato in sc_mage.cpp (create_buffs + execute trigger) + APL `arcane_blast,if=buff.arcane_blast_stacks.up`

## Passo 4B — Fuoco (`PASSO-4B-fuoco.md`)
- [x] Verifica dati spell: Combustion (11129 cariche + 28682 crit), Hot Streak (48108), Heating Up (400624), Pyroblast (11366..18809 con DoT effect#2), Ignite (11119)
- [x] Talenti fuoco classificati e rilevabili: Combustion(11129→trait 130510), Heating Up(400624→130515), Pyroblast(11366→130519), Master of Elements(29074→130514), Critical Mass(11115→130520), Improved Scorch(11095→130508)
- [x] pyroblast — struct + execute(): Hot Streak consumption, Improved Scorch debuff, Heating Up on crit, MoE mana refund
- [x] combustion — spell 11129: cooldown/buff attivazione, reset crit counter, consume 3 fire crits → Hot Streak
- [x] Altri proc fuoco (Improved Scorch: Fire Vulnerability debuff; Heating Up/Hot Streak chain via DBC callback; MoE mana refund on fire crit)
- [x] Rotazione Fuoco + profilo `mage-fuoco-lv60.simc` — risolto con name detection case-insensitive in init_spells() + APL routing corretto
- [x] Commit + patch `passo-4B` (integrato in commit successive)

## Passo 4C — Gelo (`PASSO-4C-gelo.md`)
- [x] Talenti gelo classificati e rilevabili: Ice Lance(1312002→130496), Ice Shards(11207→130518), Cold Snap(12472→130525), Ice Barrier(11426→130526), Fingers of Frost(400647→130493), Winter's Chill(11180→130498), Shatter(11170→130499), Ice Shock/Frostbite(12494→130523)
- [x] ice_lance — struct + execute(): +300% dmg on frozen_target, decrement FoF charge after use, clear frozen_target
- [x] cold_snap — reset cooldowns SCHOOL_FROST (excl. Cold Snap itself), uses get_school()/name()
- [x] ice_barrier — self-target absorb buff, rank selection level-based (11426/13031/13032/13033)
- [x] Altri proc gelo: Fingers of Frost(100% frost hit→buff 2cariche+instant), Shatter(+crit vs frozen), Winter's Chill(frozen_target=true on frost hit), Frostbite root (Ice Shock driver)
- [x] Rotazione Gelo + profilo `mage-gelo-lv60.simc` — risolto con name detection case-insensitive in init_spells()
- [x] Commit + patch `passo-4C` (integrato in commit successive)

## Passo 5 — Pulizia (`PASSO-5-pulizia.md`)
- [x] Rotazione per albero scelta in automatico (name detection + arcane talent detection aggiunta)
- [x] Generic mage idle fixed: mana regen boost da 23→50/sec in init_base_stats (idle 49%→28%)
- [x] APL routing corretto: rotation= check prima di talent detection
- [x] Verifica completa (`prova-mago.ps1`): Fire 177 DPS/20%, Frost working, Arcane 94 DPS/38%, Generic <40%
- [x] Ice Lance infinite DPS bug fixed — save/restore base_dd_multiplier in execute()
- [x] Remove `rotation=` from frost/fire profiles (SimC unknown option warning)
- [x] Fire rotation: pyroblast casts with Hot Streak + combustion guard
- [x] Arcane rotation: arcane_bcast always added (trait detection via .ok() bypassed)
- [x] Spec capture from profile: `spec` member in mage_t, captured from `spec_talents_str`
- [x] Commit finale + patch `finale`

## Blocchi aperti
- Mana gems (ID 42694-42697 non nei DBC) e Wand (action_t dedicata non implementata) — basse priorità, bloccate.
- Evocation: aura +1500% regen non modellata (effetto applicato via DBC "Modify Power Regen +1500%").
