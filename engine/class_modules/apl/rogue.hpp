#pragma once

#include "player/player.hpp"

#include <string>
#include <string_view>

namespace rogue_apl
{
std::string potion( const player_t* );
std::string flask( const player_t* );
std::string food( const player_t* );
std::string rune( const player_t* );
std::string temporary_enchant( const player_t* );
void rogue( player_t*, std::string_view spec, bool adrenaline_rush, bool ghostly_strike, bool cold_blood,
            bool blade_flurry, bool start_in_stealth, bool death_mark );
}  // namespace rogue_apl
