// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// SP_NPC_Cultist_Saber and its Powers variant test STRONG twice in both
// Raven releases. ALL therefore falls through to fast, unlike later OpenJK MP.
constexpr const char *CultistSaberProfile( int flags, bool powers ) {
	if ( flags & 1 ) {
		return flags & 8 ? ( powers ? "cultist_saber_med_throw2" : "cultist_saber_med_throw" )
						 : ( powers ? "cultist_saber_med2" : "cultist_saber_med" );
	}
	if ( flags & 2 ) {
		return flags & 8 ? ( powers ? "cultist_saber_strong_throw2" : "cultist_saber_strong_throw" )
						 : ( powers ? "cultist_saber_strong2" : "cultist_saber_strong" );
	}
	return flags & 8 ? "cultist_saber_throw" : ( powers ? "cultist_saber2" : "cultist_saber" );
}

constexpr int CultistFlags( int style, int throwing ) {
	return ( 1 << style ) | ( throwing ? 8 : 0 );
}

} // namespace jkx
