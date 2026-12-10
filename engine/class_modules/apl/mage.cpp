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

  // Precombat: Arcane Intellect buff (Intelletto +3, 1h duration)
  precombat->add_action( "arcane_intellect" );

  // Core rotation: DoT + AoE + main cast
  // Flamestrike DoT refreshes before expiring
  default_->add_action( "flamestrike,if=!ticking|remains<3" );

  // Frost Nova — AoE around caster
  default_->add_action( "frost_nova" );

  // Cone of Cold — cone AoE
  default_->add_action( "cone_of_cold" );

  // Arcane Explosion — AoE around caster
  default_->add_action( "arcane_explosion,if=spell_targets>=2" );

  // Fire Blast — instant cooldown fire damage
  default_->add_action( "fire_blast" );

  // Evocation — channel mana recovery when low
  default_->add_action( "evocation,if=mana.pct<0.3" );

  // Main cast: frostbolt as primary single-target damage
  default_->add_action( "frostbolt" );
}
}  // namespace mage_apl
