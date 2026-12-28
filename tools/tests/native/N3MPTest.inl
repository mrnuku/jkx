// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Facing.h"
#include "src/game/jkx/jk3mp/ai/Gait.h"

namespace {
static_assert( jkx::FacingStep( 90, false, false, 1, false ) == 16.5f );
static_assert( jkx::FacingStep( 90, true, false, 1, false ) == 6.0f );
static_assert( jkx::FacingStep( 90, false, true, 1, false ) == 3.15f );
static_assert( jkx::FacingStep( 90, false, false, 2, false ) == 30.0f );
static_assert( jkx::FacingStep( 90, false, false, 1, true ) == 138.0f );
static_assert( jkx::FastAimJK3SP( jkx::weapon_t::WP_BLASTER ) );
static_assert( !jkx::FastAimJK3SP( jkx::weapon_t::WP_DISRUPTOR ) );
static_assert( jkx::WampaGaitJK3MP( true, 384, 180 ) == jkx::wampaGait_t::Keep );
static_assert( jkx::WampaGaitJK3MP( true, 385, 180 ) == jkx::wampaGait_t::Far );
static_assert( jkx::WampaGaitJK3MP( false, 385, 180 ) == jkx::wampaGait_t::Keep );
static_assert( jkx::WampaGaitJK3MP( false, 257, 300 ) == jkx::wampaGait_t::Close );
static_assert( jkx::WampaGaitJK3MP( true, 256, 300 ) == jkx::wampaGait_t::Keep );
static_assert( jkx::WampaGaitJK3MP( true, 127, 300 ) == jkx::wampaGait_t::Walk );
static_assert( jkx::WampaGaitJK3MP( true, 128, 300 ) == jkx::wampaGait_t::Keep );
static_assert( jkx::ForwardClipJK3MP( true, false, true, 300 )[ 5 ] == 'W' );
static_assert( jkx::ForwardClipJK3MP( false, true, true, 180 )[ 8 ] == '2' );
static_assert( jkx::ForwardClipJK3MP( false, true, true, 300 )[ 8 ] == '1' );
}
