#include "class_modules/apl/paladin.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

namespace paladin_apl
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

// paladin_apl_start
void paladin( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  precombat->add_action( "retribution_aura" );

  // Retribution (Unsealed Wrath): Seal of Command is the main seal and Judgement is cast under it.
  // Routed by talent, like the other spec-specific rotations.
  const bool unsealed_wrath = p->find_talent_spell( talent_tree::CLASS, "Unsealed Wrath" )->ok();

  if ( unsealed_wrath )
  {
    default_->add_action( "auto_attack" );
    default_->add_action( "seal_of_command,if=!buff.seal_of_command.up" );
    default_->add_action( "judgement,if=buff.seal_of_command.up" );
    default_->add_action( "hammer_of_wrath,if=target.health.pct<=20" );
    default_->add_action( "holy_strike" );
    default_->add_action( "consecration" );
    default_->add_action( "holy_wrath" );
    default_->add_action( "exorcism" );
    default_->add_action( "holy_light,if=target.health.deficit>=crit_heal" );
    default_->add_action( "flash_of_light,if=target.health.deficit>=crit_heal" );
    return;
  }

  // Retribution with Holy Shock (WoWSims holy_shock build, no Unsealed Wrath): Seal of Command
  // under Judgement, Holy Shock on cooldown, Hammer of Wrath in the execute phase.
  if ( p->find_talent_spell( talent_tree::CLASS, "Holy Shock" )->ok() &&
       p->find_talent_spell( talent_tree::CLASS, "Seal of Command" )->ok() )
  {
    default_->add_action( "auto_attack" );
    default_->add_action( "seal_of_command,if=!buff.seal_of_command.up" );
    default_->add_action( "judgement,if=buff.seal_of_command.up" );
    default_->add_action( "consecration" );
    default_->add_action( "holy_strike" );
    default_->add_action( "holy_shock" );
    default_->add_action( "hammer_of_wrath,if=target.health.pct<=20" );
    default_->add_action( "exorcism" );
    default_->add_action( "holy_light,if=target.health.deficit>=crit_heal" );
    default_->add_action( "flash_of_light,if=target.health.deficit>=crit_heal" );
    return;
  }

  // Holy (Holy Shock talent, no Seal of Command): no seal is cast, so there is no Judgement. Holy Shock on cooldown,
  // then the spells castable on the target. WoWSims has no Holy APL file to follow; this is built from the actions
  // of this module only.
  if ( p->find_talent_spell( talent_tree::CLASS, "Holy Shock" )->ok() )
  {
    default_->add_action( "auto_attack" );
    default_->add_action( "holy_shock" );
    default_->add_action( "consecration" );
    default_->add_action( "holy_strike" );
    default_->add_action( "hammer_of_wrath,if=target.health.pct<=20" );
    default_->add_action( "exorcism" );
    default_->add_action( "holy_wrath" );
    default_->add_action( "holy_light,if=target.health.deficit>=crit_heal" );
    default_->add_action( "flash_of_light,if=target.health.deficit>=crit_heal" );
    return;
  }

  // Protection (Holy Shield talent): order of the WoWSims protection default APL. Seal of Fury
  // stands in for the Seal of the Crusader of that APL, which the module does not implement.
  if ( p->find_talent_spell( talent_tree::CLASS, "Holy Shield" )->ok() )
  {
    default_->add_action( "auto_attack" );
    default_->add_action( "seal_of_fury,if=!buff.seal_of_fury.up" );
    default_->add_action( "judgement" );
    default_->add_action( "swift_judgement" );
    default_->add_action( "consecration" );
    default_->add_action( "holy_shield" );
    default_->add_action( "holy_strike" );
    default_->add_action( "exorcism" );
    return;
  }

  default_->add_action( "auto_attack" );
  default_->add_action( "holy_shield" );
  default_->add_action( "consecration" );
  default_->add_action( "seal_of_fury,if=!buff.seal_of_fury.up" );
  default_->add_action( "swift_judgement" );
  default_->add_action( "judgement" );
  default_->add_action( "holy_strike" );
  // default_->add_action( "hammer_of_justice" );
  default_->add_action( "holy_wrath" );
  default_->add_action( "exorcism" );

  default_->add_action( "holy_light,if=target.health.deficit>=crit_heal" );
  default_->add_action( "flash_of_light,if=target.health.deficit>=crit_heal" );
}
// paladin_apl_end
}  // namespace paladin_apl
