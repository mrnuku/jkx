// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Locomotion.h"

static_assert( jkx::UseCrouchLibrary( false, false, true, false ) );
static_assert( !jkx::UseCrouchLibrary( false, false, true, true ) );
static_assert( !jkx::UseCrouchLibrary( false, false, false, false ) );
static_assert( !jkx::UseCrouchLibrary( false, true, true, false ) );
static_assert( jkx::UseCrouchLibrary( true, false, true, false ) );
static_assert( jkx::UseCrouchLibrary( true, true, false, true ) );
static_assert( ArenaClipEquals( jkx::HumanoidCrouchClip( false, false, false ), "BOTH_CROUCH1" ) );
static_assert( ArenaClipEquals( jkx::HumanoidCrouchClip( true, false, true ), "BOTH_CROUCH1IDLE" ) );
static_assert( ArenaClipEquals( jkx::HumanoidCrouchClip( false, true, false ), "BOTH_CROUCH1WALK" ) );
static_assert( ArenaClipEquals( jkx::HumanoidCrouchClip( false, true, true ), "BOTH_CROUCH1WALKBACK" ) );
static_assert( ArenaClipEquals( jkx::HumanoidCrouchClip( true, true, true ), "BOTH_CROUCH1WALKBACK" ) );
static_assert( jkx::DuckWishSpeed( 300, 300, true, true ) == 150 );
static_assert( jkx::DuckWishSpeed( 60, 300, true, true ) == 60 );
static_assert( jkx::DuckWishSpeed( 300, 300, false, true ) == 300 );
static_assert( jkx::DuckWishSpeed( 300, 300, true, false ) == 300 );
static_assert( jkx::NpcCommandScaleSP( 127, 0, 0 ) == 0 );
// Partial 30/40 input is a 40-unit command, not 50 units diagonally.
static_assert( jkx::NpcCommandScaleSP( 127, 40, 50 ) * 50 == 40 );
static_assert( jkx::NpcCommandScaleSP( 254, 127, 127 ) == 2 );
static_assert( jkx::ControlledSpeedSP( false, 300, true, false, true ) == 225 );
static_assert( jkx::ControlledSpeedSP( true, 300, true, false, true ) == 300 );
static_assert( jkx::ControlledSpeedSP( false, 300, true, true, true ) == 300 );
static_assert( jkx::ControlledSpeedSP( false, 300, true, false, false ) == 300 );

static_assert( jkx::CampaignGaitBlend( false, true, 64 ) == 100 );
static_assert( jkx::CampaignGaitBlend( true, false, 64 ) == 100 );
static_assert( jkx::CampaignGaitBlend( true, true, 64 ) == 0 );
static_assert( jkx::CampaignGaitBlend( true, false, 0 ) == 0 );
static_assert( jkx::SharesGaitRate( true, true, true, false ) );
static_assert( jkx::SharesGaitRate( true, true, false, true ) );
static_assert( !jkx::SharesGaitRate( true, false, true, true ) );
static_assert( !jkx::SharesGaitRate( false, true, true, true ) );
static_assert( !jkx::SharesGaitRate( true, true, false, false ) );

static_assert( jkx::GaitSpeedOfAnimJK3SP( true, true, false, false, 0 ) == 75.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, true, false, false, 0 ) == 50.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, false, true, false, 0 ) == 173.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, false, false, true, 6 ) == 100.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, false, false, false, 7 ) == 250.0f );
static_assert( jkx::GaitSpeedOfAnimJK3SP( false, false, false, false, 6 ) == 150.0f );
static_assert( jkx::GaitRateJK3SP( 1.0f, 1.0f, 0.0f, 150.0f ) == 0.01f );
static_assert( jkx::GaitRateJK3SP( 1.0f, 1.0f, 300.0f, 150.0f ) == 1.5f );
static_assert( jkx::GaitRateJK3SP( 1.0f, 2.0f, 300.0f, 150.0f ) == 3.0f );
static_assert( jkx::GaitRateJK3SP( 0.5f, 2.0f, 75.0f, 150.0f ) == 1.0f );
// The Rancor's full-body walk is calibrated for 173 units/s. The
// Mine Monster's 30 Hz run reaches the Ghoul2 cap at normal speed.
static_assert( jkx::GaitRateJK3SP( 1.0f, 1.0f, 86.5f, jkx::GaitSpeedOfAnimJK3SP( false, false, true, true, 0 ) ) ==
			   0.5f );
static_assert( jkx::GaitRateJK3SP( 1.5f, 1.0f, 210, jkx::GaitSpeedOfAnimJK3SP( false, false, false, false, 0 ) ) ==
			   1.0f );
// A stalled crouch or retreat enters idle, where the pose stops supplying
// root travel. A fresh idle or unrelated attack cannot start a gait.
static_assert( jkx::GaitStallPoseJK3SP( true, false, true, false, false, false, false ) );
static_assert( jkx::GaitStallPoseJK3SP( true, false, false, true, false, false, false ) );
static_assert( jkx::GaitStallPoseJK3SP( false, false, false, false, true, false, true ) );
static_assert( !jkx::GaitStallPoseJK3SP( false, false, false, false, false, false, true ) );
static_assert( !jkx::GaitStallPoseJK3SP( true, false, false, false, true, false, false ) );
static_assert( jkx::GaitStallStartJK3SP( 500, -1, 0 ) == 500 );
static_assert( jkx::GaitStallStartJK3SP( 1501, 500, 5.0f ) == 500 );
static_assert( jkx::GaitStallStartJK3SP( 1501, 500, 5.01f ) == -1 );
static_assert( !jkx::GaitStalledJK3SP( 1500, 500, true ) );
static_assert( jkx::GaitStalledJK3SP( 1501, 500, true ) );
static_assert( !jkx::GaitStalledJK3SP( 1501, 500, false ) );
static_assert( !jkx::GaitStalledJK3SP( 1501, -1, true ) );
