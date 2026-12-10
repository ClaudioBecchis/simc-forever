#include "class_modules/apl/mage.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

#include "sim/sim.hpp"

namespace mage_apl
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

void mage( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  // Precombat: Arcane Intellect buff (Intellect +3, 1h duration).
  // Gato sull'override per evitare double-application con
  // player_t::parse_raid_buffs() che gia' applica l'arcane_intellect raid buff.
  if ( p->sim->overrides.arcane_intellect != 0 )
    precombat->add_action( "arcane_intellect" );

  // Arcane talents: cooldowns BEFORE main spells
  // Check via debug_cast<mage_t*> to avoid modifying player_t base class
  auto m = debug_cast<mage_t*>( p );

  // Presence of Mind — talento 12043, cooldown 180s
  if ( m && m->buff.talent_presence_of_mind.ok() )
  {
    default_->add_action( "presence_of_mind,if=cooldown.presence_of_mind.up" );
  }

  // Arcane Power — talento 12042, cooldown 180s
  if ( m && m->buff.talent_arcane_power.ok() )
  {
    default_->add_action( "arcane_power,if=cooldown.arcane_power.up" );
  }

  // Core rotation: frostbolt come main cast (single target)
  default_->add_action( "frostbolt" );

  // Arcane Explosion — AoE filler
  default_->add_action( "arcane_explosion" );

  // Arcane Missiles — channel 6 ticks (quando disponibile, lv8+)
  default_->add_action( "arcane_missiles" );

  // Evocation — channel mana recovery when mana is low (0-100 scale)
  default_->add_action( "evocation,if=mana.pct<30" );
}
}  // namespace mage_apl
