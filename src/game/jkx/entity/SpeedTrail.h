#pragma once

namespace jkx {
constexpr float SpeedFadeSP( int age ) {
	return age < 0 || age >= 75 ? 0.0f : 1.0f - age / 75.0f;
}

constexpr int SpeedSpacingMP( float velocity ) {
	// CG_Player uses the previous positions only for direction. Otherwise
	// a slow client leaves widely separated copies of the running pose.
	return int( 6.0f * velocity * 0.004 );
}

constexpr bool SpeedImage( bool multiplayer, bool active, bool leap, bool concealed, bool firstPerson ) {
	return !concealed && !firstPerson && ( active || ( !multiplayer && leap ) );
}
}
