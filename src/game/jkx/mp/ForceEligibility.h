// Copyright (C) 2026 JKX
#pragma once
#include "ForceLoadout.h"
#include "PrivateDuel.h"

namespace jkx {
// WP_ForcePowersUpdate lends matching and neutral powers at level three.
// Keep the snapshot's base levels intact so expiry also works during replay.
constexpr int EffectiveForceRankMP( int power, int baseLevel, int side, bool enlightened ) {
	return enlightened && ( !forcePowerSide[ power ] || forcePowerSide[ power ] == side ) ? 3 : baseLevel;
}

// PM_Weapon resets saberHolstered on switching away from a saber.
// WP_ForcePowerUsable checks that field, not the current weapon slot.
constexpr bool RestrictHiltJK3MP( bool equipped, bool lit, bool partial ) {
	return !equipped || ( lit && !partial );
}

struct forceUseMP_t {
	bool academy;
	bool suppressed;
	bool paired;
	bool falling;
	bool mounted;
	bool brokenArm;
	bool privateDuel = false;

	// BG_CanUseFPNow is also checked on running powers. A lock keeps Push
	// available to break the lock, not to start an ordinary throw.
	constexpr bool CanUseFPNow( int power ) const {
		if ( suppressed || falling || ( paired && power != forceLoadout_t::Push ) ) {
			return false;
		}
		if ( privateDuel &&
			 !DuelPowerAllowedMP( academy, power == forceLoadout_t::Levitation,
								  power == forceLoadout_t::SaberOffense || power == forceLoadout_t::SaberDefense,
								  power == forceLoadout_t::SaberThrow, power == forceLoadout_t::Push, paired ) ) {
			return false;
		}
		if ( !academy ) {
			return true;
		}
		const bool arm = power == forceLoadout_t::Push || power == forceLoadout_t::Pull ||
						 power == forceLoadout_t::Grip || power == forceLoadout_t::Lightning ||
						 power == forceLoadout_t::Drain;
		return !mounted && !( brokenArm && arm );
	}

	// WP_ForcePowerUsable checks equipment on activation only. Raven
	// tests the primary model even in the branch described as dual wield.
	constexpr bool CanStart( int power, bool restrictSaber, bool stuckToWall = false ) const {
		if ( academy && stuckToWall &&
			 ( power == forceLoadout_t::Grip || power == forceLoadout_t::Lightning || power == forceLoadout_t::Drain ||
			   power == forceLoadout_t::SaberOffense || power == forceLoadout_t::SaberDefense ||
			   power == forceLoadout_t::SaberThrow ) ) {
			return false;
		}
		if ( !CanUseFPNow( power ) ) {
			return false;
		}
		return !academy || !restrictSaber ||
			   ( power != forceLoadout_t::Push && power != forceLoadout_t::Pull && power != forceLoadout_t::Telepathy &&
				 power != forceLoadout_t::Grip && power != forceLoadout_t::Lightning &&
				 power != forceLoadout_t::Drain );
	}

	// Academy rejects Grip outright before the saber-special check and
	// before paying for the cast. Outcast converts it in DoGripAction.
	constexpr bool GripAbsorbed( int power, bool ysalamiri, int absorbUntil, int now ) const {
		return academy && power == forceLoadout_t::Grip && !ysalamiri && CanUseFPNow( power ) && absorbUntil > 0 &&
			   absorbUntil >= now;
	}

	// ForcePowerUsableOn is consulted again while holding Grip. The
	// victim need not be allowed to cast the incoming power.
	constexpr bool CanAffect( int power, bool ysalamiri, bool saberSpecial, bool knockdown ) const {
		if ( ysalamiri || !CanUseFPNow( power ) ) {
			return false;
		}
		if ( academy ) {
			if ( power == forceLoadout_t::Grip && saberSpecial ) {
				// Pulling a saber special out of its move breaks the attack.
				return false;
			}
			if ( power == forceLoadout_t::Push || power == forceLoadout_t::Pull ) {
				return !knockdown;
			}
		}
		return true;
	}
};

// Outcast puts a rank-one trace straight on the push list. Academy
// checks the player at the trace as well as in the area search.
constexpr bool CheckThrowTargetMP( bool academy, int rank ) {
	return academy || rank > 1;
}

// The direct player trick bypasses the area search in both games.
// WP_UpdateMindtrickEnts can drop a protected viewer afterwards.
constexpr bool MindTrickViewerMP( int rank, bool teammate, bool usable ) {
	return rank == 1 || ( !teammate && usable );
}

constexpr bool RevealMindTrickMP( bool recentFire, bool visible, bool ysalamiri ) {
	return recentFire ? visible : ysalamiri;
}
}
