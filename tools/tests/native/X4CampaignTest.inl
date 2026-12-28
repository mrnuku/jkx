// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/gamesys/ActorPose.h"
#include "../../../src/game/jkx/gamesys/PlayerAnimation.h"

static_assert( !jkx::PelvisCompensationSP( false, 3 ) );
static_assert( !jkx::PelvisCompensationSP( true, 2 ) );
static_assert( jkx::PelvisCompensationSP( true, 3 ) );
static_assert( !jkx::CorrectMotionSP( 3, true, true, false, false ) );
static_assert( !jkx::CorrectMotionSP( 3, false, false, false, false ) );

// A Matrix camera suppresses the Speed multiplier for the whole cast.
static_assert( jkx::CampaignAnimationRate( jkx::gameVariant_t::JK2SP, 0.25f, true, false, false, false, true ) ==
			   1.0f );
static_assert( jkx::CampaignAnimationRate( jkx::gameVariant_t::JK2SP, 0.25f, false, false, true, false, true ) ==
			   1.0f );
static_assert( jkx::CampaignAnimationRate( jkx::gameVariant_t::JK3SP, 0.5f, true, true, false, false, true ) == 1.0f );
static_assert( jkx::CampaignAnimationRate( jkx::gameVariant_t::JK3SP, 0.5f, false, false, false, false, true ) ==
			   1.0f );
static_assert( jkx::CampaignAnimationRate( jkx::gameVariant_t::JK3SP, 0.5f, false, false, false, false, false ) ==
			   2.0f );
