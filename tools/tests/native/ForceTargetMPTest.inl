// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/ForceEligibility.h"

namespace {
constexpr bool ForceTargetMP( bool academy ) {
	using power				   = jkx::forceLoadout_t;
	jkx::forceUseMP_t caster   = { academy, false, false, false, false, false };
	const int		  powers[] = { power::Push,		 power::Pull,	  power::Grip,		power::Lightning,
								   power::Telepathy, power::TeamHeal, power::TeamForce, power::Drain };
	for ( int i : powers ) {
		if ( !caster.CanAffect( i, false, false, false ) || caster.CanAffect( i, true, false, false ) ) {
			return false;
		}
	}
	if ( caster.CanAffect( power::Grip, false, true, false ) == academy ||
		 caster.CanAffect( power::Push, false, false, true ) == academy ||
		 caster.CanAffect( power::Pull, false, false, true ) == academy ||
		 !caster.CanAffect( power::Lightning, false, true, true ) ||
		 !caster.CanAffect( power::Grip, false, false, true ) ||
		 !caster.CanAffect( power::Push, false, true, false ) ) {
		return false;
	}
	caster.paired = true;
	if ( !caster.CanAffect( power::Push, false, false, false ) ||
		 caster.CanAffect( power::Pull, false, false, false ) ) {
		return false;
	}
	caster.paired	  = false;
	caster.suppressed = true;
	return !caster.CanAffect( power::Grip, false, false, false );
}

static_assert( ForceTargetMP( false ) && ForceTargetMP( true ) );
static_assert( !jkx::CheckThrowTargetMP( false, 1 ) && jkx::CheckThrowTargetMP( true, 1 ) );
static_assert( jkx::CheckThrowTargetMP( false, 2 ) && jkx::CheckThrowTargetMP( true, 3 ) );
static_assert( jkx::MindTrickViewerMP( 1, true, false ) );
static_assert( !jkx::MindTrickViewerMP( 2, true, true ) && !jkx::MindTrickViewerMP( 3, false, false ) );
static_assert( jkx::MindTrickViewerMP( 3, false, true ) );
static_assert( !jkx::RevealMindTrickMP( true, false, true ) && jkx::RevealMindTrickMP( true, true, false ) );
static_assert( jkx::RevealMindTrickMP( false, false, true ) && !jkx::RevealMindTrickMP( false, true, false ) );
}
