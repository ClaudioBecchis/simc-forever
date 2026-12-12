# BLOCCO — Item non trovati nei dbc TBC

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
