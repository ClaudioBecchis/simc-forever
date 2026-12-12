# Revisione Modulo Mago — Stato e Issue Trovate

**Data:** 2026-12-12  
**Branch:** `mage-module` — 8 commit, build OK (`FINE_BUILD_0`)

---

## 1. Architettura generale

### File modificati
| File | Righe | Cosa fa |
|------|-------|---------|
| `sc_mage.hpp` | +29 | Campi talenti (combustion, heating_up, ice_lance, ecc.), buff members, frozen_target flag, metodi proc |
| `sc_mave.cpp` | ~1500 total | Tutti i spell structs, execute(), talent detection, APL routing, proc drivers |
| `apl/mage.cpp` | 194 | Rotazioni Fire/Frost/Arcane con spec auto-detection |

### Pattern usati
- **Spell execute()**: Ogni spell struct sovrascrive `execute()` per chiamare `spell_t::execute()` + logica talento
- **Proc drivers**: `special_effect_t` + `callbacks.register_callback_*` + `dbc_proc_callback_t` (pattern Druid/Priest)
- **Talent detection**: `find_talent_spell( talent_tree::CLASS, spell_id )` — cerca nel DBC trait con `id_spell == spell_id`
- **APL routing**: `mage_apl::mage()` → controlla `talent_combustion.ok()` → Fire / Frost / Arcane

---

## 2. Spell implementati (con execute())

### 🔥 Fuoco
| Spell | Execute() — Logica talento | OK? |
|-------|---------------------------|-----|
| fireball | Improved Scorch debuff, Shatter +crit, Heating Up on crit, MoE mana refund, Clearcasting | ✅ |
| scorch | Improved Scorch debuff, Heating Up on crit, MoE mana refund, Clearcasting | ✅ |
| **fire_blast** | **BUG: RESULT_CRIT check dentro block RESULT_HIT (dead code)** | ❌ |
| fireball_ao / frostbolt_ao / scorch_ao / blizzard / cone_of_cold_ao | Clone execute() con logica spec-specifica | ✅ |

### 🧊 Gelo
| Spell | Execute() — Logica talento | OK? |
|-------|---------------------------|-----|
| frostbolt | MoE mana refund, Winter's Chill debuff, Shatter +crit, FoF trigger, Clearcasting | ✅ |
| cone_of_cold / blizzard / frostfire_bolt / cone_of_cold_ao | Clone execute() con logica spec-specifica | ✅ |
| **ice_lance** | +300% dmg su frozen_target, decrementa FoF charge dopo uso | ✅ (ma problema sequenza) |

### 🔮 Arcano
| Spell | Execute() — Logica talento | OK? |
|-------|---------------------------|-----|
| arcane_blast | Combo counter logic via `buff.arcane_blast_stacks` | ✅ |
| arcane_missiles / arcane_wrath | Filler senza logica talento specifica | ✅ |

### ⏱️ Cooldown / Utility
| Spell | Implementazione | OK? |
|-------|-----------------|-----|
| **combustion** | Resetta `combustion_crit_count`, spell_t::execute() applica buff+cooldown | ✅ (parziale) |
| pyroblast | Hot Streak consumption via `buff.hot_streak->expire()` prima del cast | ⚠️ (see issues) |
| presence_of_mind | execute_time_flat_modifier() → -999s se buff up; cooldown check | ✅ |
| arcane_power | Costo mana ×1.3 quando buff active; spell_t::execute() gestisce buff+CD | ✅ |
| cold_snap | Resetta CD di tutti gli incantesimi SCHOOL_FROST (escluso Cold Snap stesso) | ✅ |
| ice_barrier | Rank selection level-based, prevent re-cast if already up | ✅ |

---

## 3. Proc handlers implementati

| Handler | Chiamato da | Logica | OK? |
|---------|-------------|--------|-----|
| `proc_heating_up()` | fireball, scorch, pyroblast (su crit) | consecutive_fire_crits++ → at 2: trigger Hot Streak | ✅ |
| `proc_fire_blast_extra_stack()` | fire_blast (su hit non-crit) | consecutive_fire_crits++ → at 2: trigger Hot Streak | ⚠️ mai chiamato (dead code path) |
| `proc_master_of_elements(mana_base)` | fireball, frostbolt, scorch, pyroblast (su crit) | resource_gain(MANA, mana_base * 0.1 * rank) | ✅ |
| `trigger_fingers_of_frost()` | frostbolt | Se FoF non pieno: trigger() + frozen_target=true | ✅ |
| `proc_winters_chill(target)` | frostbolt (su hit) | frozen_target = true | ✅ |
| `proc_improved_scorch(target)` | fireball, scorch (su hit) | Stack Fire Vulnerability debuff | ⚠️ placeholder vuoto |
| `proc_frostbite(target)` | frostbite driver | frozen_target=true; freeze_chance calcolato ma non modellato | ✅ (parziale) |
| `proc_clearcasting()` | fireball, scorch, frostbolt | 2%/rank chance → trigger clearcasting buff | ✅ |

---

## 4. 🔴 BUG TROVATI

### Bug #1: fire_blast_t::execute() — Dead code branch (LINEA ~176)
```cpp
if ( p->buff.talent_heating_up.ok() && this->execute_state->result == RESULT_HIT )
{
  if ( this->execute_state->result == RESULT_CRIT )   // ❌ MAI ESEMPLIFICATO
    p->proc_heating_up();
  else
    p->proc_fire_blast_extra_stack();
}
```

**Problema:** La condizione esterna verifica `RESULT_HIT`, ma quella interna cerca `RESULT_CRIT`. In SimC, `RESULT_HIT` e `RESULT_CRIT` sono mutuamente esclusivi → il branch `proc_heating_up()` è **inaccessibile**.

**Correzione richiesta:**
```cpp
if ( p->buff.talent_heating_up.ok() )
{
  if ( this->execute_state->result == RESULT_CRIT )
    p->proc_heating_up();
  else if ( this->execute_state->result == RESULT_HIT )
    p->proc_fire_blast_extra_stack();
}
```

### Bug #2: ice_lance_t::execute() — Sequenza frozen_target (LINEA ~507-517)
```cpp
if ( p->frozen_target )  // ← Controlla flag
  this->base_dd_multiplier *= 4.0;

spell_t::execute();       // ← Cast spell, può fallire?

if ( p->frozen_target && p->buff.fingers_of_frost && p->buff.fingers_of_frost->up() )
{
  p->buff.fingers_of_frost->decrement();
  p->frozen_target = false;  // ← Reset dopo cast
}
```

**Problema:** Se il target non è più frozen quando Ice Lance viene lanciato (es. debuff expired tra i tick), `base_dd_multiplier` viene comunque moltiplicato ma la charge FoF non viene consumata perché il flag è già false. In pratica, si potrebbe ottenere +300% danno senza consumare FoF.

**Correzione richiesta:** Controllare e resettare `frozen_target` PRIMA di applicare il moltiplicatore:
```cpp
if ( p->frozen_target && p->buff.fingers_of_frost && p->buff.fingers_of_frost->up() )
{
  this->base_dd_multiplier *= 4.0;
  p->buff.fingers_of_frost->decrement();
  p->frozen_target = false;
}
else if ( p->frozen_target )
{
  this->base_dd_multiplier *= 4.0;
  p->frozen_target = false;
}

spell_t::execute();
```

---

## 5. ⚠️ NOTE / PARZIALMENTE IMPLEMENTATE

### Pyroblast + Hot Streak (LINEA ~439-441)
```cpp
if ( p->buff.hot_streak && p->buff.hot_streak->up() )
  p->buff.hot_streak->expire();
```
**Problema:** `hot_streak->expire()` rimuove il buff. Dopo questo, se Pyroblast fa crit (execute_state dopo spell_t::execute()), non può triggerare Heating Up perché Hot Streak è già gone. Ma in realtà funziona: il controllo `execute_state->result == RESULT_CRIT` non dipende dal buff, quindi va bene.

**Tuttavia:** Quando si usa Pyroblast su Hot Streak (istantaneo), dovrebbe ancora contare per Heating Up se fa crit. Attualmente sì — il check è DOPO expire() ma controlla execute_state, non il buff. **OK.**

### Combustion — consumo crits (LINEA ~465-489)
```cpp
void execute() override
{
    p->buff.combustion_crit_count = 0;  // Resetta contatore
    spell_t::execute();                   // Applica buff + CD
}
```

**Problema:** `combustion_crit_count` viene resettato all'attivazione ma non viene mai decrementato quando i fire spells fanno crit durante il buff. Il DBC spell 11129 ha max 3 stacks che si consumano automaticamente — la logica di consumo dovrebbe essere gestita dal DBC, non manualmente.

**Verifica:** Controllare se il DBC spell 11129 gestisce il consumo dei stack tramite un "Cooldown On Event" o simile. Se sì, `combustion_crit_count` è ridondante. Altrimenti serve un handler che decrements lo stack quando fire spells crittano con Combustion attivo.

### Improved Scorch — placeholder vuoto (LINEA ~1416)
```cpp
void mage_t::proc_improved_scorch( player_t* target )
{
  // Il danno bonus è applicato dai dati passivi (ParseStatic)
  // Il debuff visualizzato è gestito dal DBC
}
```
**Nota:** Se il DBC gestisce il Fire Vulnerability debuff tramite trait effects, questo è OK. Altrimenti serve implementare un actual debuff application.

### Frostbite freeze chance (LINEA ~1360-1365)
```cpp
double freeze_chance = 0.15 * buff.talent_ice_shock.rank();
// Non modellato: i boss sono immuni al freeze
```
**Nota:** Documentato come non modellato per i boss. OK per ora.

---

## 6. 🔒 BLOCCO ATTUALE — Talent detection spec-based

### Problema
`spec=fire` + `class_talents=130528:5/...` → APL vuota (nessun talento rilevato).

### Causa
Il nuovo sistema DBC usa `id_trait_node_entry` (es. 130527) come chiave, ma i talenti hanno `id_spell` diversi dagli spell ID classic WoW:

| Talento | Spell ID classico | Trait Node Entry | id_spell nel DBC | class_talents attuale | Rilevato? |
|---------|-------------------|------------------|-------------------|----------------------|-----------|
| Arcane Power | 12042 | **130527** | 12042 ✅ | 130527:5 | ✅ |
| Presence of Mind | 12043 | **130530** | 12043 ✅ | 130530:5 | ✅ |
| Combustion | 11129 | **130510** | 11129 ✅ | ❌ NON IN LISTA | ❌ |
| Heating Up | 400624 | **130515** | 400624 ✅ | ❌ NON IN LISTA | ❌ |
| Fingers of Frost | 400647 | **130493** | 400647 ✅ | ❌ NON IN LISTA | ❌ |

### Soluzioni possibili
1. **Aggiungere i trait node corretti ai class_talents:** `class_talents=.../130510:1/130515:1/...`
2. **Aggiungere opzione `rotation=`** in mage_t per routing esplicito (bypassa talent detection)
3. **Usare `spec=fire` come fallback** se nessun talento Fire è rilevato

---

## 7. Prossimi passi raccomandati

### Immediato (pronto per commit)
1. **[Bug #1]** Fissare fire_blast_t::execute() — dead code branch
2. Compilare e testare con `prova-mago.ps1`
3. Commit del fix

### Post-fix
4. Valutare se fissare ice_lance sequenza (Bug #2)
5. Verificare Combustion stack consumption (è gestito dal DBC?)
6. Risolvere il blocco talent detection (opzione 1, 2 o 3)
7. Creare profili Fire/Frost test
