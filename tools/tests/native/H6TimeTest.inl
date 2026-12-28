// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/camera/TimeView.h"
static_assert( !jkx::EvasionShotSP( 5, true ) && !jkx::EvasionShotSP( 6, false ) && jkx::EvasionShotSP( 6, true ) );
static_assert( !jkx::ProbeMatrixJumpJK3SP( 5000, 0, 31, 0 ) );
static_assert( !jkx::ProbeMatrixJumpJK3SP( 5001, 0, 30, 0 ) );
static_assert( !jkx::ProbeMatrixJumpJK3SP( 5001, 0, 31, 1 ) );
static_assert( jkx::ProbeMatrixJumpJK3SP( 5001, 0, 31, 0 ) );
static_assert( !jkx::ProbeMatrixJumpJK3SP( 31000, 26000, 31, 0 ) );
static_assert( jkx::ProbeMatrixJumpJK3SP( 31001, 26000, 31, 0 ) );
static_assert( !jkx::MatrixJumpClearJK3SP( 0.75f ) && jkx::MatrixJumpClearJK3SP( 0.76f ) );

static_assert( !jkx::SaberDeathViewSP( 0, true, true, false, true, true ) );
static_assert( !jkx::SaberDeathViewSP( 2, false, true, false, false, true ) );
static_assert( jkx::SaberDeathViewSP( 2, false, true, false, true, false ) );
static_assert( jkx::SaberDeathViewSP( 3, false, true, false, false, false ) );
static_assert( jkx::SaberDeathViewSP( 3, true, false, true, false, false ) );
static_assert( !jkx::SaberDeathViewSP( 3, false, false, true, false, false ) );
static_assert( !jkx::SaberDeathViewSP( 4, false, true, false, true, false ) );
static_assert( jkx::SaberDeathViewSP( 4, true, true, false, false, false ) );
static_assert( jkx::SaberDeathViewSP( 4, false, false, false, false, true ) );
static_assert( jkx::SaberDeathViewSP( 5, false, false, false, false, false ) );
static_assert( !jkx::DeathViewDoneSP( 1000, 1000, false, true, false, false ) );
static_assert( jkx::DeathViewDoneSP( 1001, 1000, false, false, false, false ) );
static_assert( !jkx::DeathViewDoneSP( 10000, 10000, true, false, false, false ) );
static_assert( jkx::DeathViewDoneSP( 1234, 10000, true, true, false, false ) );
static_assert( jkx::DeathViewDoneSP( 900, 1000, false, false, false, true ) );
static_assert( jkx::DeathViewDoneSP( 900, 1000, false, false, true, false ) );
static_assert( jkx::DeathScaleSP( 0, false ) == 0.01f && jkx::DeathScaleSP( 499, false ) == 0.5f );
static_assert( jkx::DeathScaleSP( 765, true ) == 0.25f );
static_assert( jkx::DeathViewDipSP( 165 ) == 0.5f && jkx::DeathViewDipSP( 660 ) == 1.0f );
static_assert( jkx::DeathViewDipSP( 661 ) > 1.0f && jkx::DeathViewDipSP( 1000 ) == 0.0f );
static_assert( jkx::SpeedCameraBlendSP( 100 ) == 0.75f && jkx::SpeedCameraBlendSP( 50 ) == 0.875f );
static_assert( jkx::SpeedCameraBlendSP( 0 ) == 1.0f );
