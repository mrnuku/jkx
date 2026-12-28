// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Before the first cloud, only an explicit outside brush can admit a
// point. The initialized grid reverses the default for indoor markers.
constexpr bool WeatherOutside( bool initialized, bool markedOutside, bool inMarker, bool solidOrWater ) {
	if ( !initialized ) {
		return !solidOrWater && markedOutside && inMarker;
	}
	return markedOutside == inMarker;
}

constexpr int WeatherGrid( int x ) {
	const int remainder = x % 32;
	return x - remainder + ( remainder > 16 ? 32 : remainder < -16 ? -32 : 0 );
}
}
