// Copyright (C) 2026 JKX
#include "src/game/jkx/gamesys/Target.h"

static_assert( jkx::CrosshairIndex( false, 1 ) == 1 && jkx::CrosshairIndex( false, 10 ) == 0 );
static_assert( jkx::CrosshairIndex( true, 1 ) == 0 && jkx::CrosshairIndex( true, 9 ) == 8 );
static_assert( jkx::CrosshairIndex( true, 10 ) == 8 );
static_assert( jkx::CrosshairIndex( false, 9 ) == 0 && jkx::CrosshairIndex( false, 8 ) == 8 );
static_assert( jkx::ForceHintRank( true, 2, 3, 1 ) == 3 && jkx::ForceHintRank( false, 2, 3, 1 ) == 1 );
static_assert( jkx::ForceHintRank( false, 1, 0, 3 ) == 0 && jkx::ForceHintRank( false, 3, 1, 3 ) == 3 );
static_assert( jkx::ForceHintBlend( 0, true, 150 ) == .5f && jkx::ForceHintBlend( 1, false, 250 ) == .5f );
static_assert( jkx::ForceHintBlend( .5f, false, 251 ) == 0 && jkx::ForceHintBlend( .5f, true, 151 ) == 1 );
static_assert( jkx::StatusIconJK3MP( true, true, true, true ) == nullptr );
static_assert( jkx::StatusIconJK3MP( false, true, true, true )[ 12 ] == 'n' );
static_assert( jkx::StatusIconJK3MP( false, false, true, true )[ 12 ] == 'v' );
static_assert( jkx::StatusIconJK3MP( false, false, false, true )[ 12 ] == 'c' );
static_assert( jkx::FriendIconMP( true, false, false, false, false ) );
static_assert( !jkx::FriendIconMP( false, false, false, false, false ) );
static_assert( !jkx::FriendIconMP( true, true, true, false, true ) );
static_assert( jkx::FriendIconMP( true, false, true, true, false ) );

static_assert( jkx::ReticleNameAlphaMP( 800 ) == 0.5f && jkx::ReticleNameAlphaMP( 900 ) == 0.25f );
static_assert( jkx::ReticleNameAlphaMP( 1000 ) == 0 && jkx::ReticleNameAlphaMP( -1 ) == 0 );
static_assert( jkx::ReticleTeamJK3MP( true, 2, false, false, 1 ) == jkx::reticleTeam_t::FRIENDLY );
static_assert( jkx::ReticleTeamJK3MP( true, 2, true, true, 1 ) == jkx::reticleTeam_t::HOSTILE );
static_assert( jkx::ReticleTeamJK3MP( false, 2, false, false, 1 ) == jkx::reticleTeam_t::NEUTRAL );
static_assert( jkx::ReticleTeamJK3MP( false, 1, true, true, 1 ) == jkx::reticleTeam_t::FRIENDLY );
static_assert( jkx::ReticleTeamJK3MP( true, 0, true, true, 1 ) == jkx::reticleTeam_t::NEUTRAL );
