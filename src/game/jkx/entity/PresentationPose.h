// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

enum class radiusRole_t {
	Ordinary,
	SandCreature,
	Rancor,
	MutantRancor,
	Wampa,
	Vehicle,
	PilotWalker
};

constexpr int ActorRadius( gameVariant_t variant, radiusRole_t role, int axialExtent, int published, int vehicle ) {
	if ( variant == gameVariant_t::JK2MP ) {
		return role == radiusRole_t::PilotWalker ? 400 : 64;
	}
	if ( variant == gameVariant_t::JK3MP ) {
		// CG_RadiusForCent gives vehicle geometry priority over the byte
		// published for the NPC. The latter saturates at 255 for large rigs.
		if ( role == radiusRole_t::Vehicle && vehicle > 0 ) {
			return vehicle;
		}
		if ( published > 0 ) {
			return published;
		}
		if ( role == radiusRole_t::Vehicle || role == radiusRole_t::Rancor || role == radiusRole_t::MutantRancor ) {
			return 255;
		}
		return role == radiusRole_t::Wampa ? 80 : 64;
	}
	if ( variant == gameVariant_t::JK3SP ) {
		if ( role == radiusRole_t::SandCreature ) {
			return 256;
		}
		if ( role == radiusRole_t::Rancor || role == radiusRole_t::MutantRancor ) {
			return role == radiusRole_t::MutantRancor ? 300 : 150;
		}
	} else if ( variant == gameVariant_t::JK2SP ) {
		if ( role == radiusRole_t::PilotWalker ) {
			return 320;
		}
	} else {
		return 0;
	}
	return published > 0 ? published : axialExtent > 0 ? axialExtent : 60;
}

constexpr bool SamePoseBinding( int previous, int current, int oldJoint, int joint, int oldBody, int body,
								bool oldOrientated, bool orientated ) {
	return previous == current &&
		   ( !current || ( oldJoint == joint && oldBody == body && oldOrientated == orientated ) );
}

} // namespace jkx
