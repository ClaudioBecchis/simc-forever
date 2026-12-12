# Analisi Completa — Mago (SimulationCraft Forever 1.60.1.71346)

> Generata dal passo 0. Tutti i dati provengono da `simc.exe "spell_query=..."` o dai file RIFERIMENTO.

---

## 1. Incantesimi — Classificazione per priorità

### 1.1 Attacchi principali (MAIN)

| Nome | ID grado 1 | Liv | Gradi (rango:id(liv)) | Mana | Cast | GCD | Note |
|---|---|---|---|---|---|---|---|
| **Fireball** | 133 | 1 | 1:133(1)..12:25306(60) | 410 | 3.5s | 1.5s | DMG fuoco principale |
| **Frostbolt** | 116 | 4 | 1:116(4)..11:25304(60) | 290 | 3s | 1.5s | DMG gelo + slow |
| **Arcane Blast** | 18091 | 35 | 0:18091(35)..5:1239700(60) | — | 1.5s | 1.5s | DMG arcano. Riga 0 = spell 1.60 (level-scaling). Riga 0:18091 è grade 0 al lv35 |
| **Scorch** | 2948 | 22 | 1:2948(22)..7:10207(58) | 150 | 1.5s | 1.5s | DMG fuoco. Richiede target Burning (Frozen/Scorch/Fire Blast) |
| **Frostfire Bolt** | 401502 | 40 | 0:401735(1),1:401502(40),2:1237312(50),3:1237313(60) | 370 | 3s | 1.5s | DMG frostfire. Slow + DoT. Counted as BOTH Frost and Fire |
| **Pyroblast** | 11366 | 20 | 1:11366(20)..8:18809(60) | 440 | 6s | 1.5s | DMG fuoco enorme. Instant se Hot Streak attivo |

### 1.2 Attacchi secondari / canalizzati (SECONDARY / CHANNEL)

| Nome | ID grado 1 | Liv | Gradi | Mana | Durata | Tick | Note |
|---|---|---|---|---|---|---|---|
| **Arcane Missiles** | 5143 | 8 | 1:5143(8)..8:25346(60) | 85 | 3s | ~3 tick | Channelled. Missiles grants chance for next AM free. Missile Barrage talent refreshes |
| **Blizzard** | 10 | 20 | 1:10(20)..6:1279949(60) | — | — | — | Channelled AoE. Slow + DMG gelo |

### 1.3 Burst / utility offensive (BURST / UTILITY)

| Nome | ID grado 1 | Liv | Gradi | Mana | Cast | GCD | Note |
|---|---|---|---|---|---|---|---|
| **Arcane Wrath** | 1326079 | 25 | 1:1326079(25)..4:1326082(60) | 395 | 3.5s | 1.5s | Cooldown 6s. DMG arcano |
| **Fire Blast** | 2136 | 6 | 1:2136(6)..7:400623(54) | 340 | — | 1.5s | Instant. DMG fuoco. Rank 0:1213317(40) = trigger/buff |
| **Frostfire Bolt** | 401502 | 40 | vedi sopra | 370 | 3s | 1.5s | Alternativa a Fireball/Frostbolt con slow e DoT |
| **Blast Wave** | 11113 | 30 | 1:11113(30)..5:13021(60) | 545 | — | — | AoE knockback |
| **Living Bomb** | 400613 | — | 1:400613(1),2:400614(1) | — | — | — | DOT esplosivo (fire tree) |
| **Living Flame** | 401556 | — | 1:401556(1) | — | — | — | Spellfire. Da Living Bomb (fire tree) |
| **Deep Freeze** | 428739 | 60 | 1:428739(60) | — | — | 1.5s | Instant. Stun + applica Frozen (per Ice Lance) |
| **Ice Lance** | 1312002 | 20 | 0:401732(1),1:1312002(20)..6:1240047(56) | 160 | — | 1.5s | Instant. DMG gelo x4 se target Frozen |
| **Frost Nova** | 122 | 10 | 1:122(10)..4:10230(54) | 145 | — | — | CC. Freeze target + adjacent |

### 1.4 Utility / mobilità / difesa

| Nome | ID | Liv | Mana | Durata | Note |
|---|---|---|---|---|---|
| **Blink** | 1953 | 20 | — | — | Teleport 12 yards. Instant |
| **Invisibility** | 885 | 99 | — | 12s | Remove all aggro. Cooldown lungo |
| **Ice Barrier** | 11426 | 40 | 480 | — | Buff absorb. Rank 1:11426(40)..4:13033(58) |
| **Mana Shield** | 1463 | 20 | 140 | — | Assorbe danno con mana |
| **Evocation** | 12051 | 20 | — | 8s | Channel. 1500% mana regen + allow mana regen while casting |
| **Conjure Food/Water** | 587/5504 | 6/4 | 705/845 | — | Summon consumables |
| **Frost Armor / Ice Armor / Mage Armor** | 168/7302/6117 | 1/30/34 | 170/500/490 | — | Passive armor buffs |
| **Fire Ward / Frost Ward** | 543/6143 | 20/22 | 320 | — | Chance to absorb fire/frost damage |
| **Counterspell** | 2139 | 24 | — | — | Interrupt cast. Improved Counterspell talent |
| **Khadgar's Unlocking** | 491 | 18 | 220 | 10s | Unlock a locked item |
| **Sleep** | 700 | 8 | 90 | — | CC |

### 1.5 Passive / buff / proc

| Nome | ID | Liv | Tipo | Note |
|---|---|---|---|---|
| **Clearcasting** | 12536 | 10 | Buff | -100% mana cost next Frost/Arcane spell. Triggered by Arcane Concentration |
| **Hot Streak** | 48108 | 1 | Buff | Next Pyroblast instant. Trigger: 2 spell crits in a row (Fireball/Fire Blast/Scorch/Living Bomb/Frostfire Bolt) |
| **Heating Up** | 400624 | 1 | Talent-grant | Talent fire tree. Triggers Hot Streak |
| **Fingers of Frost** | 400647 | 1 | Talent-grant | Frost tree. Chill effects grant buff (max 2 stacks, 15s duration). Next Ice Lance instant (treats target as Frozen) |
| **Arcane Brilliance** | 23028 | 56 | Buff | +31 Int to raid. 3600s duration |
| **Arcane Intellect** | 1459 | 1 | Buff | +2 Int to target. Rank up to 5:10157(56). Duration 3600s |
| **Shoot** | 5019 | 1 | Ranged | Wand attack. Physical DMG. Last action in rotation |

---

## 2. Talenti — Classificazione per albero

### 2.1 Albero Arcano (colonne 1-4)

| Col | Riga | Talento | Rank | Spell ID | Tipo | Effetto |
|---|---|---|---|---|---|---|
| 1 | 1 | Wand Specialization | 2 | 6057 | PASSIVO | +13%/+25% wand damage |
| 1 | 2 | Improved Channeling | 5 | 11237 | PASSIVO | -2%/4%/6%/8%/10% channel cast time, -2%/4%/6%/8%/10% channel mana cost |
| 1 | 3 | Arcane Geometry | 2 | 11247 | PASSIVO | -2%/4% cast time for Arcane Blast, Arcane Missiles, Arcane Wrath |
| 1 | 4 | Arcane Shielding | 2 | 11252 | PASSIVO | -2%/4% damage taken from spells and effects |
| 2 | 1 | Magic Absorption | 2 | 29441 | PASSIVO | Chance to absorb next spell |
| 2 | 3 | Arcane Impact | 3 | 11242 | PROC-BUFF | Spell hits grant 3/6/9% haste for 10s (max 3 stacks, 1s rec) |
| 2 | 4 | Improved Counterspell | 2 | 11255 | PASSIVO | Spell hits stun 3s if target started casting within 8s. Reduced by Improved Counterspell |
| 2 | 5 | Presence of Mind | 1 | 12043 | AZIONE | Next spell instant cast. CD 30s. Rank 1 = spell |
| 2 | 7 | Arcane Power | 1 | 12042 | AZIONE | +30% spell power for 12s. Rank 1 = spell |
| 3 | 1 | Arcane Resilience | 3 | 28574 | PASSIVO | -2%/4%/6% chance to be hit by Arcane spells |
| 3 | 2 | Arcane Concentration | 5 | 11213 | PROC-BUFF | 16%/20%/24%/28%/32% chance per spell hit to trigger Clearcasting |
| 3 | 4 | Arcane Meditation | 3 | 18462 | PASSIVO | Regenerate 5%/10%/15% mana while casting |
| 3 | 5 | Arcane Mind | 5 | 11232 | PASSIVO | +2%/4%/6%/8%/10% max mana |
| 3 | 6 | Arcane Instability | 3 | 15058 | PROC-BUFF | +2%/4%/6% spell power when below 50% mana, +4%/8%/12% when above 50% |
| 4 | 2 | Missile Barrage | 2 | 400588 | PASSIVO | Arcane Missiles: 25%/50% chance for 2 additional missiles |
| 4 | 3 | Arcane Blast (talent) | 1 | 400574 | PASSIVO | Arcane Blast: -5% mana cost per stack (max 4 stacks, -20%). Each cast also increases damage by 10% (max 4 stacks) |
| 4 | 4 | Arcane Wrath (talent) | 1 | 1326079 | AZIONE (talent-grant) | Unlocks Arcane Wrath spell. Rank 1 = grant |

### 2.2 Albero Fuoco (colonne 5-8)

| Col | Riga | Talento | Rank | Spell ID | Tipo | Effetto |
|---|---|---|---|---|---|---|
| 5 | 2 | Ignite | 5 | 11119 | PASSIVO | Fire spells have 2%/4%/6%/8%/10% chance to apply Ignite DoT (3s, 30%/35%/40%/45%/50% SP per tick) |
| 5 | 3 | Burning Soul | 3 | 11083 | PASSIVO | Fire spells cannot be interrupted |
| 5 | 4 | Improved Scorch | 3 | 11095 | PASSIVO | -10%/20%/30% cast time for Scorch |
| 6 | 1 | Incineration | 5 | 18459 | PASSIVO | Fire spells deal +1%/2%/3%/4%/5% more damage to targets affected by your Fire spells |
| 6 | 2 | Flame Throwing | 2 | 11100 | PASSIVO | Fire spells have 10%/20% chance to reduce cast time of next Fireball/Frostfire Bolt by 0.5s |
| 6 | 3 | Improved Flamestrike | 3 | 11108 | PASSIVO | Flamestrike damage +5%/10%/15% |
| 6 | 4 | Improved Fire Ward | 2 | 11094 | PASSIVO | Fire Ward absorb +15%/30% |
| 6 | 5 | Critical Mass | 3 | 11115 | PASSIVO | Fire spell critical chance +3%/6%/9% |
| 6 | 7 | Combustion | 1 | 11129+28682 | AZIONE | +60% fire spell crit chance for 20s. Each fire crit reduces remaining cooldown by 2s |
| 7 | 1 | Accelerant | 5 | 11069 | PASSIVO | Fire spells have 3%/6%/9%/12%/15% chance to reduce cast time of next Fireball by 0.2/0.4/0.6/0.8/1.0s |
| 7 | 2 | Impact | 3 | 11103 | PASSIVO | Fire spells have 5%/10%/15% chance to stun for 3s |
| 7 | 3 | Pyroblast | 1 | 11366 | AZIONE (talent-grant) | Unlocks Pyroblast spell |
| 7 | 4 | Heating Up | 1 | 400624 | PROC-BUFF (talent) | 15% chance per Fire spell to trigger Hot Streak (instant Pyroblast) |
| 7 | 5 | Blast Wave | 1 | 11113 | AZIONE (talent-grant) | Unlocks Blast Wave (AoE knockback) |
| 7 | 6 | Fire Power | 3 | 11124 | PASSIVO | Fire spell damage +3%/6%/9% |
| 8 | 3 | Improved Fire Blast | 2 | 11078 | PASSIVO | Fire Blast: -0.25s cast time per rank. Rank 1: 1.25s, Rank 2: 1.0s |
| 8 | 4 | Master of Elements | 3 | 29074 | PASSIVO | Fire spells have 10%/20%/30% chance for next Fireball/Frostfire Bolt to be instant |

### 2.3 Albero Gelo (colonne 9-12)

| Col | Riga | Talento | Rank | Spell ID | Tipo | Effetto |
|---|---|---|---|---|---|---|
| 9 | 1 | Frost Warding | 2 | 11189 | PASSIVO | +20%/40% armor/resist from Frost Armor/Ice Armor. Frost Ward absorbs +25%/50% more |
| 9 | 2 | Ice Shards | 5 | 11207 | PASSIVO | Frost spell critical damage +5%/10%/15%/20%/25% |
| 9 | 3 | Frost Channeling | 3 | 11160 | PASSIVO | -2%/4%/6% channel cast time, -2%/4%/6% channel mana cost |
| 9 | 4 | Arctic Reach | 2 | 16757 | PASSIVO | Frost spell range +5/10 yards |
| 9 | 5 | Improved Cone of Cold | 3 | 11190 | PASSIVO | Cone of Cold slow +10%/20%/30% |
| 10 | 1 | Improved Frostbolt | 5 | 11070 | PASSIVO | -0.02/0.04/0.06/0.08/0.10s cast time per rank for Frostbolt |
| 10 | 2 | Frostbite | 3 | 11071 | PASSIVO | Frost spell critical chance +3%/6%/9%. Critical hits slow target by 30% for 3s |
| 10 | 3 | Improved Blizzard | 3 | 11185 | PASSIVO | Blizzard slows movement by 5%/10%/15% more and damage +5%/10%/15% |
| 10 | 4 | Ice Block | 1 | 11958 | AZIONE | Block all damage for 10s. Cannot act. CD 120s |
| 10 | 5 | Cold Snap | 1 | 12472 | AZIONE | Resets cooldowns of all Frost spells |
| 10 | 7 | Ice Barrier | 1 | 11426 | AZIONE (talent-grant) | Unlocks Ice Barrier (absorb buff) |
| 11 | 1 | Precision | 3 | 29438 | PASSIVO | Spell critical chance +1%/2%/3% |
| 11 | 2 | Improved Frost Nova | 2 | 11165 | PASSIVO | Frost Nova freeze duration +1/2s |
| 11 | 3 | Ice Lance | 1 | 1312002 | AZIONE (talent-grant) | Unlocks Ice Lance (instant, 4x dmg if target Frozen) |
| 11 | 5 | Fingers of Frost | 2 | 400647 | PROC-BUFF (talent) | Chill effects 15% chance to grant Fingers of Frost (max 2 stacks, 15s). Next Ice Lance instant + treats target as Frozen |
| 11 | 6 | Winter's Chill | 5 | 11180 | PASSIVO | Frost spells slow movement speed by 2%/4%/6%/8%/10% |
| 12 | 2 | Permafrost | 3 | 11175 | PASSIVO | Frozen targets take +2%/4%/6% damage from all sources |
| 12 | 4 | Shatter | 3 | 11170 | PASSIVO | Frozen targets take +10%/20%/30% damage from all spells and effects |

---

## 3. Riepilogo classificazioni

### 3.1 Talenti per tipo

**AZIONE** (spell con cast/azione propria, va creata una action_t):
- Presence of Mind (12043) — instant cast buff
- Arcane Power (12042) — 12s buff
- Arcane Wrath (1326079) — 3.5s cast spell
- Combustion (11129+28682) — 20s buff
- Pyroblast (11366) — 6s cast spell
- Blast Wave (11113) — instant AoE
- Ice Block (11958) — 10s invulnerability
- Cold Snap (12472) — CD reset
- Ice Barrier (11426) — absorb buff
- Ice Lance (1312002) — instant spell

**PROC-BUFF** (talent che applica un buff triggerabile):
- Arcane Impact (11242) — haste buff
- Arcane Concentration (11213) — triggers Clearcasting
- Heating Up (400624) — triggers Hot Streak
- Fingers of Frost (400647) — grants FOF buff

**PASSIVO** (modificatore/statistica, non ha spell da registrare):
- Tutti gli altri talenti (Wand Specialization, Arcane Subtlety, Arcane Geometry, Arcane Shielding, Magic Absorption, Improved Counterspell, Arcane Resilience, Arcane Meditation, Arcane Mind, Arcane Instability, Missile Barrage, Arcane Blast, Ignite, Burning Soul, Improved Scorch, Incineration, Flame Throwing, Improved Flamestrike, Improved Fire Ward, Critical Mass, Accelerant, Impact, Fire Power, Improved Fire Blast, Master of Elements, Frost Warding, Ice Shards, Frost Channeling, Arctic Reach, Improved Cone of Cold, Improved Frostbolt, Frostbite, Improved Blizzard, Precision, Improved Frost Nova, Winter's Chill, Permafrost, Shatter, Improved Channeling)

### 3.2 Spells dubbie — Verifica

| Spell | Risultato | ID principale | Note |
|---|---|---|---|
| Arcane Blast | ✅ Esiste | 18091 (r0), 400574 (talent) | Rank 0 = 1.60 level-scaling. Talent 400574 sblocca il spell |
| Arcane Wrath | ✅ Esiste | 1326079 | Rank 1 al lv25, fino a lv60. Talent-grant |
| Frost Blast | ✅ Esiste (RIFERIMENTO) | 2136 (r1), 1213317 (r0) | Rank 0:1213317(40) = trigger/buff. Rank 1 al lv6 |
| Frostfire Bolt | ✅ Esiste | 401502 | Rank 1 al lv40, 2 al lv50, 3 al lv60 |
| Hot Streak | ✅ Esiste | 48108 | Buff. Triggered by Heating Up talent |
| Fingers of Frost | ✅ Esiste | 400647 (talent) / 400669 (buff) | Talent-grant. Chill effects trigger buff |
| Clearcasting | ✅ Esiste | 12536 | Buff -100% mana cost. Triggered by Arcane Concentration |
| Shoot | ✅ Esiste | 5019 | Ranged wand attack. Physical |
| Arcane Brilliance | ✅ Esiste | 23028 | Raid buff +31 Int. Lv56 |
| Arcane Charge | ❌ NON esiste | — | Non trovata. Potrebbe essere implementata diversamente |

### 3.3 Pattern chiave dal codice di riferimento

1. **Classe**: `struct mage_t final : public player_t { ... mage_t(sim_t* s, sv n, race_e r=RACE_NONE) : player_t(s,MAGE,n,r){} }`
2. **Action struct**: `struct mage_action_t : public parse_action_effects_t<mage_action_t> { ... }`
3. **Spell registration**: `init_spells()` registra `spell_ranks_t` con `find_rank()` poi `parse_all_passive_talents()`
4. **Action registration**: `create_action(sv name, sv opts)` matcha il nome e ritorna new action
5. **APL**: `mage.cpp`/`mage.hpp` con funzioni `potion()`, `flask()`, `food()`, `rune()`, `temporary_enchant()`, e lista d'azione
6. **Clearcasting consumption**: `if (data().affected_by(p()->buff.clearcasting->data())) p()->buff.clearcasting->expire();`
7. **Channelled spells**: `channeled = true; tick_action = new nome_tick_t(player);`
8. **Talent spell registration**: `find_talent_spell(talent_tree::CLASS, "Nome")`
9. **get_action pattern** (da druid.cpp): template per evitare duplicati di azioni background

### 3.4 Ordine di implementazione (da Passo 1 in poi)

1. **Passo 1 — Scheletro**: struct mage_t con metodi, struct mage_action_t, forward declarations
2. **Passo 2 — Spells**: init_spells() con tutti i spell_ranks_t e parse_all_passive_talents()
3. **Passo 3 — Azioni base**: create_action() per Fireball, Frostbolt, Arcane Blast, Scorch, Frostfire Bolt, Fire Blast
4. **Passo 4 — Spell effects**: execute() per ogni spell con damage formula, proc Clearcasting
5. **Passo 5 — Talenti**: implementare talent-grant (Presence of Mind, Arcane Power, ecc.) e proc-buff (Heating Up, Fingers of Frost, Arcane Concentration)
6. **Passo 6 — Channelled**: Arcane Missiles, Blizzard
7. **Passo 7 — APL**: warlock() style action priority list
8. **Passo 8 — Testing**: profili di prova, verifica danni, ottimizzazione
