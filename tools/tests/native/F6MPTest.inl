// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/Enhancement.h"
#include "src/game/jkx/mp/ForcePowers.h"
#include "src/game/jkx/mp/Seeing.h"

constexpr bool DefenseTicksMP( bool academy ) {
	using power = jkx::forceLoadout_t;
	jkx::enhancementMP_t state;
	int					 energy = 100;
	int					 health = 100;
	if ( !state.Toggle( power::Protect, 1, 100, health, energy, 0, true ) || energy != 50 ||
		 state.protectUntil != 20100 ) {
		return false;
	}
	state.Update( academy, 1, 100, true, energy, health );
	state.Update( academy, 1, 400, true, energy, health );
	if ( energy != 49 || state.protectDrainTime != 400 ||
		 state.Toggle( power::Absorb, 1, 400, health, energy, 1600, true ) || !state.protectUntil ) {
		return false;
	}
	state.Update( academy, 1, 401, true, energy, health );
	if ( energy != 48 || !state.Toggle( power::Absorb, 2, 402, health, energy, 1600, true ) || energy != 23 ||
		 state.protectUntil || state.absorbUntil != 20402 ) {
		return false;
	}
	state.Update( academy, 2, 402, true, energy, health );
	state.Update( academy, 2, 703, true, energy, health );
	if ( energy != ( academy ? 22 : 21 ) || state.absorbDrainTime != ( academy ? 1002 : 1003 ) ) {
		return false;
	}
	energy = 1;
	state.Update( academy, 2, 1004, true, energy, health );
	return !energy && !state.Active( ) && health == 100;
}

constexpr bool RageTicksMP( int rank ) {
	using power = jkx::forceLoadout_t;
	jkx::enhancementMP_t state;
	int					 energy = 100;
	int					 health = 10;
	if ( state.Toggle( power::Rage, rank, 100, 9, energy, 0, true ) ||
		 !state.Toggle( power::Rage, rank, 100, health, energy, 0, true ) || energy != 50 ||
		 state.rageUntil != 2100 + 6000 * rank ) {
		return false;
	}
	state.Update( false, rank, 100, true, energy, health );
	const int next = 100 + rank * 150;
	state.Update( false, rank, next, true, energy, health );
	if ( health != 8 || state.rageDrainTime != next ) {
		return false;
	}
	health = 3;
	state.Update( true, rank, next + 1, true, energy, health );
	if ( health != 1 || !state.rageUntil ) {
		return false;
	}
	state.Update( true, rank, 1200, true, energy, health );
	if ( health != 1 || state.rageUntil || state.rageRecovery != 11200 ||
		 state.Toggle( power::Rage, rank, 11200, 50, energy, 0, true ) ||
		 !state.Toggle( power::Rage, rank, 11201, 50, energy, 0, true ) || energy ) {
		return false;
	}
	return !state.Toggle( power::Rage, rank, 12701, 50, energy, 12701, false ) &&
		   state.Toggle( power::Rage, rank, 12702, 50, energy, 12701, false ) && state.rageRecovery == 22702;
}

constexpr bool EnhancementExpiryMP( ) {
	using power = jkx::forceLoadout_t;
	jkx::enhancementMP_t state;
	int					 energy = 100;
	int					 health = 100;
	int					 seeing = 0;
	if ( !state.Toggle( power::Rage, 3, 10, health, energy, 0, true ) ||
		 !jkx::ForceSeeingMP( 3, 11, energy, seeing, 1510 ) || seeing != 30011 ||
		 !state.Toggle( power::Protect, 3, 12, health, energy, 1511, true ) || state.rageRecovery != 10012 ||
		 state.rageUntil || energy != 20 ) {
		return false;
	}
	state.Update( true, 3, 20012, true, energy, health );
	if ( !state.protectUntil || energy != 19 ) {
		return false;
	}
	state.Update( true, 3, 20013, true, energy, health );
	if ( state.Active( ) || !state.Toggle( power::Absorb, 3, 20014, health, energy, 0, true ) ) {
		return false;
	}
	state.Update( true, 3, 20014, false, energy, health );
	return !state.Active( ) && energy == 9 && seeing == 30011;
}

constexpr bool HealLimitsMP( bool academy ) {
	int energy = 100;
	return !jkx::ForceHeal( academy, 3, 200, 150, energy ) && jkx::ForceHeal( academy, 3, 148, 150, energy ) == 2 &&
		   energy == ( academy ? 50 : 75 );
}

static_assert( DefenseTicksMP( false ) && DefenseTicksMP( true ) );
static_assert( RageTicksMP( 1 ) && RageTicksMP( 2 ) && RageTicksMP( 3 ) );
static_assert( EnhancementExpiryMP( ) );
static_assert( HealLimitsMP( false ) && HealLimitsMP( true ) );
