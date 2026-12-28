// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/PowerDuel.h"

static_assert( jkx::PowerDuelEntryJK3MP( jkx::duelTeam_t::LONE, false, 0 ) );
static_assert( jkx::PowerDuelEntryJK3MP( jkx::duelTeam_t::DOUBLE, false, 0 ) );
static_assert( !jkx::PowerDuelEntryJK3MP( jkx::duelTeam_t::FREE, false, 0 ) );
static_assert( !jkx::PowerDuelEntryJK3MP( jkx::duelTeam_t::UNASSIGNED, false, 0 ) );
static_assert( !jkx::PowerDuelEntryJK3MP( jkx::duelTeam_t::LONE, true, 0 ) );
static_assert( !jkx::PowerDuelEntryJK3MP( jkx::duelTeam_t::DOUBLE, false, 2 ) );

static_assert( jkx::PowerDuelDecided( 0, true ) );
static_assert( !jkx::PowerDuelDecided( 1, true ) );
static_assert( jkx::PowerDuelDecided( 2, false ) );
static_assert( !jkx::PowerDuelDecided( -1, false ) );
static_assert( jkx::PowerDuelActive( true, false, 1, false ) );
static_assert( !jkx::PowerDuelActive( false, false, 100, false ) );
static_assert( !jkx::PowerDuelActive( true, true, 100, false ) );
static_assert( !jkx::PowerDuelActive( true, false, 0, false ) );
static_assert( !jkx::PowerDuelActive( true, false, 100, true ) );
