# Riferimento — come è scritto un modulo di classe (esempi veri dai moduli di Forever)

File da leggere per intero (nell'ordine): `engine/class_modules/sc_warlock.cpp` (354 righe, il più semplice),
poi `sc_druid.cpp` (1.527 righe: talenti, buff, proc) e `sc_priest.cpp` (946: canalizzati, Wand Specialization).
Qui sotto gli estratti più utili; i numeri di riga sono quelli di `c9171bd`.

## 1. Scheletro di un lanciatore con mana (`sc_warlock.cpp`)

```cpp
struct warlock_t final : public player_t
{
  warlock_t( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) :
    player_t( sim, WARLOCK, name, r ) {}

  resource_e primary_resource() const override { return RESOURCE_MANA; }

  std::string default_potion() const override { return warlock_apl::potion( this ); }
  std::string default_flask() const override  { return warlock_apl::flask( this ); }
  std::string default_food() const override   { return warlock_apl::food( this ); }

  action_t* create_action( util::string_view name, util::string_view options_str ) override;
  void init_action_list() override;
  void init_base_stats() override;
  void init_spells() override;

  struct { spell_ranks_t corruption; spell_ranks_t immolate; spell_ranks_t shadow_bolt; } rank;
};
```

Classe base per le azioni e incantesimo semplice (5 righe: costruttore + `parse_options`):

```cpp
template <class Base>
struct warlock_action_t : public parse_action_effects_t<Base>
{
private:
  using ab = parse_action_effects_t<Base>;
public:
  using base_t = warlock_action_t<Base>;
  template <typename... Args> warlock_action_t( Args&&... args ) : ab( std::forward<Args>( args )... ) {}
  warlock_t* p() { return debug_cast<warlock_t*>( this->player ); }
  const warlock_t* p() const { return debug_cast<const warlock_t*>( this->player ); }
};
using warlock_spell_t = warlock_action_t<spell_t>;

struct shadow_bolt_t : public warlock_spell_t
{
  shadow_bolt_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "shadow_bolt", player, player->rank.shadow_bolt.find_rank()->spell() )
  { parse_options( options_str ); }
};
```

`find_rank()` sceglie da solo il grado PIÙ ALTO disponibile al livello del personaggio (controlla
`spell->ok()`); per questo i gradi vanno elencati dal più basso al più alto.

## 2. Registrare le azioni, i gradi e la rotazione (`sc_warlock.cpp` righe 252-354)

```cpp
action_t* warlock_t::create_action( util::string_view name, util::string_view options_str )
{
  if ( name == "shadow_bolt" ) return new shadow_bolt_t( this, options_str );
  if ( name == "immolate" )    return new immolate_t( this, options_str );
  return player_t::create_action( name, options_str );
}

void warlock_t::init_base_stats()
{
  player_t::init_base_stats();
  base.attack_crit_chance = get_passive_player_value(0.02, "all_crit");
  base.spell_crit_chance  = get_passive_player_value(0.01701, "all_crit");
}

void warlock_t::init_spells()
{
  player_t::init_spells();
  rank.shadow_bolt = { this,
    spell_container_t().set_spell(   686 ),
    spell_container_t().set_spell(   695 ),
    /* ... un set_spell per ogni grado, dal più basso al più alto ... */
  };
  parse_all_class_passives();   // applica da solo gli effetti passivi di classe letti dai dati
  parse_all_passive_talents();  // applica da solo gli effetti dei talenti PASSIVI
}

void warlock_t::init_action_list()
{
  if ( !action_list_str.empty() ) { player_t::init_action_list(); return; }
  clear_action_priority_lists();
  warlock_apl::warlock( this );       // la rotazione sta in apl/warlock.cpp
  use_default_action_list = true;
  player_t::init_action_list();
}
```

Il valore di critico base del mago NON va inventato: leggilo dai dati (passivo di classe, `spell_query`) o,
se non c'è, dal Mago di WoWSims (`mage.go`), e segnalalo con un commento `TODO`.

**Attenzione ai gradi:** nelle tabelle di riferimento a volte un grado ha DUE id (per esempio Fire Blast
`1:2136` e `1:400618`). Uno è l'incantesimo che il giocatore lancia, l'altro è una variante o un effetto.
Distinguili con `spell_query=spell.id=<id>` (livello, costo, tempo di lancio, etichetta «Mage Spells») e
guarda come fa Stregone/Druido per lo stesso tipo di incantesimo; nel dubbio, scrivilo in `BLOCCO.md`.

## 3. Rotazione predefinita (`apl/warlock.cpp`)

```cpp
void warlock( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );
  precombat->add_action( "summon_imp" );
  default_->add_action( "immolate,if=!ticking|remains<2" );
  default_->add_action( "corruption,if=!ticking|remains<2" );
  default_->add_action( "shadow_bolt" );
}
```

## 4. Talenti, buff e proc (`sc_druid.cpp`)

Dichiarazione e ricerca di un talento (righe 66-90 e 221-250):

```cpp
struct talents_t { player_talent_t natures_grace; player_talent_t moonkin_form; /* ... */ } talent;
struct buffs_t   { buff_t* clearcasting; buff_t* natures_grace; /* ... */ } buff;

talent.moonkin_form = find_talent_spell( talent_tree::CLASS, "Moonkin Form" );
if ( talent.moonkin_form->ok() ) { /* il talento è attivo nel profilo */ }
```

Creazione dei buff (righe 1392-1400): `make_buff_fallback` crea il buff solo se la condizione è vera.

```cpp
buff.clearcasting  = make_buff_fallback( omen_of_clarity_buff->ok(), this, "clearcasting", omen_of_clarity_buff );
auto const natures_grace_buff = talent.natures_grace->ok() ? talent.natures_grace->effectN( 1 ).trigger()
                                                           : spell_data_t::not_found();
buff.natures_grace = make_buff_fallback( natures_grace_buff->ok(), this, "natures_grace", natures_grace_buff );
```

Un buff che consuma i lanci (Clearcasting, riga 497): nell'`execute()` della classe base delle azioni

```cpp
if ( this->data().affected_by( this->p()->buff.clearcasting->data() ) )
  this->p()->buff.clearcasting->expire();
```

Un proc agganciato al lancio di un altro incantesimo (riga 1463): `driver->spell_id, [ this ]( auto, auto, auto, auto ) { buff.clearcasting->trigger(); }`.
Un buff che modifica le azioni: `parse_effects( buff.natures_grace );` (riga 1482) e `action->parse_effects( buff.clearcasting );` (1494).

## 5. Azioni di buff (`sc_druid.cpp` righe 859-895)

```cpp
struct mark_of_the_wild_t : public druid_spell_t
{
  mark_of_the_wild_t( druid_t* player, std::string_view options_str )
    : druid_spell_t( "mark_of_the_wild", player, player->rank.mark_of_the_wild.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful    = false;
    background = sim->overrides.mark_of_the_wild != 0;   // già fornito dal raid: non va lanciato
  }
  void execute() override { druid_spell_t::execute(); p()->buff.mark_of_the_wild->trigger(); }
};
```

(`Arcane Intellect` del Mago segue lo stesso schema; guarda se `sim->overrides` ha già `arcane_intellect`.)

## 6. Incantesimi canalizzati

Hurricane del Druido (`sc_druid.cpp` righe 780-810): `channeled = true; tick_action = new hurricane_tick_t( player );`
dove `hurricane_tick_t` è un'azione di danno `background = dual = true; aoe = -1;`. Altri esempi: Penance
nel Sacerdote (`sc_priest.cpp` righe 595-700). Arcane Missiles e Blizzard seguono questo modello.

## 7. Cosa NON trovi ancora in nessun modulo

- **Wand (Shoot):** nel Sacerdote c'è solo il talento «Wand Specialization» e un commento
  «Apply to the wand auto attack once implemented»: nessun modulo ha ancora il colpo con la bacchetta. È una
  voce a bassa priorità (vedi `PASSO-3-meccaniche.md`).

## 8. Prove veloci di una singola azione

`simc.exe profiles\Mage\<profilo>.simc actions=fire_blast iterations=500 threads=4` esegue solo quell'azione;
`log=1 iterations=1 max_time=30 threads=1` stampa gli eventi; `debug=1` stampa anche perché un'azione non è
pronta («ready() failed ...»). È così che si è trovato il difetto del Druido.
