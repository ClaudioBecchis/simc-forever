#include "class_modules/apl/shaman.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

namespace shaman_apl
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

// Elemental (WoWSims elemental/defaults.siml, restricted to implemented spells): totems kept up,
// Chain Lightning and Fire Nova on 2+ targets, Flame Shock kept up, Lightning Bolt otherwise.
// Mana Potion at 80% mana and Mana Tide (talent) at 50% mana. WoWSims' Wizard Oil is not modeled.
static void elemental( const player_t* p, action_priority_list_t* precombat, action_priority_list_t* default_ )
{
  precombat->add_action( "strength_of_earth_totem" );
  precombat->add_action( "mana_spring_totem" );
  precombat->add_action( "searing_totem,if=spell_targets<2" );
  precombat->add_action( "magma_totem,if=spell_targets>=2" );

  default_->add_action( "mana_potion,if=mana.pct<80" );
  if ( p->find_talent_spell( talent_tree::CLASS, "Mana Tide Totem" ).ok() )
    default_->add_action( "mana_tide_totem,if=mana.pct<50" );
  default_->add_action( "strength_of_earth_totem,if=!buff.strength_of_earth.up" );
  default_->add_action( "mana_spring_totem,if=!buff.mana_spring_totem.up" );
  default_->add_action( "searing_totem,if=spell_targets<2&!buff.searing_totem.up" );
  default_->add_action( "magma_totem,if=spell_targets>=2&!buff.magma_totem.up" );
  default_->add_action( "flame_shock,if=!ticking|remains<1" );
  default_->add_action( "chain_lightning,if=spell_targets>=2" );
  default_->add_action( "fire_nova,if=spell_targets>=2" );
  default_->add_action( "lightning_bolt" );
}

// Enhancement (WoWSims enhancement default build, single target): Windfury Weapon, totems kept up,
// Flame Shock, Stormstrike, Earth Shock, Lightning Bolt at five Maelstrom Weapon stacks, Fire Nova.
static void enhancement( action_priority_list_t* precombat, action_priority_list_t* default_ )
{
  precombat->add_action( "windfury_weapon" );
  precombat->add_action( "strength_of_earth_totem" );
  precombat->add_action( "mana_spring_totem" );
  precombat->add_action( "magma_totem" );

  default_->add_action( "auto_attack" );
  default_->add_action( "mana_potion,if=mana.pct<60" );
  default_->add_action( "windfury_weapon" );
  default_->add_action( "strength_of_earth_totem,if=!buff.strength_of_earth.up" );
  default_->add_action( "mana_spring_totem,if=!buff.mana_spring_totem.up" );
  default_->add_action( "magma_totem,if=!buff.magma_totem.up" );
  default_->add_action( "flame_shock,if=!ticking|remains<1" );
  default_->add_action( "stormstrike" );
  default_->add_action( "earth_shock,if=dot.flame_shock.ticking|!action.flame_shock.enabled" );
  default_->add_action( "lightning_bolt,if=buff.maelstrom_weapon.stack>=5" );
  default_->add_action( "fire_nova" );
}

//shaman_apl_start
void shaman( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  // Spec from talents: Maelstrom Weapon (Enhancement) selects the Enhancement rotation.
  if ( p->find_talent_spell( talent_tree::CLASS, "Maelstrom Weapon" ).ok() )
    enhancement( precombat, default_ );
  else
    elemental( p, precombat, default_ );
}
//shaman_apl_end
}  // namespace shaman_apl
