#include "class_modules/apl/druid.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

namespace druid_apl
{
std::string potion( const player_t* )
{
  return "disabled";
}

std::string flask( const player_t* )
{
  return "disabled";
}

std::string food( const player_t* )
{
  return "disabled";
}

std::string rune( const player_t* )
{
  return "disabled";
}

std::string temporary_enchant( const player_t* )
{
  return "disabled";
}

namespace
{
// Talents are routed by name: a talent that is not taken has no rank, so ok() is false.
bool has_talent( const player_t* p, std::string_view name )
{
  return p->find_talent_spell( talent_tree::CLASS, name ).ok();
}

void balance_list( player_t* p )
{
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );
  action_priority_list_t* balance   = p->get_action_priority_list( "balance" );
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );

  precombat->add_action( "moonkin_form" );
  precombat->add_action( "entangling_roots" );
  precombat->add_action( "snapshot_stats" );

  // Auto attack first: it is free and never blocks a cast; at the end of the list Wrath would always win
  default_->add_action( "auto_attack" );
  default_->add_action( "call_action_list,name=balance" );

  balance->add_action( "faerie_fire,if=time<1" );
  // No Hurricane on a single target: WoWSims casts it only on several targets
  balance->add_action( "innervate,if=mana.pct<40" );
  balance->add_action( "starfire,if=buff.clearcasting.react|buff.eclipse.react" );
  // Refresh 2.5s before the end, as WoWSims does; the dot is still applied when it has fallen off
  balance->add_action( "moonfire,if=dot.moonfire.remains<=2.5" );
  balance->add_action( "insect_swarm,if=dot.insect_swarm.remains<=2.5" );
  balance->add_action( "wrath" );
}

// Feral Cat: energy-limited, so the list spends energy on the highest damage per point first.
// Ferocious Bite is used only while Rip still has 4s or more; Rip is refreshed at five points.
void feral_cat_list( player_t* p )
{
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );

  precombat->add_action( "cat_form" );
  precombat->add_action( "snapshot_stats" );

  default_->add_action( "auto_attack" );
  default_->add_action( "faerie_fire,if=time<1" );
  default_->add_action( "shifting_power,if=energy<=53" );
  default_->add_action( "ferocious_bite,if=combo_points>=5&dot.rip.remains>=4" );
  default_->add_action( "rip,if=combo_points>=5&dot.rip.remains<4" );
  default_->add_action( "rake,if=dot.rake.remains<3" );
  // Shredding Attacks replaces Claw as the paw builder
  if ( has_talent( p, "Shredding Attacks" ) )
    default_->add_action( "shred" );
  else
    default_->add_action( "claw" );
}

// Feral Bear: rage-limited. Primal Bite first, Maul as the rage filler. Enrage keeps rage from running dry.
void feral_bear_list( player_t* p )
{
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );

  precombat->add_action( "bear_form" );
  precombat->add_action( "snapshot_stats" );

  default_->add_action( "auto_attack" );
  default_->add_action( "bear_form" );
  default_->add_action( "faerie_fire,if=time<1" );
  default_->add_action( "enrage,if=rage<10" );
  default_->add_action( "demoralizing_roar" );
  default_->add_action( "primal_bite,if=rage>=20" );
  // WoWSims: Lacerate is the bleed builder; Swipe replaces it when the talent is not taken
  if ( has_talent( p, "Lacerate" ) )
    default_->add_action( "lacerate" );
  else
    default_->add_action( "swipe" );
  default_->add_action( "maul,if=rage>=15" );
}
}  // namespace

// druid_apl_start
void druid( player_t* p )
{
  // Spec is read from the talents: Moonkin Form for Balance; Primal Bite without Shredding Attacks for Feral Bear;
  // Feral Cat otherwise.
  if ( has_talent( p, "Moonkin Form" ) )
  {
    balance_list( p );
    return;
  }

  if ( !has_talent( p, "Shredding Attacks" ) && has_talent( p, "Primal Bite" ) )
  {
    feral_bear_list( p );
    return;
  }

  feral_cat_list( p );
}
// druid_apl_end
}  // namespace druid_apl
