// ==========================================================================
// Dedmonwakeen's DPS-DPM Simulator.
// Send questions to natehieter@gmail.com
// ==========================================================================

#include "simulationcraft.hpp"
#include "action/parse_effects.hpp"

#include "class_modules/apl/mage.hpp"

namespace {

// ==========================================================================
// Mage
// ==========================================================================
struct mage_t final : public player_t
{
  mage_t( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) :
    player_t( sim, MAGE, name, r ) {}

  resource_e primary_resource() const override { return RESOURCE_MANA; }

  std::string default_potion() const override { return mage_apl::potion( this ); }
  std::string default_flask() const override  { return mage_apl::flask( this ); }
  std::string default_food() const override   { return mage_apl::food( this ); }

  action_t* create_action( util::string_view name, util::string_view options_str ) override;
  void init_action_list() override;
  void init_base_stats() override;
  void init_spells() override;

  struct
  {
    spell_ranks_t fireball;
    spell_ranks_t frostbolt;
    spell_ranks_t scorch;
  } rank;
};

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
}

void mage_t::init_spells()
{
  player_t::init_spells();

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

action_t* mage_t::create_action( util::string_view name, util::string_view options_str )
{
  if ( name == "fireball" )
    return new fireball_t( this, options_str );
  if ( name == "frostbolt" )
    return new frostbolt_t( this, options_str );
  if ( name == "scorch" )
    return new scorch_t( this, options_str );

  return player_t::create_action( name, options_str );
}

const module_t* module_t::mage()
{
  static mage_module_t m;
  return &m;
}
