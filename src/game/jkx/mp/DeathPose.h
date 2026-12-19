#pragma once

namespace jkx {
constexpr int lastDeathPoseJK3MP = 25;

// Raven's BG_PickAnim retries missing clips. At the retry limit the rig
// is treated as having no death animation, even if the last draw matched.
template<class Draw, class Available> constexpr int PickDeathPoseJK3MP( Draw draw, Available available ) {
	for ( int count = 1; count <= 1000; ++count ) {
		const int pose = draw( lastDeathPoseJK3MP );
		if ( available( pose ) ) {
			return count < 1000 ? pose : 0;
		}
	}
	return 0;
}

// Reliable events and health snapshots can arrive in either order. The
// entity spawn id protects the client slot, the life guards its respawns.
struct deathPose_t {
	int life   = 0;
	int number = 0;
	int time   = 0;

	constexpr void Queue( int currentLife, int eventLife, int pose, int eventTime ) {
		if ( eventLife >= currentLife && eventLife > life && pose > 0 && pose <= lastDeathPoseJK3MP ) {
			life   = eventLife;
			number = pose;
			time   = eventTime;
		}
	}

	constexpr int Consume( int currentLife, bool dead ) {
		if ( currentLife != life || !dead ) {
			return 0;
		}
		const int pose = number;
		number		   = 0;
		return pose;
	}
};
} // namespace jkx
