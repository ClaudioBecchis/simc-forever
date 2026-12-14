#pragma once

#include "player/player.hpp"

// Forward declaration for APL talent checks
struct mage_t final : public player_t
{
  mage_t( sim_t* sim, util::string_view name, race_e r = RACE_NONE ) :
    player_t( sim, MAGE, name, r ) {}

  resource_e primary_resource() const override { return RESOURCE_MANA; }

  action_t* create_action( util::string_view name, util::string_view options_str ) override;
  void init_action_list() override;
  void init_base_stats() override;
  void init_spells() override;
  void create_buffs() override;
  void init_special_effects() override;

  struct
  {
    spell_ranks_t arcane_brilliance;
    spell_ranks_t arcane_intellect;
    spell_ranks_t evocation;
    spell_ranks_t fireball;
    spell_ranks_t frostbolt;
    spell_ranks_t scorch;
    spell_ranks_t fire_blast;
    spell_ranks_t frost_nova;
    spell_ranks_t cone_of_cold;
    spell_ranks_t blast_wave;
    spell_ranks_t arcane_explosion;
    spell_ranks_t flamestrike;
    spell_ranks_t blizzard;
    spell_ranks_t arcane_missiles;
    spell_ranks_t frostfire_bolt;
    spell_ranks_t arcane_blast;
    spell_ranks_t arcane_wrath;
    spell_ranks_t pyroblast;
    spell_ranks_t ice_lance;
    spell_ranks_t ignite;
  } rank;

  struct
  {
    player_talent_t talent_arcane_concentration;
    player_talent_t talent_arcane_power;
    player_talent_t talent_presence_of_mind;
    player_talent_t talent_arcane_blast;
    player_talent_t talent_combustion;
    player_talent_t talent_heating_up;
    player_talent_t talent_ice_lance;
    player_talent_t talent_pyroblast;
    player_talent_t talent_master_of_elements;
    player_talent_t talent_cold_snaps;
    player_talent_t talent_ice_shards;
    player_talent_t talent_critical_mass;
    player_talent_t talent_fingers_of_frost;
    player_talent_t talent_winters_chill;
    player_talent_t talent_ice_barrier;
    player_talent_t talent_shatter;
    player_talent_t talent_improved_scorch;
    player_talent_t talent_ice_shock;
    buff_t* clearcasting = nullptr;
    buff_t* presence_of_mind = nullptr;
    buff_t* arcane_power = nullptr;
    buff_t* heating_up = nullptr;
    buff_t* hot_streak = nullptr;
    buff_t* fingers_of_frost = nullptr;
    buff_t* arcane_blast_stacks = nullptr;  // Stacking buff da spell 400573 (Intellect+spell dmg)
    buff_t* combustion = nullptr;
    buff_t* shatter_crit = nullptr;   // Shatter crit bonus buff
    buff_t* ice_barrier = nullptr;    // Ice Barrier absorb buff
    buff_t* winter_chill_debuff = nullptr; // Winter's Chill debuff on target
    player_talent_t talent_ignite;    // Ignite talent (11119) — grants the DoT mechanic
    action_t* ignite_spell_action = nullptr;  // residual Ignite DoT (spell 412538), created in init_spells()
    int32_t consecutive_fire_crits = 0;  // Hot Streak: consecutive fire crits (reset by non-crit)
    int32_t heating_up_stacks = 0;       // Heating Up (400624): Pyroblast cast-time stacks, max 3
    bool combustion_active = false;      // Combustion (11129) active until n fire crits
    int32_t combustion_stacks = 0;       // +10% fire crit per fire hit, max 10 (spell 28682)
    int32_t combustion_crits_left = 0;   // non-periodic fire crits remaining before Combustion ends
    int32_t fingers_of_frost_charges = 0;
    timespan_t last_fingers_of_frost_refresh = timespan_t::min();
  } buff;

  // Shatter: +crit vs Frozen targets (computed from talent rank)
  double shatter_crit_value() const;

  // Frozen status: true solo quando Fingers of Frost è up (match WoWSims isFrozen)
  bool is_frozen() const;

  // Improved Scorch: Fire Vulnerability debuff stack count per target
  // Index: 0 = no debuff array (not taken), otherwise target-specific
  // For single-target sims, use improved_scorch_stacks()[0]
  int32_t& improved_scorch_stacks();

  // Frostbite: chance to Freeze targets on Chill effects (15%/rank)
  double frostbite_freeze_chance() const;

  // Explicit rotation spec override (bypasses talent detection).
  // Set via "rotation=" option. Valid values: fire, frost, arcane.
  std::string rotation = "";

  // Spec from profile "spec=" option (frost/fire/arcane).
  // Used to determine rotation when class_talents=all loads all traits.
  std::string spec = "";

  void proc_clearcasting();
  void proc_heating_up( const action_state_t* s );
  void proc_master_of_elements( double mana_base );
  void proc_frostbite( player_t* target );
  void proc_improved_scorch( player_t* target );
  void trigger_fingers_of_frost();
  void apply_ignite( player_t* target, double crit_amount );
  void fire_damage_impact( action_t* a, action_state_t* s );
  double combustion_crit_bonus() const;
  double heating_up_cast_multiplier() const;

  void apply_frostbite_debuff( player_t* target );
};
