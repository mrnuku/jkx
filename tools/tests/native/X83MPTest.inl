// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Investigation.h"
#include "src/game/jkx/ai/StormtrooperTactics.h"

namespace {
using jkx::alertLevel_t;

static_assert( jk2::SleepShuffle( 0, -1, -1 ) == jk2::sleepAction_t::STIR );
static_assert( jk2::SleepShuffle( 2000, 4000, 2000 ) == jk2::sleepAction_t::WAIT );
static_assert( jk2::SleepShuffle( 2001, 4000, 2000 ) == jk2::sleepAction_t::CHECK_SIGHT );
static_assert( jk2::SleepShuffle( 4000, 4000, 4001 ) == jk2::sleepAction_t::WAIT );
static_assert( jk2::SleepShuffle( 4001, 4000, 4001 ) == jk2::sleepAction_t::STIR );

static_assert( jkx::SleepTargetJK3MP( alertLevel_t::DISCOVERED, true, 1 ) );
static_assert( !jkx::SleepTargetJK3MP( alertLevel_t::DANGER, true, 1 ) );
static_assert( !jkx::SleepTargetJK3MP( alertLevel_t::DISCOVERED, false, 1 ) );
static_assert( !jkx::SleepTargetJK3MP( alertLevel_t::DISCOVERED, true, 0 ) );

static_assert( !jkx::InvestigateWalkJK3MP( alertLevel_t::MINOR, 4, true ) );
static_assert( !jkx::InvestigateWalkJK3MP( alertLevel_t::SUSPICIOUS, 1, true ) );
static_assert( jkx::InvestigateWalkJK3MP( alertLevel_t::SUSPICIOUS, jkx::InvestigationCount( 1, true ), true ) );
static_assert( !jkx::InvestigateWalkJK3MP( alertLevel_t::SUSPICIOUS, 2, false ) );
static_assert( jkx::InvestigationDurationJK3MP( alertLevel_t::SUSPICIOUS, 3, true, 0 ) == 15000 );
static_assert( jkx::InvestigationDurationJK3MP( alertLevel_t::MINOR, 4, false, 0 ) == 4000 );
static_assert( jkx::InvestigationDurationJK3MP( alertLevel_t::DANGER, 4, true, 0 ) == 500 );
static_assert( jkx::InvestigationDurationJK3MP( alertLevel_t::DANGER_GREAT, 4, true, 2000 ) == 2500 );
static_assert( jkx::SightLightJK3MP( 0, 180 ) && !jkx::SightLightJK3MP( -76, 180 ) );

static_assert( jkx::InvestigationQuarter( 249, 1000 ) == 0 );
static_assert( jkx::InvestigationQuarter( 250, 1000 ) == 1 );
static_assert( jkx::InvestigationYaw( jkx::InvestigationQuarter( 500, 1000 ) ) == 45 );
static_assert( jkx::InvestigationYaw( jkx::InvestigationQuarter( 750, 1000 ) ) == -45 );
static_assert( !jkx::InvestigationExpiredJK3MP( 1000, 1000 ) && jkx::InvestigationExpiredJK3MP( 1000, 1001 ) );
static_assert( jkx::DangerResponse( jkx::gameVariant_t::JK3MP, alertLevel_t::DANGER, false, true, 9 ) ==
			   jkx::dangerReaction_t::LONG_FLEE );
static_assert( !jkx::HostileDanger( alertLevel_t::DANGER, true, false, true ) );
static_assert( jkx::HostileDanger( alertLevel_t::DANGER, true, false, false ) );
} // namespace
