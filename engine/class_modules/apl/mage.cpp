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
// Fire rotation: fireball → scorch (solo debuff), pyroblast (Hot Streak), combustion
// ---------------------------------------------------------------------------
void fire_rotation( action_priority_list_t* default_, mage_t* m )
{
  if ( !m )
    return;

  // Evocation — mana recovery quando troppo basso per Fireball
  default_->add_action( "evocation,if=mana.pct<10" );

  // Combustion — cooldown 180s, usa quando disponibile e Pyroblast pronto o Hot Streak
  if ( m->buff.talent_combustion.ok() )
    default_->add_action( "combustion,if=cooldown.combustion.up" );

  // Pyroblast — quando Hot Streak attivo (istantaneo)
  default_->add_action( "pyroblast,if=buff.hot_streak.up" );

  // Fireball — main cast quando Heating Up e Hot Streak non attivi
  default_->add_action( "fireball,if=!buff.heating_up.up&&!buff.hot_streak.up" );

  // Scorch — filler quando mana basso e Heating Up / Hot Streak non attivi
  default_->add_action( "scorch,if=!buff.heating_up.up&&!buff.hot_streak.up&&mana.pct<30" );

  // Fire Blast — usa Heating Up extra stack quando Heating Up attivo
  if ( m->buff.talent_heating_up.ok() )
    default_->add_action( "fire_blast,if=buff.heating_up.up" );

  // Scorch — filler solo quando Heating Up e Hot Streak non attivi e mana basso
  default_->add_action( "scorch,if=!buff.heating_up.up&&!buff.hot_streak.up&&mana.pct<30" );

  // Flamestrike / Blast Wave — AoE disabilitati in single-target: t.target_count non disponibile in SimC 1.60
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
  // target.frozen non esiste in SimC 1.60: si usa fingers_of_frost come proxy
  if ( m->buff.talent_ice_lance.ok() )
    default_->add_action( "ice_lance,if=buff.fingers_of_frost.up" );

  // Frostbolt — main cast
  default_->add_action( "frostbolt" );

  // Cone of Cold / Blizzard — AoE disabilitati in single-target: t.target_count non disponibile in SimC 1.60

  // Frost Nova — CC quando il bersaglio è vivo e lontano
  default_->add_action( "frost_nova" );
}

// ---------------------------------------------------------------------------
// Arcane rotation: arcane_wrath (con AP/POM), arcane_missiles, arcane_blast
// ---------------------------------------------------------------------------
void arcane_rotation( action_priority_list_t* default_, mage_t* m )
{
  if ( !m )
    return;

  // Evocation — mana recovery quando <= 10%
  default_->add_action( "evocation,if=mana.pct<=10" );

  // Arcane Power — +30% damage: usa quando buff attivo
  if ( m->buff.talent_arcane_power.ok() )
    default_->add_action( "arcane_power,if=cooldown.arcane_power.up" );

  // Arcane Wrath — quando Arcane Power buff attivo (instant con Presence of Mind)
  if ( m->buff.talent_arcane_power.ok() )
    default_->add_action( "arcane_wrath,if=buff.arcane_power.up" );

  // Presence of Mind — annulla cast time: usa prima di Arcane Wrath
  if ( m->buff.talent_presence_of_mind.ok() )
    default_->add_action( "presence_of_mind,if=cooldown.presence_of_mind.up" );

  // Arcane Missiles — channel quando triggerato
  default_->add_action( "arcane_missiles" );

  // Arcane Blast — main cast (sempre disponibile per il Mago, anche senza punti trait)
  default_->add_action( "arcane_blast" );

  // Arcane Wrath — filler quando Arcane Power non attivo
  default_->add_action( "arcane_wrath" );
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

  // Precombat: Arcane Intellect buff (Intelletto +3, 1h durata).
  // Attenzione all'override per evitare double-application con
  // player_t::parse_raid_buffs() che gia' applica l'arcane_intellect raid buff.
  if ( p->sim->overrides.arcane_intellect != 0 )
    precombat->add_action( "arcane_intellect" );

  // Snapshot stats before rotation
  precombat->add_action( "snapshot_stats" );

  // Check via debug_cast<mage_t*> to avoid modifying player_t base class
  auto m = debug_cast<mage_t*>( p );

  // Routing: determina la rotazione in base allo spec attivo.
  //
  // Priorità di detection (ordine critico):
  //   1) spec=frost/fire/arcane dal profilo (maggior controllo dell'utente)
  //   2) rotation= esplicito (name detection in init_spells) → sovrascrive se presente
  //   3) Frost talents (ice_lance, fingers_of_frost) → frost
  //   4) Fire talents (combustion, heating_up) → fire
  //   5) Arcane talents (arcane_power, arcane_blast) → arcane
  //   6) Default: frost (il più comune per un Mago generico non specializzato)
  //
  // Quando class_talents=all attiva tutti i talenti (Fire + Frost),
  // la detection per nome del profilo (init_spells) è l'unico modo
  // corretto per distinguere Gelo da Fuoco.
  std::string spec = "frost";  // Default: frost (più comune, frostbolt filler)
  if ( m )
  {
    // 1) spec=frost/fire/arcane dal profilo → priorità massima
    if ( m->spec == "fire" || m->spec == "fuoco" )
      spec = "fire";
    else if ( m->spec == "frost" || m->spec == "gelo" )
      spec = "frost";
    else if ( m->spec == "arcane" )
      spec = "arcane";

    // 2) rotation= esplicito (name detection in init_spells) → sovrascrive spec
    else if ( m->rotation == "arcane" || m->rotation == "arcano" )
      spec = "arcane";
    else if ( m->rotation == "fire" || m->rotation == "fuoco" )
      spec = "fire";
    else if ( m->rotation == "frost" || m->rotation == "gelo" )
      spec = "frost";

    // 3) Solo se né spec né rotation sono impostati, usa talent detection
    else if ( m->buff.talent_ice_lance.ok() || m->buff.talent_fingers_of_frost.ok() )
      spec = "frost";
    else if ( m->buff.talent_combustion.ok() || m->buff.talent_heating_up.ok() )
      spec = "fire";
    else if ( m->buff.talent_arcane_power.ok() || m->buff.talent_arcane_blast.ok() )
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
