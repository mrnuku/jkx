// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// EvaluateConditional sends a three-decimal string to Q3_Evaluate. Keep
// that conversion local to comparisons. WAIT and stored values stay raw.
inline float IcarusFloat( float value ) {
	char text[ 64 ];
	idStr::snPrintf( text, sizeof( text ), "%.3f", double( value ) );
	return strtof( text, NULL );
}

} // namespace jkx
