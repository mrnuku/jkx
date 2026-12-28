// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/SpecificPower.h"

constexpr bool SpecificPowerTestMP( bool academy ) {
	using fp   = jkx::forceLoadout_t;
	bool latch = false;
	if ( jkx::SpecificPowerPressMP( academy, false, fp::Push, false, latch ) || latch ||
		 !jkx::SpecificPowerPressMP( academy, false, fp::Push, true, latch ) || !latch ||
		 jkx::SpecificPowerPressMP( academy, false, fp::Grip, false, latch ) || !latch ||
		 jkx::SpecificPowerPressMP( academy, true, fp::Pull, true, latch ) ||
		 jkx::SpecificPowerPressMP( academy, true, fp::Push, true, latch ) != academy ||
		 jkx::SpecificPowerPressMP( academy, false, -1, false, latch ) || latch ) {
		return false;
	}
	return jkx::SpecificPowerPressMP( academy, false, fp::Heal, true, latch ) && latch &&
		   !jkx::SpecificPowerAvailableMP( academy, fp::Speed, 1, 49, false ) &&
		   jkx::SpecificPowerAvailableMP( academy, fp::Speed, 1, 0, true ) &&
		   jkx::SpecificPowerAvailableMP( academy, fp::Heal, 1, 25, false ) == !academy &&
		   jkx::SpecificPowerAvailableMP( academy, fp::Heal, 3, 50, false ) &&
		   !jkx::SpecificPowerAvailableMP( academy, fp::Rage, 0, 100, false ) &&
		   !jkx::SpecificPowerAvailableMP( academy, fp::TeamHeal, 2, 32, false ) &&
		   jkx::SpecificPowerAvailableMP( academy, fp::TeamForce, 2, 33, false ) &&
		   jkx::SpecificPowerAvailableMP( academy, fp::Protect, 3, 10, false ) &&
		   !jkx::SpecificPowerAvailableMP( academy, fp::Absorb, 2, 24, false ) &&
		   !jkx::SpecificPowerAvailableMP( academy, fp::Telepathy, 1, 19, false ) &&
		   jkx::SpecificPowerAvailableMP( academy, fp::See, 1, 20, false );
}

static_assert( SpecificPowerTestMP( false ) );
static_assert( SpecificPowerTestMP( true ) );
static_assert( !jkx::ForcePoseActiveMP( 0, 0 ) );
static_assert( jkx::ForcePoseActiveMP( 500, 500 ) );
static_assert( !jkx::ForcePoseActiveMP( 500, 501 ) );
static_assert( !jkx::GetupThrowMP( false, jkx::handExtend_t::Getup ) );
static_assert( !jkx::GetupThrowMP( true, jkx::handExtend_t::QuickKnockdown ) );
static_assert( jkx::GetupThrowMP( true, jkx::handExtend_t::Getup ) );
static_assert( jkx::GetupThrowMP( true, jkx::handExtend_t::ForceGetup ) );
static_assert( jkx::GetupThrowMP( true, jkx::handExtend_t::QuickGetup ) );
static_assert( jkx::GetupThrowReadyJK3MP( true, 1000, 1300 ) == 1500 );
static_assert( jkx::GetupThrowReadyJK3MP( false, 1000, 1300 ) == 2100 );
static_assert( jkx::ThrowWithSaberMP( false, false, true, false ) );
static_assert( jkx::ThrowWithSaberMP( true, true, true, false ) );
static_assert( !jkx::ThrowWithSaberMP( true, false, true, false ) );
static_assert( jkx::ThrowWithSaberMP( true, false, true, true ) );
