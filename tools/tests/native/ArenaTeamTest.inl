// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ArenaTeam.h"

static_assert( jkx::PickBlueMP( 2, 1, 0, 99 ) );
static_assert( !jkx::PickBlueMP( 1, 2, 99, 0 ) );
static_assert( !jkx::PickBlueMP( 1, 1, -3, -1 ) );
static_assert( jkx::PickBlueMP( 1, 1, 12, 8 ) );
static_assert( jkx::PickBlueMP( 0, 0, 0, 0 ) );
static_assert( !jkx::TeamPermittedMP( jkx::gameVariant_t::JK2MP, 4999, 5000, false, false, false ) );
static_assert( jkx::TeamPermittedMP( jkx::gameVariant_t::JK2MP, 5000, 5000, true, true, false ) );
static_assert( jkx::TeamPermittedMP( jkx::gameVariant_t::JK3MP, 1000, 5000, true, false, false ) );
static_assert( !jkx::TeamPermittedMP( jkx::gameVariant_t::JK3MP, 5000, 0, true, true, false ) );
static_assert( !jkx::TeamPermittedMP( jkx::gameVariant_t::JK3MP, 5000, 0, true, false, true ) );
static_assert( !jkx::TeamTooLargeMP( jkx::gameVariant_t::JK2MP, true, false, 3, 2 ) );
static_assert( jkx::TeamTooLargeMP( jkx::gameVariant_t::JK2MP, true, true, 4, 2 ) );
static_assert( !jkx::TeamTooLargeMP( jkx::gameVariant_t::JK3MP, true, true, 4, 2 ) );
static_assert( jkx::TeamTooLargeMP( jkx::gameVariant_t::JK3MP, true, false, 4, 2 ) );
static_assert( !jkx::ValidTeamRequestMP( -1 ) && !jkx::ValidTeamRequestMP( int( jkx::teamRequestMP_t::COUNT ) ) );
static_assert( jkx::FollowRankMP( jkx::teamRequestMP_t::FOLLOW1 ) == 1 );
static_assert( jkx::FollowRankMP( jkx::teamRequestMP_t::FOLLOW2 ) == 2 );
static_assert( !jkx::FollowRankMP( jkx::teamRequestMP_t::SPECTATOR ) );
