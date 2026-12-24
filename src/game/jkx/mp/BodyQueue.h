#pragma once

namespace jkx {
inline constexpr int bodyQueueSize = 8;
inline constexpr int gibHealthMP   = -40;

// CG_RagDoll traces the hands only once the authored death has finished.
constexpr int FirstBodyTraceJK3MP( int start, int now, int duration ) {
	return start > 50 && now - start > duration ? 0 : 2;
}

struct bodyState_t {
	bool remove;
	bool fade;
	int	 sink;
};

constexpr bodyState_t BodySink( bool academy, int elapsed, int disintegrating = -1 ) {
	if ( disintegrating >= 0 ) {
		return { disintegrating >= 1000, true, 0 };
	}
	// BodySink fires once in Academy, then schedules the unlink eighteen
	// seconds later. Outcast sinks one unit on each successive 100 ms tick.
	if ( academy ) {
		return { elapsed >= 48000, elapsed >= 30000, 0 };
	}
	return { elapsed >= 46600, false, elapsed >= 45000 && elapsed <= 46599 ? 1 + ( elapsed - 45000 ) / 100 : 0 };
}

constexpr bool BodyDie( int &health, bool player, int sinceRespawn ) {
	// Raven disables gibbing. A copied body may disintegrate immediately,
	// but the player is protected until two seconds past the respawn time.
	if ( health > gibHealthMP ) {
		return false;
	}
	health = gibHealthMP + 1;
	return !player || sinceRespawn >= 2000;
}
} // namespace jkx
