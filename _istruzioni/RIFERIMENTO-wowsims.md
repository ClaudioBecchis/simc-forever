# Riferimento — il Mago di WoWSims (solo per capire le MECCANICHE)

Il simulatore WoWSims di Forever ha già il Mago completo, in Go, in `D:\wowsim-forever-setbonus\sim\mage\`
(copia pulita del repo upstream `wowsims/forever`, commit `87ce9ed`). **Leggilo per capire come funziona una
meccanica; i numeri (ID, costi, coefficienti) si leggono sempre da `simc.exe "spell_query=..."`.**
Non copiare il codice: è un altro linguaggio e un'altra architettura.

| Argomento | File WoWSims |
|---|---|
| Struttura generale, risorse, statistiche | `mage.go`, `talents.go` |
| Fireball, Frostbolt, Scorch, Frostfire Bolt, Pyroblast | `fireball.go`, `frostbolt.go`, `scorch.go`, `frostfire_bolt.go`, `pyroblast.go` |
| Fire Blast, Frost Nova, Cone of Cold, Blast Wave, Flamestrike | `fire_blast.go`, `frost_nova.go`, `cone_of_cold.go`, `blast_wave.go`, `flamestrike.go` |
| Blizzard, Arcane Explosion, Arcane Missiles | `blizzard.go`, `arcane_explosion.go`, `arcane_missiles.go` |
| Arcane Blast, Arcane Charge, Arcane Wrath | `arcane_blast.go`, `arcane_charge.go`, `arcane_wrath.go` |
| Cooldown | `arcane_power.go`, `combustion.go`, `presence_of_mind.go`, `cold_snap.go` |
| Difensivi e utilità | `ice_barrier.go`, `ice_block.go`, `blink.go`, `defensives.go`, `armors.go` |
| Ice Lance | `ice_lance.go` |
| Mana: Evocation e gemme | `evocation.go`, `mana_gems.go` |
| Talenti per albero | `talents_arcane.go`, `talents_fire.go`, `talents_frost.go` |
| Oggetti specifici del Mago | `items.go`, `item_weapons.go` |
| Test e risultati di riferimento | `mage_test.go`, `TestArcane.results`, `TestFire.results`, `TestFrost.results`, `TestFFB.results` |

**Preset di talenti** (per costruire profili di prova realistici per ogni albero):
`D:\wowsim-forever-setbonus\ui\specs\mage\dps\presets.ts`.

**Nota:** WoWSims ha alcuni incantesimi che nell'elenco dell'issue #43 non compaiono (Arcane Blast,
Arcane Charge, Arcane Wrath, Blink, armature). Prima di implementarli controlla con
`simc.exe "spell_query=spell.name=arcane_blast"` che esistano davvero nei dati di SimC Forever: se non
esistono, non vanno scritti.
