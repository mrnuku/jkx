#pragma once

namespace jkx {

// Fuel and E-Web bars are 20 units wide with an eight-unit gap.
constexpr int GaugeXJK3MP( int x, bool jetpack, bool cloak ) {
	return x - ( int( jetpack ) + int( cloak ) ) * 28;
}

constexpr float GaugeHeightJK3MP( int value, int maximum ) {
	if ( maximum <= 0 || value > maximum ) {
		return 0;
	}
	const float height = float( value ) / maximum * 100;
	return height < .1f ? .1f : height;
}

} // namespace jkx
