#include "class_modules/apl/mage.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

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

  // Precombat: Arcane Intellect buff (Intellect +3, 1h duration)
  precombat->add_action( "arcane_intellect" );

  // Core rotation: frostbolt as the only main cast
  default_->add_action( "frostbolt" );

  // Evocation — channel mana recovery when mana is low (0-100 scale)
  default_->add_action( "evocation,if=mana.pct<30" );
}
}  // namespace mage_apl
