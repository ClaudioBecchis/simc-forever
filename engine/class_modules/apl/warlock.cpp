#include "class_modules/apl/warlock.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

namespace warlock_apl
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
//warlock_apl_start
// Spec detection from the class-tree talent points (WoWSims build trees):
//   Affliction  = Wrack (aff tree, 1 point)
//   Demonology  = Demonic Brand (demo tree, 3 points)
//   Destruction = everything else (Shadowburn / Conflagrate / Incinerate)
void warlock( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  precombat->add_action( "summon_imp" );

  const bool affliction  = p->find_talent_spell( talent_tree::CLASS, "Wrack" ).ok();
  const bool demonology  = !affliction && p->find_talent_spell( talent_tree::CLASS, "Demonic Brand" ).ok();
  const bool destruction = !affliction && !demonology;

  // Orc racial, first as in WoWSims (cooldowns are used at once). WoWSims builds all run Orc.
  if ( p->race == RACE_ORC )
    default_->add_action( "blood_fury" );

  // Common to every spec: the assigned curse is Curse of the Elements in WoWSims.
  default_->add_action( "curse_of_the_elements,if=!debuff.curse_of_the_elements.up" );

  if ( affliction )
  {
    // WoWSims Aff: Doom only on several targets, so none on this single-target APL.
    if ( p->find_talent_spell( talent_tree::CLASS, "Amplify Curse" ).ok() )
      default_->add_action( "amplify_curse,if=!dot.bane_of_agony.ticking" );
    default_->add_action( "bane_of_agony,if=!ticking|remains<2" );
    default_->add_action( "corruption,if=!ticking|remains<2" );
    if ( p->find_talent_spell( talent_tree::CLASS, "Siphon Life" ).ok() )
      default_->add_action( "siphon_life,if=!ticking|remains<2" );
    default_->add_action( "death_coil" );
    default_->add_action( "life_tap,if=mana.pct<30" );
    default_->add_action( "shadow_bolt" );
  }
  else if ( demonology )
  {
    // WoWSims Demo: Doom, DoTs, then Searing Pain as the filler (it brands the target for the pet).
    default_->add_action( "bane_of_doom,if=!ticking" );
    default_->add_action( "immolate,if=!ticking|remains<2" );
    default_->add_action( "corruption,if=!ticking|remains<2" );
    default_->add_action( "bane_of_agony,if=!ticking|remains<2" );
    default_->add_action( "life_tap,if=mana.pct<35" );
    default_->add_action( "searing_pain" );
  }
  else if ( destruction )
  {
    default_->add_action( "bane_of_doom,if=!ticking" );
    if ( p->find_talent_spell( talent_tree::CLASS, "Conflagrate" ).ok() )
      default_->add_action( "conflagrate,if=dot.immolate.ticking" );
    if ( p->find_talent_spell( talent_tree::CLASS, "Shadowburn" ).ok() )
      default_->add_action( "shadowburn" );
    default_->add_action( "death_coil" );
    default_->add_action( "immolate,if=!ticking|remains<2" );
    default_->add_action( "corruption,if=!ticking|remains<2" );
    default_->add_action( "bane_of_agony,if=!ticking|remains<2" );
    default_->add_action( "life_tap,if=mana.pct<35" );
    if ( p->find_talent_spell( talent_tree::CLASS, "Incinerate" ).ok() )
      default_->add_action( "incinerate" );
    else
      default_->add_action( "shadow_bolt" );
  }
}
//warlock_apl_end
}  // namespace warlock_apl
