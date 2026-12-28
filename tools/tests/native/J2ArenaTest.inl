// Copyright (C) 2026 JKX
#include "src/game/jkx/jk3mp/ai/Jedi.h"

namespace {

using jkx::jediStepMP_t;
static_assert( jkx::JediPatrolAttackJK3MP( 219 * 219, 0, false ) );
static_assert( !jkx::JediPatrolAttackJK3MP( 220 * 220, 3, false ) );
static_assert( jkx::JediPatrolAttackJK3MP( 220 * 220, 3, true ) );
static_assert( jkx::JediFlipJumpJK3MP( jk2::RANK_CREWMAN, false ) );
static_assert( !jkx::JediFlipJumpJK3MP( jk2::RANK_LT_JG, false ) );
static_assert( !jkx::JediFlipJumpJK3MP( jk2::RANK_LT, true ) );
static_assert( jkx::JediDistanceJK3MP( -16, 8, true, true, 0, false, false ) == jediStepMP_t::Retreat );
static_assert( jkx::JediDistanceJK3MP( 0, 8, true, true, 0, false, false ) == jediStepMP_t::Hold );
static_assert( jkx::JediDistanceJK3MP( 50, 3, true, true, 0, false, false ) == jediStepMP_t::Retreat );
static_assert( jkx::JediDistanceJK3MP( 51, 3, true, true, 0, false, false ) == jediStepMP_t::Hold );
static_assert( jkx::JediDistanceJK3MP( 51, 3, true, true, 0, false, true ) == jediStepMP_t::Advance );
static_assert( jkx::JediDistanceJK3MP( 200, 8, true, true, 0, true, false ) == jediStepMP_t::Hold );
static_assert( jkx::JediDistanceJK3MP( 201, 8, true, true, 0, true, false ) == jediStepMP_t::Advance );
static_assert( jkx::JediDistanceJK3MP( 256, 8, true, false, jk2::RANK_LT, false, false ) == jediStepMP_t::Hold );
static_assert( jkx::JediDistanceJK3MP( 256, 8, true, false, jk2::RANK_LT_COMM, false, false ) ==
			   jediStepMP_t::Advance );
static_assert( jkx::JediDistanceJK3MP( 256, 8, false, true, 0, false, false ) == jediStepMP_t::Hold );
static_assert( jkx::JediDistanceJK3MP( 257, 1, false, false, 0, false, false ) == jediStepMP_t::Advance );

} // namespace
