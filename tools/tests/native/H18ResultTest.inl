// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/hud/Result.h"

static_assert( !jkx::ShowResultSP( 1000, 1000, true, false, false, false ) );
static_assert( jkx::ShowResultSP( 1001, 1000, true, false, false, false ) );
static_assert( jkx::ShowResultSP( 500, 1000, false, true, false, false ) );
static_assert( !jkx::ShowResultSP( 500, 1000, false, true, true, false ) );
static_assert( !jkx::ShowResultSP( 500, 1000, false, true, false, true ) );
static_assert( jkx::MissionAccuracyJK2( 0, 5 ) == 0.f );
static_assert( jkx::MissionAccuracyJK2( 2, 3 ) == 150.f );
constexpr int jk2SummaryTie[] = { 0, 2, 7, 7, 6 };
static_assert( jkx::FavoriteWeaponJK2( jk2SummaryTie, 5 ) == 2 );
