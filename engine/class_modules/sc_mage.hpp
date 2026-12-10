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
    buff_t* clearcasting = nullptr;
    buff_t* presence_of_mind = nullptr;
    buff_t* arcane_power = nullptr;
  } buff;

  cooldown_t* cooldown_presence_of_mind = nullptr;
  cooldown_t* cooldown_arcane_power = nullptr;

  void proc_clearcasting();
};
