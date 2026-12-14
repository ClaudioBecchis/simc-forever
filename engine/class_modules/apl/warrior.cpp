#include "class_modules/apl/warrior.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

namespace warrior_apl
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

//warrior_apl_start
// The spec is read from the talents: Mortal Strike = Arms, Bloodthirst = Fury,
// Shield Slam = Protection. Profiles with none of them keep the generic list.
// Each spec list works from the stance its precombat list sets (no stance
// dancing yet), so abilities that need another stance are skipped by ready().
void warrior( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  const bool arms = p->find_talent_spell( talent_tree::CLASS, "Mortal Strike" ).ok();
  const bool fury = !arms && p->find_talent_spell( talent_tree::CLASS, "Bloodthirst" ).ok();
  const bool prot = !arms && !fury && p->find_talent_spell( talent_tree::CLASS, "Shield Slam" ).ok();

  if ( arms )
  {
    precombat->add_action( "battle_stance" );
    precombat->add_action( "battle_shout" );

    default_->add_action( "auto_attack" );
    default_->add_action( "battle_shout,if=!buff.battle_shout.up" );
    default_->add_action( "bloodrage,if=rage<80" );
    default_->add_action( "victory_rush,if=buff.victorious.up" );
    default_->add_action( "mortal_strike" );
    default_->add_action( "overpower,if=buff.overpower.up" );
    default_->add_action( "execute,if=target.health.pct<=20" );
    default_->add_action( "rend,if=!ticking" );
    default_->add_action( "slam,if=rage>=30" );
    default_->add_action( "sunder_armor,if=debuff.sunder_armor.stack<5|debuff.sunder_armor.remains<5" );
    default_->add_action( "heroic_strike,if=rage>=30" );
  }
  else if ( fury )
  {
    precombat->add_action( "berserker_stance" );
    precombat->add_action( "battle_shout" );
    precombat->add_action( "bloodrage" );

    default_->add_action( "auto_attack" );
    default_->add_action( "battle_shout,if=!buff.battle_shout.up" );
    default_->add_action( "death_wish" );
    default_->add_action( "recklessness" );
    default_->add_action( "bloodrage,if=rage<80" );
    default_->add_action( "victory_rush,if=buff.victorious.up" );
    default_->add_action( "battle_stance,if=buff.overpower.up" );
    default_->add_action( "overpower,if=buff.overpower.up" );
    default_->add_action( "berserker_stance,if=buff.battle_stance.up" );
    default_->add_action( "bloodthirst" );
    default_->add_action( "whirlwind" );
    default_->add_action( "execute,if=target.health.pct<=20" );
    default_->add_action( "heroic_strike,if=rage>=30" );
  }
  else if ( prot )
  {
    precombat->add_action( "battle_stance" );
    precombat->add_action( "battle_shout" );

    default_->add_action( "auto_attack" );
    default_->add_action( "battle_shout,if=!buff.battle_shout.up" );
    default_->add_action( "victory_rush,if=buff.victorious.up" );
    default_->add_action( "defensive_stance,if=buff.revenge_available.up" );
    default_->add_action( "revenge,if=buff.revenge_available.up" );
    default_->add_action( "battle_stance,if=buff.defensive_stance.up" );
    default_->add_action( "shield_slam" );
    default_->add_action( "overpower,if=buff.overpower.up" );
    default_->add_action( "execute,if=target.health.pct<=20" );
    default_->add_action( "rend,if=!ticking" );
    default_->add_action( "thunder_clap,if=spell_targets>=2" );
    default_->add_action( "sunder_armor,if=debuff.sunder_armor.stack<5|debuff.sunder_armor.remains<5" );
    default_->add_action( "slam,if=rage>=30" );
    default_->add_action( "heroic_strike,if=rage>=30" );
  }
  else
  {
    precombat->add_action( "bloodrage" );
    precombat->add_action( "battle_shout" );
    precombat->add_action( "charge" );

    default_->add_action( "auto_attack" );

    default_->add_action( "battle_shout,if=!buff.battle_shout.up" );
    default_->add_action( "demoralizing_shout,if=!debuff.demoralizing_shout.up" );
    default_->add_action( "intimidating_shout" );
    default_->add_action( "bloodrage,if=rage<80" );
    default_->add_action( "victory_rush,if=buff.victorious.up" );
    default_->add_action( "execute,if=target.health.pct<=20" );
    default_->add_action( "rend,if=!ticking" );
    default_->add_action( "overpower,if=buff.overpower.up" );
    default_->add_action( "revenge,if=buff.revenge_available.up" );
    default_->add_action( "retaliation" );
    default_->add_action( "mocking_blow" );
    default_->add_action( "disarm" );
    default_->add_action( "shield_block" );
    default_->add_action( "sunder_armor,if=debuff.sunder_armor.stack<5|debuff.sunder_armor.remains<5" );
    default_->add_action( "shield_bash" );
    default_->add_action( "thunder_clap,if=spell_targets>=2" );
    default_->add_action( "cleave,if=spell_targets>=2" );
    default_->add_action( "slam,if=rage>=30" );
    default_->add_action( "heroic_strike,if=rage>=30" );
  }
}
//warrior_apl_end

}  // namespace warrior_apl
