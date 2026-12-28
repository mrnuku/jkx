// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/ai/SentryClock.h"
#include "../../../src/game/jkx/mp/Deployable.h"
#include "../../../src/game/jkx/mp/Holdable.h"

static_assert( jkx::SeekerDeadlineMP( 75, true, true ) == 0 );
static_assert( jkx::SeekerDeadlineMP( 75, false, true ) == 30075 );
static_assert( jkx::SeekerDeadlineMP( 75, true, false ) == 30075 );
static_assert( !jkx::SeekerActiveMP( 0, jkx::SeekerDeadlineMP( 0, true, true ) ) );
static_assert( jkx::SeekerSideJK3MP( true, false )[ 0 ] == 'p' );
static_assert( jkx::SeekerSideJK3MP( false, true )[ 0 ] == 'e' );
static_assert( jkx::SeekerSideJK3MP( false, false )[ 0 ] == 'n' );

static_assert( jkx::SentryProtectedSide( false, -1, 2 ) == 2 );
static_assert( jkx::SentryProtectedSide( true, -1, 2 ) == -1 );
static_assert( jkx::SentryProtectedSide( false, 0, 2 ) == 0 );
static_assert( jkx::SentryTrack( false, true, true, 600, 0 ) == jkx::sentryTrack_t::Renew );
static_assert( jkx::SentryTrack( true, true, true, 600, 0 ) == jkx::sentryTrack_t::Keep );
static_assert( jkx::SentryTrack( false, false, false, 600, 600 ) == jkx::sentryTrack_t::Keep );
static_assert( jkx::SentryTrack( true, false, false, 600, 600 ) == jkx::sentryTrack_t::Clear );
static_assert( jkx::SentryTrack( true, true, false, 600, 600 ) == jkx::sentryTrack_t::Keep );
static_assert( jkx::SentryTrack( true, true, false, 601, 600 ) == jkx::sentryTrack_t::Lose );
static_assert( jkx::SentrySightMP( false, 0.9f, false ) && !jkx::SentrySightMP( true, 0.9f, false ) );
