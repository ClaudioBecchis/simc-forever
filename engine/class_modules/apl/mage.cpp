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

// ---------------------------------------------------------------------------
// Fire rotation: scorch → fireball, fire_blast → pyroblast, combustion
// ---------------------------------------------------------------------------
void fire_rotation( action_priority_list_t* default_, mage_t* m )
{
  if ( !m )
    return;

  // Combustion — cooldown 180s, usa quando disponibile e Hot Streak ready
  if ( m->buff.talent_combustion.ok() )
    default_->add_action( "combustion,if=cooldown.combustion.up" );

  // Fireball — main cast quando Heating Up non attivo (non Hot Streak)
  default_->add_action( "fireball,if=!buff.heating_up.up" );

  // Fire Blast — usa Heating Up extra stack quando Heating Up è a 1 stack
  if ( m->buff.talent_heating_up.ok() )
    default_->add_action( "fire_blast,if=buff.heating_up.up&buff.heating_up.stacks==1" );

  // Scorch — filler quando Hot Streak non attivo (Pyroblast istantaneo lo è)
  default_->add_action( "scorch,if=!buff.hot_streak.up" );

  // Pyroblast — quando Hot Streak attivo (istantaneo)
  default_->add_action( "pyroblast,if=buff.hot_streak.up" );

  // Arcane Blast — quando Arcane Blast talento attivo (combo counter)
  // (Il controllo talento è fatto in create_action per scorc_t)
  default_->add_action( "arcane_blast,if=buff.arcane_blast_stacks.up" );

  // Flamestrike — AoE quando >= 3 target
  default_->add_action( "flamestrike,if=t.target_count>=3" );

  // Blast Wave — AoE quando >= 3 target (con cooldown)
  default_->add_action( "blast_wave,if=t.target_count>=3&cd.blast_wave.remains>0" );
}

// ---------------------------------------------------------------------------
// Frost rotation: frostbolt → cone_of_cold, ice_lance, cold_snap, ice_barrier
// ---------------------------------------------------------------------------
void frost_rotation( action_priority_list_t* default_, mage_t* m )
{
  if ( !m )
    return;

  // Cold Snap — resetta cooldown frost quando disponibile (usare strategicamente)
  if ( m->buff.talent_cold_snaps.ok() )
    default_->add_action( "cold_snap,if=cooldown.cold_snap.up" );

  // Ice Barrier — scudo assorbente quando disponibile
  if ( m->buff.talent_ice_barrier.ok() )
    default_->add_action( "ice_barrier,if=cooldown.ice_barrier.up" );

  // Ice Lance — quando il bersaglio è Frozen (FoF o Winter's Chill)
  if ( m->buff.talent_ice_lance.ok() )
    default_->add_action( "ice_lance,if=target.frozen" );

  // Frostbolt — main cast
  default_->add_action( "frostbolt" );

  // Cone of Cold — AoE quando >= 3 target
  default_->add_action( "cone_of_cold,if=t.target_count>=3" );

  // Blizzard — AoE quando >= 3 target (channel)
  default_->add_action( "blizzard,if=t.target_count>=3" );

  // Frost Nova — CC quando il bersaglio è vivo e lontano
  default_->add_action( "frost_nova" );
}

// ---------------------------------------------------------------------------
// Arcane rotation: arcane_blast → arcane_missiles, arcane_wrath, arcane_barrage
// ---------------------------------------------------------------------------
void arcane_rotation( action_priority_list_t* default_, mage_t* m )
{
  if ( !m )
    return;

  // Presence of Mind — annulla cast time
  if ( m->buff.talent_presence_of_mind.ok() )
    default_->add_action( "presence_of_mind,if=cooldown.presence_of_mind.up" );

  // Arcane Power — +30% damage
  if ( m->buff.talent_arcane_power.ok() )
    default_->add_action( "arcane_power,if=cooldown.arcane_power.up" );

  // Arcane Blast — main cast con combo counter
  if ( m->buff.talent_arcane_blast.ok() )
    default_->add_action( "arcane_blast" );

  // Arcane Missiles — channel quando triggerato
  default_->add_action( "arcane_missiles" );

  // Arcane Wrath — filler
  default_->add_action( "arcane_wrath" );

  // Evocation — mana recovery
  default_->add_action( "evocation,if=mana.pct<30" );
}

// ---------------------------------------------------------------------------
// Shared cooldowns: potion, flask, food, rune, temporary_enchant
// ---------------------------------------------------------------------------
void shared_cooldowns( action_priority_list_t* default_ )
{
  // Potion — usa quando mana < 50%
  default_->add_action( "potion,if=mana.pct<50" );
}

// ---------------------------------------------------------------------------
// Main entry point — routes to spec-specific rotation
// ---------------------------------------------------------------------------
void mage( player_t* p )
{
  action_priority_list_t* precombat = p->get_action_priority_list( "precombat" );
  action_priority_list_t* default_  = p->get_action_priority_list( "default" );

  // Precombat: Arcane Intellect buff (Intellect +3, 1h duration).
  // Attenzione all'override per evitare double-application con
  // player_t::parse_raid_buffs() che gia' applica l'arcane_intellect raid buff.
  if ( p->sim->overrides.arcane_intellect != 0 )
    precombat->add_action( "arcane_intellect" );

  // Snapshot stats before rotation
  precombat->add_action( "snapshot_stats" );

  // Check via debug_cast<mage_t*> to avoid modifying player_t base class
  auto m = debug_cast<mage_t*>( p );

  // Routing: determina la rotazione in base allo spec attivo
  // Lo spec è determinato dai talenti presi
  std::string spec = "arcane";
  if ( m )
  {
    // Se il player ha il talento Combustion (Fire), usa la rotazione Fire
    if ( m->buff.talent_combustion.ok() )
      spec = "fire";
    else if ( m->buff.talent_ice_lance.ok() || m->buff.talent_fingers_of_frost.ok() )
      spec = "frost";
    else
      spec = "arcane";
  }

  // Spec-specific rotation
  if ( spec == "fire" )
  {
    fire_rotation( default_, m );
  }
  else if ( spec == "frost" )
  {
    frost_rotation( default_, m );
  }
  else
  {
    arcane_rotation( default_, m );
  }

  // Shared cooldowns (potion, etc.)
  shared_cooldowns( default_ );
}
}  // namespace mage_apl
