// Copyright (C) 2026 JKX
#pragma once

#include "../../entity/TargetPolicy.h"

namespace jkx {
constexpr bool TargetBeamAutomatic( int flags ) {
	return !( flags & ( 1 | 8 ) );
}

constexpr int TargetBeamNextThink( int now, bool resumed ) {
	return now + ( resumed ? 50 : TARGET_FRAME_TIME );
}

constexpr int TargetBeamDebounce( int now, float wait, int jitter ) {
	return int( now + ( wait >= TARGET_FRAME_TIME ? wait : float( TARGET_FRAME_TIME ) ) + jitter );
}

constexpr bool TargetBeamCanUse( bool linking, bool disabled ) {
	return !linking && !disabled;
}

constexpr bool TargetBeamOpen( int flags ) {
	return ( flags & 2 ) != 0;
}

constexpr bool TargetBeamImpact( int flags ) {
	return !( flags & 16 );
}

// Raven's scheduler accepts effect names relative to effects/. Restrict
// custom beam declarations to the converter's normalized identifiers.
constexpr bool TargetBeamIdentifier( const char *path ) {
	bool segment = false;
	for ( const char *p = path; *p; ++p ) {
		if ( *p == '/' ) {
			if ( !segment ) {
				return false;
			}
			segment = false;
		} else if ( ( *p >= 'a' && *p <= 'z' ) || ( *p >= '0' && *p <= '9' ) || *p == '-' || *p == '_' ) {
			segment = true;
		} else {
			return false;
		}
	}
	return segment;
}

constexpr bool TargetBeamLegacyLine( bool authoredEffect, bool shader ) {
	// CG_DrawTargetBeam skips an unresolved custom template. Older map
	// exports without an effect name carry only the native beam shader.
	return !authoredEffect && shader;
}

constexpr const char *TargetBeamDamage( int flags ) {
	return flags & 4 ? "damage_target_beam_no_knockback" : "damage_target_beam";
}
} // namespace jkx
