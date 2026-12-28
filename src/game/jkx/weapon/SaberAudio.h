// Copyright (C) 2026 JKX
#pragma once

class idEntity;

namespace jkx {

const char *ProfileSwingJK3( const idEntity &actor, bool spin );
const char *FrameSaberSoundJK3( const idEntity &actor, const char *shader );

// PM_SetSaberMove plays fast swings for specials and strong windups.
// Academy assigns the dual and staff swings to the medium bank.
constexpr int SaberSwingBank( bool academy, int style, bool ordinary ) {
	if ( !ordinary ) {
		return 1;
	}
	if ( style == 3 || style == 4 ) {
		return 7;
	}
	return style == 2 || ( academy && ( style == 6 || style == 7 ) ) ? 4 : 1;
}

constexpr int SaberSpinCueSP( int rank ) {
	return rank == 1 ? 3 : rank == 2 ? 2 : 1;
}

// Academy SP uses the primary loop for either lit hilt. MP spatializes
// a second, distinct sample only when the left hilt has visible length.
constexpr int SaberHumMaskJK3( bool multiplayer, bool primary, bool secondary, bool sameSample ) {
	if ( !multiplayer ) {
		return primary || secondary ? 1 : 0;
	}
	return ( primary ? 1 : 0 ) | ( secondary && ( !primary || !sameSample ) ? 2 : 0 );
}

constexpr bool SaberFirstPerson( bool local, bool thirdPerson, bool spectator, bool privateView, bool mounted,
								 bool intermission ) {
	return local && !thirdPerson && !spectator && !privateView && !mounted && !intermission;
}

} // namespace jkx
