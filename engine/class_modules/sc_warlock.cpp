#include "simulationcraft.hpp"
#include "action/parse_effects.hpp"

#include "class_modules/apl/warlock.hpp"

namespace warlock
{
struct warlock_t;

struct warlock_t final : public player_t
{
  warlock_t( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) :
    player_t( sim, WARLOCK, name, r ) {}

  resource_e primary_resource() const override { return RESOURCE_MANA; }

  void create_buffs() override;

  struct
  {
    buff_t* amplify_curse = nullptr;  // Amplify Curse: the next Bane of Agony deals more damage
  } buff;

  std::string default_potion() const override   { return warlock_apl::potion( this ); }
  std::string default_flask() const override    { return warlock_apl::flask( this ); }
  std::string default_food() const override     { return warlock_apl::food( this ); }

  action_t* create_action( util::string_view name, util::string_view options_str ) override;
  void init_action_list() override;
  void init_base_stats() override;
  void init_spells() override;

  void create_pets() override;

  struct pets_t
  {
    pet_t* imp = nullptr;
  } pets;

  struct
  {
    spell_ranks_t bane_of_agony;
    spell_ranks_t bane_of_doom;
    spell_ranks_t corruption;
    spell_ranks_t curse_of_the_elements;
    spell_ranks_t death_coil;
    spell_ranks_t firebolt;
    spell_ranks_t immolate;
    spell_ranks_t incinerate;
    spell_ranks_t conflagrate;
    spell_ranks_t life_tap;
    spell_ranks_t shadow_bolt;
    spell_ranks_t searing_pain;
    spell_ranks_t shadowburn;
    spell_ranks_t siphon_life;
  } rank;

  // Class-tree talents. The spec is read from them in warlock_apl::warlock().
  struct
  {
    player_talent_t amplify_curse;
    player_talent_t conflagrate;
    player_talent_t demonic_brand;
    player_talent_t improved_life_tap;
    player_talent_t incinerate;
    player_talent_t shadowburn;
    player_talent_t siphon_life;
    player_talent_t wrack;
  } talent;

  gain_t* gain_life_tap = nullptr;
};

struct warlock_module_t : public module_t
{
  warlock_module_t() : module_t( WARLOCK )
  { }

  player_t* create_player( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) const override
  {
    auto p = new warlock_t( sim, name, r );
    return p;
  }

  bool valid() const override
  { return true; }

  void register_hotfixes() const override {}

  void register_actor_initializers( sim_t* ) const override {}
};

template <class Base>
struct warlock_action_t : public parse_action_effects_t<Base>
{
private:
  using ab = parse_action_effects_t<Base>;

public:
  using base_t = warlock_action_t<Base>;

  template <typename... Args>
  warlock_action_t( Args&&... args ) : ab( std::forward<Args>( args )... ) {}

  warlock_t* p()
  { return debug_cast<warlock_t*>( this->player ); }

  const warlock_t* p() const
  { return debug_cast<const warlock_t*>( this->player ); }
};

using warlock_spell_t  = warlock_action_t<spell_t>;

// Shadow Bolt
struct shadow_bolt_t : public warlock_spell_t
{
  shadow_bolt_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "shadow_bolt", player, player->rank.shadow_bolt.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Immolate
struct immolate_t : public warlock_spell_t
{
  immolate_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "immolate", player, player->rank.immolate.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Corruption
struct corruption_t : public warlock_spell_t
{
  corruption_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "corruption", player, player->rank.corruption.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Curse of Agony (Bane of Agony in the SimC data)
// While Amplify Curse is up, the cast carries its +50% (effect 1 of 18288), snapshotted into the ticks; the buff is
// used up by that cast.
struct bane_of_agony_t : public warlock_spell_t
{
  bane_of_agony_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "bane_of_agony", player, player->rank.bane_of_agony.find_rank()->spell() )
  {
    parse_options( options_str );
  }

  double composite_persistent_multiplier( const action_state_t* s ) const override
  {
    double m = warlock_spell_t::composite_persistent_multiplier( s );
    if ( p()->buff.amplify_curse->check() )
      m *= 1.0 + p()->find_spell( 18288 )->effectN( 1 ).percent();
    return m;
  }

  void execute() override
  {
    const bool amplified = p()->buff.amplify_curse->check();
    warlock_spell_t::execute();
    if ( amplified )
      p()->buff.amplify_curse->expire();
  }
};

// Amplify Curse (class talent): 30s, 180s cooldown; the next Bane of Agony is amplified.
struct amplify_curse_t : public warlock_spell_t
{
  amplify_curse_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "amplify_curse", player, player->find_spell( 18288 ) )
  {
    parse_options( options_str );
    harmful = false;
  }

  void execute() override
  {
    warlock_spell_t::execute();
    p()->buff.amplify_curse->trigger();
  }
};

// Searing Pain: fire damage, the filler of Demonology in WoWSims
struct searing_pain_t : public warlock_spell_t
{
  searing_pain_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "searing_pain", player, player->rank.searing_pain.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Curse of Doom (Bane of Doom in the SimC data)
struct bane_of_doom_t : public warlock_spell_t
{
  bane_of_doom_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "bane_of_doom", player, player->rank.bane_of_doom.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Curse of the Elements: applies the engine target debuff (debuffs.curse_of_the_elements of the target).
struct curse_of_the_elements_t : public warlock_spell_t
{
  curse_of_the_elements_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "curse_of_the_elements", player, player->rank.curse_of_the_elements.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful = false;
  }

  void execute() override
  {
    warlock_spell_t::execute();
    // Engine target debuff: its +% damage taken is applied by the player core (player.cpp).
    target->debuffs.curse_of_the_elements->trigger();
  }
};

// Siphon Life (class talent)
struct siphon_life_t : public warlock_spell_t
{
  siphon_life_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "siphon_life", player, player->rank.siphon_life.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Incinerate (class talent)
struct incinerate_t : public warlock_spell_t
{
  incinerate_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "incinerate", player, player->rank.incinerate.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Conflagrate (class talent): instant, 10s cooldown, consumes the target's Immolate in-game
struct conflagrate_t : public warlock_spell_t
{
  conflagrate_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "conflagrate", player, player->rank.conflagrate.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Shadowburn (class talent): instant, 15s cooldown
struct shadowburn_t : public warlock_spell_t
{
  shadowburn_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "shadowburn", player, player->rank.shadowburn.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Death Coil: 120s cooldown
struct death_coil_t : public warlock_spell_t
{
  death_coil_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "death_coil", player, player->rank.death_coil.find_rank()->spell() )
  {
    parse_options( options_str );
  }
};

// Life Tap: converts health into mana. The amount is the rank's Dummy effect value, paid as health and gained as mana.
// Improved Life Tap (18182) adds 10% of the mana gained per rank (its effect 1 reads 10 and 20 for ranks 1 and 2).
struct life_tap_t : public warlock_spell_t
{
  double amount = 0.0;

  life_tap_t( warlock_t* player, util::string_view options_str ) :
    warlock_spell_t( "life_tap", player, player->rank.life_tap.find_rank()->spell() )
  {
    parse_options( options_str );
    harmful = false;
    amount = data().effectN( 1 ).average( player );
  }

  void execute() override
  {
    warlock_spell_t::execute();
    const double mana_gain = amount * ( 1.0 + 0.10 * p()->talent.improved_life_tap.rank() );
    p()->resource_loss( RESOURCE_HEALTH, amount, nullptr, this );
    p()->resource_gain( RESOURCE_MANA, mana_gain, p()->gain_life_tap, this );
  }
};

struct summon_imp_t final : public warlock_spell_t
{
  summon_imp_t( warlock_t* player, std::string_view options_str ) :
    warlock_spell_t( "summon_imp", player, player->find_spell( 688 ) )
  {
    parse_options( options_str );
    harmful = false;
  }

  void execute() override
  {
    warlock_spell_t::execute();
    p()->pets.imp->summon();
  }
};

///////////////////////////////////////////
//
// Demons
//
///////////////////////////////////////////

namespace pets {
  struct warlock_pet_t : public pet_t
  {
    warlock_pet_t( sim_t* sim, warlock_t* owner, std::string_view pet_name, pet_e pet_type, bool guardian = false ) :
      pet_t( sim, owner, pet_name, pet_type, guardian, false )
    {
    }

    const warlock_t* o() const
    { return static_cast<warlock_t*>( owner ); }

    warlock_t* o()
    { return static_cast<warlock_t*>( owner ); }
  };

  template <class Base>
  struct warlock_pet_action_t : parse_action_effects_t<Base>
  {
  private:
    using ab = parse_action_effects_t<Base>;
  public:
    using base_t = warlock_pet_action_t<Base>;

    template <typename... Args>
    warlock_pet_action_t( Args&&... args ) : ab( std::forward<Args>( args )... ) {}

    warlock_pet_t* p()
    { return debug_cast<warlock_pet_t*>( this->player ); }

    const warlock_pet_t* p() const
    { return debug_cast<const warlock_pet_t*>( this->player ); }

    warlock_t* o()
    { return debug_cast<warlock_t*>( p()->owner ); }

    const warlock_t* o() const
    { return debug_cast<const warlock_t*>( p()->owner ); }
  };

  using warlock_pet_attack_t = warlock_pet_action_t<melee_attack_t>;
  using warlock_pet_spell_t  = warlock_pet_action_t<spell_t>;

  namespace imp {
    struct imp_pet_t : warlock_pet_t
    {
      imp_pet_t( sim_t* sim, warlock_t* owner ) :
        warlock_pet_t( sim, owner, "imp", PET_IMP )
      {
        // from level 6-10 imp character sheet
        owner_coeff.armor = 0.35;
        owner_coeff.ap_from_sp = 0.17;

        // TODO: Imp HP looks to come from a table
        owner_coeff.health = 1.5;
        stamina_per_owner = 0;

        // matches in-game stats but int might not actually do anything on the pet
        intellect_per_owner = 0.3;
      }

      resource_e primary_resource() const override { return RESOURCE_MANA; }

      // copies owner's crit which matches imp char sheet
      double pet_crit() const override
      { return current_pet_stats.composite_spell_crit; }

      double resource_regen_per_second( resource_e r ) const override
      {
        if ( r != RESOURCE_MANA )
        {
          return pet_t::resource_regen_per_second( r );
        }

        // TODO - this is at level 7, probably need a table for this
        return recent_cast() ? 1.65 : 2.73;
      }

      void init_base_stats() override
      {
        warlock_pet_t::init_base_stats();

        // TODO: figure this out - probably another table of int/mana at every level
        // fit to obsevations level 3-8 but starts to break down at level 9
        double mana = 29 + (9.5 * level());
        resources.base[ RESOURCE_MANA ] = std::floor(mana);
      }

      void init_action_list() override
      {
        action_list_str = "firebolt";
        warlock_pet_t::init_action_list();
      }

      action_t* create_action( std::string_view, std::string_view ) override;
    };

    // TODO: There's some funky delay on beta. Some casts are back-to-back, some have a 0.5-1.0s gap even when
    // the imp has mana
    struct firebolt_t : warlock_pet_spell_t
    {
      firebolt_t( std::string_view n, imp_pet_t* p, std::string_view options_str  ) :
        warlock_pet_spell_t( n, p, p->o()->rank.firebolt.find_rank()->spell() )
      {
        parse_options( options_str );

        // beta casts have been wonky with gaps in between casts
        //ability_lag.mean   = 500_ms;
        //ability_lag.stddev = 100_ms;
      }
    };

    action_t* imp_pet_t::create_action( std::string_view name, std::string_view options_str )
    {
      if ( name == "firebolt" ) return new firebolt_t( name, this, options_str );

      return warlock_pet_t::create_action( name, options_str );
    }
  }
}

action_t* warlock_t::create_action( util::string_view name, util::string_view options_str )
{
  if ( name == "shadow_bolt" )
    return new shadow_bolt_t( this, options_str );
  if ( name == "immolate" )
    return new immolate_t( this, options_str );
  if ( name == "corruption" )
    return new corruption_t( this, options_str );
  if ( name == "bane_of_agony" )
    return new bane_of_agony_t( this, options_str );
  if ( name == "bane_of_doom" )
    return new bane_of_doom_t( this, options_str );
  if ( name == "curse_of_the_elements" )
    return new curse_of_the_elements_t( this, options_str );
  if ( name == "siphon_life" )
    return new siphon_life_t( this, options_str );
  if ( name == "incinerate" )
    return new incinerate_t( this, options_str );
  if ( name == "conflagrate" )
    return new conflagrate_t( this, options_str );
  if ( name == "shadowburn" )
    return new shadowburn_t( this, options_str );
  if ( name == "death_coil" )
    return new death_coil_t( this, options_str );
  if ( name == "life_tap" )
    return new life_tap_t( this, options_str );
  if ( name == "searing_pain" )
    return new searing_pain_t( this, options_str );
  if ( name == "amplify_curse" )
    return new amplify_curse_t( this, options_str );

  if ( name == "summon_imp" )
    return new summon_imp_t( this, options_str );

  return player_t::create_action( name, options_str );
}

void warlock_t::create_buffs()
{
  player_t::create_buffs();

  buff.amplify_curse = make_buff( this, "amplify_curse", find_spell( 18288 ) );
}

void warlock_t::create_pets()
{
  player_t::create_pets();

  pets.imp = new pets::imp::imp_pet_t( sim, this );
}

void warlock_t::init_base_stats()
{
  player_t::init_base_stats();

  base.attack_crit_chance = get_passive_player_value(0.02, "all_crit");
  base.spell_crit_chance = get_passive_player_value(0.01701, "all_crit");
}

void warlock_t::init_spells()
{
  player_t::init_spells();

  // Ranks are the classic rank IDs from the SimC spell data, verified with spell_query.
  // find_rank() picks the highest rank usable at the player's level.
  rank.bane_of_agony = { this,
    spell_container_t().set_spell(   980 ),
    spell_container_t().set_spell(  1014 ),
    spell_container_t().set_spell(  6217 ),
    spell_container_t().set_spell( 11711 ),
    spell_container_t().set_spell( 11712 ),
    spell_container_t().set_spell( 11713 ),
  };

  rank.bane_of_doom = { this,
    spell_container_t().set_spell(  603 ),
  };

  rank.corruption = { this,
    spell_container_t().set_spell(   172 ),
    spell_container_t().set_spell(  6222 ),
    spell_container_t().set_spell(  6223 ),
    spell_container_t().set_spell(  7648 ),
    spell_container_t().set_spell( 11671 ),
    spell_container_t().set_spell( 11672 ),
    spell_container_t().set_spell( 25311 ),
  };

  rank.curse_of_the_elements = { this,
    spell_container_t().set_spell(  440892 ),
    spell_container_t().set_spell( 1311676 ),
    spell_container_t().set_spell( 1311677 ),
    spell_container_t().set_spell( 1311680 ),
  };

  rank.death_coil = { this,
    spell_container_t().set_spell(  6789 ),
    spell_container_t().set_spell( 17925 ),
    spell_container_t().set_spell( 17926 ),
  };

  rank.firebolt = { this,
    spell_container_t().set_spell(  3110 ),  // 1
    spell_container_t().set_spell(  7799 ),  // 8
    spell_container_t().set_spell(  7800 ),  // 18
    spell_container_t().set_spell(  7801 ),  // 28
    spell_container_t().set_spell(  7802 ),  // 38
    spell_container_t().set_spell( 11762 ),  // 48
    spell_container_t().set_spell( 11763 ),  // 58
  };

  rank.immolate = { this,
    spell_container_t().set_spell(   348 ),
    spell_container_t().set_spell(   707 ),
    spell_container_t().set_spell(  1094 ),
    spell_container_t().set_spell(  2941 ),
    spell_container_t().set_spell( 11665 ),
    spell_container_t().set_spell( 11667 ),
    spell_container_t().set_spell( 11668 ),
    spell_container_t().set_spell( 25309 ),
  };

  rank.incinerate = { this,
    spell_container_t().set_spell( 412758 ),  // lv40
    spell_container_t().set_spell( 1293812 ), // lv50
    spell_container_t().set_spell( 1293813 ), // lv60
  };

  rank.conflagrate = { this,
    spell_container_t().set_spell( 17962 ),  // lv40
    spell_container_t().set_spell( 18930 ),  // lv48
    spell_container_t().set_spell( 18931 ),  // lv54
    spell_container_t().set_spell( 18932 ),  // lv60
  };

  rank.life_tap = { this,
    spell_container_t().set_spell(  1454 ),
    spell_container_t().set_spell(  1455 ),
    spell_container_t().set_spell(  1456 ),
    spell_container_t().set_spell( 11687 ),
    spell_container_t().set_spell( 11688 ),
    spell_container_t().set_spell( 11689 ),
  };

  rank.shadow_bolt = { this,
    spell_container_t().set_spell(   686 ),
    spell_container_t().set_spell(   695 ),
    spell_container_t().set_spell(   705 ),
    spell_container_t().set_spell(  1088 ),
    spell_container_t().set_spell(  1106 ),
    spell_container_t().set_spell(  7641 ),
    spell_container_t().set_spell( 11659 ),
    spell_container_t().set_spell( 11660 ),
    spell_container_t().set_spell( 11661 ),
    spell_container_t().set_spell( 25307 ),
  };

  rank.searing_pain = { this,
    spell_container_t().set_spell(  5676 ),
    spell_container_t().set_spell( 17919 ),
    spell_container_t().set_spell( 17920 ),
    spell_container_t().set_spell( 17921 ),
    spell_container_t().set_spell( 17922 ),
    spell_container_t().set_spell( 17923 ),
  };

  rank.shadowburn = { this,
    spell_container_t().set_spell( 17877 ),
    spell_container_t().set_spell( 18867 ),
    spell_container_t().set_spell( 18868 ),
    spell_container_t().set_spell( 18869 ),
    spell_container_t().set_spell( 18870 ),
    spell_container_t().set_spell( 18871 ),
  };

  rank.siphon_life = { this,
    spell_container_t().set_spell( 18265 ),
    spell_container_t().set_spell( 18879 ),
    spell_container_t().set_spell( 18880 ),
    spell_container_t().set_spell( 18881 ),
  };

  talent.amplify_curse      = find_talent_spell( talent_tree::CLASS, "Amplify Curse" );
  talent.conflagrate        = find_talent_spell( talent_tree::CLASS, "Conflagrate" );
  talent.demonic_brand      = find_talent_spell( talent_tree::CLASS, "Demonic Brand" );
  talent.improved_life_tap  = find_talent_spell( talent_tree::CLASS, "Improved Life Tap" );
  talent.incinerate     = find_talent_spell( talent_tree::CLASS, "Incinerate" );
  talent.shadowburn     = find_talent_spell( talent_tree::CLASS, "Shadowburn" );
  talent.siphon_life    = find_talent_spell( talent_tree::CLASS, "Siphon Life" );
  talent.wrack          = find_talent_spell( talent_tree::CLASS, "Wrack" );

  gain_life_tap = get_gain( "life_tap" );

  parse_all_class_passives();
  parse_all_passive_talents();
}

void warlock_t::init_action_list()
{
  if ( !action_list_str.empty() )
  {
    player_t::init_action_list();
    return;
  }

  clear_action_priority_lists();
  warlock_apl::warlock( this );
  use_default_action_list = true;
  player_t::init_action_list();
}

}  // namespace warlock

const module_t* module_t::warlock()
{
  static warlock::warlock_module_t m;
  return &m;
}
