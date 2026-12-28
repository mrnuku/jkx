// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/PosedTrace.h"

static_assert( jkx::ReticleContactJK3MP( false, false, true ) == jkx::reticleContact_t::Hull );
static_assert( jkx::ReticleContactJK3MP( true, true, true ) == jkx::reticleContact_t::Reject );
static_assert( jkx::ReticleContactJK3MP( true, false, false ) == jkx::reticleContact_t::Hull );
static_assert( jkx::ReticleContactJK3MP( true, false, true ) == jkx::reticleContact_t::ConfirmPose );

static_assert( jkx::CrosshairTraceJK3MP( true, true, 6000 ).posed );
static_assert( !jkx::CrosshairTraceJK3MP( true, false, 6000 ).posed );
static_assert( !jkx::CrosshairTraceJK3MP( false, true, 6000 ).posed );
static_assert( jkx::CrosshairTraceJK3MP( false, false, 6000 ).range == 131072 );
static_assert( jkx::CrosshairTraceJK3MP( true, false, 8192 ).range == 8192 );
static_assert( jkx::SightMuzzleJK3MP( jkx::weapon_t::WP_SABER ).forward == 0 );
static_assert( jkx::SightMuzzleJK3MP( jkx::weapon_t::WP_DISRUPTOR ).up == 0 );
static_assert( jkx::SightMuzzleJK3MP( jkx::weapon_t::WP_MELEE ).right == 0 );
static_assert( jkx::SightMuzzleJK3MP( jkx::weapon_t::WP_STUN_BATON ).right == 0 );
static_assert( jkx::SightMuzzleJK3MP( jkx::weapon_t::WP_REPEATER ).right == 4.5f );
static_assert( jkx::SightMuzzleJK3MP( jkx::weapon_t::WP_ROCKET_LAUNCHER ).up == -4 );
