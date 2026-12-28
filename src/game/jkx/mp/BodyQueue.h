// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
inline constexpr int bodyQueueSize = 8;
inline constexpr int gibHealthMP   = -40;

// CG_BodyQueueCopy removes attachments above WP_BRYAR_PISTOL. In
// both games slot zero is the sidearm. Slot 12 is Outcast's baton or
// Academy melee. Academy's old Bryar is a dropped weapon.
constexpr bool BodyWeaponMP( int slot, bool inFlight, bool academy ) {
	return slot == 0 || slot == 12 || ( academy && slot == 15 ) || ( slot == 2 && !inFlight );
}

constexpr bool BodyWeaponEventMP( int current, int pending, int incoming ) {
	return incoming > 0 && incoming >= current && incoming > pending;
}

// CG_RagDoll locks the current frame. The final sample cannot be
// the start of a two-frame interval, so use the preceding frame.
constexpr int BodyRagFrameJK3MP( int oneBased, int count ) {
	return count >= 2 && oneBased >= count ? count - 2 : -1;
}

// CG_BodyQueueCopy resumes one frame after the source and freezes at
// the last frame for an unrelated animation. Native frames are one-based,
// so the reported frame is already the next zero-based sample.
constexpr int BodyPoseStartMP( int now, int frame, int frames, int duration ) {
	if ( frames < 2 || duration <= 0 ) {
		return now;
	}
	const int last = frames - 1;
	if ( frame < 1 || frame >= last ) {
		return now - duration;
	}
	return now - int( ( static_cast<long long>( frame ) * duration + last - 1 ) / last );
}

// CG_RagDoll traces the hands only once the authored death has finished.
constexpr int FirstBodyTraceJK3MP( int start, int now, int duration ) {
	return start > 50 && now - start > duration ? 0 : 2;
}

// Only the rendering peer advances a second, visual-only figure. Never
// advance a second time for prediction or touch another duel instance.
constexpr bool VisualFigureJK3MP( bool academy, bool newFrame, bool viewer, bool sameInstance, bool stale ) {
	return academy && newFrame && viewer && sameInstance && !stale;
}

// CG_BodyQueueCopy duplicates the outgoing model before resetting its
// owner. A corpse snapshot can precede the owner transition or follow it.
// The slot alone cannot identify a previous occupant or a skipped life.
struct bodyOwnerRag_t {
	int			spawn	   = 0;
	int			life	   = 0;
	int			instance   = 0;
	int			model	   = -1;
	int			pose	   = 0;
	int			death	   = 0;
	int			transition = 0;
	const char *reference  = nullptr;

	constexpr bool Matches( int currentSpawn, int currentLife, bool spectator, int bodyInstance, int bodyModel,
							int bodyPose, int copy, int bodySpawn, int bodyLife, bool currentDeath ) const {
		if ( life <= 0 || currentLife <= 0 || life != bodyLife || spawn != bodySpawn || spawn != currentSpawn ||
			 instance != bodyInstance || model != bodyModel || pose != bodyPose || death > copy || copy > transition ) {
			return false;
		}
		return currentDeath ? currentLife == life && !spectator
							: currentLife - 1 == life || ( spectator && currentLife == life );
	}
};

struct bodyState_t {
	bool remove;
	bool fade;
	int	 sink;
};

// CG_General truncates the tint counter before testing > 200.
constexpr int bodyBurnStartJK3MP = 2513;

constexpr int BodyTintJK3MP( int elapsed ) {
	return elapsed < 13 ? 1 : elapsed >= bodyBurnStartJK3MP ? 200 : elapsed * 8 / 100;
}

constexpr int BodyAlphaJK3MP( int elapsed ) {
	return elapsed < 0 ? 255 : elapsed > 2540 ? 0 : 254 - elapsed * 8 / 100;
}

constexpr bool BodyElectricJK3MP( int elapsed, bool light ) {
	return !light && elapsed >= 0 && elapsed < 3400;
}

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
