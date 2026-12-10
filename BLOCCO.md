# BLOCCO — Item non trovati nei dbc TBC

## Mana Gems (ID 42694–42697)

I 4 set di mana gem (Sapphire, Topaz, Star of Law, Eye of Regeneration) non
sono presenti nei dump WotLK SpellDataDump né nei dbc TBC (1.60) del binary
SimC. Non è possibile crearli come `buff_t` con `find_spell()` perché i loro
ID non esistono nel database spells del client TBC.

**Opzioni alternative (per futuro):**
- Creare il buff senza spell data (`spell_data_t::nil()`) e gestirlo manualmente
  con `trigger()` / `expire()` nel codice del giocatore
- Usare un item buff esistente (es. `Conjured Magnified Gem` spell ~16800) come
  placeholder per il trigger del buff
- Simulare l'effetto come stat flat (Intellect +X) in `init_base_stats()` senza
  il buff visuale

**Stato:** non implementato, bassa priorità rispetto ai talenti attivi.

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
