#pragma once

namespace jkx {

enum class droidOrder_t {
	Other,
	Headless,
	Spin,
	Patrol,
	Run
};

constexpr droidOrder_t DroidOrderJK3MP( bool neutral, bool ordinary, bool headOff, int roam, int now, bool look ) {
	if ( !neutral || !ordinary ) {
		return droidOrder_t::Other;
	}
	if ( headOff ) {
		return droidOrder_t::Headless;
	}
	if ( roam >= now ) {
		return droidOrder_t::Spin;
	}
	return look ? droidOrder_t::Patrol : droidOrder_t::Run;
}

constexpr int DroidForwardJK3MP( droidOrder_t order, bool goal, int headlessCommand ) {
	// Droid_Run starts at half input even if UpdateGoal finds nothing.
	return order == droidOrder_t::Headless ? headlessCommand : order == droidOrder_t::Run && !goal ? 64 : 0;
}

constexpr float DroidHeadYawJK3MP( float oldYaw, float desired, bool smoothing ) {
	// G_G2NPCAngles normalizes the destination, not the difference.
	return smoothing ? oldYaw + ( desired - oldYaw ) * 0.4f : desired;
}

constexpr bool SendDroidLookJK3MP( int previous, int next, int elapsed ) {
	return previous != next || ( next && elapsed >= 500 );
}

enum class arenaOrder_t {
	Default,
	Cinematic,
	Search,
	Wander
};

// G_ActivateBehavior accepts BSTable entries, a subset of the behavior
// states. These are indices in JKX's behaviorOrders, not Raven enum values.
constexpr bool BehaviorSlotJK3MP( int order ) {
	return order >= 1 && order <= 12 && order != 3 && order != 11;
}

constexpr int DispatchOrderJK3MP( int order, bool wampa ) {
	// NPC_RunBehavior handles cinematic before the Wampa's unconditional
	// class routine. Rancors and droids fall through to the generic orders.
	if ( order == 7 ) {
		return 7;
	}
	return wampa ? 1 : order;
}

constexpr arenaOrder_t ArenaOrderJK3MP( bool wampa, int flags, bool enemy ) {
	// NPC_RunBehavior consumes cinematic orders before the class dispatcher.
	// Wampa_Default tests SEARCH before WANDER when both flags were set.
	if ( flags & 32 ) {
		return arenaOrder_t::Cinematic;
	}
	if ( wampa && !enemy ) {
		if ( flags & 2 ) {
			return arenaOrder_t::Search;
		}
		if ( flags & 1 ) {
			return arenaOrder_t::Wander;
		}
	}
	return arenaOrder_t::Default;
}

} // namespace jkx
