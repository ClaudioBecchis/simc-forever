// ==========================================================================
// Dedmonwakeen's DPS-DPM Simulator.
// Send questions to natehieter@gmail.com
// ==========================================================================

#include "action/parse_effects.hpp"
#include "class_modules/apl/rogue.hpp"

#include "simulationcraft.hpp"

namespace
{  // UNNAMED NAMESPACE

struct rogue_t;

struct rogue_td_t : public actor_target_data_t
{
  // Combo points belong to the target they were generated on
  int combo_points = 0;

  struct debuffs_t
  {
    buff_t* hemorrhage   = nullptr;  // Hemorrhage (16511): +% damage from the caster's Rupture and Garrote
    buff_t* expose_armor = nullptr;  // Expose Armor (8647): armor reduction per combo point
  } debuffs;
  // Armor removed by the current Expose Armor (90 per combo point, spell 8647 effect 1)
  double expose_armor_reduction = 0.0;

  // Death Mark (1325758): the rogue's physical damage is stored on the target while the mark lasts
  bool   death_mark_active = false;
  double death_mark_rate   = 0.0;  // stored fraction of each hit: 12% per combo point (x Coup de Grace)
  double death_mark_cap    = 0.0;  // maximum payout, from the spell tooltip formula
  double death_mark_stored = 0.0;

  rogue_td_t( player_t& target, rogue_t& p );
};

struct rogue_t final : public parse_player_effects_t
{
  rogue_t( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) : parse_player_effects_t( sim, ROGUE, name, r )
  {
  }

  resource_e primary_resource() const override
  {
    return RESOURCE_ENERGY;
  }

  void init_base_stats() override;
  void create_buffs() override;
  void init_spells() override;

  action_t* create_action( util::string_view name, util::string_view options_str ) override;
  void init_action_list() override;
  void create_options() override;

  void parse_action_effects( action_t* );

  // Profile options: Start In Stealth (WoWSims), poison imbue per weapon ("instant", "deadly" or "none")
  bool        start_in_stealth = false;
  std::string main_hand_poison = "none";
  std::string off_hand_poison  = "none";
  // Poison spells, created in init_action_list when an imbue asks for them
  action_t* instant_poison = nullptr;
  action_t* deadly_poison  = nullptr;
  // A landed weapon hit: the imbue of its hand may cast a poison on the target
  void poison_proc( weapon_t* w, player_t* target );
  // Death Mark: stores part of a hit (mult 2 for Garrote and Rupture) while the mark is active on the target
  void death_mark_store( action_state_t* s, double mult );

  std::string default_potion() const override
  {
    return rogue_apl::potion( this );
  }
  std::string default_flask() const override
  {
    return rogue_apl::flask( this );
  }
  std::string default_food() const override
  {
    return rogue_apl::food( this );
  }

  static constexpr int max_combo_points = 5;
  // Target that currently holds the player's combo points
  player_t* combo_target = nullptr;

  int combo_points( player_t* t ) const;
  void gain_combo_points( player_t* t, int amount, gain_t* g );
  void spend_combo_points( player_t* t, gain_t* g );

  // Relentless Strikes: each finisher point restores energy with a chance (rank * 4%, spell 14179)
  void relentless_strikes_proc( int points );
  // Cold Blood is consumed by the first affected ability (sc_rogue.cpp: cold_blood_consume)
  void consume_cold_blood();
  double cold_blood_crit_bonus   = 0.0;  // spell 14177 effect 1 (100%)
  double hemorrhage_damage_bonus = 0.0;  // spell 16511 effect 3 (40%)
  double expose_armor_per_point  = 0.0;  // spell 8647 effect 1 (-90 armor per combo point)

  target_specific_t<rogue_td_t> target_data;
  rogue_td_t* get_target_data( player_t* target ) const override
  {
    assert( target );
    rogue_td_t*& td = target_data[ target ];
    if ( !td )
      td = new rogue_td_t( *target, const_cast<rogue_t&>( *this ) );

    return td;
  }

  struct talents_t
  {
    // Assassination
    // Row 1
    player_talent_t improved_gouge;
    player_talent_t remorseless_attacks;
    player_talent_t malice;
    // Row 2
    player_talent_t ruthlessness;
    player_talent_t improved_expose_armor;
    player_talent_t improved_slice_and_dice;
    // Row 3
    player_talent_t vigor;
    player_talent_t blood_splatter;
    player_talent_t lethality;
    // Row 4
    player_talent_t vile_poisons;
    player_talent_t cold_blood;
    player_talent_t improved_poisons;
    // Row 5
    player_talent_t relentless_strikes;
    player_talent_t venom;
    player_talent_t improved_kidney_shot;
    // Row 6
    player_talent_t seal_fate;
    // Row 7
    player_talent_t mutilate;

    // Combat
    // Row 1
    player_talent_t coup_de_grace;
    player_talent_t efficient_strikes;
    player_talent_t lightning_reflexes;
    // Row 2
    player_talent_t puncturing_wounds;
    player_talent_t deflection;
    player_talent_t precision;
    player_talent_t improved_sprint;
    // Row 3
    player_talent_t endurance;
    player_talent_t riposte;
    player_talent_t composure;
    // Row 4
    player_talent_t improved_kick;
    player_talent_t flawless_execution;
    player_talent_t weapon_expertise;
    player_talent_t aggression;
    // Row 5
    player_talent_t dual_wield_specialization;
    player_talent_t blade_flurry;
    player_talent_t hack_and_slash;
    // Row 6
    player_talent_t flash_of_steel;
    // Row 7
    player_talent_t adrenaline_rush;

    // Subtlety
    // Row 1
    player_talent_t setup;
    player_talent_t master_of_deception;
    player_talent_t opportunity;
    // Row 2
    player_talent_t dirty_deeds;
    player_talent_t camouflage;
    player_talent_t improved_ambush;
    player_talent_t dirty_tricks;
    // Row 3
    player_talent_t initiative;
    player_talent_t premeditation;
    player_talent_t serrated_blades;
    // Row 4
    player_talent_t elusiveness;
    player_talent_t ghostly_strike;
    player_talent_t quick_getaway;
    // Row 5
    player_talent_t heightened_senses;
    player_talent_t preparation;
    player_talent_t hemorrhage;
    // Row 6
    player_talent_t boot_knife;
    // Row 7
    player_talent_t death_mark;
  } talent;

  struct buffs_t
  {
    buff_t* slice_and_dice   = nullptr;
    buff_t* adrenaline_rush  = nullptr;
    buff_t* cold_blood       = nullptr;
    buff_t* blade_flurry     = nullptr;
    buff_t* ghostly_strike   = nullptr;  // next Garrote / Ambush does not need Stealth (spell 1329326)
    buff_t* stealth          = nullptr;  // Stealth (1787): Ambush and Garrote need it; the other rogue abilities break it
  } buff;

  struct
  {
    spell_ranks_t sinister_strike;
    spell_ranks_t backstab;
    spell_ranks_t eviscerate;
    spell_ranks_t slice_and_dice;
    spell_ranks_t rupture;
  } rank;
};

rogue_td_t::rogue_td_t( player_t& target, rogue_t& p ) : actor_target_data_t( &target, &p )
{
  if ( p.talent.hemorrhage.ok() )
    debuffs.hemorrhage = make_buff( *this, "hemorrhage", p.find_spell( 16511 ) );

  debuffs.expose_armor = make_buff( *this, "expose_armor", p.find_spell( 8647 ) );
}

template <class Base>
struct rogue_action_t : public parse_action_effects_t<Base>
{
  template <typename... Args>
  rogue_action_t( Args&&... args ) : ab( std::forward<Args>( args )... )
  {
    if ( ab::data().ok() )
      p()->parse_action_effects( this );
  }

  rogue_t* p()
  {
    return debug_cast<rogue_t*>( this->player );
  }

  const rogue_t* p() const
  {
    return debug_cast<const rogue_t*>( this->player );
  }

  double gain_energize_resource( resource_e resource_type, double amount, gain_t* g ) override
  {
    if ( resource_type == RESOURCE_COMBO_POINT )
    {
      this->p()->gain_combo_points( this->target, static_cast<int>( amount ), g );
    }

    return ab::gain_energize_resource( resource_type, amount, g );
  }

  std::unique_ptr<expr_t> create_expression( util::string_view name ) override
  {
    if ( name == "combo_points" )
      return make_fn_expr( name, [ this ]() { return this->p()->combo_points( this->target ); } );

    return ab::create_expression( name );
  }

  // Cold Blood: +100% crit chance for the abilities flagged cold_blood_bonus
  double composite_crit_chance() const override
  {
    double c = ab::composite_crit_chance();
    if ( cold_blood_bonus && p()->buff.cold_blood && p()->buff.cold_blood->check() )
      c += p()->cold_blood_crit_bonus;
    return c;
  }

  // The flagged ability ends Cold Blood once it has executed (Mutilate ends it after its two hits)
  void execute() override
  {
    ab::execute();

    if ( cold_blood_consume )
      p()->consume_cold_blood();

    // Stealth (WoWSims BreakStealth): every rogue ability that does not opt out ends it on execute
    if ( breaks_stealth && p()->buff.stealth->check() )
      p()->buff.stealth->expire();
  }

  // Weapon hits (weapon damage effects) cast the poison of their hand's imbue; hits feed Death Mark
  void impact( action_state_t* s ) override
  {
    ab::impact( s );

    if ( this->result_is_hit( s->result ) )
    {
      if ( this->weapon && this->weapon_multiplier > 0 )
        p()->poison_proc( this->weapon, s->target );
      if ( stores_death_mark )
        p()->death_mark_store( s, death_mark_doubled ? 2.0 : 1.0 );
    }
  }

  // Periodic damage (Rupture, Garrote) feeds Death Mark as well
  void tick( dot_t* d ) override
  {
    ab::tick( d );

    if ( stores_death_mark )
      p()->death_mark_store( d->state, death_mark_doubled ? 2.0 : 1.0 );
  }

  // Hemorrhage: Rupture (and Garrote) damage is increased while the target carries the debuff
  double composite_target_multiplier( player_t* t ) const override
  {
    double m = ab::composite_target_multiplier( t );
    if ( hemorrhage_affected && p()->get_target_data( t )->debuffs.hemorrhage &&
         p()->get_target_data( t )->debuffs.hemorrhage->check() )
      m *= 1.0 + p()->hemorrhage_damage_bonus;
    return m;
  }

  // Expose Armor: the armor removed from the target is also removed from the armor used for mitigation
  double composite_target_armor( const action_state_t* s ) const override
  {
    double a  = ab::composite_target_armor( s );
    auto   td = p()->get_target_data( s->target );
    if ( td->debuffs.expose_armor && td->debuffs.expose_armor->check() )
      a = std::max( 0.0, a - td->expose_armor_reduction );
    return a;
  }

  // TODO: Verify if we need to put the Energy refund back here

  bool cold_blood_bonus   = false;  // +100% crit while Cold Blood is up (set by the constructors)
  bool cold_blood_consume = false;  // ends Cold Blood on execute
  bool hemorrhage_affected = false; // Rupture and Garrote take the Hemorrhage bonus
  bool breaks_stealth      = true;  // ends Stealth on execute (off for Cold Blood, Adrenaline Rush, Blade Flurry, Stealth)
  bool stores_death_mark   = true;  // its damage is stored by Death Mark (off for the poisons and the mark itself)
  bool death_mark_doubled  = false; // Garrote and Rupture store at twice the rate (WoWSims)

protected:
  /// typedef for rogue_action_t<action_base_t>
  using base_t = rogue_action_t<Base>;

private:
  /// typedef for the templated action type, eg. spell_t, attack_t, heal_t
  using ab = parse_action_effects_t<Base>;
};

using rogue_attack_t = rogue_action_t<melee_attack_t>;
using rogue_spell_t  = rogue_action_t<spell_t>;

struct rogue_combo_attack_t : public rogue_attack_t
{
  rogue_combo_attack_t( std::string_view n, rogue_t* player, const spell_data_t* s ) : rogue_attack_t( n, player, s )
  {
  }

  bool ready() override
  {
    if ( p()->combo_points( target ) < 1 )
      return false;

    return rogue_attack_t::ready();
  }

  void execute() override
  {
    combo_points = p()->combo_points( target );

    rogue_attack_t::execute();
  }

  void consume_resource() override
  {
    if ( this->data().flags( SX_DISCOUNT_ON_MISS ) && this->result_is_miss( execute_state->result ) )
    {
      resource_e cr = current_resource();

      last_resource_cost = cost();

      last_resource_cost *= .2;

      player->resource_loss( cr, last_resource_cost, nullptr, this );

      sim->print_log( "{} consumes {} {} for {} ({})", *player, last_resource_cost, cr, *this,
                      player->resources.current[ cr ] );

      stats->consume_resource( cr, last_resource_cost );
    }
    else
    {
      rogue_attack_t::consume_resource();

      p()->spend_combo_points( target, gain );

      if ( finisher )
        p()->relentless_strikes_proc( combo_points );
    }
  }

protected:
  int combo_points = 0;
  // Finishers trigger Relentless Strikes for each point they spend
  bool finisher = false;
};

// Abilities

// Auto attack swings: a landed swing casts the poison of its hand's imbue
struct rogue_white_swing_t : public white_swing_t
{
  rogue_t* rogue;

  rogue_white_swing_t( std::string_view n, weapon_t& w, action_t* parent, rogue_t* r )
    : white_swing_t( n, w, parent ), rogue( r )
  {
  }

  void impact( action_state_t* s ) override
  {
    white_swing_t::impact( s );

    if ( result_is_hit( s->result ) )
    {
      rogue->poison_proc( weapon, s->target );
      rogue->death_mark_store( s, 1.0 );
    }
  }
};

struct rogue_auto_attack_t : public auto_attack_t
{
  rogue_auto_attack_t( rogue_t* p, util::string_view options_str ) : auto_attack_t( options_str, p )
  {
    parse_options( options_str );

    p->main_hand_attack = new rogue_white_swing_t( "main_hand", p->equipped_weapons[ SLOT_MAIN_HAND ], this, p );
    if ( p->equipped_weapons[ SLOT_OFF_HAND ].type == WEAPON_NONE )
      p->melee_attacks.erase( SLOT_OFF_HAND );
    else
      p->off_hand_attack = new rogue_white_swing_t( "off_hand", p->equipped_weapons[ SLOT_OFF_HAND ], this, p );
  }
};

struct sinister_strike_t : public rogue_attack_t
{
  sinister_strike_t( rogue_t* player, util::string_view options_str )
    : rogue_attack_t( "sinister_strike", player, player->rank.sinister_strike.find_rank()->spell() )
  {
    parse_options( options_str );
    cold_blood_bonus   = true;
    cold_blood_consume = true;
  }
};

struct backstab_t : public rogue_attack_t
{
  backstab_t( rogue_t* player, util::string_view options_str )
    : rogue_attack_t( "backstab", player, player->rank.backstab.find_rank()->spell() )
  {
    parse_options( options_str );
    cold_blood_bonus   = true;
    cold_blood_consume = true;
  }

  bool ready() override
  {
    return base_t::ready() && player->position() == POSITION_BACK;
  }
};

struct eviscerate_t : public rogue_combo_attack_t
{
  eviscerate_t( rogue_t* player, util::string_view options_str )
    : rogue_combo_attack_t( "eviscerate", player, player->rank.eviscerate.find_rank()->spell() )
  {
    parse_options( options_str );

    amount_delta           = 0.0;  // combo point damage is flat so we handle spread in base_da_min/max
    spell_power_mod.direct = 0.0;  // nullify the 1 from spell data
    finisher               = true;
    cold_blood_bonus       = true;
    cold_blood_consume     = true;
  }

  double cp_bonus() const
  {
    return combo_points * data().effectN( 1 ).pp_combo_points();
  }

  // TODO Forever: Verify the 3% per combo point. Looks right from low level logs
  double attack_direct_power_coefficient( const action_state_t* ) const override
  {
    return 0.03 * combo_points;
  }

  // Eviscerate doesn't apply the base damage spread to the extra damage from combo points

  double base_da_min( const action_state_t* ) const override
  {
    const auto& e = data().effectN( 1 );
    return e.base_value() * ( 1 - e.m_delta() / 2 ) + cp_bonus();
  }

  double base_da_max( const action_state_t* ) const override
  {
    const auto& e = data().effectN( 1 );
    return e.base_value() * ( 1 + e.m_delta() / 2 ) + cp_bonus();
  }
};

struct slice_and_dice_t : public rogue_combo_attack_t
{
  slice_and_dice_t( rogue_t* player, util::string_view options_str )
    : rogue_combo_attack_t( "slice_and_dice", player, player->rank.slice_and_dice.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful  = false;
    finisher = true;
  }

  timespan_t get_triggered_duration( const int cp )
  {
    return ( timespan_t::from_seconds( cp * 3 ) + p()->buff.slice_and_dice->data().duration() ) *
           ( 1.0 + p()->talent.improved_slice_and_dice->effectN( 1 ).percent() );
  }

  void execute() override
  {
    rogue_combo_attack_t::execute();

    p()->buff.slice_and_dice->trigger( get_triggered_duration( combo_points ) );
  }
};

struct rupture_t : public rogue_combo_attack_t
{
  rupture_t( rogue_t* player, util::string_view options_str )
    : rogue_combo_attack_t( "rupture", player, player->rank.rupture.find_rank()->spell() )
  {
    parse_options( options_str );
    finisher            = true;
    hemorrhage_affected = true;
    death_mark_doubled  = true;
  }

  // Spell description (Rupture rank 2, id 8639): lasts 6 s + 2 s per combo point
  timespan_t composite_dot_duration( const action_state_t* ) const override
  {
    return timespan_t::from_seconds( 6.0 + 2.0 * combo_points );
  }

  // Effect 1 gains pp_combo_points per combo point on each tick
  double base_ta( const action_state_t* s ) const override
  {
    return rogue_combo_attack_t::base_ta( s ) + data().effectN( 1 ).pp_combo_points() * combo_points;
  }
};

// Weapon hits of Mutilate: 399960 (main hand) and 399961 (off hand, requires off-hand weapon)
struct mutilate_hit_t : public rogue_attack_t
{
  mutilate_hit_t( rogue_t* player, std::string_view n, unsigned spell_id, weapon_t* w )
    : rogue_attack_t( n, player, player->find_spell( spell_id ) )
  {
    background         = true;
    weapon             = w;
    cold_blood_bonus   = true;
    // Spell 399956 effect 4: "Damage increased by $m4% against Poisoned targets" (50)
    poisoned_bonus = player->find_spell( 399956 )->effectN( 4 ).percent();
  }

  // Poisoned targets: the Deadly Poison that this rogue applied (WoWSims: poisoned = Deadly Poison dot active)
  double composite_target_multiplier( player_t* t ) const override
  {
    double m = rogue_attack_t::composite_target_multiplier( t );
    if ( p()->deadly_poison && p()->deadly_poison->get_dot( t ) && p()->deadly_poison->get_dot( t )->is_ticking() )
      m *= 1.0 + poisoned_bonus;
    return m;
  }

  double poisoned_bonus = 0.0;
};

// Spell 399956 carries the cost (60 energy) and the 2 combo points (energize effect 1);
// the two weapon hits are children executed when the main attack is not a miss.
struct mutilate_t : public rogue_attack_t
{
  mutilate_hit_t* mh_hit;
  mutilate_hit_t* oh_hit;

  mutilate_t( rogue_t* player, util::string_view options_str )
    : rogue_attack_t( "mutilate", player, player->find_spell( 399956 ) )
  {
    parse_options( options_str );

    mh_hit = new mutilate_hit_t( player, "mutilate_mh", 399960, &player->equipped_weapons[ SLOT_MAIN_HAND ] );
    oh_hit = new mutilate_hit_t( player, "mutilate_oh", 399961, &player->equipped_weapons[ SLOT_OFF_HAND ] );
    add_child( mh_hit );
    add_child( oh_hit );
    cold_blood_bonus = true;
  }

  void execute() override
  {
    rogue_attack_t::execute();

    if ( !result_is_miss( execute_state->result ) )
    {
      mh_hit->execute();
      oh_hit->execute();
    }

    // Cold Blood covers both hits and ends with the cast (WoWSims: ends on the MH melee cast)
    p()->consume_cold_blood();
  }
};

struct hemorrhage_t : public rogue_attack_t
{
  hemorrhage_t( rogue_t* player, util::string_view options_str )
    : rogue_attack_t( "hemorrhage", player, player->find_spell( 16511 ) )
  {
    parse_options( options_str );
  }

  void impact( action_state_t* s ) override
  {
    rogue_attack_t::impact( s );

    if ( result_is_hit( s->result ) )
      p()->get_target_data( s->target )->debuffs.hemorrhage->trigger();
  }
};

struct ghostly_strike_t : public rogue_attack_t
{
  ghostly_strike_t( rogue_t* player, util::string_view options_str )
    : rogue_attack_t( "ghostly_strike", player, player->find_spell( 14278 ) )
  {
    parse_options( options_str );
  }

  void execute() override
  {
    rogue_attack_t::execute();

    p()->buff.ghostly_strike->trigger();
  }
};

// Garrote: needs Stealth or the Ghostly Strike aura (WoWSims garrote.go: IsStealthed || GhostlyStrikeAura),
// and to be behind the target unless Dirty Deeds is known. Stealth ends on execute (base class).
struct garrote_t : public rogue_attack_t
{
  garrote_t( rogue_t* player, util::string_view options_str )
    : rogue_attack_t( "garrote", player, player->find_spell( 11290 ) )
  {
    parse_options( options_str );
    hemorrhage_affected = true;
    death_mark_doubled  = true;
  }

  bool ready() override
  {
    if ( !p()->buff.stealth->check() && !p()->buff.ghostly_strike->check() )
      return false;

    if ( p()->position() != POSITION_BACK && !p()->talent.dirty_deeds.ok() )
      return false;

    return rogue_attack_t::ready();
  }

  void execute() override
  {
    rogue_attack_t::execute();

    if ( p()->buff.ghostly_strike->check() )
      p()->buff.ghostly_strike->expire();
  }
};

// Ambush (WoWSims ambush.go): needs a dagger in the main hand, Stealth or the Ghostly Strike aura, and to be
// behind the target. Opens from Stealth when the profile has start_in_stealth=1 and the APL lists it first.
struct ambush_t : public rogue_attack_t
{
  ambush_t( rogue_t* player, util::string_view options_str )
    : rogue_attack_t( "ambush", player, player->find_spell( 11269 ) )
  {
    parse_options( options_str );
    cold_blood_bonus   = true;
    cold_blood_consume = true;
  }

  bool ready() override
  {
    if ( !p()->buff.stealth->check() && !p()->buff.ghostly_strike->check() )
      return false;

    if ( p()->equipped_weapons[ SLOT_MAIN_HAND ].type != WEAPON_DAGGER )
      return false;

    if ( p()->position() != POSITION_BACK )
      return false;

    return rogue_attack_t::ready();
  }

  void execute() override
  {
    rogue_attack_t::execute();

    if ( p()->buff.ghostly_strike->check() )
      p()->buff.ghostly_strike->expire();
  }
};

// Stealth (WoWSims stealth.go, prepull only): castable out of combat, then the Stealth aura is up.
struct stealth_t : public rogue_spell_t
{
  stealth_t( rogue_t* player, util::string_view options_str )
    : rogue_spell_t( "stealth", player, player->find_spell( 1787 ) )
  {
    parse_options( options_str );
    harmful        = false;
    breaks_stealth = false;
  }

  bool ready() override
  {
    if ( p()->in_combat || p()->buff.stealth->check() )
      return false;

    return rogue_spell_t::ready();
  }

  void execute() override
  {
    rogue_spell_t::execute();

    p()->buff.stealth->trigger();
  }
};

struct expose_armor_t : public rogue_combo_attack_t
{
  expose_armor_t( rogue_t* player, util::string_view options_str )
    : rogue_combo_attack_t( "expose_armor", player, player->find_spell( 8647 ) )
  {
    parse_options( options_str );
    finisher = true;
  }

  void impact( action_state_t* s ) override
  {
    rogue_combo_attack_t::impact( s );

    if ( result_is_hit( s->result ) )
    {
      auto td = p()->get_target_data( s->target );
      td->expose_armor_reduction = -p()->expose_armor_per_point * combo_points;
      td->debuffs.expose_armor->trigger();
    }
  }
};

struct adrenaline_rush_t : public rogue_spell_t
{
  adrenaline_rush_t( rogue_t* player, util::string_view options_str )
    : rogue_spell_t( "adrenaline_rush", player, player->find_spell( 13750 ) )
  {
    parse_options( options_str );
    harmful        = false;
    breaks_stealth = false;
  }

  void execute() override
  {
    rogue_spell_t::execute();

    p()->buff.adrenaline_rush->trigger();
  }
};

struct cold_blood_t : public rogue_spell_t
{
  cold_blood_t( rogue_t* player, util::string_view options_str )
    : rogue_spell_t( "cold_blood", player, player->find_spell( 14177 ) )
  {
    parse_options( options_str );
    harmful        = false;
    breaks_stealth = false;
  }

  void execute() override
  {
    rogue_spell_t::execute();

    p()->buff.cold_blood->trigger();
  }
};

// Blade Flurry: melee attack speed (spell 13877, effect 1). The second-target cleave is not modelled (single target).
struct blade_flurry_t : public rogue_spell_t
{
  blade_flurry_t( rogue_t* player, util::string_view options_str )
    : rogue_spell_t( "blade_flurry", player, player->find_spell( 13877 ) )
  {
    parse_options( options_str );
    harmful        = false;
    breaks_stealth = false;
  }

  void execute() override
  {
    rogue_spell_t::execute();

    p()->buff.blade_flurry->trigger();
  }
};

void rogue_t::init_base_stats()
{
  base.attack_power_per_strength = 1.0;
  base.attack_power_per_agility  = 1.0;

  parse_player_effects_t::init_base_stats();

  // TODO - can this base stuff be moved into core?

  base.all_crit          = 0.0;
  base.spell_crit_chance = 0.0;

  base.dodge_per_agility = 2.0 * base.attack_crit_per_agility;
  auto base_dodge =
      ( dbc->race_base( race ).agility + dbc->attribute_base( type, level() ).agility ) * base.dodge_per_agility;

  base.attack_crit_chance = get_passive_player_value( 0.0, "attack_crit" );
  base.parry              = get_passive_player_value( 0.0, "parry" );
  base.dodge              = get_passive_player_value( base_dodge, "dodge" );

  base.stats.attack_power = 2.0 * level() - 20.0;
}

void rogue_t::create_buffs()
{
  buff.slice_and_dice = make_buff( this, "slice_and_dice", rank.slice_and_dice.find_rank()->spell() )
                            ->set_constant_behavior( buff_constant_behavior::NEVER_CONSTANT );

  parse_effects( buff.slice_and_dice );

  if ( talent.adrenaline_rush.ok() )
  {
    buff.adrenaline_rush = make_buff( this, "adrenaline_rush", find_spell( 13750 ) );
    parse_effects( buff.adrenaline_rush );
  }

  // Cold Blood: infinite aura, consumed by the next affected ability
  if ( talent.cold_blood.ok() )
    buff.cold_blood = make_buff( this, "cold_blood", find_spell( 14177 ) );

  if ( talent.blade_flurry.ok() )
  {
    buff.blade_flurry = make_buff( this, "blade_flurry", find_spell( 13877 ) );
    parse_effects( buff.blade_flurry );
  }

  // Always present (Garrote and Ambush check it without the talent); a fallback buff never triggers without the talent
  buff.ghostly_strike = make_buff_fallback( talent.ghostly_strike.ok(), this, "ghostly_strike", find_spell( 1329326 ) );

  // Stealth (1787): stays up until a rogue ability breaks it (WoWSims StealthAura)
  buff.stealth = make_buff( this, "stealth", find_spell( 1787 ) );

  parse_player_effects_t::create_buffs();
}

void rogue_t::init_spells()
{
  parse_player_effects_t::init_spells();

  rank.sinister_strike = {
      this,
      spell_container_t().set_spell( 1752 ),
      spell_container_t().set_spell( 1757 ),
      spell_container_t().set_spell( 1758 ),
      spell_container_t().set_spell( 1759 ),
      spell_container_t().set_spell( 1760 ),
      spell_container_t().set_spell( 8621 ),
      spell_container_t().set_spell( 11293 ),
      spell_container_t().set_spell( 11294 ),
  };

  rank.eviscerate = {
      this,
      spell_container_t().set_spell( 2098 ),
      spell_container_t().set_spell( 6760 ),
      spell_container_t().set_spell( 6761 ),
      spell_container_t().set_spell( 6762 ),
      spell_container_t().set_spell( 8623 ),
      spell_container_t().set_spell( 8624 ),
      spell_container_t().set_spell( 11299 ),
      spell_container_t().set_spell( 11300 ),
      spell_container_t().set_spell( 31016 ),
  };

  rank.backstab = {
      this,
      spell_container_t().set_spell( 53 ),
      spell_container_t().set_spell( 2589 ),
      spell_container_t().set_spell( 2590 ),
      spell_container_t().set_spell( 2591 ),
      spell_container_t().set_spell( 8721 ),
      spell_container_t().set_spell( 11279 ),
      spell_container_t().set_spell( 11280 ),
      spell_container_t().set_spell( 11281 ),
      spell_container_t().set_spell( 25300 ),
  };

  rank.slice_and_dice = { this, spell_container_t().set_spell( 5171 ), spell_container_t().set_spell( 6774 ) };

  rank.rupture = {
      this,
      spell_container_t().set_spell( 1943 ),
      spell_container_t().set_spell( 8639 ),
      spell_container_t().set_spell( 8640 ),
      spell_container_t().set_spell( 11273 ),
      spell_container_t().set_spell( 11274 ),
      spell_container_t().set_spell( 11275 ),
  };

  parse_all_class_passives();
  parse_all_passive_talents();

  // Assassination
  talent.improved_gouge          = find_talent_spell( talent_tree::CLASS, "Improved Gouge" );
  talent.remorseless_attacks     = find_talent_spell( talent_tree::CLASS, "Remorseless Attacks" );
  talent.malice                  = find_talent_spell( talent_tree::CLASS, "Malice" );
  talent.ruthlessness            = find_talent_spell( talent_tree::CLASS, "Ruthlessness" );
  talent.improved_expose_armor   = find_talent_spell( talent_tree::CLASS, "Improved Expose Armor" );
  talent.improved_slice_and_dice = find_talent_spell( talent_tree::CLASS, "Improved Slice and Dice" );
  talent.vigor                   = find_talent_spell( talent_tree::CLASS, "Vigor" );
  talent.blood_splatter          = find_talent_spell( talent_tree::CLASS, "Blood Splatter" );
  talent.lethality               = find_talent_spell( talent_tree::CLASS, "Lethality" );
  talent.vile_poisons            = find_talent_spell( talent_tree::CLASS, "Vile Poisons" );
  talent.cold_blood              = find_talent_spell( talent_tree::CLASS, "Cold Blood" );
  talent.improved_poisons        = find_talent_spell( talent_tree::CLASS, "Improved Poisons" );
  talent.relentless_strikes      = find_talent_spell( talent_tree::CLASS, "Relentless Strikes" );
  talent.venom                   = find_talent_spell( talent_tree::CLASS, "Venom" );
  talent.improved_kidney_shot    = find_talent_spell( talent_tree::CLASS, "Improved Kidney Shot" );
  talent.seal_fate               = find_talent_spell( talent_tree::CLASS, "Seal Fate" );
  talent.mutilate                = find_talent_spell( talent_tree::CLASS, "Mutilate" );

  // Combat
  talent.coup_de_grace             = find_talent_spell( talent_tree::CLASS, "Coup de Grace" );
  talent.efficient_strikes         = find_talent_spell( talent_tree::CLASS, "Efficient Strikes" );
  talent.lightning_reflexes        = find_talent_spell( talent_tree::CLASS, "Lightning Reflexes" );
  talent.puncturing_wounds         = find_talent_spell( talent_tree::CLASS, "Puncturing Wounds" );
  talent.deflection                = find_talent_spell( talent_tree::CLASS, "Deflection" );
  talent.precision                 = find_talent_spell( talent_tree::CLASS, "Precision" );
  talent.improved_sprint           = find_talent_spell( talent_tree::CLASS, "Improved Sprint" );
  talent.endurance                 = find_talent_spell( talent_tree::CLASS, "Endurance" );
  talent.riposte                   = find_talent_spell( talent_tree::CLASS, "Riposte" );
  talent.composure                 = find_talent_spell( talent_tree::CLASS, "Composure" );
  talent.improved_kick             = find_talent_spell( talent_tree::CLASS, "Improved Kick" );
  talent.flawless_execution        = find_talent_spell( talent_tree::CLASS, "Flawless Execution" );
  talent.weapon_expertise          = find_talent_spell( talent_tree::CLASS, "Weapon Expertise" );
  talent.aggression                = find_talent_spell( talent_tree::CLASS, "Aggression" );
  talent.dual_wield_specialization = find_talent_spell( talent_tree::CLASS, "Dual Wield Specialization" );
  talent.blade_flurry              = find_talent_spell( talent_tree::CLASS, "Blade Flurry" );
  talent.hack_and_slash            = find_talent_spell( talent_tree::CLASS, "Hack and Slash" );
  talent.flash_of_steel            = find_talent_spell( talent_tree::CLASS, "Flash of Steel" );
  talent.adrenaline_rush           = find_talent_spell( talent_tree::CLASS, "Adrenaline Rush" );

  // Subtlety
  talent.setup               = find_talent_spell( talent_tree::CLASS, "Setup" );
  talent.master_of_deception = find_talent_spell( talent_tree::CLASS, "Master of Deception" );
  talent.opportunity         = find_talent_spell( talent_tree::CLASS, "Opportunity" );
  talent.dirty_deeds         = find_talent_spell( talent_tree::CLASS, "Dirty Deeds" );
  talent.camouflage          = find_talent_spell( talent_tree::CLASS, "Camouflage" );
  talent.improved_ambush     = find_talent_spell( talent_tree::CLASS, "Improved Ambush" );
  talent.dirty_tricks        = find_talent_spell( talent_tree::CLASS, "Dirty Tricks" );
  talent.initiative          = find_talent_spell( talent_tree::CLASS, "Initiative" );
  talent.premeditation       = find_talent_spell( talent_tree::CLASS, "Premeditation" );
  talent.serrated_blades     = find_talent_spell( talent_tree::CLASS, "Serrated Blades" );
  talent.elusiveness         = find_talent_spell( talent_tree::CLASS, "Elusiveness" );
  talent.ghostly_strike      = find_talent_spell( talent_tree::CLASS, "Ghostly Strike" );
  talent.quick_getaway       = find_talent_spell( talent_tree::CLASS, "Quick Getaway" );
  talent.heightened_senses   = find_talent_spell( talent_tree::CLASS, "Heightened Senses" );
  talent.preparation         = find_talent_spell( talent_tree::CLASS, "Preparation" );
  talent.hemorrhage          = find_talent_spell( talent_tree::CLASS, "Hemorrhage" );
  talent.boot_knife          = find_talent_spell( talent_tree::CLASS, "Boot Knife" );
  talent.death_mark          = find_talent_spell( talent_tree::CLASS, "Death Mark" );

  // Improved Slice and Dice applies to the total duration, not the base duration
  deregister_passive_spell( talent.improved_slice_and_dice );

  // Values from spell data (see the comments on the members)
  cold_blood_crit_bonus   = find_spell( 14177 )->effectN( 1 ).percent();
  hemorrhage_damage_bonus = find_spell( 16511 )->effectN( 3 ).percent();
  expose_armor_per_point  = find_spell( 8647 )->effectN( 1 ).pp_combo_points();
}

// Death Mark (WoWSims death_mark.go): a finisher that marks the target for 6 s. The rogue's physical damage is stored
// on the target (12% per combo point, Garrote and Rupture at twice the rate), then paid out once as the tick, capped by
// the spell tooltip formula: (156 + 245 per point + 0.04 AP per point) * (1 + crit) * coup, coup = 1.5 (x Coup de Grace).
// The payout is a normal tick, so the engine's target modifiers apply to it (WoWSims ignores them).
struct death_mark_t : public rogue_combo_attack_t
{
  death_mark_t( rogue_t* player, util::string_view options_str )
    : rogue_combo_attack_t( "death_mark", player, player->find_spell( 1325758 ) )
  {
    parse_options( options_str );
    finisher          = true;
    may_crit          = false;
    stores_death_mark = false;
  }

  void execute() override
  {
    rogue_combo_attack_t::execute();

    // Tooltip variables: $ratio = 12 (%), $maxAP = 0.04; Coup de Grace (14162) scales the rate and the cap when known
    const double points = combo_points;
    const double cdg    = p()->talent.coup_de_grace.ok() ? 1.0 + p()->find_spell( 14162 )->effectN( 1 ).percent() : 1.0;
    const double coup   = 1.5 * cdg;

    auto td               = p()->get_target_data( target );
    td->death_mark_active = true;
    td->death_mark_stored = 0.0;
    td->death_mark_rate   = 0.12 * points * cdg;
    td->death_mark_cap    = ( 156.0 + 245.0 * points + 0.04 * points * p()->composite_melee_attack_power() ) *
                         ( 1.0 + p()->composite_melee_crit_chance() ) * coup;
  }

  // The payout: the stored damage is the single tick of the mark
  double base_ta( const action_state_t* s ) const override
  {
    return p()->get_target_data( s->target )->death_mark_stored;
  }

  void tick( dot_t* d ) override
  {
    rogue_combo_attack_t::tick( d );

    auto td               = p()->get_target_data( d->target );
    td->death_mark_active = false;
    td->death_mark_stored = 0.0;
  }
};

// Poisons (WoWSims poisons.go): cast by the weapon imbue on landed weapon hits, see rogue_t::poison_proc.
// Instant Poison: direct nature damage (spell 11337, rank VI: the WoWSims default main-hand imbue, Instant Poison VI).
struct instant_poison_t : public rogue_spell_t
{
  instant_poison_t( rogue_t* player ) : rogue_spell_t( "instant_poison", player, player->find_spell( 11337 ) )
  {
    background        = true;
    harmful           = true;
    breaks_stealth    = false;
    stores_death_mark = false;
  }

  // WoWSims: 0.01 attack power per hit, measured in game (EV-0086)
  double spell_direct_power_coefficient( const action_state_t* ) const override
  {
    return 0.01;
  }
};

// Deadly Poison: stacking nature dot (spell 11354, rank IV: the WoWSims default off-hand imbue, Deadly Poison IV).
// A cast on an active dot adds a stack, up to the spell's max stacks; each tick scales with the stacks (engine dot
// stacking). Mutilate hits on the target get +50% (see mutilate_hit_t).
struct deadly_poison_t : public rogue_spell_t
{
  deadly_poison_t( rogue_t* player ) : rogue_spell_t( "deadly_poison", player, player->find_spell( 11354 ) )
  {
    background        = true;
    harmful           = true;
    may_crit          = false;
    breaks_stealth    = false;
    stores_death_mark = false;
  }

  // WoWSims: 0.009 attack power per tick and stack, measured in game (EV-0086)
  double spell_tick_power_coefficient( const action_state_t* ) const override
  {
    return 0.009;
  }
};

action_t* rogue_t::create_action( util::string_view name, util::string_view options_str )
{
  if ( name == "auto_attack" )
    return new rogue_auto_attack_t( this, options_str );

  // builders
  if ( name == "sinister_strike" )
    return new sinister_strike_t( this, options_str );
  if ( name == "backstab" )
    return new backstab_t( this, options_str );

  // finishers
  if ( name == "eviscerate" )
    return new eviscerate_t( this, options_str );
  if ( name == "slice_and_dice" )
    return new slice_and_dice_t( this, options_str );
  if ( name == "rupture" )
    return new rupture_t( this, options_str );

  // talent-gated: created only when the talent is taken
  if ( name == "mutilate" && talent.mutilate.ok() )
    return new mutilate_t( this, options_str );
  if ( name == "hemorrhage" && talent.hemorrhage.ok() )
    return new hemorrhage_t( this, options_str );
  if ( name == "ghostly_strike" && talent.ghostly_strike.ok() )
    return new ghostly_strike_t( this, options_str );
  if ( name == "adrenaline_rush" && talent.adrenaline_rush.ok() )
    return new adrenaline_rush_t( this, options_str );
  if ( name == "cold_blood" && talent.cold_blood.ok() )
    return new cold_blood_t( this, options_str );
  if ( name == "blade_flurry" && talent.blade_flurry.ok() )
    return new blade_flurry_t( this, options_str );
  // Garrote and Ambush are base rogue abilities (WoWSims rogue.go registers them without a talent)
  if ( name == "garrote" )
    return new garrote_t( this, options_str );
  if ( name == "ambush" )
    return new ambush_t( this, options_str );
  if ( name == "expose_armor" )
    return new expose_armor_t( this, options_str );
  if ( name == "stealth" )
    return new stealth_t( this, options_str );
  if ( name == "death_mark" && talent.death_mark.ok() )
    return new death_mark_t( this, options_str );

  return parse_player_effects_t::create_action( name, options_str );
}

void rogue_t::create_options()
{
  parse_player_effects_t::create_options();

  add_option( opt_bool( "rogue.start_in_stealth", start_in_stealth ) );
  add_option( opt_string( "rogue.main_hand_poison", main_hand_poison ) );
  add_option( opt_string( "rogue.off_hand_poison", off_hand_poison ) );
}

void rogue_t::init_action_list()
{
  // Poisons are created only when an imbue asks for them (the spell is then cast on weapon hits)
  if ( main_hand_poison == "instant" || off_hand_poison == "instant" )
    instant_poison = new instant_poison_t( this );
  if ( main_hand_poison == "deadly" || off_hand_poison == "deadly" )
    deadly_poison = new deadly_poison_t( this );

  if ( !action_list_str.empty() )
  {
    parse_player_effects_t::init_action_list();
    return;
  }

  // Spec from the talents actually taken (not from the profile name):
  // Mutilate -> Assassination; Hemorrhage / Ghostly Strike / Death Mark -> Subtlety; otherwise Combat.
  std::string_view spec = "combat";
  if ( talent.mutilate.ok() )
    spec = "assassination";
  else if ( talent.hemorrhage.ok() || talent.ghostly_strike.ok() || talent.death_mark.ok() )
    spec = "subtlety";

  clear_action_priority_lists();
  rogue_apl::rogue( this, spec, talent.adrenaline_rush.ok(), talent.ghostly_strike.ok(), talent.cold_blood.ok(),
                    talent.blade_flurry.ok(), start_in_stealth, talent.death_mark.ok() );
  use_default_action_list = true;
  parse_player_effects_t::init_action_list();
}

void rogue_t::death_mark_store( action_state_t* s, double mult )
{
  auto td = get_target_data( s->target );
  if ( !td->death_mark_active || s->result_amount <= 0.0 )
    return;

  td->death_mark_stored =
      std::min( td->death_mark_stored + s->result_amount * td->death_mark_rate * mult, td->death_mark_cap );
}

void rogue_t::poison_proc( weapon_t* w, player_t* target )
{
  if ( !w || !target )
    return;

  const bool          main_hand = w == &equipped_weapons[ SLOT_MAIN_HAND ];
  const std::string&  imbue     = main_hand ? main_hand_poison : off_hand_poison;

  // Chances per landed weapon hit: WoWSims poisons.go (Instant 0.2, measured EV-0087; Deadly 0.3)
  if ( imbue == "instant" && instant_poison && sim->rng().roll( 0.2 ) )
  {
    instant_poison->set_target( target );
    instant_poison->execute();
  }
  else if ( imbue == "deadly" && deadly_poison && sim->rng().roll( 0.3 ) )
  {
    deadly_poison->set_target( target );
    deadly_poison->execute();
  }
}

void rogue_t::parse_action_effects( action_t* action )
{
  auto _a = dynamic_cast<parse_action_base_t*>( action );
  assert( _a );

  // TODO: parse action-affecting rogue buffs here as they are implemented.
}

int rogue_t::combo_points( player_t* t ) const
{
  return t ? get_target_data( t )->combo_points : 0;
}

void rogue_t::gain_combo_points( player_t* t, int amount, gain_t* )
{
  if ( combo_target && combo_target != t )
  {
    auto old_td = get_target_data( combo_target );
    sim->print_log( "{} loses {} combo_points on {}", *this, old_td->combo_points, *combo_target );
    resource_loss( RESOURCE_COMBO_POINT, old_td->combo_points, get_gain( "combo_points_lost" ) );
    old_td->combo_points = 0;
  }

  combo_target = t;

  auto td          = get_target_data( t );
  td->combo_points = std::min( td->combo_points + amount, max_combo_points );
}

void rogue_t::spend_combo_points( player_t* t, gain_t* g )
{
  auto td = get_target_data( t );

  sim->print_log( "{} spends {} combo_points on {}", *this, td->combo_points, *t );

  resource_loss( RESOURCE_COMBO_POINT, td->combo_points, g );
  td->combo_points = 0;
}

// Relentless Strikes (spell 14179): chance per point = rank * 4% (effect 1 values 4/8/12/16/20),
// restores 25 energy (trigger spell 14181, effect 1). The chance is per point, as in WoWSims.
void rogue_t::relentless_strikes_proc( int points )
{
  if ( !talent.relentless_strikes.ok() || points <= 0 )
    return;

  const double chance_per_point = 0.04 * talent.relentless_strikes.rank();
  if ( sim->rng().roll( chance_per_point * points ) )
    resource_gain( RESOURCE_ENERGY, find_spell( 14181 )->effectN( 1 ).base_value(), get_gain( "relentless_strikes" ) );
}

void rogue_t::consume_cold_blood()
{
  if ( buff.cold_blood && buff.cold_blood->check() )
    buff.cold_blood->expire();
}

// ROGUE MODULE INTERFACE ===================================================

class rogue_module_t : public module_t
{
public:
  rogue_module_t() : module_t( ROGUE )
  {
  }

  player_t* create_player( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) const override
  {
    return new rogue_t( sim, name, r );
  }

  bool valid() const override
  {
    return true;
  }

  void register_hotfixes() const override
  {
  }

  void register_actor_initializers( sim_t* ) const override
  {
  }
};

}  // UNNAMED NAMESPACE

const module_t* module_t::rogue()
{
  static rogue_module_t m;
  return &m;
}
