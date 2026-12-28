// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3/vehicle/FighterPose.h"

static_assert( jkx::InitialFighterPoseJK3( false ) == 0 );
static_assert( jkx::InitialFighterPoseJK3( true ) == 2 );
static_assert( jkx::FighterClipJK3( -1, 2 ) == jkx::fighterClip_t::Idle );
static_assert( jkx::FighterPoseJK3( 0, true, 0.4f, false ) == 2 );
static_assert( jkx::FighterPoseJK3( 0, true, 0.41f, false ) == 0 );
static_assert( jkx::FighterPoseJK3( 2, false, 0.2f, false ) == 1 );
static_assert( jkx::FighterClipJK3( 2, 1 ) == jkx::fighterClip_t::WingsOpen );
static_assert( jkx::FighterPoseJK3( 1, true, 0.4f, false ) == 3 );
static_assert( jkx::FighterWingsOpenJK3( 3 ) );
static_assert( jkx::FighterClipJK3( 1, 3 ) == jkx::fighterClip_t::GearOpen );
static_assert( jkx::FighterPoseJK3( 3, false, 1.0f, false ) == 3 );
static_assert( jkx::FighterClipJK3( 3, 3 ) == jkx::fighterClip_t::Unchanged );
static_assert( jkx::FighterPoseJK3( 3, true, 0.5f, false ) == 1 );
static_assert( jkx::FighterClipJK3( 3, 1 ) == jkx::fighterClip_t::GearClose );
static_assert( jkx::FighterPoseJK3( 1, true, 0.5f, false ) == 0 );
static_assert( jkx::FighterPoseJK3( 3, false, 1.0f, true ) == 2 );
static_assert( jkx::FighterClipJK3( 3, 2 ) == jkx::fighterClip_t::WingsClose );
