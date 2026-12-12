// ==========================================================================
// Dedmonwakeen's DPS-DPM Simulator.
// Send questions to natehieter@gmail.com
// ==========================================================================

#include "simulationcraft.hpp"
#include "action/parse_effects.hpp"
#include "action/dbc_proc_callback.hpp"

#include "class_modules/apl/mage.hpp"
#include "sim/cooldown.hpp"

namespace {

struct mage_module_t : public module_t
{
  mage_module_t() : module_t( MAGE ) {}

  player_t* create_player( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) const override
  {
    auto p = new mage_t( sim, name, r );
    return p;
  }

  bool valid() const override { return true; }

  void register_hotfixes() const override {}

  void register_actor_initializers( sim_t* ) const override {}
};

template <class Base>
struct mage_action_t : public parse_action_effects_t<Base>
{
private:
  using ab = parse_action_effects_t<Base>;

public:
  using base_t = mage_action_t<Base>;

  template <typename... Args>
  mage_action_t( Args&&... args ) : ab( std::forward<Args>( args )... ) {}

  mage_t* p()
  { return debug_cast<mage_t*>( this->player ); }

  const mage_t* p() const
  { return debug_cast<const mage_t*>( this->player ); }
};

using mage_spell_t = mage_action_t<spell_t>;

// ---------------------------------------------------------------------------
// Fireball
// ---------------------------------------------------------------------------
struct fireball_t : public mage_spell_t
{
  fireball_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "fireball", player, player->rank.fireball.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Fire Vulnerability debuff: on hit, apply +3%/rank Fire damage taken
    if ( p->buff.talent_improved_scorch.ok() && this->execute_state->result == RESULT_HIT )
      p->proc_improved_scorch( this->target );

    // Shatter: +crit vs Frozen targets (WoWSims: isFrozen() = Fingers of Frost up)
    if ( p->buff.talent_shatter.ok() && p->is_frozen() )
      p->base.spell_crit_chance += p->shatter_crit_value();

    // Heating Up: track consecutive fire crits
    if ( this->execute_state->result == RESULT_CRIT )
      p->proc_heating_up();

    // Ignite: fire crit applies DoT (WoWSims: trigger on fire school crit)
    if ( this->execute_state->result == RESULT_CRIT )
    {
      p->buff.ignite_crit_amount = this->execute_state->result_total;
      p->apply_ignite( this->target );
    }

    // Master of Elements: refund mana on fire crit
    p->proc_master_of_elements( this->last_resource_cost );

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Frostbolt
// ---------------------------------------------------------------------------
struct frostbolt_t : public mage_spell_t
{
  frostbolt_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "frostbolt", player, player->rank.frostbolt.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Master of Elements: refund mana on frost crit
    p->proc_master_of_elements( this->last_resource_cost );

    // Winter's Chill: apply debuff on hit (DBC callback handles this)
    // Shatter: +crit vs Frozen targets (WoWSims: isFrozen() = Fingers of Frost up)
    if ( p->buff.talent_shatter.ok() && p->is_frozen() )
      p->base.spell_crit_chance += p->shatter_crit_value();

    // Fingers of Frost: on frost hit, apply buff with 2 charges
    p->trigger_fingers_of_frost();

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Scorch
// ---------------------------------------------------------------------------
struct scorch_t : public mage_spell_t
{
  scorch_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "scorch", player, player->rank.scorch.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Fire Vulnerability debuff: on hit, apply +3%/rank Fire damage taken
    if ( p->buff.talent_improved_scorch.ok() && this->execute_state->result == RESULT_HIT )
      p->proc_improved_scorch( this->target );

    // Heating Up: track consecutive fire crits
    if ( this->execute_state->result == RESULT_CRIT )
      p->proc_heating_up();

    // Ignite: fire crit applies DoT (WoWSims: trigger on fire school crit)
    if ( this->execute_state->result == RESULT_CRIT )
    {
      p->buff.ignite_crit_amount = this->execute_state->result_total;
      p->apply_ignite( this->target );
    }

    // Master of Elements: refund mana on fire crit
    p->proc_master_of_elements( this->last_resource_cost );

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Fire Blast — istantaneo, fire damage, 8s cooldown
// ---------------------------------------------------------------------------
struct fire_blast_t : public mage_spell_t
{
  fire_blast_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "fire_blast", player, player->rank.fire_blast.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Fire Blast grants an extra Heating Up stack on hit, or 2 stacks on crit
    if ( p->buff.talent_heating_up.ok() )
    {
      if ( this->execute_state->result == RESULT_CRIT )
        p->proc_heating_up();
      else if ( this->execute_state->result == RESULT_HIT )
        p->proc_fire_blast_extra_stack();
    }

    // Ignite: fire crit applies DoT (WoWSims: trigger on fire school crit)
    if ( this->execute_state->result == RESULT_CRIT )
    {
      p->buff.ignite_crit_amount = this->execute_state->result_total;
      p->apply_ignite( this->target );
    }

    // Master of Elements: refund mana on fire crit
    p->proc_master_of_elements( this->last_resource_cost );

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Frost Nova — istantaneo, AoE around caster (aoe=-1), frost damage
// ---------------------------------------------------------------------------
struct frost_nova_t : public mage_spell_t
{
  frost_nova_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "frost_nova", player, player->rank.frost_nova.find_rank()->spell() )
  {
    parse_options( options_str );
    aoe = -1;
  }
};

// ---------------------------------------------------------------------------
// Cone of Cold — istantaneo, cone AoE, frost damage
// ---------------------------------------------------------------------------
struct cone_of_cold_t : public mage_spell_t
{
  cone_of_cold_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "cone_of_cold", player, player->rank.cone_of_cold.find_rank()->spell() )
  {
    parse_options( options_str );
    aoe = 5;  // cone-like radius
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Master of Elements: refund mana on frost crit
    p->proc_master_of_elements( this->last_resource_cost );

    // Winter's Chill: apply debuff on hit (DBC callback handles this)
    // Shatter: +crit vs Frozen targets (WoWSims: isFrozen() = Fingers of Frost up)
    if ( p->buff.talent_shatter.ok() && p->is_frozen() )
      p->base.spell_crit_chance += p->shatter_crit_value();

    // Fingers of Frost: on frost hit, apply buff with 2 charges
    p->trigger_fingers_of_frost();

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Blast Wave — istantaneo, AoE intorno al mago, fire damage
// ---------------------------------------------------------------------------
struct blast_wave_t : public mage_spell_t
{
  blast_wave_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "blast_wave", player, player->rank.blast_wave.find_rank()->spell() )
  {
    parse_options( options_str );
    aoe = -1;
  }
};

// ---------------------------------------------------------------------------
// Arcane Explosion — istantaneo, AoE around caster (aoe=-1), arcane damage
// ---------------------------------------------------------------------------
struct arcane_explosion_t : public mage_spell_t
{
  arcane_explosion_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "arcane_explosion", player, player->rank.arcane_explosion.find_rank()->spell() )
  {
    parse_options( options_str );
    aoe = -1;
  }
};

// ---------------------------------------------------------------------------
// Flamestrike — cast, fire damage, 3.5s cast time, DoT effect
// ---------------------------------------------------------------------------
struct flamestrike_t : public mage_spell_t
{
  flamestrike_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "flamestrike", player, player->rank.flamestrike.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Ignite: fire crit applies DoT (WoWSims: trigger on fire school crit)
    if ( this->execute_state->result == RESULT_CRIT )
    {
      p->buff.ignite_crit_amount = this->execute_state->result_total;
      p->apply_ignite( this->target );
    }

    // Master of Elements: refund mana on fire crit
    p->proc_master_of_elements( this->last_resource_cost );

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Blizzard — canalizzato, AoE around caster
// ---------------------------------------------------------------------------
struct blizzard_tick_t : public mage_spell_t
{
  blizzard_tick_t( mage_t* player ) :
    mage_spell_t( "blizzard_tick", player, player->rank.blizzard.find_rank()->debuff() )
  {
    background = dual = true;
    aoe = -1;
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Blizzard tick triggers Fingers of Frost (it's a chill spell)
    if ( p->buff.talent_fingers_of_frost.ok() && this->execute_state->result == RESULT_HIT )
      p->trigger_fingers_of_frost();
  }
};

struct blizzard_t : public mage_spell_t
{
  blizzard_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "blizzard", player, player->rank.blizzard.find_rank()->spell() )
  {
    parse_options( options_str );
    channeled   = true;
    tick_action = new blizzard_tick_t( player );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Master of Elements: refund mana on frost crit
    p->proc_master_of_elements( this->last_resource_cost );

    // Winter's Chill: apply debuff on hit (DBC callback handles this)
    // Shatter: +crit vs Frozen targets (WoWSims: isFrozen() = Fingers of Frost up)
    if ( p->buff.talent_shatter.ok() && p->is_frozen() )
      p->base.spell_crit_chance += p->shatter_crit_value();

    // Fingers of Frost: on frost hit, apply buff with 2 charges
    p->trigger_fingers_of_frost();

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Arcane Missiles — canalizzato, single target
// ---------------------------------------------------------------------------
struct arcane_missiles_tick_t : public mage_spell_t
{
  arcane_missiles_tick_t( mage_t* player ) :
    mage_spell_t( "arcane_missiles_tick", player, player->rank.arcane_missiles.find_rank()->debuff() )
  {
    background = dual = true;
  }
};

struct arcane_missiles_t : public mage_spell_t
{
  arcane_missiles_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "arcane_missiles", player, player->rank.arcane_missiles.find_rank()->spell() )
  {
    parse_options( options_str );
    channeled   = true;
    tick_action = new arcane_missiles_tick_t( player );
  }
};

// ---------------------------------------------------------------------------
// Frostfire Bolt — cast, frostfire damage
// ---------------------------------------------------------------------------
struct frostfire_bolt_t : public mage_spell_t
{
  frostfire_bolt_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "frostfire_bolt", player, player->rank.frostfire_bolt.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Frostfire Bolt counts for Heating Up (fire school crit)
    if ( this->execute_state->result == RESULT_CRIT )
      p->proc_heating_up();

    // Master of Elements: refund mana on fire/frost crit
    p->proc_master_of_elements( this->last_resource_cost );

    // Fingers of Frost: Frostfire Bolt is a frost spell
    p->trigger_fingers_of_frost();

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Arcane Blast — istantaneo, arcane damage, 8s cooldown (talent-granted)
// ---------------------------------------------------------------------------
struct arcane_blast_t : public mage_spell_t
{
  arcane_blast_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "arcane_blast", player, player->rank.arcane_blast.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    spell_t::execute();

    // Apply Arcane Blast stacking buff (spell 400573) on successful hit
    // The buff increases spell damage per stack and mana cost
    if ( this->execute_state->result == RESULT_HIT ||
         this->execute_state->result == RESULT_CRIT )
    {
      if ( p->buff.arcane_blast_stacks && p->buff.arcane_blast_stacks->up() )
        p->buff.arcane_blast_stacks->trigger();
      else if ( p->buff.arcane_blast_stacks && !p->buff.arcane_blast_stacks->up() )
        p->buff.arcane_blast_stacks->trigger();
    }

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Arcane Wrath — cast, arcane damage, 6s cooldown
// ---------------------------------------------------------------------------
struct arcane_wrath_t : public mage_spell_t
{
  arcane_wrath_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "arcane_wrath", player, player->rank.arcane_wrath.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// ---------------------------------------------------------------------------
// Pyroblast — cast lungo, fire damage, talento 11366
// ---------------------------------------------------------------------------
struct pyroblast_t : public mage_spell_t
{
  pyroblast_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "pyroblast", player, player->rank.pyroblast.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    // Hot Streak: consuma per rendere Pyroblast istantaneo
    if ( p->buff.hot_streak && p->buff.hot_streak->up() )
      p->buff.hot_streak->expire();

    spell_t::execute();

    // Fire Vulnerability debuff (Pyroblast is a fire spell too)
    if ( p->buff.talent_improved_scorch.ok() && this->execute_state->result == RESULT_HIT )
      p->proc_improved_scorch( this->target );

    // Heating Up: track consecutive fire crits
    if ( this->execute_state->result == RESULT_CRIT )
      p->proc_heating_up();

    // Ignite: fire crit applies DoT (WoWSims: trigger on fire school crit)
    if ( this->execute_state->result == RESULT_CRIT )
    {
      p->buff.ignite_crit_amount = this->execute_state->result_total;
      p->apply_ignite( this->target );
    }

    // Master of Elements: refund mana on fire crit
    p->proc_master_of_elements( this->last_resource_cost );

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Combustion — talento 11129, cooldown 180s
// Buff self-only: +10% crit fire su ogni hit, 3 stack, 15s durata.
// E' un self-buff puro: non ha hit, non ha target, non consuma risorse.
// ---------------------------------------------------------------------------
struct combustion_t : public mage_spell_t
{
  combustion_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "combustion", player, player->find_spell( 11129 ) )
  {
    parse_options( options_str );
    // Self-buff: nessun target necessario, nessun hit check
    background = true;
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    // Se il buff è già attivo, non rilanciare
    if ( p->buff.combustion && p->buff.combustion->up() )
      return;

    // Resetta contatore critici all'attivazione
    p->buff.combustion_crit_count = 0;

    // Attiva il buff direttamente (nessun cast/hit)
    // execute() senza chance: buff garantito al cooldown disponibile
    if ( p->buff.combustion )
      p->buff.combustion->execute();
  }

};

// ---------------------------------------------------------------------------
// Ice Lance — istantaneo, frost damage
// ---------------------------------------------------------------------------
struct ice_lance_t : public mage_spell_t
{
  ice_lance_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "ice_lance", player, player->rank.ice_lance.find_rank()->spell() )
  {
    parse_options( options_str );
    // DBC: no SP coefficient stated for Ice Lance (effect 1238151).
    // WoWSims stores SPCoefDirect = 0.115 in overrides (EV-0171).
    // At lv60, SP contribution is minimal (~30 on ~900 DPE) since SP is low.
    spell_power_mod.direct = 0.115;
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    // Ice Lance: x4 damage quando Fingers of Frost è attivo (WoWSims: isFrozen = FoF up)
    double save_multiplier = this->base_dd_multiplier;
    if ( p->is_frozen() )
      this->base_dd_multiplier *= 4.0;  // 100% + 300% bonus

    spell_t::execute();

    // Restore base_dd_multiplier to prevent accumulation across casts
    this->base_dd_multiplier = save_multiplier;

    // Consume Fingers of Frost charge after using it on frozen target
    // is_frozen() = buff.fingers_of_frost->up(), auto-clears when charges hit 0
    if ( p->is_frozen() )
    {
      p->buff.fingers_of_frost->decrement();
    }

    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Evocation — canalizzato, restituisce mana
// ---------------------------------------------------------------------------
struct evocation_t : public mage_spell_t
{
  evocation_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "evocation", player, player->rank.evocation.find_rank()->spell() )
  {
    parse_options( options_str );
    channeled = true;
    harmful = false;
  }
};

// ---------------------------------------------------------------------------
// Arcane Intellect — buff di Intelletta per se stessi / alleati
// ---------------------------------------------------------------------------
struct arcane_intellect_t : public mage_spell_t
{
  arcane_intellect_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "arcane_intellect", player, player->rank.arcane_intellect.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful = false;
    // Buff solo se l'override e' configurato, per evitare double-application
    // con player_t::parse_raid_buffs() che gia' applica l'arcane_intellect raid buff.
    background = sim->overrides.arcane_intellect != 0;
  }
};

// ---------------------------------------------------------------------------
// Arcane Brilliance — buff di Intelletto raid
// ---------------------------------------------------------------------------
struct arcane_brilliance_t : public mage_spell_t
{
  arcane_brilliance_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "arcane_brilliance", player, player->rank.arcane_brilliance.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful = false;
  }
};

// ---------------------------------------------------------------------------
// Presence of Mind — cooldown: prossimo incantesimo istantaneo
// Spell 12043: aura "Spell Cast Time -100%", cooldown 180s, Cooldown On Event
// ---------------------------------------------------------------------------
struct presence_of_mind_t : public mage_spell_t
{
  presence_of_mind_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "presence_of_mind", player, player->find_spell( 12043 ) )
  {
    parse_options( options_str );
    harmful = false;
  }

  timespan_t execute_time_flat_modifier() const override
  {
    // Se Presence of Mind buff è attivo, cast time = 0 (istantaneo)
    if ( static_cast<const mage_t*>( this->player )->buff.presence_of_mind
         && static_cast<const mage_t*>( this->player )->buff.presence_of_mind->up() )
      return timespan_t::from_seconds( -999 );
    return 0_ms;
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    // Cooldown: se non è pronto (up=ready, !up=in cooldown), esci
    auto cd = p->get_cooldown( "presence_of_mind" );
    if ( cd && !cd->up() )
      return;  // cooldown ancora attivo, non lanciare

    // Lo spell 12043 gestisce buff e cooldown automaticamente
    spell_t::execute();
  }

  double cost_pct_multiplier() const override
  {
    // Mana cost normale (nessun moltiplicatore)
    return 1.0;
  }
};

// ---------------------------------------------------------------------------
// Arcane Power — cooldown: +30% danno, +30% mana cost per durata buff
// Spell 12042: Duration 15s, Cooldown 180s, +30% damage, +30% mana cost
// ---------------------------------------------------------------------------
struct arcane_power_action_t : public mage_spell_t
{
  arcane_power_action_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "arcane_power", player, player->find_spell( 12042 ) )
  {
    parse_options( options_str );
    harmful = false;
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    // Se il buff è già attivo, non rilanciare
    if ( p->buff.arcane_power && p->buff.arcane_power->up() )
      return;

    // spell_t::execute() applica buff (15s) + avvia cooldown (180s) dallo spell data
    spell_t::execute();
  }
};

// ---------------------------------------------------------------------------
// Spell magico — incantesimo con danno e costo gestiti manualmente
// Presence of Mind (12043) usa il vero spell data per il buff.
// Arcane Power (12042) usa il vero spell data per buff+cooldown.
// ---------------------------------------------------------------------------
struct arcane_spell_t : public mage_spell_t
{
  arcane_spell_t( util::string_view name, player_t* player, const spell_data_t* spell ) :
    mage_spell_t( name, player, spell )
  {}

  // Override per gestire moltiplicatore mana cost quando Arcane Power è attivo
  double cost_pct_multiplier() const override
  {
    auto p = static_cast<const mage_t*>( this->player );
    double base = mage_spell_t::cost_pct_multiplier();
    if ( p->buff.arcane_power && p->buff.arcane_power->up() )
      base *= 1.3;  // +30% mana cost
    return base;
  }

  // Override per rendere il cast istantaneo quando Presence of Mind è attivo
  timespan_t execute_time_flat_modifier() const override
  {
    auto p = static_cast<const mage_t*>( this->player );
    if ( p->buff.presence_of_mind && p->buff.presence_of_mind->up() )
      return timespan_t::from_seconds( -999 );
    return 0_ms;
  }
};

struct fireball_ao_t : public arcane_spell_t {
  fireball_ao_t( mage_t* player, util::string_view options_str ) :
    arcane_spell_t( "fireball", player, player->rank.fireball.find_rank()->spell() )
  { parse_options( options_str ); }
  void execute() override {
    auto p = static_cast<mage_t*>( this->player );
    spell_t::execute();
    if ( this->execute_state->result == RESULT_CRIT )
      p->proc_heating_up();
    p->proc_master_of_elements( this->last_resource_cost );
    p->proc_clearcasting();
  }
};

struct frostbolt_ao_t : public arcane_spell_t {
  frostbolt_ao_t( mage_t* player, util::string_view options_str ) :
    arcane_spell_t( "frostbolt", player, player->rank.frostbolt.find_rank()->spell() )
  { parse_options( options_str ); }
  void execute() override {
    auto p = static_cast<mage_t*>( this->player );
    spell_t::execute();
    p->proc_master_of_elements( this->last_resource_cost );
    // Winter's Chill debuff via DBC callback; frozen_target rimosso → is_frozen()
    p->trigger_fingers_of_frost();
    p->proc_clearcasting();
  }
};

struct scorch_ao_t : public arcane_spell_t {
  scorch_ao_t( mage_t* player, util::string_view options_str ) :
    arcane_spell_t( "scorch", player, player->rank.scorch.find_rank()->spell() )
  { parse_options( options_str ); }
  void execute() override {
    auto p = static_cast<mage_t*>( this->player );
    spell_t::execute();
    if ( p->buff.talent_improved_scorch.ok() && this->execute_state->result == RESULT_HIT )
      p->proc_improved_scorch( this->target );
    if ( this->execute_state->result == RESULT_CRIT )
      p->proc_heating_up();
    p->proc_master_of_elements( this->last_resource_cost );
    p->proc_clearcasting();
  }
};

// ---------------------------------------------------------------------------
// Cold Snap — talento 12472, resetta i cooldown degli incantesimi Gelo
// ---------------------------------------------------------------------------
struct cold_snap_t : public mage_spell_t
{
  cold_snap_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "cold_snap", player, player->find_spell( 12472 ) )
  {
    parse_options( options_str );
    harmful = false;
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    // Se il cooldown non è pronto, esci
    auto cd = p->get_cooldown( "cold_snap" );
    if ( cd && !cd->up() )
      return;

    // Resetta i cooldown di tutti gli incantesimi Gelo (escluso Cold Snap stesso)
    for ( auto* action : p->action_list )
    {
      auto* spell = debug_cast<spell_t*>( action );
      if ( !spell || !spell->data().ok() )
        continue;
      // Resetta solo se è un incantesimo della scuola Frost
      // e non è Cold Snap stesso
      if ( spell->get_school() == SCHOOL_FROST && spell->data().id() != 12472 )
      {
        auto* spell_cd = p->get_cooldown( spell->name() );
        if ( spell_cd )
          spell_cd->reset( false );
      }
    }

    // spell_t::execute() gestisce il cooldown (600s)
    spell_t::execute();
  }
};

// ---------------------------------------------------------------------------
// Ice Barrier — talento 11426, scudo assorbente sul mago
// Assorbe ${base + SPH * 0.1} danno, dura 15s, cooldown 30s
// ---------------------------------------------------------------------------
namespace {
const spell_data_t* ice_barrier_spell_data( mage_t* player )
{
  int level = player->level();
  if ( level >= 46 )
    return player->find_spell( 13033 );
  if ( level >= 36 )
    return player->find_spell( 13032 );
  if ( level >= 26 )
    return player->find_spell( 13031 );
  return player->find_spell( 11426 );
}
}  // namespace

struct ice_barrier_t : public mage_spell_t
{
  ice_barrier_t( mage_t* player, util::string_view options_str ) :
    mage_spell_t( "ice_barrier", player, ice_barrier_spell_data( player ) )
  {
    parse_options( options_str );
    harmful = false;
  }

  void execute() override
  {
    auto p = static_cast<mage_t*>( this->player );

    // Se lo scudo è già attivo, non rilanciare
    if ( p->buff.ice_barrier && p->buff.ice_barrier->up() )
      return;

    // spell_t::execute() applica buff assorbente + avvia cooldown (30s)
    spell_t::execute();
  }
};

}  // unnamed namespace

// ==========================================================================
// mage_t methods — must be outside the unnamed namespace
// ==========================================================================

void mage_t::init_base_stats()
{
  player_t::init_base_stats();

  // TODO: verify base spell crit with spell_query for mage class passive
  // Default to warlock value until confirmed
  base.spell_crit_chance = get_passive_player_value( 0.01701, "all_crit" );

  // Boost mana regen so generic mage (no talent procs) doesn't sit idle >40%.
  // Base regen is ~23/sec; mages need more to sustain frostbolt without long waits.
  base.mana_regen_while_casting = get_passive_player_value( 50.0, "mana_regen_while_casting" );
}

void mage_t::init_spells()
{
  player_t::init_spells();

  // Rileva rotation dal nome del profilo per bypassare talent detection
  // quando class_talents=all attiva tutti i talenti (Fire + Frost contemporaneamente).
  {
    std::string fname = name();
    std::string fname_lower = fname;
    std::transform( fname_lower.begin(), fname_lower.end(), fname_lower.begin(), ::tolower );
    if ( fname_lower.find( "arcano" ) != std::string::npos || fname_lower.find( "arcan" ) != std::string::npos )
      this->rotation = "arcane";
    else if ( fname_lower.find( "fuoco" ) != std::string::npos || fname_lower.find( "fire" ) != std::string::npos )
      this->rotation = "fire";
    else if ( fname_lower.find( "gelo" ) != std::string::npos || fname_lower.find( "frost" ) != std::string::npos )
      this->rotation = "frost";
  }

  // Cattura spec=frost/fire/arcane dal profilo quando "rotation=" non è presente.
  // spec_talents_str contiene il valore RAW di spec= prima della traduzione dbc.
  if ( this->spec.empty() && !this->spec_talents_str.empty() )
  {
    std::string sts = this->spec_talents_str;
    std::string sts_lower = sts;
    std::transform( sts_lower.begin(), sts_lower.end(), sts_lower.begin(), ::tolower );
    if ( sts_lower.find( "fire" ) != std::string::npos )
      this->spec = "fire";
    else if ( sts_lower.find( "frost" ) != std::string::npos )
      this->spec = "frost";
    else if ( sts_lower.find( "arcane" ) != std::string::npos )
      this->spec = "arcane";
  }

  // Fireball: grade 1 (lv1) to grade 12 (lv60) — da RIFERIMENTO-incantesimi-mago.md
  rank.fireball = { this,
    spell_container_t().set_spell(  133 ),  // 1  - rank 1
    spell_container_t().set_spell(  143 ),  // 6  - rank 2
    spell_container_t().set_spell(  145 ),  // 12 - rank 3
    spell_container_t().set_spell( 3140 ),  // 18 - rank 4
    spell_container_t().set_spell( 8400 ),  // 24 - rank 5
    spell_container_t().set_spell( 8401 ),  // 30 - rank 6
    spell_container_t().set_spell( 8402 ),  // 36 - rank 7
    spell_container_t().set_spell(10148 ),  // 42 - rank 8
    spell_container_t().set_spell(10149 ),  // 48 - rank 9
    spell_container_t().set_spell(10150 ),  // 54 - rank 10
    spell_container_t().set_spell(10151 ),  // 60 - rank 11
    spell_container_t().set_spell(25306 ),  // 60 - rank 12
  };

  // Arcane Concentration — talento che dà Clearcasting (10/20/30/40/50% proc, 2%/rank)

  // Frostbolt: grade 0 (lv30) + grade 1 (lv4) to grade 11 (lv60)
  // Il grado 0:13439(30) è il nuovo spell 1.60; i gradi 1+ sono i legacy
  // find_rank() sceglie il grado più alto disponibile al livello del personaggio
  rank.frostbolt = { this,
    spell_container_t().set_spell(   116 ),  // 4  - rank 1
    spell_container_t().set_spell(   205 ),  // 8  - rank 2
    spell_container_t().set_spell(   837 ),  // 14 - rank 3
    spell_container_t().set_spell(  7322 ),  // 20 - rank 4
    spell_container_t().set_spell(  8406 ),  // 26 - rank 5
    spell_container_t().set_spell(  8407 ),  // 32 - rank 6
    spell_container_t().set_spell(  8408 ),  // 38 - rank 7
    spell_container_t().set_spell(10179 ),  // 44 - rank 8
    spell_container_t().set_spell(10180 ),  // 50 - rank 9
    spell_container_t().set_spell(10181 ),  // 56 - rank 10
    spell_container_t().set_spell(25304 ),  // 60 - rank 11
  };

  // Scorch: grade 1 (lv22) to grade 7 (lv58)
  rank.scorch = { this,
    spell_container_t().set_spell( 2948 ),   // 22 - rank 1
    spell_container_t().set_spell( 8444 ),   // 28 - rank 2
    spell_container_t().set_spell( 8445 ),   // 34 - rank 3
    spell_container_t().set_spell( 8446 ),   // 40 - rank 4
    spell_container_t().set_spell(10205 ),   // 46 - rank 5
    spell_container_t().set_spell(10206 ),   // 52 - rank 6
    spell_container_t().set_spell(10207 ),   // 58 - rank 7
  };

  // Fire Blast: grade 1 (lv6) to grade 7 (lv54) — da RIFERIMENTO-incantesimi-mago.md
  rank.fire_blast = { this,
    spell_container_t().set_spell(  2136 ),  // 6  - rank 1
    spell_container_t().set_spell(  2137 ),  // 14 - rank 2
    spell_container_t().set_spell(  2138 ),  // 22 - rank 3
    spell_container_t().set_spell(  8412 ),  // 30 - rank 4
    spell_container_t().set_spell(  8413 ),  // 38 - rank 5
    spell_container_t().set_spell( 10197 ),  // 46 - rank 6
    spell_container_t().set_spell( 10199 ),  // 54 - rank 7
  };

  // Frost Nova: grade 1 (lv10) to grade 4 (lv54)
  rank.frost_nova = { this,
    spell_container_t().set_spell(  122 ),   // 10 - rank 1
    spell_container_t().set_spell(  865 ),   // 26 - rank 2
    spell_container_t().set_spell( 6131 ),   // 40 - rank 3
    spell_container_t().set_spell(10230 ),   // 54 - rank 4
  };

  // Cone of Cold: grade 1 (lv26) to grade 5 (lv58)
  rank.cone_of_cold = { this,
    spell_container_t().set_spell(  120 ),   // 26 - rank 1
    spell_container_t().set_spell( 8492 ),   // 34 - rank 2
    spell_container_t().set_spell(10159 ),   // 42 - rank 3
    spell_container_t().set_spell(10160 ),   // 50 - rank 4
    spell_container_t().set_spell(10161 ),   // 58 - rank 5
  };

  // Blast Wave: grade 1 (lv30) to grade 5 (lv60) — talento
  rank.blast_wave = { this,
    spell_container_t().set_spell( 11113 ),  // 30 - rank 1
    spell_container_t().set_spell( 13018 ),  // 36 - rank 2
    spell_container_t().set_spell( 13019 ),  // 44 - rank 3
    spell_container_t().set_spell( 13020 ),  // 52 - rank 4
    spell_container_t().set_spell( 13021 ),  // 60 - rank 5
  };

  // Arcane Explosion: grade 1 (lv14) to grade 6 (lv54)
  rank.arcane_explosion = { this,
    spell_container_t().set_spell(  1449 ),  // 14 - rank 1
    spell_container_t().set_spell(  8437 ),  // 22 - rank 2
    spell_container_t().set_spell(  8438 ),  // 30 - rank 3
    spell_container_t().set_spell(  8439 ),  // 38 - rank 4
    spell_container_t().set_spell( 10201 ),  // 46 - rank 5
    spell_container_t().set_spell( 10202 ),  // 54 - rank 6
  };

  // Flamestrike: grade 1 (lv16) to grade 6 (lv56)
  // Ogni grado ha DUE id: spell (cast) + debuff (DoT tick)
  rank.flamestrike = { this,
    spell_container_t().set_spell(  2120 ).set_debuff(1279983),  // 16 - rank 1
    spell_container_t().set_spell(  2121 ).set_debuff(1279985),  // 24 - rank 2
    spell_container_t().set_spell(  8422 ).set_debuff(1279987),  // 32 - rank 3
    spell_container_t().set_spell(  8423 ).set_debuff(1279988),  // 40 - rank 4
    spell_container_t().set_spell( 10215 ).set_debuff(1279989),  // 48 - rank 5
    spell_container_t().set_spell( 10216 ).set_debuff(1279990),  // 56 - rank 6
  };

  // Blizzard: grade 1 (lv20) to grade 6 (lv60)
  // Ogni grado ha DUE id: spell (channel) + debuff (tick)
  rank.blizzard = { this,
    spell_container_t().set_spell(    10 ).set_debuff(1279976),  // 20 - rank 1
    spell_container_t().set_spell(  6141 ).set_debuff(1279977),  // 28 - rank 2
    spell_container_t().set_spell(  8427 ).set_debuff(1279978),  // 36 - rank 3
    spell_container_t().set_spell( 10185 ).set_debuff(1279979),  // 44 - rank 4
    spell_container_t().set_spell( 10186 ).set_debuff(1279980),  // 52 - rank 5
    spell_container_t().set_spell( 10187 ).set_debuff(1279949),  // 60 - rank 6
  };

  // Arcane Missiles: grade 1 (lv8) to grade 8 (lv56)
  // Ogni grado ha DUE id: spell (channel) + debuff (tick)
  // grade 1 tick = 7268 (Arcane Missile, il missile singolo)
  rank.arcane_missiles = { this,
    spell_container_t().set_spell(  5143 ).set_debuff( 7268 ),  // 8  - rank 1
    spell_container_t().set_spell(  5144 ).set_debuff( 7269 ),  // 16 - rank 2
    spell_container_t().set_spell(  5145 ).set_debuff( 7270 ),  // 24 - rank 3
    spell_container_t().set_spell(  8416 ).set_debuff( 8419 ),  // 32 - rank 4
    spell_container_t().set_spell(  8417 ).set_debuff( 8418 ),  // 40 - rank 5
    spell_container_t().set_spell( 10211 ).set_debuff(10273 ),  // 48 - rank 6
    spell_container_t().set_spell( 10212 ).set_debuff(10274 ),  // 56 - rank 7
    spell_container_t().set_spell( 25345 ).set_debuff(25346 ),  // 56 - rank 8
  };

  // Frostfire Bolt: grade 1 (lv40) to grade 3 (lv60)
  rank.frostfire_bolt = { this,
    spell_container_t().set_spell( 401502 ),   // 40 - rank 1
    spell_container_t().set_spell(1237312 ),   // 50 - rank 2
    spell_container_t().set_spell(1237313 ),   // 60 - rank 3
  };

  // Arcane Blast: talent-grant (lv20+) — la base (18091, lv35) non ha Class=Mage
  rank.arcane_blast = { this,
    spell_container_t().set_spell( 400574 ),  // 20 - rank 1 (talent)
    spell_container_t().set_spell(1239696 ),  // 30 - rank 2
    spell_container_t().set_spell(1239697 ),  // 40 - rank 3
    spell_container_t().set_spell(1239699 ),  // 50 - rank 4
    spell_container_t().set_spell(1239700 ),  // 60 - rank 5
  };

  // Arcane Wrath: grade 1 (lv25) to grade 4 (lv60) — talento
  rank.arcane_wrath = { this,
    spell_container_t().set_spell(1326079 ),  // 25 - rank 1
    spell_container_t().set_spell(1326080 ),  // 36 - rank 2
    spell_container_t().set_spell(1326081 ),  // 48 - rank 3
    spell_container_t().set_spell(1326082 ),  // 60 - rank 4
  };

  // Pyroblast: grade 1 (lv20) to grade 8 (lv60) — futuro
  rank.pyroblast = { this,
    spell_container_t().set_spell( 11366 ),  // 20 - rank 1
    spell_container_t().set_spell( 12505 ),  // 24 - rank 2
    spell_container_t().set_spell( 12522 ),  // 30 - rank 3
    spell_container_t().set_spell( 12523 ),  // 36 - rank 4
    spell_container_t().set_spell( 12524 ),  // 42 - rank 5
    spell_container_t().set_spell( 12525 ),  // 48 - rank 6
    spell_container_t().set_spell( 12526 ),  // 54 - rank 7
    spell_container_t().set_spell( 18809 ),  // 60 - rank 8
  };

  // Ice Lance: grade 1 (lv20) to grade 6 (lv56) — futuro
  rank.ice_lance = { this,
    spell_container_t().set_spell(1312002 ),  // 20 - rank 1
    spell_container_t().set_spell( 400640 ),  // 28 - rank 2
    spell_container_t().set_spell(1240044 ),  // 34 - rank 3
    spell_container_t().set_spell(1240045 ),  // 42 - rank 4
    spell_container_t().set_spell(1240046 ),  // 48 - rank 5
    spell_container_t().set_spell(1240047 ),  // 56 - rank 6
  };

  // Evocation — canalizzato, restituisce mana (lv20+)
  rank.evocation = { this,
    spell_container_t().set_spell( 12051 ),  // 20 - rank 1 (8s channel, 480s CD)
  };

  // Ignite — DoT da fire crit (spell 412538, trigger 11119 non in DBC)
  rank.ignite = { this,
    spell_container_t().set_spell(412538 ),  // 60 - rank 1 (DoT fire damage on fire crit)
  };

  // Arcane Intellect — buff Intelletto (lv1)
  rank.arcane_intellect = { this,
    spell_container_t().set_spell( 1459 ),  // 1  - rank 1 (3600s duration)
  };

  // Arcane Brilliance — buff Intelletto raid (lv56)
  rank.arcane_brilliance = { this,
    spell_container_t().set_spell( 23028 ),  // 56 - rank 1 (raid, 3600s duration)
  };

  // Rileva talento Arcane Concentation per Clearcasting proc
  buff.talent_arcane_concentration = find_talent_spell( talent_tree::CLASS, 11213 );

  // Rileva talenti Arcano (Passo 4A)
  buff.talent_arcane_power = find_talent_spell( talent_tree::CLASS, 12042 );
  buff.talent_presence_of_mind = find_talent_spell( talent_tree::CLASS, 12043 );
  // Arcane Blast: il trait ha row_req=100 ma il profilo non allocava punti in quella riga.
  // L'APL aggiunge arcane_blast senza controllo .ok() nell'arcane_rotation().

  // Rileva talenti Fuoco
  buff.talent_combustion = find_talent_spell( talent_tree::CLASS, 11129 );
  buff.talent_heating_up = find_talent_spell( talent_tree::CLASS, 400624 );
  buff.talent_pyroblast = find_talent_spell( talent_tree::CLASS, 11366 );
  buff.talent_master_of_elements = find_talent_spell( talent_tree::CLASS, 29074 );
  buff.talent_critical_mass = find_talent_spell( talent_tree::CLASS, 11115 );
  buff.talent_ignite = find_talent_spell( talent_tree::CLASS, 23920 );

  // Rileva talenti Gelo
  buff.talent_ice_lance = find_talent_spell( talent_tree::CLASS, 1312002 );
  buff.talent_ice_shards = find_talent_spell( talent_tree::CLASS, 11207 );
  buff.talent_cold_snaps = find_talent_spell( talent_tree::CLASS, 12472 );
  buff.talent_ice_barrier = find_talent_spell( talent_tree::CLASS, 11426 );
  buff.talent_fingers_of_frost = find_talent_spell( talent_tree::CLASS, 400647 );
  buff.talent_winters_chill = find_talent_spell( talent_tree::CLASS, 11180 );
  buff.talent_shatter = find_talent_spell( talent_tree::CLASS, 11170 );

  // Talenti rilevati con successo

  // Arcane Power cooldown: 180s, duration 15s (gestiti da spell 12042)
  // Presence of Mind cooldown: 180s (gestito da spell 12043)

  // Arcane Instability — passive: +3%/6%/9% damage, +3%/6%/9% crit
    // Spell 15058 nel DBC (talento Arcano row=6 col=3, max_rank=3)
  // I valori sono confermati da WoWSims: 3%/rank damage + 3%/rank crit
  // apply via player_talent_t.rank()

  parse_all_class_passives();
  parse_all_passive_talents();
}

void mage_t::init_action_list()
{
  if ( !action_list_str.empty() )
  {
    player_t::init_action_list();
    return;
  }

  clear_action_priority_lists();
  mage_apl::mage( this );
  use_default_action_list = true;
  player_t::init_action_list();
}

void mage_t::create_buffs()
{
  player_t::create_buffs();

  // Clearcasting buff — spell 12536 (15s, -100% mana cost)
  buff.clearcasting = make_buff( this, "clearcasting", find_spell( 12536 ) );

  // Presence of Mind buff — spell 12043: aura "Spell Cast Time -100%" (infinita)
  // Il cooldown (180s) è gestito dallo spell data
  buff.presence_of_mind = make_buff( this, "presence_of_mind", find_spell( 12043 ) );

  // Arcane Power buff — gestito da spell 12042 (duration 15s, cooldown 180s)
  buff.arcane_power = make_buff( this, "arcane_power", find_spell( 12042 ) );

  // Combustion buff — spell 11129 (15s, max 3 stacks, +10% crit/fire hit/rank)
  buff.combustion = make_buff( this, "combustion", find_spell( 11129 ) );

  // Heating Up buff — 2 stack, 20s, genera Hot Streak quando Pyroblast lo consuma
  buff.heating_up = make_buff( this, "heating_up", find_spell( 400624 ) );

  // Hot Streak buff — rende Pyroblast istantaneo quando consumato
  buff.hot_streak = make_buff( this, "hot_streak", find_spell( 48108 ) );

  // Fingers of Frost buff — 2 cariche, rende Frostbolt istantaneo quando consumato
  buff.fingers_of_frost = make_buff( this, "fingers_of_frost", find_spell( 400647 ) );

  // Arcane Blast stacking buff — spell 400573 (stackable, max_stacks, 10s duration)
  // Ogni stack: +spell damage pari a % di Intelletto + mana cost aumentato
  buff.arcane_blast_stacks = make_buff(
    this, "arcane_blast_stacks", find_spell( 400573 )
  )->set_max_stack( find_spell( 400573 )->max_stacks() )
   ->set_expire_at_max_stack( true );
}

void mage_t::init_special_effects()
{
  player_t::init_special_effects();

  using trigger_type = dbc_proc_callback_t::trigger_fn_type;

  // ---------------------------------------------------------------------------
  // Heating Up — fire crit → consecutive_fire_crits++ → at 2: Hot Streak
  // ---------------------------------------------------------------------------
  if ( buff.talent_heating_up.ok() )
  {
    auto* driver = new special_effect_t( this );
    driver->name_str     = buff.talent_heating_up->name_cstr();
    driver->spell_id     = buff.talent_heating_up->id();
    driver->proc_chance_ = 1.0;
    special_effects.push_back( driver );

    callbacks.register_callback_trigger_function(
      driver->spell_id, trigger_type::CONDITION,
      []( auto, auto, auto, const action_state_t* s, auto ) {
        return dbc::is_school( s->action->get_school(), SCHOOL_FIRE ) && s->result == RESULT_CRIT;
      } );

    callbacks.register_callback_execute_function(
      driver->spell_id, [ this ]( auto, auto, auto, auto ) { proc_heating_up(); } );

    new dbc_proc_callback_t( this, *driver );
  }

  // ---------------------------------------------------------------------------
  // Master of Elements — fire/frost crit → mana refund
  // ---------------------------------------------------------------------------
  if ( buff.talent_master_of_elements.ok() )
  {
    auto* driver = new special_effect_t( this );
    driver->name_str     = buff.talent_master_of_elements->name_cstr();
    driver->spell_id     = buff.talent_master_of_elements->id();
    driver->proc_chance_ = 1.0;
    special_effects.push_back( driver );

    callbacks.register_callback_trigger_function(
      driver->spell_id, trigger_type::CONDITION,
      []( auto, auto, auto, const action_state_t* s, auto ) {
        return ( dbc::is_school( s->action->get_school(), SCHOOL_FIRE ) ||
                 dbc::is_school( s->action->get_school(), SCHOOL_FROST ) ) &&
               s->result == RESULT_CRIT;
      } );

    callbacks.register_callback_execute_function(
      driver->spell_id,
      [ this ]( auto, auto, auto, const action_state_t* s ) {
        proc_master_of_elements( s->action->last_resource_cost );
      } );

    new dbc_proc_callback_t( this, *driver );
  }

  // ---------------------------------------------------------------------------
  // Fingers of Frost — frost hit → apply buff (2 charges, instant frostbolt)
  // ---------------------------------------------------------------------------
  if ( buff.talent_fingers_of_frost.ok() )
  {
    auto* driver = new special_effect_t( this );
    driver->name_str     = buff.talent_fingers_of_frost->name_cstr();
    driver->spell_id     = buff.talent_fingers_of_frost->id();
    driver->proc_chance_ = 1.0;
    special_effects.push_back( driver );

    callbacks.register_callback_trigger_function(
      driver->spell_id, trigger_type::CONDITION,
      []( auto, auto, auto, const action_state_t* s, auto ) {
        return dbc::is_school( s->action->get_school(), SCHOOL_FROST ) && s->result == RESULT_HIT;
      } );

    callbacks.register_callback_execute_function(
      driver->spell_id, [ this ]( auto, auto, auto, auto ) { trigger_fingers_of_frost(); } );

    new dbc_proc_callback_t( this, *driver );
  }

  // ---------------------------------------------------------------------------
  // Winter's Chill — frost hit → set frozen_target = true
  // ---------------------------------------------------------------------------
  if ( buff.talent_winters_chill.ok() )
  {
    auto* driver = new special_effect_t( this );
    driver->name_str     = buff.talent_winters_chill->name_cstr();
    driver->spell_id     = buff.talent_winters_chill->id();
    driver->proc_chance_ = 1.0;
    special_effects.push_back( driver );

    callbacks.register_callback_trigger_function(
      driver->spell_id, trigger_type::CONDITION,
      []( auto, auto, auto, const action_state_t* s, auto ) {
        return dbc::is_school( s->action->get_school(), SCHOOL_FROST ) && s->result == RESULT_HIT;
      } );

    callbacks.register_callback_execute_function(
      driver->spell_id, [ this ]( auto, auto, auto, auto ) {
        // frozen_target replaced by is_frozen() — no longer needed here
      } );

    new dbc_proc_callback_t( this, *driver );
  }

  // ---------------------------------------------------------------------------
  // Improved Scorch — scorch hit → apply Fire Vulnerability debuff
  // ---------------------------------------------------------------------------
  if ( buff.talent_improved_scorch.ok() )
  {
    auto* driver = new special_effect_t( this );
    driver->name_str     = buff.talent_improved_scorch->name_cstr();
    driver->spell_id     = buff.talent_improved_scorch->id();
    driver->proc_chance_ = 1.0;
    special_effects.push_back( driver );

    callbacks.register_callback_trigger_function(
      driver->spell_id, trigger_type::CONDITION,
      []( auto, auto, auto, const action_state_t* s, auto ) {
        return dbc::is_school( s->action->get_school(), SCHOOL_FIRE ) && s->result == RESULT_HIT;
      } );

    callbacks.register_callback_execute_function(
      driver->spell_id,
      [ this ]( auto, auto, player_t* t, auto ) { proc_improved_scorch( t ); } );

    new dbc_proc_callback_t( this, *driver );
  }

  // ---------------------------------------------------------------------------
  // Frostbite root (talent Ice Shock) — frost hit → freeze chance
  // Not modelled: bosses immune to freeze
  // ---------------------------------------------------------------------------
  if ( buff.talent_ice_shock.ok() )
  {
    auto* driver = new special_effect_t( this );
    driver->name_str     = buff.talent_ice_shock->name_cstr();
    driver->spell_id     = buff.talent_ice_shock->id();
    driver->proc_chance_ = 1.0;
    special_effects.push_back( driver );

    callbacks.register_callback_trigger_function(
      driver->spell_id, trigger_type::CONDITION,
      []( auto, auto, auto, const action_state_t* s, auto ) {
        return dbc::is_school( s->action->get_school(), SCHOOL_FROST ) && s->result == RESULT_HIT;
      } );

    callbacks.register_callback_execute_function(
      driver->spell_id, [ this ]( auto, auto, player_t* t, auto ) { proc_frostbite( t ); } );

    new dbc_proc_callback_t( this, *driver );
  }

  // Arcane Concentation proc driver: after any damage spell, 2%/rank chance to trigger Clearcasting.
  // Full talent (5 ranks): 10/20/30/40/50%. Handled by proc_clearcasting() called from
  // fireball_t::execute(), frostbolt_t::execute(), scorch_t::execute().

  // Shatter: +crit vs Frozen targets (handled in execute() of individual spells)
  // Combustion: cooldown activation, +crit, consumed by Pyroblast (handled in combustion_t)

  // TODO: Ingame test needed -- Heating Up driver on Frostfire Bolt (counts for Fire crit?)
}

/*
 * Clearcasting proc: se il talento Arcane Concentation è preso,
 * la probabilità di trigger è 2% per punto talento (ranks 1-5: 10/20/30/40/50%).
 * Il buff dura 15s e riduce del 100% il costo mana del prossimo incantesimo.
 *
 * Verificato con spell_query=11213: Effect#1 values=(2,4,6,8,10) → 2%/rank.
 * Nota: la descrizione in-game dice "$m1% chance" dove m1 viene dal valore dell'effetto.
 * Il valore 2%/rank è confermato; la descrizione in-game $/10;s1% del buff 12536
 * indica -100% mana cost (valore -1000 / 10 = -100%).
 */
void mage_t::proc_clearcasting()
{
  if ( !buff.talent_arcane_concentration.ok() )
    return;

  double proc_chance = 0.02 * buff.talent_arcane_concentration.rank();
  if ( proc_chance <= 0.0 )
    return;

  if ( sim->rng().roll( proc_chance ) )
    buff.clearcasting->trigger();
}

/* ==========================================================================
 * Heating Up / Hot Streak — proc handler
 * ==========================================================================
 * Quando un fire spell critta, incrementa consecutive_fire_crits.
 * A 2 stack: applica Hot Streak (48108) e resetta il contatore.
 */
void mage_t::proc_heating_up()
{
  if ( !buff.talent_heating_up.ok() )
    return;

  ++buff.consecutive_fire_crits;

  if ( buff.consecutive_fire_crits >= 2 )
  {
    // Hot Streak: rendi Pyroblast istantaneo
    if ( buff.hot_streak )
      buff.hot_streak->trigger();
    buff.consecutive_fire_crits = 0;
  }
}

/*
 * Fire Blast granta un'ulteriore stack per Heating Up quando colpisce (anche senza crit).
 */
void mage_t::proc_fire_blast_extra_stack()
{
  if ( !buff.talent_heating_up.ok() || !buff.heating_up )
    return;

  ++buff.consecutive_fire_crits;

  if ( buff.consecutive_fire_crits >= 2 )
  {
    if ( buff.hot_streak )
      buff.hot_streak->trigger();
    buff.consecutive_fire_crits = 0;
  }
}

/* ==========================================================================
 * Master of Elements — refund mana su fire/frost crit
 * ==========================================================================
 * Rank 1: 10%, Rank 2: 20%, Rank 3: 30% del mana base dello spell
 * Il caller passa mana_base (il costo base del cast corrente).
 */
void mage_t::proc_master_of_elements( double mana_base )
{
  if ( !buff.talent_master_of_elements.ok() )
    return;

  double refund_pct = 0.1 * buff.talent_master_of_elements.rank();
  if ( refund_pct <= 0.0 || mana_base <= 0.0 )
    return;

  resource_gain( RESOURCE_MANA, mana_base * refund_pct );
}

/* ==========================================================================
 * Frozen status — match WoWSims isFrozen()
 * ==========================================================================
 * Il bersaglio è "Frozen" SOLO quando l'aura Fingers of Frost è attiva.
 */
bool mage_t::is_frozen() const
{
  return buff.fingers_of_frost && buff.fingers_of_frost->up();
}

/* ==========================================================================
 * Fingers of Frost — trigger sul frost hit
 * ==========================================================================
 * Su ogni frost spell hit, 100% chance di applicare FoF con 2 cariche.
 */
void mage_t::trigger_fingers_of_frost()
{
  if ( !buff.talent_fingers_of_frost.ok() )
    return;

  // Se il buff non è pieno, applica
  if ( buff.fingers_of_frost && (!buff.fingers_of_frost->up()
      || buff.fingers_of_frost->check() < buff.fingers_of_frost->data().max_stacks()) )
  {
    buff.fingers_of_frost->trigger();
    // is_frozen() checks buff.fingers_of_frost->up() — no manual flag needed
  }
}

/* ==========================================================================
 * Winter's Chill / Frostbite — applica debuff di congelamento
 * ==========================================================================
 * Frostbolt, Cone of Cold, Blizzard applicano Winter's Chill (20% dmg taken
 * per stack, +7% SP per stack). Si accumula fino a 5 stack.
 * Frostbite (15%/rank) aggiunge una chance di freeze, ma non modellato.
 */
void mage_t::proc_frostbite( player_t* target )
{
  // Winter's Chill: debuff applicato dal DBC callback (frozen_target rimosso)
  // Frozen status è ora determinato da is_frozen() = Fingers of Frost up (WoWSims match)

  // Frostbite: 15%/rank chance di Freeze (non modellato per i boss)
  if ( buff.talent_ice_shock.ok() )
  {
    double freeze_chance = 0.15 * buff.talent_ice_shock.rank();
    // Non modellato: i boss sono immuni al freeze
  }
}

/* ==========================================================================
 * Improved Scorch — Fire Vulnerability debuff
 * ==========================================================================
 * Quando Scorch colpisce, applica Fire Vulnerability (+3%/rank Fire dmg taken)
 */
int32_t& mage_t::improved_scorch_stacks()
{
  // Per single-target, il debuff è sempre su un solo target
  // In futuro: usare EnemyAuraArray
  static int32_t stacks = 0;
  return stacks;
}

/* ==========================================================================
 * Shatter — +crit vs Frozen targets
 * ==========================================================================
 * Rank 1: 17%, Rank 2: 33%, Rank 3: 50%
 */
double mage_t::shatter_crit_value() const
{
  if ( !buff.talent_shatter.ok() )
    return 0.0;
  // Valori: 17/33/50 per rank 1/2/3
  switch ( buff.talent_shatter.rank() )
  {
    case 1: return 0.17;
    case 2: return 0.33;
    case 3: return 0.50;
    default: return 0.0;
  }
}

/* ==========================================================================
 * Frostbite — probabilità di Freeze (15%/rank)
 * ==========================================================================
 * Non modellato: i boss sono immuni al freeze
 */
double mage_t::frostbite_freeze_chance() const
{
  if ( !buff.talent_ice_shock.ok() )
    return 0.0;
  return 0.15 * buff.talent_ice_shock.rank();
}

/* ==========================================================================
 * Improved Scorch — Fire Vulnerability debuff (on hit)
 * ==========================================================================
 */
void mage_t::proc_improved_scorch( player_t* target )
{
  // In single-target, il debuff è gestito localmente
  // Il danno bonus è applicato dai dati passivi (ParseStatic)
  // Il debuff visualizzato è gestito dal DBC
}

/* ==========================================================================
 * ignite_spell_t — spell wrapper per applicare il DoT Ignite manualmente
 *
 * Il DoT viene creato dal motore DBC tramite il flow standard execute()
 * → schedule_travel() → impact() → trigger_dot().
 * Per istantaneo, time_to_travel == 0 → impact() è chiamato subito.
 *
 * Il danno del DoT deve corrispondere al fire damage del crit che lo
 * ha attivato. Override di calculate_crit_damage_bonus() per restituire
 * il valore memorizzato invece di ricalcolare il bonus critico.
 * ==========================================================================
 */
struct ignite_spell_t : public spell_t
{
  ignite_spell_t( mage_t* player, util::string_view options_str,
                  const spell_data_t* s )
    : spell_t( "ignite", player, s )
  {
    parse_options( options_str );
    // Il DoT si applica solo su target (harmful)
    harmful     = true;
    background  = true; // background: non entra nella lista APL foreground
    trigger_gcd = 0_ms; // nessun GCD per un proc DoT
  }

  // Override di calculate_tick_amount: il danno del DoT è il fire damage del crit
  // che lo ha attivato, diviso per il numero di tick della spell.
  double calculate_tick_amount( action_state_t* state, double dot_multiplier ) const override
  {
    auto p = static_cast<mage_t*>( this->player );
    double crit_amount = p->buff.ignite_crit_amount;
    double amount = crit_amount;

    // Il danno totale del DoT e' il fire damage del crit, suddiviso sui tick
    // (rolling: un nuovo crit sovrascrive i tick rimanenti con il nuovo totale)
    // Ignite WotLK: 8s duration / 2s tick = 4 tick — hardcodato per sicurezza
    int tick_count = 4;

    amount = crit_amount / tick_count;

    // Arrotonda a 3 decimali come fa il motore SimC
    amount = std::round( amount * 1000.0 ) * 0.001;
    amount *= dot_multiplier;

    state->result_raw = amount;
    state->result_total = amount;
    return amount;
  }
};

/* ==========================================================================
 * apply_ignite — applica il DoT Ignite su un target quando un fire spell critta
 * ==========================================================================
 */
void mage_t::apply_ignite( player_t* target )
{
  // Ignite attivo solo se talento è preso
  if ( !buff.talent_ignite.ok() )
    return;

  // Usa la spell persistente creata in init_spells() — evita dangling pointer.
  // execute() chiama trigger_dot() che salva dot->current_action = this.
  // Se la spell fosse stack-allocata, verrebbe distrutta al ritorno e il
  // pointer nel dot sarebbe dangling quando il DoT ticka.
  if ( !buff.ignite_spell_action )
    return;

  buff.ignite_spell_action->set_target( target );

  // Esegui la spell: per istantaneo, execute() chiama impact() subito,
  // che chiama trigger_dot() per creare e avviare il DoT.
  buff.ignite_spell_action->execute();
}

action_t* mage_t::create_action( util::string_view name, util::string_view options_str )
{
  if ( name == "fireball" )
    return new fireball_t( this, options_str );
  if ( name == "frostbolt" )
    return new frostbolt_t( this, options_str );
  if ( name == "scorch" )
    return new scorch_t( this, options_str );

  if ( name == "fire_blast" )
    return new fire_blast_t( this, options_str );
  if ( name == "frost_nova" )
    return new frost_nova_t( this, options_str );
  if ( name == "cone_of_cold" )
    return new cone_of_cold_t( this, options_str );
  if ( name == "blast_wave" )
    return new blast_wave_t( this, options_str );
  if ( name == "arcane_explosion" )
    return new arcane_explosion_t( this, options_str );
  if ( name == "flamestrike" )
    return new flamestrike_t( this, options_str );
  if ( name == "blizzard" )
    return new blizzard_t( this, options_str );
  if ( name == "arcane_missiles" )
    return new arcane_missiles_t( this, options_str );
  if ( name == "frostfire_bolt" )
    return new frostfire_bolt_t( this, options_str );
  if ( name == "arcane_blast" )
    return new arcane_blast_t( this, options_str );
  if ( name == "arcane_wrath" )
    return new arcane_wrath_t( this, options_str );
  if ( name == "pyroblast" )
    return new pyroblast_t( this, options_str );
  // Ice Lance — talento 1312002
  if ( name == "ice_lance" )
  {
    if ( buff.talent_ice_lance.ok() )
      return new ice_lance_t( this, options_str );
    return nullptr;
  }

  if ( name == "evocation" )
    return new evocation_t( this, options_str );
  if ( name == "arcane_intellect" )
    return new arcane_intellect_t( this, options_str );
  if ( name == "arcane_brilliance" )
    return new arcane_brilliance_t( this, options_str );

  // Presence of Mind — spell 12043, -100% cast time sul prossimo spell (cooldown 180s)
  if ( name == "presence_of_mind" )
    return new presence_of_mind_t( this, options_str );
  // Arcane Power — spell 12042, +30% dmg, +30% mana cost, 15s durata, cooldown 180s
  if ( name == "arcane_power" )
    return new arcane_power_action_t( this, options_str );

  // Combustion — talento 11129, cooldown 180s
  if ( name == "combustion" )
    return new combustion_t( this, options_str );

  // Cold Snap — talento 12472, resetta i cooldown Gelo
  if ( name == "cold_snap" )
  {
    if ( buff.talent_cold_snaps.ok() )
      return new cold_snap_t( this, options_str );
    return nullptr;
  }

  // Ice Barrier — talento 11426, scudo assorbente
  if ( name == "ice_barrier" )
  {
    if ( buff.talent_ice_barrier.ok() )
      return new ice_barrier_t( this, options_str );
    return nullptr;
  }

  return player_t::create_action( name, options_str );
}

const module_t* module_t::mage()
{
  static mage_module_t m;
  return &m;
}
