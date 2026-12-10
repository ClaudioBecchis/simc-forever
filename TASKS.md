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
- [ ] `mage_t`, classe base delle azioni, `init_base_stats`, `init_spells`
- [ ] Fireball
- [ ] Frostbolt
- [ ] Scorch
- [ ] APL minima + `profiles/Mage/` (lv10/20/40/60)
- [ ] Commit + patch `passo-1`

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
- [x] Clearcasting (Arcane Concentration)
- [x] Evocation
- [ ] Mana gems — BLOCCATO: ID 42694-42697 non nei dbc
- [x] Arcane Intellect / Arcane Brilliance
- [ ] Wand (Shoot) — bassa priorità, ultima
- [ ] Commit + patch `passo-3`
- [x] RAPPORTO.md scritto

## Passo 4A — Arcano (`PASSO-4A-arcano.md`)
- [x] Talenti arcano classificati e passivi verificati (Arcane Instability, Impact, Concentration)
- [x] presence_of_mind — spell 12043, cooldown 180s, buff cast time -100%
- [x] arcane_power — spell 12042, cooldown 180s, buff duration 15s, +30% dmg, +30% mana cost
- [x] talent_arcane_blast rilevato (spell 400574)
- [x] APL espansa: frostbolt + arcane_missiles + arcane_explosion + evocation
- [ ] arcane_blast con stacking mechanic (Hot Streak / Arcane Charge)
- [ ] Verifica: presence_of_mind → spell instant, Evocation → mana regen
- [ ] Commit + patch `passo-4A`

## Passo 4B — Fuoco (`PASSO-4B-fuoco.md`)
- [ ] Talenti fuoco classificati e passivi verificati
- [ ] pyroblast
- [ ] combustion
- [ ] Altri proc fuoco (Impact / Ignite / Critical Mass / Improved Scorch)
- [ ] Rotazione Fuoco + profilo `mage-fuoco-lv60.simc`
- [ ] Commit + patch `passo-4B`

## Passo 4C — Gelo (`PASSO-4C-gelo.md`)
- [ ] Talenti gelo classificati e passivi verificati
- [ ] ice_lance
- [ ] cold_snap
- [ ] ice_barrier (se influisce)
- [ ] Altri proc gelo (Fingers of Frost / Shatter / Winter's Chill ...)
- [ ] Rotazione Gelo + profilo `mage-gelo-lv60.simc`
- [ ] Commit + patch `passo-4C`

## Passo 5 — Pulizia (`PASSO-5-pulizia.md`)
- [ ] Rotazione per albero scelta in automatico
- [ ] Pulizia e controllo di stile
- [ ] Verifica completa (`prova-mago.ps1`, simulazioni lunghe, regressione Druido/Stregone)
- [ ] `RAPPORTO_FINALE.md`, patch `finale`, commit finale

## Blocchi aperti
(nessuno)
