// ==========================================================================
// Dedmonwakeen's DPS-DPM Simulator.
// Send questions to natehieter@gmail.com
// ==========================================================================

#include "simulationcraft.hpp"
#include "action/parse_effects.hpp"
#include "class_modules/apl/shaman.hpp"

namespace {

struct shaman_t final : public player_t
{
  shaman_t( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) :
    player_t( sim, SHAMAN, name, r ) {}

  resource_e primary_resource() const override { return RESOURCE_MANA; }

  void init_base_stats() override;
  void init_spells() override;
  void create_buffs() override;
  void create_actions() override;

  std::string default_potion() const override   { return shaman_apl::potion( this ); }
  std::string default_flask() const override    { return shaman_apl::flask( this ); }
  std::string default_food() const override     { return shaman_apl::food( this ); }

  double composite_melee_attack_power() const override;
  void invalidate_cache( cache_e c ) override;

  // Maelstrom Weapon per-stack modifiers from spell 408505 (effect 1: cast time, effect 3: damage)
  double maelstrom_cast_mod() const;
  double maelstrom_damage_mod() const;

  action_t* create_action( util::string_view name, util::string_view options_str ) override;
  void init_action_list() override;

  struct buffs_t
  {
    buff_t* flametongue_weapon = nullptr;
    buff_t* rockbiter_weapon = nullptr;
    buff_t* windfury_weapon = nullptr;

    buff_t* strength_of_earth = nullptr;

    // Totems: the buff stands the totem and its period ticks the attack or the pulse
    buff_t* searing_totem = nullptr;
    buff_t* magma_totem = nullptr;
    buff_t* mana_spring_totem = nullptr;
    buff_t* mana_tide_totem = nullptr;

    // Maelstrom Weapon stacks (WoWSims: maelstromWeaponAura), up to 5, 30 s
    buff_t* maelstrom_weapon = nullptr;
    // Stormstrike: next Lightning Bolt / Chain Lightning / Earth Shock takes +20% damage
    buff_t* stormstrike_empower = nullptr;
  } buff;

  struct talents_t
  {
    // Enhancement
    // Row 1
    // player_talent_t thundering_strikes;

    // Row 2
    player_talent_t mental_dexterity;

    // Row 6
    player_talent_t maelstrom_weapon;
  } talent;

  action_t* flametongue_attack = nullptr;

  // Windfury Weapon (passive 439431: 20% per main-hand hit, 1.5 s ICD; 8233: +AP and extra attacks)
  action_t* windfury_strike = nullptr;
  cooldown_t* windfury_icd = nullptr;
  double windfury_chance = 0;
  double windfury_ap_bonus = 0;
  int windfury_extra_attacks = 0;
  bool windfury_strike_active = false;

  // Totem attacks (ticked by the totem buffs)
  action_t* searing_attack = nullptr;
  action_t* magma_pulse = nullptr;
  action_t* fire_nova_damage = nullptr;

  struct
  {
    spell_ranks_t earth_shock;
    spell_ranks_t flame_shock;
    spell_ranks_t flametongue_weapon;
    spell_ranks_t rockbiter_weapon;
    spell_ranks_t windfury_weapon;
    spell_ranks_t strength_of_earth_totem;
    spell_ranks_t lightning_bolt;
    spell_ranks_t chain_lightning;
  } rank;
};

// SHAMAN MODULE INTERFACE ==================================================

struct shaman_module_t : public module_t
{
  shaman_module_t() : module_t( SHAMAN ) {}

  player_t* create_player( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) const override
  {
    auto p = new shaman_t( sim, name, r );
    return p;
  }

  bool valid() const override
  {
    return true;
  }

  void register_actor_initializers( sim_t* ) const override {}

  void register_hotfixes() const override {}
};

template <class Base>
struct shaman_action_t : public parse_action_effects_t<Base>
{
private:
  using ab = parse_action_effects_t<Base>;

public:
  using base_t = shaman_action_t<Base>;

  template <typename... Args>
  shaman_action_t( Args&&... args ) : ab( std::forward<Args>( args )... ) {}

  shaman_t* p()
  { return debug_cast<shaman_t*>( this->player ); }

  const shaman_t* p() const
  { return debug_cast<const shaman_t*>( this->player ); }
};


using shaman_attack_t = shaman_action_t<melee_attack_t>;
using shaman_spell_t  = shaman_action_t<spell_t>;

void shaman_t::init_base_stats()
{
  base.attack_power_per_strength = 2.0;

  player_t::init_base_stats();

  base.stats.attack_power = 2.0 * level() - 20.0;

  // original classic crit rates according to
  // * https://github.com/wowsims/classic/blob/master/sim/core/base_stats.go#L84
  // TODO: Verify in-game
  base.attack_crit_chance = get_passive_player_value( 0.017, "all_crit" );
  base.spell_crit_chance = get_passive_player_value( 0.023, "all_crit" );
}

void shaman_t::init_spells()
{
  player_t::init_spells();

  rank.earth_shock = spell_ranks_t( this,
    spell_container_t().set_spell( 8042 ),
    spell_container_t().set_spell( 8044 ),
    spell_container_t().set_spell( 8045 ),
    spell_container_t().set_spell( 8046 ),
    spell_container_t().set_spell( 10412 ),
    spell_container_t().set_spell( 10413 ),
    spell_container_t().set_spell( 10414 )
  );
  rank.flame_shock = spell_ranks_t( this,
    spell_container_t().set_spell( 8050 ),
    spell_container_t().set_spell( 8052 ),
    spell_container_t().set_spell( 8053 ),
    spell_container_t().set_spell( 10447 ),
    spell_container_t().set_spell( 10448 ),
    spell_container_t().set_spell( 29228 )
  );
  rank.flametongue_weapon = spell_ranks_t( this,
    spell_container_t().set_spell( 8024 ).set_driver( 8026 ).set_attack( 29469 ),
    spell_container_t().set_spell( 8027 ).set_driver( 8028 ).set_attack( 29470 ),
    spell_container_t().set_spell( 8030 ).set_driver( 8029 ).set_attack( 10444 ),
    spell_container_t().set_spell( 16339 ).set_driver( 10445 ).set_attack( 10444 ),
    spell_container_t().set_spell( 16341 ).set_driver( 16343 ).set_attack( 10444 ),
    spell_container_t().set_spell( 16342 ).set_driver( 16344 ).set_attack( 10444 )
  );
  rank.windfury_weapon = spell_ranks_t( this,
    spell_container_t().set_spell( 8232 ),
    spell_container_t().set_spell( 8235 ),
    spell_container_t().set_spell( 10486 ),
    spell_container_t().set_spell( 16362 )
  );
  rank.rockbiter_weapon = spell_ranks_t( this,
    spell_container_t().set_spell( 8017 ).set_passive( 10400 ),
    spell_container_t().set_spell( 8018 ).set_passive( 15567 ),
    spell_container_t().set_spell( 8019 ).set_passive( 15568 ),
    spell_container_t().set_spell( 10399 ).set_passive( 15569 ),
    spell_container_t().set_spell( 16314 ).set_passive( 16311 ),
    spell_container_t().set_spell( 16315 ).set_passive( 16312 ),
    spell_container_t().set_spell( 16316 ).set_passive( 16313 )
  );
  rank.strength_of_earth_totem = spell_ranks_t( this,
    spell_container_t().set_spell( 8075 ).set_aura( 8076 ),
    spell_container_t().set_spell( 8160 ).set_aura( 8162 ),
    spell_container_t().set_spell( 8161 ).set_aura( 8163 ),
    spell_container_t().set_spell( 10442 ).set_aura( 10441 ),
    spell_container_t().set_spell( 25361 ).set_aura( 25362 )
  );
  // Lightning Bolt ranks 1-10 (WoWSims: lightningBoltRanks; rank 8 = 10392, rank 10 = 15208)
  rank.lightning_bolt = spell_ranks_t( this,
    spell_container_t().set_spell( 403 ),
    spell_container_t().set_spell( 529 ),
    spell_container_t().set_spell( 548 ),
    spell_container_t().set_spell( 915 ),
    spell_container_t().set_spell( 943 ),
    spell_container_t().set_spell( 6041 ),
    spell_container_t().set_spell( 10391 ),
    spell_container_t().set_spell( 10392 ),
    spell_container_t().set_spell( 15207 ),
    spell_container_t().set_spell( 15208 )
  );
  // Chain Lightning ranks 1-4 (rank 4 = 10605)
  rank.chain_lightning = spell_ranks_t( this,
    spell_container_t().set_spell( 421 ),
    spell_container_t().set_spell( 930 ),
    spell_container_t().set_spell( 2860 ),
    spell_container_t().set_spell( 10605 )
  );

  parse_all_class_passives();
  parse_all_passive_talents();

  talent.mental_dexterity = find_talent_spell( talent_tree::CLASS, "Mental Dexterity" );
  talent.maelstrom_weapon = find_talent_spell( talent_tree::CLASS, "Maelstrom Weapon" );
}

double shaman_t::composite_melee_attack_power() const
{
  double ap = player_t::composite_melee_attack_power();

  ap += std::floor( talent.mental_dexterity->effectN( 1 ).percent() * cache.intellect() );

  // Windfury extra attacks carry the +AP of 8233 while they are dealt
  if ( windfury_strike_active )
    ap += windfury_ap_bonus;

  return ap;
}

double shaman_t::maelstrom_cast_mod() const
{
  return find_spell( 408505, SPEC_NONE )->effectN( 1 ).percent();
}

double shaman_t::maelstrom_damage_mod() const
{
  return find_spell( 408505, SPEC_NONE )->effectN( 3 ).percent();
}

void shaman_t::invalidate_cache( cache_e c )
{
  player_t::invalidate_cache( c );

  if ( c == CACHE_INTELLECT && talent.mental_dexterity.ok() )
    invalidate_cache( CACHE_ATTACK_POWER );
}

// ==========================================================================
// Shaman Shock Spells
// ==========================================================================

// TODO: Shared shock abstraction?

// Stormstrike empower: Lightning Bolt, Chain Lightning and Earth Shock take the bonus of the next
// Stormstrike (WoWSims: the aura consumed by these spells, 20% from the Stormstrike effect 2)
struct stormstrike_nature_spell_t : public shaman_spell_t
{
  stormstrike_nature_spell_t( util::string_view name, shaman_t* player, const spell_data_t* s ) :
    shaman_spell_t( name, player, s )
  {}

  double composite_da_multiplier( const action_state_t* state ) const override
  {
    double m = shaman_spell_t::composite_da_multiplier( state );

    if ( p()->buff.stormstrike_empower->check() )
      m *= 1.0 + p()->buff.stormstrike_empower->default_value;

    return m;
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.stormstrike_empower->expire();
  }
};

// Earth Shock

struct earth_shock_t : public stormstrike_nature_spell_t
{
  earth_shock_t( shaman_t* player, util::string_view options_str ) :
    stormstrike_nature_spell_t( "earth_shock", player, player->rank.earth_shock.find_rank()->spell() )
  {
    parse_options( options_str );

    cooldown           = player->get_cooldown( "shock" );
    cooldown->duration = data().cooldown();
  }
};

// Flame Shock

struct flame_shock_t : public shaman_spell_t
{
  flame_shock_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "flame_shock", player, player->rank.flame_shock.find_rank()->spell() )
  {
    parse_options( options_str );

    cooldown           = player->get_cooldown( "shock" );
    cooldown->duration = data().cooldown();
  }
};

// ==========================================================================
// Lightning Bolt
// Maelstrom Weapon: each stack takes 20% off the cast time and cost and adds 15% damage (408505
// effects 1 and 3), up to five stacks; the cast consumes them. Enhancement APL casts it at five.

struct lightning_bolt_t : public stormstrike_nature_spell_t
{
  lightning_bolt_t( shaman_t* player, util::string_view options_str ) :
    stormstrike_nature_spell_t( "lightning_bolt", player, player->rank.lightning_bolt.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  double maelstrom_stacks() const
  {
    if ( !p()->talent.maelstrom_weapon.ok() )
      return 0;

    return p()->buff.maelstrom_weapon->check();
  }

  timespan_t execute_time() const override
  {
    timespan_t t = shaman_spell_t::execute_time();

    if ( maelstrom_stacks() > 0 )
      t *= 1.0 + maelstrom_stacks() * p()->maelstrom_cast_mod();

    return t;
  }

  double composite_da_multiplier( const action_state_t* state ) const override
  {
    double m = stormstrike_nature_spell_t::composite_da_multiplier( state );

    if ( maelstrom_stacks() > 0 )
      m *= 1.0 + maelstrom_stacks() * p()->maelstrom_damage_mod();

    return m;
  }

  void execute() override
  {
    stormstrike_nature_spell_t::execute();

    if ( maelstrom_stacks() > 0 )
      p()->buff.maelstrom_weapon->expire();
  }
};

// Chain Lightning

struct chain_lightning_t : public stormstrike_nature_spell_t
{
  chain_lightning_t( shaman_t* player, util::string_view options_str ) :
    stormstrike_nature_spell_t( "chain_lightning", player, player->rank.chain_lightning.find_rank()->spell() )
  {
    parse_options( options_str );

    cooldown           = player->get_cooldown( "chain_lightning" );
    cooldown->duration = data().cooldown();
  }
};

// Stormstrike (melee, instant; +20% damage from the next nature spell via stormstrike_nature_spell_t)

struct stormstrike_t : public shaman_attack_t
{
  stormstrike_t( shaman_t* player, util::string_view options_str ) :
    shaman_attack_t( "stormstrike", player, player->find_spell( 17364, SPEC_NONE ) )
  {
    parse_options( options_str );

    weapon             = &player->equipped_weapons[ SLOT_MAIN_HAND ];
    weapon_multiplier  = 1.0;   // Weapon Damage% effect 3 = 100
    normalize_weapon_speed = true;
    cooldown           = player->get_cooldown( "stormstrike" );
    cooldown->duration = data().cooldown();
  }

  void impact( action_state_t* state ) override
  {
    shaman_attack_t::impact( state );

    if ( result_is_hit( state->result ) )
      p()->buff.stormstrike_empower->trigger();
  }
};

// ==========================================================================
// Shaman Weapon Imbues
// ==========================================================================

// Windfury extra attack: a main-hand weapon hit with the +AP of 8233 (windfury_strike_active), dealt
// by windfury_weapon_t's proc. The strike spell 439440 is not in the SimC data, so it is a plain hit.
struct windfury_strike_t : public shaman_attack_t
{
  windfury_strike_t( shaman_t* player ) :
    shaman_attack_t( "windfury_strike", player, spell_data_t::nil() )
  {
    weapon            = &player->equipped_weapons[ SLOT_MAIN_HAND ];
    weapon_multiplier = 1.0;
    school            = SCHOOL_PHYSICAL;
    trigger_gcd       = 0_ms;
    background        = true;
    may_glance        = true;
    may_crit          = true;
    may_dodge         = true;
    may_parry         = true;
    special           = true;
  }

  void execute() override
  {
    p()->windfury_strike_active = true;
    shaman_attack_t::execute();
    p()->windfury_strike_active = false;
  }
};

struct windfury_weapon_t : public shaman_spell_t
{
  windfury_weapon_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "windfury_weapon", player, player->rank.windfury_weapon.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful = false;
    target = player;
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.flametongue_weapon->expire();
    p()->buff.rockbiter_weapon->expire();
    p()->buff.windfury_weapon->trigger();
  }

  bool ready() override
  {
    if ( p()->buff.windfury_weapon->check() )
      return false;

    return shaman_spell_t::ready();
  }
};

struct flametongue_attack_t : public shaman_spell_t
{
  flametongue_attack_t( shaman_t* player ) :
    shaman_spell_t( "flametongue_attack", player, player->rank.flametongue_weapon.find_rank()->attack() )
  {
    background = true;

    auto driver = player->rank.flametongue_weapon.find_rank()->driver();

    double proc_value = driver->effectN( 1 ).average( player, player->level() );
    double weapon_speed = player->equipped_weapons[ SLOT_MAIN_HAND ].swing_time.total_seconds();

    base_dd_min = base_dd_max = proc_value * weapon_speed / 100.0;
  }
};

struct flametongue_weapon_t : public shaman_spell_t
{
  flametongue_weapon_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "flametongue_weapon", player, player->rank.flametongue_weapon.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful = false;
    target = player;
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.rockbiter_weapon->expire();
    p()->buff.windfury_weapon->expire();
    p()->buff.flametongue_weapon->trigger();
  }

  bool ready() override
  {
    if ( p()->buff.flametongue_weapon->check() )
      return false;

    return shaman_spell_t::ready();
  }
};

// rockbiter weapon

struct rockbiter_weapon_t : public shaman_spell_t
{
  rockbiter_weapon_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "rockbiter_weapon", player, player->rank.rockbiter_weapon.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful = false;
    target = player;
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.flametongue_weapon->expire();
    p()->buff.windfury_weapon->expire();
    p()->buff.rockbiter_weapon->trigger();
  }

  bool ready() override
  {
    if ( p()->buff.rockbiter_weapon->check() )
      return false;

    return shaman_spell_t::ready();
  }
};

// ==========================================================================
// Shaman Totems
// ==========================================================================

// TODO: Totem element exclusivity
// TODO: Make totems a unit for use with range?
// TODO: Party buff

struct strength_of_earth_totem_t : public shaman_spell_t
{
  strength_of_earth_totem_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "strength_of_earth_totem", player, player->rank.strength_of_earth_totem.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful = false;
    background = sim->overrides.strength_of_earth_totem != 0;
    target = player;
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.strength_of_earth->trigger();
  }
};

// Fire totems (Searing, Magma) share the fire slot. Each totem is a buff that ticks its attack; the
// attacks hit the current target only (single target), not every enemy in the radius.

// Searing Totem attack: 10436 every cast time of 10436 plus 225 ms (the period of WoWSims EV-0011)
struct searing_attack_t : public shaman_spell_t
{
  searing_attack_t( shaman_t* player ) :
    shaman_spell_t( "searing_attack", player, player->find_spell( 10436, SPEC_NONE ) )
  {
    background = true;
  }
};

struct searing_totem_t : public shaman_spell_t
{
  searing_totem_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "searing_totem", player, player->find_spell( 10438, SPEC_NONE ) )
  {
    parse_options( options_str );
    harmful = false;
    target  = player;
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.magma_totem->expire();
    p()->buff.searing_totem->trigger();
  }
};

// Magma Totem pulse: 10581 every 2 s (period of the passive 10584)
struct magma_pulse_t : public shaman_spell_t
{
  magma_pulse_t( shaman_t* player ) :
    shaman_spell_t( "magma_pulse", player, player->find_spell( 10581, SPEC_NONE ) )
  {
    background = true;
  }
};

struct magma_totem_t : public shaman_spell_t
{
  magma_totem_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "magma_totem", player, player->find_spell( 10587, SPEC_NONE ) )
  {
    parse_options( options_str );
    harmful = false;
    target  = player;
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.searing_totem->expire();
    p()->buff.magma_totem->trigger();
  }
};

// Fire Nova (408345): 408428 on the target, only while a fire totem stands (the totem is not consumed,
// as in WoWSims)
struct fire_nova_damage_t : public shaman_spell_t
{
  fire_nova_damage_t( shaman_t* player ) :
    shaman_spell_t( "fire_nova_damage", player, player->find_spell( 408428, SPEC_NONE ) )
  {
    background = true;
  }
};

struct fire_nova_t : public shaman_spell_t
{
  fire_nova_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "fire_nova", player, player->find_spell( 408345, SPEC_NONE ) )
  {
    parse_options( options_str );

    cooldown           = player->get_cooldown( "fire_nova" );
    cooldown->duration = data().cooldown();
  }

  bool ready() override
  {
    if ( !p()->buff.searing_totem->check() && !p()->buff.magma_totem->check() )
      return false;

    return shaman_spell_t::ready();
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->fire_nova_damage->execute_on_target( target );
  }
};

// Mana Spring Totem (10497): pulses 10494 mana every 2 s (own mana only: the sim has one player)
struct mana_spring_totem_t : public shaman_spell_t
{
  mana_spring_totem_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "mana_spring_totem", player, player->find_spell( 10497, SPEC_NONE ) )
  {
    parse_options( options_str );
    harmful = false;
    target  = player;
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.mana_spring_totem->trigger();
  }
};

// Mana Tide Totem (16190): 16191 mana every 3 s for its 13 s, 300 s cooldown
struct mana_tide_totem_t : public shaman_spell_t
{
  mana_tide_totem_t( shaman_t* player, util::string_view options_str ) :
    shaman_spell_t( "mana_tide_totem", player, player->find_spell( 16190, SPEC_NONE ) )
  {
    parse_options( options_str );
    harmful = false;
    target  = player;

    cooldown           = player->get_cooldown( "mana_tide_totem" );
    cooldown->duration = data().cooldown();
  }

  void execute() override
  {
    shaman_spell_t::execute();

    p()->buff.mana_tide_totem->trigger();
  }
};

// ==========================================================================
// Shaman Attack
// ==========================================================================

// shaman_attack_t::impact ============================================

// Melee Attack =============================================================

struct shaman_melee_t : public shaman_attack_t
{
  shaman_melee_t( util::string_view name, player_t* player, weapon_t* w )
    : shaman_attack_t( name, player, spell_data_t::nil() )
  {
    weapon            = w;
    weapon_multiplier = 1.0;
    base_execute_time = w->swing_time;
    school            = SCHOOL_PHYSICAL;
    trigger_gcd       = 0_ms;

    background        = true;
    repeating         = true;
    may_glance        = true;
    may_crit          = true;
    may_dodge         = true;
    may_parry         = true;
    special           = false;
  }

  void impact( action_state_t* state ) override
  {
    shaman_attack_t::impact( state );

    if ( result_is_hit( state->result ) && p()->buff.flametongue_weapon->check() )
      p()->flametongue_attack->execute_on_target( state->target );

    // Windfury Weapon: 20% per hit (439431), 1.5 s ICD; the extra attacks follow the hit
    if ( result_is_hit( state->result ) && p()->buff.windfury_weapon->check() && p()->windfury_icd->up() &&
         rng().roll( p()->windfury_chance ) )
    {
      p()->windfury_icd->start();
      for ( int i = 0; i < p()->windfury_extra_attacks; i++ )
        p()->windfury_strike->execute_on_target( state->target );
    }

    // Maelstrom Weapon: PPM from the talent (408498 effect 2) scaled to this weapon's speed
    if ( result_is_hit( state->result ) && p()->talent.maelstrom_weapon.ok() )
    {
      double ppm   = p()->talent.maelstrom_weapon->effectN( 2 ).base_value();
      double speed = weapon->swing_time.total_seconds();
      p()->buff.maelstrom_weapon->trigger( 1, buff_t::DEFAULT_VALUE(), ppm * speed / 60.0 );
    }
  }
};


struct shaman_auto_attack_t : public shaman_attack_t
{
  shaman_auto_attack_t( shaman_t* p, util::string_view options_str )
    : shaman_attack_t( "auto_attack", p, spell_data_t::nil() )
  {
    parse_options( options_str );
    trigger_gcd           = 0_ms;
    ignore_false_positive = true;

    assert( p->equipped_weapons[ SLOT_MAIN_HAND ].type != WEAPON_NONE );

    p->main_hand_attack = new shaman_melee_t( "melee", p, &p->equipped_weapons[ SLOT_MAIN_HAND ] );
  }

  void execute() override
  {
    player->main_hand_attack->schedule_execute();
  }

  bool ready() override
  {
    if ( player->is_moving() )
    {
      return false;
    }
    return player->main_hand_attack->execute_event == nullptr;
  }
};

action_t* shaman_t::create_action( util::string_view name, util::string_view options_str )
{
  if ( name == "auto_attack" )
    return new shaman_auto_attack_t( this, options_str );

  if ( name == "earth_shock" )
    return new earth_shock_t( this, options_str );
  if ( name == "flame_shock" )
    return new flame_shock_t( this, options_str );

  if ( name == "lightning_bolt" )
    return new lightning_bolt_t( this, options_str );
  if ( name == "chain_lightning" )
    return new chain_lightning_t( this, options_str );
  if ( name == "stormstrike" )
    return new stormstrike_t( this, options_str );

  if ( name == "flametongue_weapon" )
    return new flametongue_weapon_t( this, options_str );
  if ( name == "rockbiter_weapon" )
    return new rockbiter_weapon_t( this, options_str );

  if ( name == "strength_of_earth_totem" )
    return new strength_of_earth_totem_t( this, options_str );
  if ( name == "searing_totem" )
    return new searing_totem_t( this, options_str );
  if ( name == "magma_totem" )
    return new magma_totem_t( this, options_str );
  if ( name == "mana_spring_totem" )
    return new mana_spring_totem_t( this, options_str );
  if ( name == "mana_tide_totem" )
    return new mana_tide_totem_t( this, options_str );
  if ( name == "fire_nova" )
    return new fire_nova_t( this, options_str );
  if ( name == "windfury_weapon" )
    return new windfury_weapon_t( this, options_str );

  return player_t::create_action( name, options_str );
}

void shaman_t::create_buffs()
{
  player_t::create_buffs();

  buff.flametongue_weapon = make_buff( this, "flametongue_weapon", rank.flametongue_weapon.find_rank()->spell() );
  buff.rockbiter_weapon = make_buff<stat_buff_t>( this, "rockbiter_weapon", rank.rockbiter_weapon.find_rank()->passive() );

  auto soet_rank = rank.strength_of_earth_totem.find_rank();
  buff.strength_of_earth = make_buff<stat_buff_t>( this, "strength_of_earth", soet_rank->aura() )
    ->set_duration( soet_rank->spell()->duration() );

  const spell_data_t* mw = find_spell( 408505, SPEC_NONE );
  buff.maelstrom_weapon = make_buff( this, "maelstrom_weapon", mw )
    ->set_max_stack( 5 );

  const spell_data_t* stormstrike = find_spell( 17364, SPEC_NONE );
  buff.stormstrike_empower = make_buff( this, "stormstrike_empower" )
    ->set_duration( stormstrike->duration() )
    ->set_default_value( stormstrike->effectN( 2 ).percent() );

  buff.windfury_weapon = make_buff( this, "windfury_weapon", rank.windfury_weapon.find_rank()->spell() );

  const spell_data_t* windfury_passive = find_spell( 439431, SPEC_NONE );
  windfury_chance = windfury_passive->proc_chance();
  windfury_icd    = get_cooldown( "windfury_weapon_icd" );
  windfury_icd->duration = windfury_passive->internal_cooldown();

  // Totems: the period is the one of the spell (cast time, or effect period); the attack and pulse
  // actions are created in create_actions() and read at tick time
  const spell_data_t* searing = find_spell( 10438, SPEC_NONE );
  buff.searing_totem = make_buff( this, "searing_totem" )
    ->set_duration( searing->duration() )
    ->set_period( find_spell( 10436, SPEC_NONE )->cast_time() + timespan_t::from_millis( 225 ) )
    ->set_tick_callback( [ this ]( buff_t*, int, timespan_t ) { searing_attack->execute_on_target( target ); } );

  const spell_data_t* magma = find_spell( 10587, SPEC_NONE );
  buff.magma_totem = make_buff( this, "magma_totem" )
    ->set_duration( magma->duration() )
    ->set_period( find_spell( 10584, SPEC_NONE )->effectN( 1 ).period() )
    ->set_tick_callback( [ this ]( buff_t*, int, timespan_t ) { magma_pulse->execute_on_target( target ); } );

  const spell_data_t* mana_spring = find_spell( 10494, SPEC_NONE );
  buff.mana_spring_totem = make_buff( this, "mana_spring_totem" )
    ->set_duration( find_spell( 10497, SPEC_NONE )->duration() )
    ->set_period( mana_spring->effectN( 1 ).period() )
    ->set_tick_callback( [ this, mana_spring ]( buff_t*, int, timespan_t ) {
        resource_gain( RESOURCE_MANA, mana_spring->effectN( 1 ).average( this, level() ), get_gain( "mana_spring_totem" ) ); } );

  const spell_data_t* mana_tide = find_spell( 16191, SPEC_NONE );
  buff.mana_tide_totem = make_buff( this, "mana_tide_totem" )
    ->set_duration( find_spell( 16190, SPEC_NONE )->duration() )
    ->set_period( mana_tide->effectN( 1 ).period() )
    ->set_tick_callback( [ this, mana_tide ]( buff_t*, int, timespan_t ) {
        resource_gain( RESOURCE_MANA, mana_tide->effectN( 1 ).average( this, level() ), get_gain( "mana_tide_totem" ) ); } );
}

void shaman_t::create_actions()
{
  flametongue_attack = new flametongue_attack_t( this );

  windfury_strike = new windfury_strike_t( this );
  searing_attack  = new searing_attack_t( this );
  magma_pulse     = new magma_pulse_t( this );
  fire_nova_damage = new fire_nova_damage_t( this );

  const spell_data_t* windfury_extra = find_spell( 8233, SPEC_NONE );
  windfury_ap_bonus      = windfury_extra->effectN( 1 ).average( this, level() );
  windfury_extra_attacks = as<int>( windfury_extra->effectN( 2 ).base_value() );

  player_t::create_actions();
}

void shaman_t::init_action_list()
{
  if ( !action_list_str.empty() )
  {
    player_t::init_action_list();
    return;
  }

  clear_action_priority_lists();
  shaman_apl::shaman( this );
  use_default_action_list = true;
  player_t::init_action_list();
}

}  // namespace

const module_t* module_t::shaman()
{
  static ::shaman_module_t m;
  return &m;
}
