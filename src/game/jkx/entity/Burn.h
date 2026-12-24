#pragma once

namespace jkx {
// RB_CalcDisintegrateColors compares in squared model units. Its bands
// therefore get narrower as the radius grows away from the contact.
constexpr float BurnDistance( int elapsed, float distanceSquared ) {
	const float radius = elapsed * 0.045f;
	return distanceSquared - radius * radius;
}

constexpr int BurnIntensity( float distance ) {
	return distance < 0 ? -1 : distance < 60 ? 0 : distance < 150 ? 0x6f : distance < 180 ? 0xaf : 255;
}

constexpr bool BurnShell( bool multiplayer, bool academy ) {
	// Outcast MP disabled the second pass because it sorted inconsistently.
	return !multiplayer || academy;
}
} // namespace jkx
