// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float InvincibleTintJK2SP( float fraction ) {
	// force/invin combines a linear fade with a second fade starting halfway.
	return fraction < 0.0f || fraction >= 1.0f ? 0.0f
		   : fraction <= 0.5f				   ? 1.0f - 0.5f * fraction
											   : 1.5f * ( 1.0f - fraction );
}

// All four releases floor a negative brightness into an unsigned byte
// during the last half second. At 1 ms remaining the byte is still 1.
constexpr int ShockBrightness( int remaining ) {
	return remaining <= 0 ? 0 : remaining >= 500 ? 255 : 1 + remaining * 255 / 500;
}

constexpr bool ShowAbsorbMP( bool academy, bool self, bool active, bool recentHit ) {
	return academy ? ( self && active ) || recentHit : active;
}

constexpr bool StrongShellJK3SP( int protect, int absorb ) {
	return protect > 1 || absorb > 1;
}

// G_Damage and G_MissileImpact. Only an unexpired short flicker can be
// extended by a direct droid hit. DEMP never replaces a running shock.
constexpr int DroidShockJK3MP( int now, int until, bool directDroidHit ) {
	return directDroidHit && until < now + 100 ? now + 450 : until;
}

constexpr bool ShockArcs( bool multiplayer, bool academy ) {
	return !multiplayer || academy;
}

constexpr bool ShockContact( float fraction, float roll, bool drained ) {
	return fraction < 1.0f || roll > 0.94f || drained;
}

constexpr int ShockJoint( int attempt, int randomJoint ) {
	return attempt <= 5 ? randomJoint : attempt < 12 ? attempt - 5 : 6;
}

// SV_QsortEntityNumbers orders snapshot subjects before CG_AddPacketEntities.
// An entity reusing a low slot comes first even if it spawned last. Offscreen
// subjects still consume their slot before CG_DrawHealthBars projects them.
struct sightBarsJK3SP_t {
	int subjects[ 32 ] = { };
	int count		   = 0;

	constexpr void Add( int number ) {
		if ( count == 32 && number >= subjects[ 31 ] ) {
			return;
		}
		if ( count < 32 ) {
			++count;
		}
		int slot = count - 1;
		while ( slot && subjects[ slot - 1 ] > number ) {
			subjects[ slot ] = subjects[ slot - 1 ];
			--slot;
		}
		subjects[ slot ] = number;
	}
};

constexpr bool SightHealthJK3SP( int rank, bool blue, int health, int maximum, float distanceSquared ) {
	return rank > 2 && !blue && health > 0 && maximum > 0 && distanceSquared < 422.0f * 422.0f;
}

}
