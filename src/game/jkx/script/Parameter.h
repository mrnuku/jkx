// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

inline float ScriptIncrement( const char *value ) {
	// Only a non-zero signed adjustment is relative. "+0" is a literal.
	if ( value[ 0 ] == '+' || value[ 0 ] == '-' ) {
		const float delta = float( atof( value + 1 ) );
		return value[ 0 ] == '-' ? -delta : delta;
	}
	return 0.0f;
}

// Map parsing evaluates a signed counter against zero. Later target and
// script writes use the current value, including a previously unset slot.
inline bool SetParm( idDict &args, const char *key, const char *value, bool spawning ) {
	// Raven expanded the original 16-byte slots to fit a Q3 path.
	char		text[ 64 ];
	const float delta = ScriptIncrement( value );
	if ( delta != 0.0f ) {
		const float result = spawning ? delta : float( delta + atof( args.GetString( key ) ) );
		if ( FLOAT_IS_NAN( result ) || FLOAT_IS_INF( result ) ) {
			return false;
		}
		idStr::snPrintf( text, sizeof( text ), "%f", double( result ) );
	} else {
		idStr::Copynz( text, value, sizeof( text ) );
		if ( idStr::Length( value ) >= int( sizeof( text ) ) ) {
			gameLocal.Warning( "SET_PARM: %s truncated to '%s'", key, text );
		}
	}
	args.Set( key, text );
	return true;
}

} // namespace jkx
