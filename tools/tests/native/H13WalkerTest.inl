// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/sp/vehicle/WalkerPose.h"
#include "../../../src/game/jkx/jk3mp/ai/Specialist.h"
#include "../../../src/game/jkx/ai/MarkPolicy.h"

static_assert( jkx::SpecialistJK3MP( jkx::specialistMP_t::Walker, jkx::weapon_t::WP_NONE, false, true, false ) ==
			   jkx::specialistMP_t::Walker );
static_assert( jkx::SpecialistJK3MP( jkx::specialistMP_t::Walker, jkx::weapon_t::WP_NONE, true, true, false ) ==
			   jkx::specialistMP_t::Default );
static_assert( jkx::MarkOrder( true, "bs_stand_and_shoot" ) && jkx::MarkOrder( true, "bs_hunt_and_kill" ) );
static_assert( !jkx::MarkOrder( true, "bs_stand_guard" ) && !jkx::MarkOrder( true, "bs_cinematic" ) );
static_assert( jkx::WalkerOrderJK3MP( false, false, true ) == jkx::walkerOrderMP_t::Idle );
static_assert( jkx::WalkerOrderJK3MP( false, true, false ) == jkx::walkerOrderMP_t::Patrol );
static_assert( jkx::WalkerOrderJK3MP( true, false, true ) == jkx::walkerOrderMP_t::Hunt );
static_assert( jkx::WalkerOrderJK3MP( true, true, false ) == jkx::walkerOrderMP_t::Face );

static_assert( jkx::WalkerTravelYawSP( 150, false ) == 60 );
static_assert( jkx::WalkerTravelYawSP( -150, true ) == 60 );
static_assert( jkx::WalkerTravelYawSP( -151, true ) == 0 );
static_assert( jkx::WalkerTargetStepSP( -90, true, 150 ) == -5 );
static_assert( jkx::WalkerTargetStepSP( 90, true, 151 ) == 10 );
static_assert( jkx::WalkerTargetStepSP( 90, false, 0 ) == 10 );
static_assert( jkx::WalkerTurnClipSP( 45, false, true ) == 0 );
static_assert( jkx::WalkerTurnClipSP( 46, false, true ) == 1 );
static_assert( jkx::WalkerTurnClipSP( -46, false, true ) == -1 );
static_assert( jkx::WalkerTurnClipSP( -46, true, true ) == 0 );
static_assert( jkx::WalkerTurnClipSP( 46, false, false ) == 0 );
static_assert( jkx::WalkerLegStepSP( 50, false, 0 ) == 5 );
static_assert( jkx::WalkerLegStepSP( 51, false, 0 ) == 1 );
static_assert( jkx::WalkerLegStepSP( -60, false, 0 ) == -10 );
static_assert( jkx::WalkerLegStepSP( -60, true, 0.5f ) == -40 );
static_assert( jkx::WalkerLegStepSP( 20, true, 1 ) == 20 );
