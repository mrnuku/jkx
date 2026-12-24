#pragma once

#include "TargetPolicy.h"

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

constexpr bool TargetBeamLegacyLine( bool authoredEffect, bool shader ) {
	// CG_DrawTargetBeam skips an unresolved custom template. Older map
	// exports without an effect name carry only the native beam shader.
	return !authoredEffect && shader;
}

constexpr const char *TargetBeamDamage( int flags ) {
	return flags & 4 ? "damage_target_beam_no_knockback" : "damage_target_beam";
}
} // namespace jkx
