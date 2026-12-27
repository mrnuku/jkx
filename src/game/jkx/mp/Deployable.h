#pragma once

namespace jkx {
// PlaceSentryGun records the team at deployment. In a free-for-all
// teamowner 16 marks hostile equipment except for its own deployer.
constexpr int DeploymentSideMP( bool teams, bool red ) {
	return teams ? ( red ? 1 : 2 ) : 16;
}

constexpr bool ValidDeploymentSideMP( int side ) {
	return side == 1 || side == 2 || side == 16;
}

constexpr int ShieldHealthMP( bool siege ) {
	return siege ? 2000 : 250;
}

constexpr int ShieldDrainMP( bool siege, bool solid ) {
	return solid ? ShieldHealthMP( siege ) / 25 : 1;
}

constexpr bool ShieldPassMP( bool teams, bool owner, bool sameTeam ) {
	return teams ? sameTeam : owner;
}

constexpr bool SentrySightMP( bool acquire, float fraction, bool hitTarget ) {
	return acquire ? fraction > 0.0f && ( hitTarget || fraction == 1.0f ) : hitTarget || fraction >= 0.9f;
}

constexpr bool SentryExpiredMP( int now, int deadline, int ammo ) {
	return now > deadline || ammo == 0;
}

// CG_Player sees the expiry packed above MAX_GENTITIES. The server
// instead uses the bare deadline when it emits the final spark.
constexpr int SeekerDropMP( int remaining ) {
	const int steps = ( remaining + 1024 ) / 80;
	return remaining >= 5000 || steps >= 55 ? 0 : 55 - ( steps < 1 ? 1 : steps );
}
}
