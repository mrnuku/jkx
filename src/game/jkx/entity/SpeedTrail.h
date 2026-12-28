// Copyright (C) 2026 JKX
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

constexpr float SpeedChannel( float channel, float fade ) {
	return int( channel * 255.0f * fade ) / 255.0f;
}

constexpr bool SpeedImage( bool academy, bool multiplayer, bool active, bool leap, bool concealed, bool firstPerson ) {
	return !concealed && !firstPerson && ( active || ( academy && !multiplayer && leap ) );
}
}
