//==========================================================================
// Dedmonwakeen's DPS-DPM Simulator.
// Send questions to natehieter@gmail.com
// ==========================================================================

#include "simulationcraft.hpp"
#include "action/parse_effects.hpp"
#include "class_modules/apl/hunter.hpp"

// TODO: Default to max distance
// TODO: ItemDamageRanged for ranged weapon damage multipliers
// TODO: Does "plain" +Attack Power contribute to RAP?

namespace
{
// =========================================================================
// Hunter
// =========================================================================

struct hunter_pet_t;

struct hunter_t final : public parse_player_effects_t
{
  using base_t = parse_player_effects_t;

  hunter_t( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) :
    base_t( sim, HUNTER, name, r ) {}

  resource_e primary_resource() const override { return RESOURCE_MANA; }

  void init_spells() override;
  void init_base_stats() override;
  void init_action_list() override;
  void init_finished() override;

  action_t* create_action( util::string_view name, util::string_view options_str ) override;
  void create_buffs() override;
  void create_options() override;
  void create_pets() override;
  void arise() override;
  void assess_damage( school_e, result_amount_type, action_state_t* ) override;

  void parse_player_effects() {}
  void apply_action_effects( action_t* ) {}

  // Action list used when no action list is given: "turret" (Beast Mastery, Marksmanship) or "weave" (Survival melee).
  std::string hunter_style = "turret";

  hunter_pet_t* pet = nullptr;

  struct buffs_t
  {
    buff_t* aspect_of_the_hawk = nullptr;
    buff_t* hunters_mark       = nullptr;
    buff_t* rapid_fire         = nullptr;
    // Defensive State (5302): opened by a dodged melee attack, enables Mongoose Bite for its duration
    buff_t* defensive_state    = nullptr;
  } buff;

  struct
  {
    // Sniper Shot (talent Sniper Shot, spell 1310687)
    player_talent_t sniper_shot;
    // Bestial Wrath (class talent, spell 19574): needs the pet
    player_talent_t bestial_wrath;
  } talent;

  struct
  {
    spell_ranks_t aspect_of_the_hawk;
    spell_ranks_t arcane_shot;
    spell_ranks_t aimed_shot;
    spell_ranks_t multi_shot;
    spell_ranks_t serpent_sting;
    spell_ranks_t hunters_mark;
    spell_ranks_t sniper_shot;
    spell_ranks_t raptor_strike;
    spell_ranks_t wing_clip;
    spell_ranks_t mongoose_bite;
  } rank;
};

template <class Base>
struct hunter_action_t : public parse_action_effects_t<Base>
{
  private:
    using ab = parse_action_effects_t<Base>;

  public:
    using base_t = hunter_action_t<Base>;

    template <typename... Args>
    hunter_action_t( Args&&... args ) : ab( std::forward<Args>( args )... ) {
      if ( ab::data().ok() )
        p()->apply_action_effects( this );
    }

    hunter_t* p()
    { return debug_cast<hunter_t*>( this->player ); }

    const hunter_t* p() const
    { return debug_cast<const hunter_t*>( this->player ); }
};

using hunter_melee_t  = hunter_action_t<melee_attack_t>;
using hunter_ranged_t = hunter_action_t<ranged_attack_t>;
using hunter_spell_t  = hunter_action_t<spell_t>;

// ================================================================================
// Hunter Buffs
// ================================================================================
struct aspect_of_the_hawk_t : public hunter_spell_t
{
  aspect_of_the_hawk_t( hunter_t* player, util::string_view options_str ) :
    hunter_spell_t( "aspect_of_the_hawk", player, player->rank.aspect_of_the_hawk.find_rank()->spell() )
  {
    parse_options( options_str );

    harmful  = false;
    may_miss = false;

    target   = player;
  }

  void execute() override
  {
    hunter_spell_t::execute();

    p()->buff.aspect_of_the_hawk->trigger();
  }
};


// ================================================================================
// Hunter Ranged
// ================================================================================

struct hunter_ranged_attack_t : public hunter_ranged_t
{
  bool first = true;

  hunter_ranged_attack_t( hunter_t* player, util::string_view name )
    : hunter_ranged_t( name, player, player->find_spell( 75 ) )
  {
    weapon            = &player->equipped_weapons[ SLOT_RANGED ];
    weapon_multiplier = 1.0;
    base_execute_time = weapon->swing_time;
    school            = SCHOOL_PHYSICAL;
    trigger_gcd       = 0_ms;

    background        = true;
    repeating         = true;
    may_crit          = true;
    special           = false;
  }

  void reset() override
  {
    hunter_ranged_t::reset();
    first = true;
  }

  timespan_t execute_time() const override
  {
    if ( !player->in_combat )
      return 10_ms;
    if ( first )
      return 100_ms;
    return hunter_ranged_t::execute_time();
  }

  void execute() override
  {
    first = false;
    hunter_ranged_t::execute();
  }
};

struct hunter_auto_shot_t : public hunter_ranged_t
{
  hunter_auto_shot_t( hunter_t* player, util::string_view options_str )
    : hunter_ranged_t( "auto_shot", player, player->find_spell( 75 ) )
  {
    parse_options( options_str );

    trigger_gcd           = 0_ms;
    ignore_false_positive = true;

    assert( player->equipped_weapons[ SLOT_RANGED ].type != WEAPON_NONE );

    player->ranged_attack = new hunter_ranged_attack_t( player, "auto_shot" );
  }

  void execute() override
  {
    p()->ranged_attack->schedule_execute();
  }

  bool ready() override
  {
    // TODO: Copied from auto attacks and not correct for hunter.
    // Figure out the auto shot timers around movement. Roughly seemed like you could move until about 0.5s before
    // the next shot to avoid interruption
    if ( p()->is_moving() )
    {
      return false;
    }

    return p()->ranged_attack->execute_event == nullptr;
  }
};

struct arcane_shot_t : public hunter_ranged_t
{
  arcane_shot_t( hunter_t* player, util::string_view options_str )
    : hunter_ranged_t( "arcane_shot", player, player->rank.arcane_shot.find_rank()->spell() )
  {
    parse_options( options_str );

    // TODO Forever: Verify at ranks higher than 1. Only tested at low levels
    attack_power_mod.direct = 0.10;
  }
};

struct aimed_shot_t : public hunter_ranged_t
{
  aimed_shot_t( hunter_t* player, util::string_view options_str )
    : hunter_ranged_t( "aimed_shot", player, player->rank.aimed_shot.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

struct multi_shot_t : public hunter_ranged_t
{
  multi_shot_t( hunter_t* player, util::string_view options_str )
    : hunter_ranged_t( "multi_shot", player, player->rank.multi_shot.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

struct sniper_shot_t : public hunter_ranged_t
{
  sniper_shot_t( hunter_t* player, util::string_view options_str )
    : hunter_ranged_t( "sniper_shot", player, player->rank.sniper_shot.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  bool ready() override
  {
    // Only castable with the talent taken (the APL line stays valid without it).
    if ( !p()->talent.sniper_shot.ok() )
      return false;

    return hunter_ranged_t::ready();
  }
};

struct hunters_mark_t : public hunter_spell_t
{
  hunters_mark_t( hunter_t* player, util::string_view options_str )
    : hunter_spell_t( "hunters_mark", player, player->rank.hunters_mark.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    hunter_spell_t::execute();

    p()->buff.hunters_mark->trigger();
  }
};

struct rapid_fire_t : public hunter_spell_t
{
  rapid_fire_t( hunter_t* player, util::string_view options_str )
    : hunter_spell_t( "rapid_fire", player, player->find_spell( 3045 ) )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    hunter_spell_t::execute();

    p()->buff.rapid_fire->trigger();
  }
};

struct serpent_sting_t : public hunter_ranged_t
{
  serpent_sting_t( hunter_t* player, util::string_view options_str )
    : hunter_ranged_t( "serpent_sting", player, player->rank.serpent_sting.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Survival melee (weave): Raptor Strike, Mongoose Bite and Wing Clip, main hand weapon.
struct raptor_strike_t : public hunter_melee_t
{
  raptor_strike_t( hunter_t* player, util::string_view options_str )
    : hunter_melee_t( "raptor_strike", player, player->rank.raptor_strike.find_rank()->spell() )
  {
    parse_options( options_str );
    weapon = &player->equipped_weapons[ SLOT_MAIN_HAND ];
  }
};

// Mongoose Bite: usable only while Defensive State (opened by a dodged melee attack) is up. WoWSims also allows it
// with Expose Prey; that talent is not modelled here.
struct mongoose_bite_t : public hunter_melee_t
{
  mongoose_bite_t( hunter_t* player, util::string_view options_str )
    : hunter_melee_t( "mongoose_bite", player, player->rank.mongoose_bite.find_rank()->spell() )
  {
    parse_options( options_str );
    weapon = &player->equipped_weapons[ SLOT_MAIN_HAND ];
  }

  bool ready() override
  {
    if ( !p()->buff.defensive_state->check() )
      return false;

    return hunter_melee_t::ready();
  }

  void execute() override
  {
    hunter_melee_t::execute();

    p()->buff.defensive_state->expire();
  }
};

struct wing_clip_t : public hunter_melee_t
{
  wing_clip_t( hunter_t* player, util::string_view options_str )
    : hunter_melee_t( "wing_clip", player, player->rank.wing_clip.find_rank()->spell() )
  {
    parse_options( options_str );
    weapon = &player->equipped_weapons[ SLOT_MAIN_HAND ];
  }
};

// ================================================================================
// Hunter Pet (Raptor)
// ================================================================================
// Stats as in WoWSims (sim/hunter/pets.go): attack power 0.3 * 14 * creature auto attack dps of the level,
// swing (dps - AP / 14) * 2 with +-20 %, 2 s speed. The creature dps is read from the expected stats (dbc).
// TODO: Happiness (+25 % damage in WoWSims) is not in the spell data: not applied.
// TODO: Owner stat inheritance (AP 10 % of the owner's, crit, hit) not applied: the pet keeps its base stats.
struct hunter_pet_t final : public pet_t
{
  using base_t = pet_t;

  struct buffs_t
  {
    buff_t* bestial_wrath = nullptr;
  } buff;

  struct
  {
    spell_ranks_t bite;
    spell_ranks_t claw;
  } rank;

  hunter_pet_t( sim_t* sim, hunter_t* owner ) :
    base_t( sim, owner, "raptor", PET_RAPTOR )
  {
  }

  resource_e primary_resource() const override { return RESOURCE_FOCUS; }

  // pet_t's attack power only holds the owner-based part: the base attack power set in init_base_stats is added here.
  double composite_melee_attack_power() const override
  { return base.stats.attack_power + base_t::composite_melee_attack_power(); }

  void init_spells() override
  {
    base_t::init_spells();

    rank.bite = { this,
      spell_container_t().set_spell( 17253 ),
      spell_container_t().set_spell( 17255 ),
      spell_container_t().set_spell( 17256 ),
      spell_container_t().set_spell( 17257 ),
      spell_container_t().set_spell( 17258 ),
      spell_container_t().set_spell( 17259 ),
      spell_container_t().set_spell( 17260 ),
      spell_container_t().set_spell( 17261 ),
    };
    rank.claw = { this,
      spell_container_t().set_spell( 16827 ),
      spell_container_t().set_spell( 16828 ),
      spell_container_t().set_spell( 16829 ),
      spell_container_t().set_spell( 16830 ),
      spell_container_t().set_spell( 16831 ),
      spell_container_t().set_spell( 16832 ),
      spell_container_t().set_spell( 3010 ),
      spell_container_t().set_spell( 3009 ),
    };
  }

  void init_base_stats() override
  {
    base_t::init_base_stats();

    const double creature_dps = dbc->expected_stat( level() ).creature_auto_attack_dps;
    const double ap           = 0.3 * 14 * creature_dps;
    const double swing        = ( creature_dps - ap / 14 ) * 2;

    base.stats.attack_power = ap;

    weapon_t& mh   = equipped_weapons[ SLOT_MAIN_HAND ];
    mh             = weapon_t( WEAPON_BEAST, swing, timespan_t::from_seconds( 2.0 ) );
    mh.slot        = SLOT_MAIN_HAND;
    mh.min_dmg     = swing * ( 1 - 0.2 );
    mh.max_dmg     = swing * ( 1 + 0.2 );
  }

  // The power table marks Focus as not active for the PET type, so the pet's focus bar is set here from the
  // Focus power data (max and regen per second), as the player's resources would be.
  void init_resources( bool force ) override
  {
    base_t::init_resources( force );

    const auto focus                                  = power_type_data_t::find( RESOURCE_FOCUS, dbc->ptr );
    resources.active_resource[ RESOURCE_FOCUS ]       = true;
    resources.base[ RESOURCE_FOCUS ]                  = focus.base();
    resources.base_regen_per_second[ RESOURCE_FOCUS ] = focus.regen_per_second();
    resources.initial[ RESOURCE_FOCUS ]               = focus.base();
    resources.current[ RESOURCE_FOCUS ]               = resources.initial[ RESOURCE_FOCUS ];
    resources.max[ RESOURCE_FOCUS ]                   = resources.initial[ RESOURCE_FOCUS ];
  }

  void init_action_list() override
  {
    action_list_str = "auto_attack/bite/claw,if=!cooldown.bite.up";
    base_t::init_action_list();
  }

  void create_buffs() override
  {
    base_t::create_buffs();

    buff.bestial_wrath = make_buff( this, "bestial_wrath", find_spell( 19574 ) );
  }

  // Bestial Wrath: the aura's effect 2 (+50 % damage done) applies to the pet's damage.
  double composite_player_multiplier( school_e school ) const override
  {
    double m = base_t::composite_player_multiplier( school );

    if ( buff.bestial_wrath && buff.bestial_wrath->check() )
      m *= 1.0 + buff.bestial_wrath->data().effectN( 2 ).percent();

    return m;
  }

  action_t* create_action( util::string_view name, util::string_view options_str ) override;
};

template <class Base>
struct hunter_pet_action_t : public parse_action_effects_t<Base>
{
private:
  using ab = parse_action_effects_t<Base>;

public:
  using base_t = hunter_pet_action_t<Base>;

  template <typename... Args>
  hunter_pet_action_t( Args&&... args ) : ab( std::forward<Args>( args )... ) {}

  hunter_pet_t* p()
  { return debug_cast<hunter_pet_t*>( this->player ); }
};

struct bite_t : public hunter_pet_action_t<melee_attack_t>
{
  bite_t( hunter_pet_t* p, util::string_view options_str )
    : base_t( "bite", p, p->rank.bite.find_rank()->spell() )
  {
    parse_options( options_str );
    weapon = &p->equipped_weapons[ SLOT_MAIN_HAND ];
  }
};

struct claw_t : public hunter_pet_action_t<melee_attack_t>
{
  claw_t( hunter_pet_t* p, util::string_view options_str )
    : base_t( "claw", p, p->rank.claw.find_rank()->spell() )
  {
    parse_options( options_str );
    weapon = &p->equipped_weapons[ SLOT_MAIN_HAND ];
  }
};

action_t* hunter_pet_t::create_action( util::string_view name, util::string_view options_str )
{
  if ( name == "bite" ) return new bite_t( this, options_str );
  if ( name == "claw" ) return new claw_t( this, options_str );
  if ( name == "auto_attack" ) return new auto_attack_t( options_str, this );

  return base_t::create_action( name, options_str );
}

struct bestial_wrath_t : public hunter_spell_t
{
  bestial_wrath_t( hunter_t* player, util::string_view options_str )
    : hunter_spell_t( "bestial_wrath", player, player->find_spell( 19574 ) )
  {
    parse_options( options_str );
  }

  bool ready() override
  {
    // Needs the talent and a pet out; the buff lives on the pet.
    if ( !p()->talent.bestial_wrath.ok() || !p()->pet || !p()->pet->summoned )
      return false;

    return hunter_spell_t::ready();
  }

  void execute() override
  {
    hunter_spell_t::execute();

    p()->pet->buff.bestial_wrath->trigger();
  }
};

void hunter_t::init_spells()
{
  base_t::init_spells();

  parse_all_class_passives();
  parse_all_passive_talents();

  rank.aspect_of_the_hawk = { this,
    spell_container_t().set_spell( 13165 ),
    spell_container_t().set_spell( 14318 ),
    spell_container_t().set_spell( 14319 ),
    spell_container_t().set_spell( 14320 ),
    spell_container_t().set_spell( 14321 ),
    spell_container_t().set_spell( 14322 ),
    spell_container_t().set_spell( 25296 ),
  };
  rank.arcane_shot = { this,
    spell_container_t().set_spell(  3044 ),
    spell_container_t().set_spell( 14281 ),
    spell_container_t().set_spell( 14282 ),
    spell_container_t().set_spell( 14283 ),
    spell_container_t().set_spell( 14284 ),
    spell_container_t().set_spell( 14285 ),
    spell_container_t().set_spell( 14286 ),
    spell_container_t().set_spell( 14287 ),
  };
  rank.aimed_shot = { this,
    spell_container_t().set_spell( 19434 ),
    spell_container_t().set_spell( 20900 ),
    spell_container_t().set_spell( 20901 ),
    spell_container_t().set_spell( 20902 ),
    spell_container_t().set_spell( 20903 ),
    spell_container_t().set_spell( 20904 ),
  };
  rank.multi_shot = { this,
    spell_container_t().set_spell( 2643 ),
  };
  rank.serpent_sting = { this,
    spell_container_t().set_spell( 425728 ),
    spell_container_t().set_spell( 425729 ),
    spell_container_t().set_spell( 425730 ),
    spell_container_t().set_spell( 425732 ),
    spell_container_t().set_spell( 425733 ),
    spell_container_t().set_spell( 425734 ),
    spell_container_t().set_spell( 425735 ),
    spell_container_t().set_spell( 425736 ),
    spell_container_t().set_spell( 425737 ),
  };
  rank.hunters_mark = { this,
    spell_container_t().set_spell( 1130 ),
    spell_container_t().set_spell( 14323 ),
    spell_container_t().set_spell( 14324 ),
    spell_container_t().set_spell( 14325 ),
  };
  rank.sniper_shot = { this,
    spell_container_t().set_spell( 1310687 ),
    spell_container_t().set_spell( 1310785 ),
  };

  rank.raptor_strike = { this,
    spell_container_t().set_spell( 2973 ),
    spell_container_t().set_spell( 14260 ),
    spell_container_t().set_spell( 14261 ),
    spell_container_t().set_spell( 14262 ),
    spell_container_t().set_spell( 14263 ),
    spell_container_t().set_spell( 14264 ),
    spell_container_t().set_spell( 14265 ),
    spell_container_t().set_spell( 14266 ),
  };
  rank.mongoose_bite = { this,
    spell_container_t().set_spell( 1495 ),
    spell_container_t().set_spell( 14269 ),
    spell_container_t().set_spell( 14270 ),
    spell_container_t().set_spell( 14271 ),
  };
  rank.wing_clip = { this,
    spell_container_t().set_spell( 2974 ),
    spell_container_t().set_spell( 14267 ),
    spell_container_t().set_spell( 14268 ),
  };

  talent.sniper_shot    = find_talent_spell( talent_tree::CLASS, 1310687 );
  talent.bestial_wrath  = find_talent_spell( talent_tree::CLASS, 19574 );
}

void hunter_t::create_options()
{
  base_t::create_options();

  add_option( opt_string( "hunter_style", hunter_style ) );
}

void hunter_t::assess_damage( school_e school, result_amount_type type, action_state_t* s )
{
  base_t::assess_damage( school, type, s );

  // Melee only (WoWSims: ProcMaskMelee); an attack with a weapon is a melee swing.
  if ( s->result == RESULT_DODGE && s->action && s->action->weapon )
    buff.defensive_state->trigger();
}

void hunter_t::create_pets()
{
  base_t::create_pets();

  pet = new hunter_pet_t( sim, this );
}

void hunter_t::arise()
{
  base_t::arise();

  // The Raptor is out from the start, only for the Bestial Wrath talent build (WoWSims: pet uptime 1).
  if ( pet && talent.bestial_wrath.ok() )
    pet->summon();
}

void hunter_t::init_base_stats()
{
  if ( base.distance < 1 )
  {
    base.distance = find_spell( 75 )->max_range();

    // TODO: Set melee distance for survival hunter
  }
  base.attack_power_per_strength = 1.0;
  base.attack_power_per_agility  = 1.0;

  base.ranged_attack_power_per_agility = 2.0;

  base_t::init_base_stats();

  base.attack_crit_chance = 0;
  // TODO Forever: Only checked on low level characters
  base.spell_crit_chance = 0.036;

  base.stats.attack_power        = 2.0 * level() - 20.0;
  base.stats.ranged_attack_power = 2.0 * level() - 20.0;

  // TODO Forever: Dodge, parry chance
}

void hunter_t::init_action_list()
{
  if ( !action_list_str.empty() )
  {
    base_t::init_action_list();
    return;
  }

  clear_action_priority_lists();
  if ( hunter_style == "weave" )
    hunter_apl::hunter_weave( this );
  else
    hunter_apl::hunter( this );
  use_default_action_list = true;
  base_t::init_action_list();
}

void hunter_t::init_finished()
{
  parse_player_effects();

  base_t::init_finished();
}

action_t* hunter_t::create_action( util::string_view name, util::string_view options_str )
{
  if ( name == "auto_shot" )          return new hunter_auto_shot_t( this, options_str );
  if ( name == "auto_attack" )        return new auto_attack_t( options_str, this );
  if ( name == "arcane_shot" )        return new arcane_shot_t( this, options_str );
  if ( name == "aimed_shot" )         return new aimed_shot_t( this, options_str );
  if ( name == "multi_shot" )         return new multi_shot_t( this, options_str );
  if ( name == "serpent_sting" )      return new serpent_sting_t( this, options_str );
  if ( name == "aspect_of_the_hawk" ) return new aspect_of_the_hawk_t( this, options_str );
  if ( name == "rapid_fire" )         return new rapid_fire_t( this, options_str );
  if ( name == "hunters_mark" )       return new hunters_mark_t( this, options_str );
  if ( name == "sniper_shot" )        return new sniper_shot_t( this, options_str );
  if ( name == "raptor_strike" )      return new raptor_strike_t( this, options_str );
  if ( name == "wing_clip" )          return new wing_clip_t( this, options_str );
  if ( name == "mongoose_bite" )      return new mongoose_bite_t( this, options_str );
  if ( name == "bestial_wrath" )      return new bestial_wrath_t( this, options_str );

  return base_t::create_action( name, options_str );
}

void hunter_t::create_buffs()
{
  buff.aspect_of_the_hawk = make_buff<stat_buff_t>( this, "aspect_of_the_hawk", rank.aspect_of_the_hawk.find_rank()->spell() );

  // Hunter's Mark: +Ranged Attack Power for the hunter (effect 2, data value per rank) for the mark's duration.
  // Modelled on the player (single target): the 'Unknown(127)' aura is not parsed automatically.
  {
    const spell_data_t* mark = rank.hunters_mark.find_rank()->spell();
    buff.hunters_mark        = make_buff<stat_buff_t>( this, "hunters_mark", mark )
                            ->add_stat( STAT_RANGED_ATTACK_POWER, mark->effectN( 2 ).base_value() );
  }

  buff.defensive_state = make_buff( this, "defensive_state", find_spell( 5302 ) );

  // Rapid Fire: +40% attack speed via haste pct (drives auto_attack_speed for Auto Shot).
  buff.rapid_fire = make_buff( this, "rapid_fire", find_spell( 3045 ) )
                        ->set_default_value_from_effect( 1 )
                        ->set_pct_buff_type( STAT_PCT_BUFF_HASTE )
                        ->add_invalidate( CACHE_AUTO_ATTACK_SPEED );

  base_t::create_buffs();
}

// HUNTER MODULE INTERFACE ==================================================

struct hunter_module_t: public module_t
{
  hunter_module_t(): module_t( HUNTER ) {}

  player_t* create_player( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) const override
  {
    auto  player = new hunter_t( sim, name, r );
    return player;
  }

  bool valid() const override { return true; }

  void register_hotfixes() const override {}

  void register_actor_initializers( sim_t* ) const override {}
};

} // UNNAMED NAMESPACE

const module_t* module_t::hunter()
{
  static hunter_module_t m;
  return &m;
}
