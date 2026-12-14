#include "class_modules/apl/hunter.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

namespace hunter_apl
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

//hunter_apl_start
void hunter( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  precombat->add_action( "aspect_of_the_hawk" );

  // Ordine della rotazione "turret" di WoWSims (ui/specs/hunter/dps/apls/turret.apl.siml): Serpent Sting,
  // Arcane Shot, Aimed Shot, Sniper Shot per ultimo. Multi-Shot solo con piu' bersagli.
  default_->add_action( "auto_shot" );
  default_->add_action( "aspect_of_the_hawk,if=!buff.aspect_of_the_hawk.up" );
  default_->add_action( "hunters_mark,if=!buff.hunters_mark.up" );
  default_->add_action( "rapid_fire,if=time>=5" );
  default_->add_action( "bestial_wrath,if=time>=5" );
  default_->add_action( "serpent_sting,if=!ticking" );
  default_->add_action( "arcane_shot" );
  default_->add_action( "multi_shot,if=spell_targets>=2" );
  default_->add_action( "aimed_shot" );
  default_->add_action( "sniper_shot" );
}

// Survival melee weave (WoWSims default APL, "Melee weave" without Aimed Shot): Raptor Strike, Mongoose Bite, Wing Clip,
// then the ranged rotation. Movement between melee and range is not modelled.
void hunter_weave( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  precombat->add_action( "aspect_of_the_hawk" );

  default_->add_action( "auto_attack" );
  default_->add_action( "auto_shot" );
  default_->add_action( "aspect_of_the_hawk,if=!buff.aspect_of_the_hawk.up" );
  default_->add_action( "hunters_mark,if=!buff.hunters_mark.up" );
  default_->add_action( "rapid_fire,if=time>=5" );
  default_->add_action( "bestial_wrath,if=time>=5" );
  default_->add_action( "raptor_strike" );
  default_->add_action( "mongoose_bite" );
  default_->add_action( "wing_clip" );
  default_->add_action( "serpent_sting,if=!ticking" );
  default_->add_action( "arcane_shot" );
  default_->add_action( "multi_shot,if=spell_targets>=2" );
}
//hunter_apl_end
}  // namespace hunter_apl
