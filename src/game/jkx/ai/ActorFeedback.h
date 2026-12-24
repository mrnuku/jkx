#pragma once

namespace jkx {

constexpr bool ShockArcs( bool multiplayer, bool academy ) {
	return !multiplayer || academy;
}

constexpr bool ShockContact( float fraction, float roll, bool drained ) {
	return fraction < 1.0f || roll > 0.94f || drained;
}

constexpr int ShockJoint( int attempt, int randomJoint ) {
	return attempt <= 5 ? randomJoint : attempt < 12 ? attempt - 5 : 6;
}

constexpr bool SightHealthJK3SP( int rank, bool blue, int health, int maximum, float distanceSquared ) {
	return rank > 2 && !blue && health > 0 && maximum > 0 && distanceSquared < 422.0f * 422.0f;
}

}
