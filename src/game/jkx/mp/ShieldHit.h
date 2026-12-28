// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr int ShieldDurationMP( int absorbed ) {
	return absorbed <= 0 ? 0 : absorbed > 100 ? 2000 : 500 + absorbed * 15;
}

// CG_PlayerShieldHit also preserves the previous direction on an equal deadline.
constexpr bool ExtendShieldMP( int index, int absorbed, int now, int until ) {
	return index >= 0 && index < 162 && absorbed > 0 && now + ShieldDurationMP( absorbed ) > until;
}

constexpr int ShieldIntensityMP( int remaining, float flicker ) {
	const int intensity = int( 255.0 * ( remaining / 2000.0 ) + flicker * 16.0f );
	return remaining <= 0 ? 0 : intensity > 255 ? 255 : intensity;
}

constexpr float ShieldScaleMP( int intensity ) {
	return float( 1.4 - intensity * ( 0.4 / 255.0 ) );
}

// CreateShield recenters the collision hull with integer halves. The
// positive endpoint keeps the odd unit when drawing the oriented line.
constexpr int ShieldPositiveEdgeMP( int width ) {
	return width - width / 2;
}

// The snapshot already has the recentered origin and integral half
// extents. Only the two discarded low bits and ShieldPain are missing.
constexpr int shieldDamageMP = 4;

// Both releases give LE_OLINE a constant width and full alpha until expiration.
constexpr bool ShieldLineActiveMP( int start, int now ) {
	return now >= start && now - start < 50;
}

constexpr bool EmitShieldLineMP( bool paused, bool hidden, bool stale, int instance, int viewInstance ) {
	return !paused && !hidden && !stale && instance == viewInstance;
}

constexpr int ShieldFieldStateMP( int width, int height, bool damaged ) {
	return ( width & 1 ) | ( ( height & 1 ) << 1 ) | ( damaged ? shieldDamageMP : 0 );
}

constexpr int ShieldFieldWidthMP( int halfWidth, int state ) {
	return halfWidth * 2 + ( state & 1 );
}

constexpr int ShieldFieldHeightMP( int halfHeight, int state ) {
	return halfHeight * 2 + ( ( state >> 1 ) & 1 );
}

enum class shieldReplayMP_t {
	Ignore,
	Apply,
	Rebuild
};

constexpr shieldReplayMP_t ShieldFieldReplayMP( int current, int incoming, bool built ) {
	if ( incoming < 0 || incoming > 7 || current == incoming ) {
		return shieldReplayMP_t::Ignore;
	}
	return built && ( ( current ^ incoming ) & 3 ) ? shieldReplayMP_t::Rebuild : shieldReplayMP_t::Apply;
}

constexpr int ShieldUpperClipMP( int height, bool alongX ) {
	return alongX ? height / 2 : height;
}

// DoLine_Oriented maps S from top to bottom and T along the barrier.
constexpr int ShieldSMP( int corner ) {
	return corner < 2 ? 1 : 0;
}

constexpr int ShieldTMP( int corner ) {
	return corner == 1 || corner == 2 ? 1 : 0;
}
}
