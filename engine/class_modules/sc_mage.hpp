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
    buff_t* clearcasting = nullptr;
    buff_t* presence_of_mind = nullptr;
    buff_t* arcane_power = nullptr;
    buff_t* heating_up = nullptr;
    buff_t* hot_streak = nullptr;
    buff_t* fingers_of_frost = nullptr;
    buff_t* combustion = nullptr;
    int32_t consecutive_fire_crits = 0;  // Heating Up counter
    int32_t combustion_crit_count = 0;   // crits during Combustion buff
    timespan_t last_fingers_of_frost_refresh = timespan_t::min();
  } buff;

  void proc_clearcasting();
};
