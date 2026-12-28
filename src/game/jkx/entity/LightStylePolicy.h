// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

constexpr bool LightSwitchEligible( gameVariant_t variant, bool named, bool misc ) {
	// Outcast MP frees even a named SP_light. Only the campaigns register
	// misc_dlight, which can run its initial Use without a targetname.
	const bool campaign = variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP;
	return misc ? campaign : named && ( campaign || variant == gameVariant_t::JK3MP );
}

constexpr bool LightStyleStartsOn( int spawnflags, bool misc = false ) {
	return !( spawnflags & ( misc ? 1 : 4 ) );
}

constexpr bool ValidLightStyle( int style ) {
	return style >= 0 && style < 64;
}

constexpr bool WorldLightStyle( int style ) {
	// SP_worldspawn reserves zero for normal light, and the upper half
	// of the configuration strings for switched styles.
	return style > 0 && style < 32;
}

constexpr const char *DefaultLightStyle( int style, int channel ) {
	// Raven's SP_worldspawn patterns are monochrome except the blending test.
	switch ( style ) {
		case 0:
			return "z";
		case 1:
			return "mmnmmommommnonmmonqnmmo";
		case 2:
			return "abcdefghijklmnopqrstuvwxyzyxwvutsrqponmlkjihgfedcb";
		case 3:
			return "mmmmmaaaaammmmmaaaaaabcdefgabcdefg";
		case 4:
			return "mamamamamama";
		case 5:
			return "jklmnopqrstuvwxyzyxwvutsrqponmlkj";
		case 6:
			return "nmonqnmomnmomomno";
		case 7:
			return "mmmaaaabcdefgmmmmaaaammmaamm";
		case 8:
			return "mmmaaammmaaammmabcdefaaaammmmabcdefmmmaaaa";
		case 9:
			return "aaaaaaaazzzzzzzz";
		case 10:
			return "mmamammmmammamamaaamammma";
		case 11:
			return "abcdefghijklmnopqrrqponmlkjihgfedcba";
		case 12:
			return "mkigegik";
		case 13:
			return channel == 0	  ? "abcdefghijklmqrstuvwxyz"
				   : channel == 1 ? "zyxwvutsrqmlkjihgfedcba"
								  : "aammbbzzccllcckkffyyggp";
		default:
			return "";
	}
}

constexpr float LightStyleValue( const char *channel, int time ) {
	// CG_SetLightstyle quantizes to a byte before CG_RunLightStyles
	// indexes the global 20 Hz clock. Toggling never restarts its phase.
	int length = 0;
	while ( channel[ length ] ) {
		++length;
	}
	if ( !length ) {
		return 1.0f;
	}
	const int sample = time > 0 ? ( time / 50 ) % length : 0;
	const int value	 = int( float( channel[ sample ] - 'a' ) / 25.0f * 255.0f );
	return float( value ) / 255.0f;
}

} // namespace jkx
