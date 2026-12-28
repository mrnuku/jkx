// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/camera/TimeView.h"

static_assert( jkx::SpeedViewSP( 0, 10000, 2000 ).fov == 0.0f );
static_assert( jkx::SpeedViewSP( 1, 7500, 7500 ).range == 0.0f );
static_assert( jkx::SpeedViewSP( 1, 7500, 7000 ).range == 15.0f );
static_assert( jkx::SpeedViewSP( 2, 5000, 4000 ).range == 45.0f );
static_assert( jkx::SpeedViewSP( 3, 2500, 500 ).range == 60.0f );
static_assert( jkx::SpeedViewSP( 3, 2500, 250 ).fov == 20.0f );
static_assert( jkx::SpeedViewSP( 3, 2500, 0 ).fov == 0.0f );
static_assert( jkx::SpeedViewFractionSP( 500, 250 ) == 0.5f );
static_assert( jkx::ChaseIntervalSP( -1, 0.25f ) == -1 );
static_assert( jkx::ChaseIntervalSP( 16, 0.25f ) == 64 );
static_assert( jkx::ChaseIntervalSP( 16, 0.0f ) == 16 );
static_assert( jkx::RemoteEyeFovSP( 5 ) == 10 );
static_assert( jkx::RemoteEyeFovSP( 160 ) == 120 );
static_assert( jkx::RemoteEyeFovSP( 90 ) == 90 );
static_assert( jkx::SaberEyeBlendSP( -45.0f ) == 0.5f );
static_assert( jkx::SaberEyeBlendSP( 90.0f ) == 1.0f );
static_assert( jkx::HeldRangeJK3SP( jkx::captureView_t::Rancor, 2, 90 ) == 360 );
static_assert( jkx::HeldRangeJK3SP( jkx::captureView_t::Wampa, 1.5f, 90 ) == 180 );
static_assert( jkx::HeldRangeJK3SP( jkx::captureView_t::Sand, 3, 90 ) == 180 );
static_assert( jkx::HeldHeightJK3SP( jkx::captureView_t::Wampa, 16 ) == -48 );
static_assert( jkx::HeldHeightJK3SP( jkx::captureView_t::Sand, 16 ) == 192 );
static_assert( jkx::HeldHeightJK3SP( jkx::captureView_t::Free, 16 ) == 16 );
