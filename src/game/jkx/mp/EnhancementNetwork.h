// Copyright (C) 2026 JKX
#pragma once
#include "ForceNetwork.h"
#include "Enhancement.h"

namespace jkx {

struct enhancementSampleMP_t {
	int				life  = 0;
	int				arena = 0;
	int				time  = 0;
	enhancementMP_t state;
	int				seeingUntil = 0;

	// Academy uses bit 3 for the get-up torso and bit 5 for PW_PULL.
	// The separate throwReady snapshot supplies the effect deadline.
	constexpr int PoseByte( bool academy ) const {
		return state.dodgeAnim | ( academy && state.getupPush ? 8 : 0 ) | ( academy && state.pullEffect ? 32 : 0 );
	}

	constexpr void ReadPoseByte( bool academy, int value ) {
		state.getupPush = academy && ( value & 8 ) != 0;
		state.pullEffect = academy && ( value & 32 ) != 0;
		state.dodgeAnim	 = academy ? value & ~40 : value;
	}

	constexpr bool Deadline( int value, int duration ) const {
		return value >= 0 && value - time <= duration;
	}

	constexpr bool Valid( ) const {
		return life > 0 && arena >= 0 && time >= 0 &&
			   !( state.rageUntil && ( state.protectUntil || state.absorbUntil ) ) &&
			   !( state.protectUntil && state.absorbUntil ) && Deadline( state.rageUntil, 20000 ) &&
			   Deadline( state.protectUntil, 20000 ) && Deadline( state.absorbUntil, 20000 ) &&
			   Deadline( state.rageRecovery, 10000 ) && Deadline( state.noLightningTime, 400 ) &&
			   Deadline( state.rageDrainTime, 450 ) && Deadline( state.protectDrainTime, 300 ) &&
			   Deadline( state.absorbDrainTime, 600 ) && Deadline( seeingUntil, 30000 ) &&
			   Deadline( state.pushEffectTime, 600 ) && !( state.pushEffectTime && seeingUntil ) &&
			   state.dodgeAnim >= 0 && state.dodgeAnim <= 4 && Deadline( state.dodgeUntil, 300 ) &&
			   ( state.dodgeAnim == 0 ) == ( state.dodgeUntil == 0 );
	}

	constexpr bool Changed( const enhancementSampleMP_t &previous ) const {
		const enhancementMP_t &old = previous.state;
		return life != previous.life || arena != previous.arena || state.rageUntil != old.rageUntil ||
			   state.protectUntil != old.protectUntil || state.absorbUntil != old.absorbUntil ||
			   state.rageRecovery != old.rageRecovery || state.noLightningTime != old.noLightningTime ||
			   state.rageDrainTime != old.rageDrainTime || state.protectDrainTime != old.protectDrainTime ||
			   state.absorbDrainTime != old.absorbDrainTime || seeingUntil != previous.seeingUntil ||
			   state.dodgeAnim != old.dodgeAnim || state.dodgeUntil != old.dodgeUntil ||
			   state.pushEffectTime != old.pushEffectTime || state.getupPush != old.getupPush ||
			   state.pullEffect != old.pullEffect;
	}

	constexpr enhancementSampleMP_t At( int currentLife, int instance, int snapshot, bool alive ) const {
		if ( !alive || life != currentLife || arena != instance || time > snapshot ) {
			return { };
		}
		// Expiring Rage also starts a recovery window. Only the authoritative
		// transition supplies that deadline, never a delayed client's clock.
		enhancementSampleMP_t sample = *this;
		if ( sample.state.rageUntil < snapshot ) {
			sample.state.rageUntil = 0;
		}
		if ( sample.state.protectUntil < snapshot ) {
			sample.state.protectUntil = 0;
		}
		if ( sample.state.absorbUntil < snapshot ) {
			sample.state.absorbUntil = 0;
		}
		if ( sample.seeingUntil < snapshot ) {
			sample.seeingUntil = 0;
		}
		if ( sample.state.pushEffectTime <= snapshot ) {
			sample.state.pushEffectTime = 0;
		}
		if ( sample.state.dodgeUntil < snapshot ) {
			sample.state.dodgeAnim	= 0;
			sample.state.dodgeUntil = 0;
		}
		return sample;
	}
};

using enhancementNetworkMP_t = forceNetworkMP_t<enhancementSampleMP_t>;

} // namespace jkx
