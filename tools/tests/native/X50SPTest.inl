// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/ProbeFlight.h"

static_assert( jkx::SeekerOrderSP( false, "bs_stand_guard" ) );
static_assert( !jkx::SeekerOrderSP( false, "BS_FOLLOW_LEADER" ) );
static_assert( !jkx::SeekerOrderSP( false, "bs_search" ) );
static_assert( jkx::SeekerOrderSP( true, "bs_follow_leader" ) );
static_assert( jkx::SeekerOrderSP( true, "bs_search" ) );
static_assert( !jkx::SeekerOrderSP( true, "BS_CINEMATIC" ) && !jkx::SeekerOrderSP( false, "bs_cinematic" ) );
static_assert( !jkx::SeekerOrderSP( true, "bs_default", true ) && !jkx::SeekerOrderSP( false, "", true ) );
static_assert( jkx::SeekerOrderSP( true, "bs_default" ) && jkx::SeekerOrderSP( false, "" ) );
#include "src/game/jkx/jk3sp/ai/RocketTrooper.h"

static_assert( jkx::RemoteIdealSquared( 0 ) == 6400 && jkx::RemoteIdealSquared( 1 ) == 12800 );
static_assert( jkx::RemoteThrust( 12000.9f, jkx::RemoteIdealSquared( 0.5f ), true, 2 ) == 0 );
static_assert( jkx::RemoteThrust( 12001, jkx::RemoteIdealSquared( 0.5f ), true, 2 ) == 20 );
static_assert( !jkx::ProbeRanged( false, false, true, true ).face );
static_assert( jkx::ProbeRanged( false, false, true, true ).fire );
static_assert( !jkx::ProbeRanged( false, true, true, true ).fire );
static_assert( !jkx::StopJetJK3SP( 0, true, true, false, false, false ) );
static_assert( !jkx::StopJetJK3SP( 1, false, false, false, false, true ) );
static_assert( jkx::StopJetJK3SP( 1, true, false, false, false, true ) );
static_assert( jkx::StopJetJK3SP( 1, false, true, false, false, true ) );
static_assert( jkx::StopJetJK3SP( -1, false, false, false, false, false ) );
static_assert( !jkx::StopJetJK3SP( -1, false, false, true, false, false ) );
static_assert( !jkx::StopJetJK3SP( -1, false, false, false, true, false ) );
static_assert( jkx::StopJetJK3SP( -1, true, false, true, true, false ) );
