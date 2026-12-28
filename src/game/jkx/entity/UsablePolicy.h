// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

constexpr bool WallRegistered( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP;
}

enum class wallChange_t {
	Hide,
	Solid,
	Restore
};

constexpr wallChange_t WallChange( gameVariant_t variant, bool solid, int count ) {
	// Academy SP keeps a separate on/off count. A clip-only wall can be on
	// without ever having CONTENTS_SOLID, and must recover its brush mask.
	if ( variant == gameVariant_t::JK3SP ) {
		return count ? wallChange_t::Hide : wallChange_t::Restore;
	}
	return solid ? wallChange_t::Hide : wallChange_t::Solid;
}

constexpr bool BrushControlsPortal( bool multiplayer, bool wall, int flags ) {
	// START_OFF walls never own the area portal, even after turning on.
	return !( flags & 1 ) && ( !multiplayer || wall );
}

enum class usableDamage_t {
	HEALTH,
	USE,
	PAIN_TARGET
};

constexpr usableDamage_t UsableDamage( gameVariant_t variant, bool paintarget, bool killed ) {
	// Both MP G_Damage implementations intercept ordinary ET_MOVER hits
	// before damage. Only glass and breakables set the exemption marker.
	if ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) {
		return usableDamage_t::USE;
	}
	if ( variant == gameVariant_t::JK3SP && paintarget && !killed ) {
		return usableDamage_t::PAIN_TARGET;
	}
	return usableDamage_t::HEALTH;
}

// Outcast MP's SP_func_static leaves InitMover's binary use in place.
// Both endpoints coincide, so its duration is the one millisecond minimum.
enum class staticMove_t {
	pos1,
	opening,
	pos2,
	closing
};

constexpr int StaticMoveTimeJK2MP( staticMove_t state, int now, int started ) {
	if ( state == staticMove_t::pos1 ) {
		return 51;
	}
	// Reversing uses the elapsed part of the old trip, even if the
	// initial 50 ms lead-in has not elapsed yet.
	return now <= started ? 0 : 1;
}

constexpr bool UsableShader( gameVariant_t variant, int endFrame ) {
	return variant != gameVariant_t::JK2MP && endFrame > 0;
}

constexpr bool UsableReturnsSolid( gameVariant_t variant, int count, bool hidden, bool waiting ) {
	// Academy MP scripts can independently hide a solid brush or reveal
	// an absent one. func_usable_use latches count before the BLOCKCHECK.
	return variant == gameVariant_t::JK3MP ? !count : hidden && !waiting;
}

constexpr bool CanUseBrushMP( bool academyBrush, bool hidden, bool useDisabled ) {
	// A trace already hit the physical brush. SVF_NOCLIENT affects
	// visibility, while ALWAYS_ON clears the use function itself.
	return academyBrush ? !useDisabled : !hidden;
}

constexpr bool RemovableUsable( gameVariant_t variant, int flags, int endFrame, bool named ) {
	return variant != gameVariant_t::NONE && variant != gameVariant_t::JK2MP && named &&
		   !UsableShader( variant, endFrame ) && !( flags & 8 );
}

constexpr bool UsableByPlayer( gameVariant_t variant, bool usable, int flags, bool rearmed ) {
	if ( variant == gameVariant_t::JK2MP ) {
		return usable;
	}
	if ( usable && ( flags & 32 ) && ( variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP ) ) {
		return false;
	}
	return rearmed || ( flags & 64 );
}

constexpr bool ToggleStaticShader( gameVariant_t variant, int flags ) {
	// Academy SP consumes SWITCH_SHADER in SP_func_static, then remaps
	// CRUSHER to bit 4. func_static_use tests the resulting bit, not the input.
	return variant != gameVariant_t::JK2MP && ( flags & ( variant == gameVariant_t::JK3SP ? 8 : 4 ) );
}

constexpr int NextUsableFrame( int frame, int endFrame ) {
	return frame >= endFrame ? 0 : frame + 1;
}

} // namespace jkx
