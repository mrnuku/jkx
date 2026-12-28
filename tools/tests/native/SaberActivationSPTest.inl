// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3sp/weapon/SaberActivation.h"

static_assert( jkx::StaffCycleJK3SP( 0, 7, 7, false ) == 1 );
static_assert( jkx::StaffCycleJK3SP( 5, 7, 7, false ) == 3 );
static_assert( jkx::StaffCycleJK3SP( 7, 7, 3, false ) == 5 );
static_assert( jkx::StaffCycleJK3SP( 1, 7, 3, false ) == 7 );
static_assert( jkx::StaffCycleJK3SP( 1, 3, 3, true ) == 1 );
static_assert( jkx::StaffCycleJK3SP( 3, 3, 0, false ) == 3 );
static_assert( jkx::DualCycleJK3SP( 1, 7, 1, 7, 1, 3, false ).offhand == 4 );
static_assert( jkx::DualCycleJK3SP( 1, 4, 1, 7, 1, 3, false ).offhand == 7 );
static_assert( jkx::DualCycleJK3SP( 0, 0, 3, 1, 3, 1, false ).primary == 3 );
static_assert( jkx::DualCycleJK3SP( 0, 0, 3, 1, 3, 1, false ).offhand == 0 );
static_assert( jkx::DualCycleJK3SP( 0, 0, 3, 1, 3, 1, true ).primary == 0 );
static_assert( jkx::SaberLiquidBlocksSP( false, true ) && jkx::SaberLiquidBlocksSP( true, false ) );
static_assert( !jkx::SaberLiquidBlocksSP( true, true ) );
static_assert( jkx::ImmersedSabersJK3SP( 3, 1, false, true ).primary == 0 );
static_assert( jkx::ImmersedSabersJK3SP( 3, 1, false, true ).offhand == 1 );
static_assert( jkx::ImmersedSabersJK3SP( 3, 1, true, false ).primary == 3 );
static_assert( jkx::ImmersedSabersJK3SP( 3, 1, true, false ).offhand == 0 );
static_assert( jkx::CinematicSaberPoseJK3( true, true, false ) && jkx::CinematicSaberPoseJK3( true, false, true ) );
static_assert( !jkx::CinematicSaberPoseJK3( false, true, false ) && !jkx::CinematicSaberPoseJK3( true, false, false ) );
