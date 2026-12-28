// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Only Academy arms a proximity sensor. Outcast's alternate trap
// goes straight to laserTrapExplode at LT_ALT_TIME.
constexpr bool TimedTrapMP( bool academy, bool alternate ) {
	return alternate && !academy;
}

constexpr int TrapActivationMP( bool alternate ) {
	return alternate ? 2000 : 1000;
}

constexpr bool TripwireTriggeredMP( bool client, bool startSolid ) {
	return client || startSolid;
}

enum class deploymentContact_t {
	MOUNT,
	SKIP_OWNER,
	DELAY,
	REBOUND,
	EXPLODE
};

constexpr deploymentContact_t DeploymentContact( bool academy, bool mine, bool owner, bool stationaryBrush,
												 bool moverTop, bool weapon ) {
	// Raven touchLaserTrap avoids leaving trip mines suspended after a door moves.
	if ( mine ) {
		return owner ? deploymentContact_t::SKIP_OWNER : deploymentContact_t::DELAY;
	}
	if ( academy && ( stationaryBrush || moverTop ) ) {
		return deploymentContact_t::MOUNT;
	}
	return weapon ? deploymentContact_t::EXPLODE : deploymentContact_t::REBOUND;
}

// A primed pack can land during the short remote fuse. Preserve Sil's
// OpenJK correction instead of replacing that fuse with another 30 seconds.
constexpr int DetPackMountDelayMP( int now, int pending ) {
	return pending > now ? pending - now : pending > 0 ? 0 : 30000;
}

constexpr int DetPackDamageDelayMP( int draw ) {
	return 50 + draw;
}

constexpr int DetPackRemoteDelayMP( float draw ) {
	return 100 + int( draw * 200.0f );
}

enum class packExit_t {
	KEEP,
	PRIME,
	REMOVE
};

constexpr packExit_t DetPackExitMP( bool planted, bool spectating, int health, bool switchingSides, bool siege ) {
	if ( !planted || spectating || health <= 0 ) {
		return packExit_t::KEEP;
	}
	return switchingSides && siege ? packExit_t::REMOVE : packExit_t::PRIME;
}

constexpr bool DetPackContactMP( float fraction ) {
	return fraction < 1.0f;
}

constexpr float DetPackRebound( float velocity, float normal, int draw ) {
	const float magnitude = velocity < 0.0f ? -velocity : velocity;
	return velocity + normal * ( magnitude * ( draw * 0.1f ) );
}
}
