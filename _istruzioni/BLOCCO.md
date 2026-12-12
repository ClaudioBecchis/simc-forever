# BLOCCO — Item non trovati nei dbc TBC

## Ice Lance SP Coefficient (PASSO 6)
**Problema:** Ice Lance DPE=917 troppo alto rispetto a Frostbolt DPE=673 (ratio 1.36x).
Ice Lance dovrebbe avere DPE inferiore o paragonabile a Frostbolt.

**Analisi DBC completata:** Ice Lance (id=1240047) ha `_sp_coeff=0` in DBC.
Tuttavia il danno effettivo è 844 (vs base 145), indicando scaling da spell power mancante o errato.

**Root cause:** Il metodo `average()` in `spell_data.cpp` usa `_m_coeff * spell_scaling(PLAYER_SPECIAL_SCALE8, 60)` per Ice Lance,
ma il `spell_power_mod.direct` rimane 0 (da `spelleffect_data.sp_coeff()`).

**Soluzione identificata:** Impostare `spell_power_mod.direct = 0.115` (WoWSims EV-0171) in `ice_lance_t`.

**Dettagli completi:** `D:\SimC-Forever\repo\_istruzioni/ice-lance-investigation.md`

**Stato:** ✅ APPLICATO. `spell_power_mod.direct = 0.115` in `ice_lance_t` (commit 49d9fd5).
Verificato: Ice Lance DPE=920, Frostbolt DPE=673, ratio 1.37x (stabile con SP=0).

## Mana Gems (Conjure Mana Agate/Jade/Citrine/Ruby)

**Motivo errato:** Il blocco precedente affermava che gli spell non esistevano
nei DBC. In realtà i 4 spell esistono:
  - Conjure Mana Agate:  759
  - Conjure Mana Jade:   3552
  - Conjure Mana Citrine:10053
  - Conjure Mana Ruby:   10054
Tutti presenti in sc_spell_data.inc (1.60).

**Osservazione:** Questi spell sono channelled (3s) e rigenerano mana (+1500%
mod power regen). Per implementarli serve una action_t dedicata che gestisca
il channel e la rigenerazione, oppure si può usare il pattern evocation_t
come riferimento.

**Stato:** da implementare come action_t dedicato (es. mana_gem_t) o
ignorarli se non utili per la rotazione.

## Wand / Shoot (Shoot action)

L'azione "shoot" (attacco con arco/fionda) richiede una struttura action_t
dedicata che gestisca:
- Tempo di cast fisso (~3s base, modificato da haste)
- Danno basato su attack power (non spell power)
- Possibili effetti proc (es. wand spells)

Non è ancora stato implementato il supporto per le wand spells (es.
`Arcane Explosion` no, ma `Wand Specialization` talent, `Devastating Wand`,
etc.).

**Stato:** bassa priorità, da implementare dopo i talenti principali.
