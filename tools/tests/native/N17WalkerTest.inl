// Copyright (C) 2026 JKX
#include "src/game/jkx/sp/vehicle/WalkerOrder.h"
#include "src/game/jkx/jk3mp/ai/Specialist.h"

namespace {

static_assert( jkx::WalkerOrderSP( false, false, true ) == jkx::walkerOrder_t::Idle );
static_assert( jkx::WalkerOrderSP( false, true, false ) == jkx::walkerOrder_t::Patrol );
static_assert( jkx::WalkerOrderSP( true, true, false ) == jkx::walkerOrder_t::Hold );
static_assert( jkx::WalkerOrderSP( true, false, true ) == jkx::walkerOrder_t::Hunt );

using jkx::specialistMP_t;
static_assert( jkx::BehaviorIntervalJK3MP( specialistMP_t::Jedi, 2, jk2::RANK_LT_JG ) == 100 );
static_assert( jkx::BehaviorIntervalJK3MP( specialistMP_t::Jedi, 2, jk2::RANK_LT ) == 50 );
static_assert( jkx::BehaviorIntervalJK3MP( specialistMP_t::Jedi, 1, jk2::RANK_CAPTAIN ) == 100 );
static_assert( jkx::BehaviorIntervalJK3MP( specialistMP_t::Fett, 2, jk2::RANK_CAPTAIN ) == 100 );
static_assert( jkx::SpecialistJK3MP( specialistMP_t::Rancor, jkx::weapon_t::WP_SABER, false, true, false ) ==
			   specialistMP_t::Jedi );
static_assert( jkx::SpecialistJK3MP( specialistMP_t::Fett, jkx::weapon_t::WP_BLASTER, true, true, false ) ==
			   specialistMP_t::Fett );
static_assert( jkx::SpecialistJK3MP( specialistMP_t::Creature, jkx::weapon_t::WP_NONE, true, true, false ) ==
			   specialistMP_t::Default );
static_assert( jkx::SpecialistJK3MP( specialistMP_t::Disabled, jkx::weapon_t::WP_NONE, false, true, false ) ==
			   specialistMP_t::Disabled );
static_assert( jkx::SpecialistJK3MP( specialistMP_t::Droid, jkx::weapon_t::WP_NONE, false, false, true ) ==
			   specialistMP_t::Droid );

} // namespace
