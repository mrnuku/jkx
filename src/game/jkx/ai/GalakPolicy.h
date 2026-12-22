#pragma once

namespace jk2 {
constexpr bool GalakSmack( bool shield, float distanceSquared, float facing ) {
	return !shield && distanceSquared < 80 * 80 && facing > 0.3f;
}

constexpr bool GalakLaser( int generator, float distanceSquared, float facing, bool turret, bool bothBlocked,
						   int roll ) {
	return generator > 25 && facing > 0.3f && !turret &&
		   ( bothBlocked || ( !roll && distanceSquared > 256 * 256 && distanceSquared < 448 * 448 ) );
}

constexpr bool GalakAlternate( bool current, float distanceSquared, bool sentry, bool rapid, bool lob ) {
	if ( rapid && !sentry && distanceSquared < 256 * 256 ) {
		return false;
	}
	return current || ( lob && ( sentry || distanceSquared > 448 * 448 ) );
}

constexpr bool GalakCoverFire( bool lob, int elapsed, float muzzleSquared, float missSquared ) {
	return elapsed < 10000 && muzzleSquared >= ( lob ? 256 * 256 : 128 * 128 ) &&
		   ( elapsed <= 5000 || missSquared <= ( lob ? 512 * 512 : 256 * 256 ) );
}

// WP_LobFire tests the ideal speed first. Its skip calculation then
// starts at 200 even though the caller requests a minimum of 300.
constexpr int GalakLobSpeed( int attempt ) {
	return attempt ? ( attempt + 1 ) * 100 : 1500;
}

constexpr bool GalakGloat( bool chase, float horizontalSquared, int now, int deadline ) {
	return !chase || horizontalSquared <= 64 * 64 || now > deadline;
}
}
