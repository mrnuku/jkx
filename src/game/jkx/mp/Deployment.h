#pragma once

namespace jkx {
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

constexpr float DetPackRebound( float velocity, float normal, int draw ) {
	const float magnitude = velocity < 0.0f ? -velocity : velocity;
	return velocity + normal * ( magnitude * ( draw * 0.1f ) );
}
}
