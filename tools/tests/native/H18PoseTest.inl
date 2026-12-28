// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/ItemPose.h"

static_assert( jkx::HolocronYawSP( 512 ) == 90 && jkx::HolocronYawSP( 2048 ) == 0 );
static_assert( jkx::HolocronPhaseSP( 0, 0 ) == 5 && jkx::HolocronPhaseSP( 0, 1 ) > 5 );
static_assert( jkx::HolocronHeightSP( -1 ) == 9 && jkx::HolocronHeightSP( 1 ) == 15 );
static_assert( jkx::LockerPitchSP( 16, false, false ) == -75 && jkx::LockerPitchSP( 0, false, false ) == 0 );
static_assert( jkx::LockerPitchSP( 16, true, false ) == 0 && jkx::LockerPitchSP( 16, false, true ) == 0 );
static_assert( jkx::SaberPickupGlowSP( false, 64, true, false ) && !jkx::SaberPickupGlowSP( true, 64, true, false ) );
static_assert( jkx::SaberPickupGlowSP( true, 0, true, false ) && !jkx::SaberPickupGlowSP( false, 0, true, true ) );
static_assert( !jkx::SaberPickupGlowSP( false, 0, false, false ) );
static_assert( jkx::SaberPickupRadiusSP( jkx::SaberPickupPulseSP( 0 ) ) == 250 );
