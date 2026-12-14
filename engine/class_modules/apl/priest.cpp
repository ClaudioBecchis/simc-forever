#include "class_modules/apl/priest.hpp"

#include "player/action_priority_list.hpp"
#include "player/player.hpp"

namespace priest_apl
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

//priest_apl_start
void priest( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  // Spec from the talents: Devouring Contagion is Shadow only, Holy Specialization is Holy only, Twin Disciplines is Discipline
  const bool shadow = p->find_talent_spell( talent_tree::CLASS, "Devouring Contagion" ).ok();
  const bool holy   = !shadow && p->find_talent_spell( talent_tree::CLASS, "Holy Specialization" ).ok();

  if ( shadow )
  {
    precombat->add_action( "shadowform" );

    default_->add_action( "dark_sacrifice,if=mana.pct<50" );
    default_->add_action( "shadow_word_pain,if=!ticking" );
    default_->add_action( "devouring_plague,if=!ticking" );
    default_->add_action( "mind_blast" );
    default_->add_action( "shadow_word_death" );
    default_->add_action( "penance" );
    default_->add_action( "starshards" );
    default_->add_action( "inner_focus" );
    default_->add_action( "mind_flay" );
    default_->add_action( "smite" );
  }
  else if ( holy )
  {
    // Holy: Holy Fire (DoT) and Penance are the main damage, Smite fills the gaps
    default_->add_action( "holy_fire,if=!ticking" );
    default_->add_action( "penance" );
    default_->add_action( "smite" );
  }
  else
  {
    // Discipline: Penance is the main damage, Holy Fire and Smite fill the gaps
    default_->add_action( "penance" );
    default_->add_action( "shadow_word_pain,if=!ticking" );
    default_->add_action( "holy_fire,if=!ticking" );
    default_->add_action( "smite" );
  }
}
//priest_apl_end
}  // namespace priest_apl
