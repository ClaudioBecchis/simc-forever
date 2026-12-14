#include "class_modules/apl/rogue.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

namespace rogue_apl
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
//rogue_apl_start
void rogue( player_t* p, std::string_view spec, bool adrenaline_rush, bool ghostly_strike )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  default_->add_action( "auto_attack" );

  if ( spec == "assassination" )
  {
    // Mutilate build: finishers at 5 points, Mutilate as the builder.
    // Rupture comes before Slice and Dice: otherwise Slice and Dice takes every 5-point combo and Rupture never casts.
    default_->add_action( "rupture,if=combo_points>=5&!ticking" );
    default_->add_action( "slice_and_dice,if=combo_points>=5&buff.slice_and_dice.remains<6" );
    default_->add_action( "eviscerate,if=combo_points>=5" );
    // Builder blocked at 5 points: the finisher is waited for (energy pooling)
    default_->add_action( "mutilate,if=combo_points<5" );
  }
  else if ( spec == "subtlety" )
  {
    // Hemorrhage build: Hemorrhage as the builder, Rupture and Slice and Dice as finishers.
    // The builder is blocked while the finisher is wanted, so energy is pooled for Eviscerate
    // (Hemorrhage costs 30 energy, Eviscerate 35: without the block the builder always fires first).
    default_->add_action( "rupture,if=combo_points>=5&!ticking" );
    default_->add_action( "slice_and_dice,if=combo_points>=5&buff.slice_and_dice.remains<6" );
    default_->add_action( "eviscerate,if=combo_points>=2&buff.slice_and_dice.up" );
    // Ghostly Strike before Hemorrhage, as in the WoWSims rotation (only when the talent is taken)
    if ( ghostly_strike )
      default_->add_action( "ghostly_strike,if=combo_points<2|!buff.slice_and_dice.up" );
    default_->add_action( "hemorrhage,if=combo_points<2|!buff.slice_and_dice.up" );
    default_->add_action( "sinister_strike,if=combo_points<2|!buff.slice_and_dice.up" );
  }
  else
  {
    // Combat build: Sinister Strike as the builder, Adrenaline Rush when talented
    if ( adrenaline_rush )
      default_->add_action( "adrenaline_rush" );

    default_->add_action( "slice_and_dice,if=combo_points>=5&buff.slice_and_dice.remains<6" );
    default_->add_action( "eviscerate,if=combo_points>=2&buff.slice_and_dice.up" );
    // Same energy pooling as above
    default_->add_action( "sinister_strike,if=combo_points<2|!buff.slice_and_dice.up" );
  }
}
//rogue_apl_end
}  // namespace rogue_apl
