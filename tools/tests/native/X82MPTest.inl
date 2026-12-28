// Copyright (C) 2026 JKX
#include "src/game/jkx/ai/Patrol.h"
#include "src/game/jkx/jk3mp/ai/Behavior.h"
#include "src/game/jkx/jk3mp/ai/Jedi.h"

static_assert( jkx::EffectiveOrderJK3MP( 1, 1, 2 ) == 2 );
static_assert( jkx::EffectiveOrderJK3MP( 1, 6, 2 ) == 6 );
static_assert( jkx::EffectiveOrderJK3MP( 5, 6, 2 ) == 5 );
static_assert( jkx::FollowDefaultJK3MP( true, false, false, false, false ) );
static_assert( jkx::FollowDefaultJK3MP( true, false, true, true, false ) );
static_assert( !jkx::FollowDefaultJK3MP( true, false, true, true, true ) );
static_assert( !jkx::FollowDefaultJK3MP( true, false, true, false, false ) );
static_assert( !jkx::FollowDefaultJK3MP( true, true, false, false, false ) );
static_assert( !jkx::FollowDefaultJK3MP( false, false, false, false, false ) );
static_assert( jkx::FollowFireJK3MP( 29.99f, 90, 60 ) );
static_assert( !jkx::FollowFireJK3MP( 30, 90, 60 ) );
static_assert( !jkx::FollowFireJK3MP( 36, 90, 90 ) );
static_assert( !jkx::FollowFireJK3MP( 0, 0, 90 ) );
static_assert( !jkx::PatrolDue( 100, 100 ) && jkx::PatrolDue( 101, 100 ) );
static_assert( jkx::PatrolDeadline( 101, 0.125f ) == 226 );
static_assert( jkx::GuardScan( 0.49f ) && !jkx::GuardScan( 0.5f ) );
static_assert( jkx::GuardSearch( true, false, false ) == jkx::guardSearch_t::None );
static_assert( jkx::GuardSearch( false, true, false ) == jkx::guardSearch_t::None );
static_assert( jkx::GuardSearch( false, false, true ) == jkx::guardSearch_t::PlayerFirst );
static_assert( jkx::GuardSearch( false, false, false ) == jkx::guardSearch_t::Nearest );
static_assert( jkx::JediFollowStepJK3MP( 96, 48, 150, false ) == jkx::jediFollowStep_t::Hold );
static_assert( jkx::JediFollowStepJK3MP( 96, 49, 80, true ) == jkx::jediFollowStep_t::Walk );
static_assert( jkx::JediFollowStepJK3MP( 96, 49, 80, false ) == jkx::jediFollowStep_t::Run );
static_assert( jkx::JediFollowStepJK3MP( 96, 10, 47, true ) == jkx::jediFollowStep_t::Back );
static_assert( jkx::ProtectedOrderJK3MP( false, false, true, 101, 100, false ) );
static_assert( !jkx::ProtectedOrderJK3MP( false, false, true, 100, 100, false ) );
static_assert( jkx::ProtectedOrderJK3MP( false, false, true, 100, 100, true ) );
static_assert( !jkx::ProtectedOrderJK3MP( false, true, true, 101, 100, true ) );
static_assert( !jkx::ProtectedOrderJK3MP( false, false, false, 101, 100, true ) );
static_assert( jkx::ProtectedOrderJK3MP( true, true, false, 0, 100, false ) );
