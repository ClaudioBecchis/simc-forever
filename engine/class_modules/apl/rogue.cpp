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
void rogue( player_t* p, std::string_view spec, bool adrenaline_rush, bool ghostly_strike, bool cold_blood,
            bool blade_flurry, bool start_in_stealth, bool death_mark )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  // Start In Stealth (WoWSims prepull castSpell 1787): the Stealth aura is up before the first ability
  if ( start_in_stealth )
    precombat->add_action( "stealth" );

  default_->add_action( "auto_attack" );

  if ( spec == "assassination" )
  {
    // Mutilate build: Mutilate builds; Cold Blood and Eviscerate come at 4 points (WoWSims: 5 points, or 4 with the
    // Mutilate talent). Measured on the Assassination profile, 120 s, 1000 iterations: 761 DPS with the 5-point rule,
    // 794 with the 4-point rule. Rupture stays at 5 points: with the finisher at 4 it never casts (0 casts in the log).
    // Rupture comes before Slice and Dice: otherwise Slice and Dice takes every 5-point combo and Rupture never casts.
    default_->add_action( "rupture,if=combo_points>=5&!ticking" );
    default_->add_action( "slice_and_dice,if=combo_points>=5&buff.slice_and_dice.remains<6" );
    if ( cold_blood )
      default_->add_action( "cold_blood,if=combo_points>=4" );
    default_->add_action( "eviscerate,if=combo_points>=4" );
    // Builder blocked at 4 points: the finisher is waited for (energy pooling)
    default_->add_action( "mutilate,if=combo_points<4" );
  }
  else if ( spec == "subtlety" )
  {
    // Hemorrhage build: Hemorrhage as the builder, Rupture and Slice and Dice as finishers.
    // The builder is blocked while the finisher is wanted, so energy is pooled for Eviscerate
    // (spell data: Hemorrhage 16511 costs 35 energy, Eviscerate 35 as well).
    // Garrote while the Ghostly Strike aura is up (or Stealth): WoWSims castSpell 11290 with the Ghostly Strike condition
    if ( ghostly_strike )
      default_->add_action( "garrote,if=combo_points<5&!ticking&buff.ghostly_strike.up" );
    // Death Mark at 4 points, before Rupture, as in WoWSims (castSpell 1325758 at 4+ points)
    if ( death_mark )
      default_->add_action( "death_mark,if=combo_points>=4" );
    default_->add_action( "rupture,if=combo_points>=5&!ticking" );
    default_->add_action( "slice_and_dice,if=combo_points>=5&buff.slice_and_dice.remains<6" );
    default_->add_action( "eviscerate,if=combo_points>=2&buff.slice_and_dice.up" );
    // Ghostly Strike as in WoWSims (castSpell 14278): refreshes the aura when Garrote is about to expire
    // (WoWSims also requires Dirty Deeds or the target not in front; the profile takes Dirty Deeds).
    // The 21 s / 2 s branch is kept as in WoWSims.
    if ( ghostly_strike )
      default_->add_action(
          "ghostly_strike,if=combo_points<5&(dot.garrote.remains<=4|(dot.garrote.remains>=21&debuff.hemorrhage.remains>=2))" );
    default_->add_action( "hemorrhage,if=combo_points<2|!buff.slice_and_dice.up" );
    default_->add_action( "sinister_strike,if=combo_points<2|!buff.slice_and_dice.up" );
  }
  else
  {
    // Combat build: Sinister Strike as the builder, Adrenaline Rush when talented
    if ( adrenaline_rush )
      default_->add_action( "adrenaline_rush" );
    // Blade Flurry: attack speed only in a single-target sim, used on cooldown
    if ( blade_flurry )
      default_->add_action( "blade_flurry" );

    default_->add_action( "slice_and_dice,if=combo_points>=5&buff.slice_and_dice.remains<6" );
    default_->add_action( "eviscerate,if=combo_points>=2&buff.slice_and_dice.up" );
    // Same energy pooling as above
    default_->add_action( "sinister_strike,if=combo_points<2|!buff.slice_and_dice.up" );
  }
}
//rogue_apl_end
}  // namespace rogue_apl
