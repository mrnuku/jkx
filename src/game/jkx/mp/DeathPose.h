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
	bool consumed = false;
	bool fallback = false;

	constexpr void Queue( int currentLife, int eventLife, int pose, int eventTime, bool fromSnapshot = false ) {
		if ( eventLife >= currentLife && eventLife > life && pose > 0 && pose <= lastDeathPoseJK3MP ) {
			life   = eventLife;
			number = pose;
			time   = eventTime;
			consumed = false;
			fallback = fromSnapshot;
		}
	}

	// A joining Outcast client may already be playing the fixed death
	// animation from its first health snapshot. In that case seek the
	// existing clip once instead of admitting the death a second time.
	constexpr bool Initial( bool academy, int currentLife, int eventLife, int pose, int sent, int start ) {
		if ( eventLife < currentLife || eventLife < life || start < 0 || start > sent || ( !academy && pose != 1 ) ) {
			return false;
		}
		if ( !academy && eventLife == life && fallback && number == pose && start <= time ) {
			time	 = start;
			fallback = false;
			return consumed;
		}
		Queue( currentLife, eventLife, pose, start );
		return false;
	}

	constexpr int Consume( int currentLife, bool dead ) {
		if ( currentLife != life || !dead || consumed || !number ) {
			return 0;
		}
		consumed = true;
		return number;
	}
};
} // namespace jkx
