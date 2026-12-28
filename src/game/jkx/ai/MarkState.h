// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// NPC_RemoveBody advances nextBStateThink even if carrying a key or
// waiting on ICARUS prevents Mark1_dying on this tick.
template<class Dict> constexpr bool MarkDeathTick( Dict &args, int clip, int current, int end, int now ) {
	if ( clip <= 0 || current != clip || end <= now || now < args.GetInt( "markDeathThink" ) ) {
		return false;
	}
	args.SetInt( "markDeathThink", now + 100 );
	return true;
}

// Mark2_AttackDecision waits for the named transition, even if a different
// pose has already ended. A cycling native animation has no end time.
constexpr bool MarkTransitionComplete( int clip, int current, int end, int now ) {
	return clip > 0 && current == clip && end >= 0 && end <= now;
}

// NPC_RemoveBody in Outcast updates the running script but still fires.
// Academy applies G_OkayToRemoveCorpse before calling Mark1_dying.
constexpr bool MarkDyingSP( bool academy, bool key, bool running, bool riding, bool held ) {
	return !key && !( academy && ( running || riding || held ) );
}

constexpr bool MarkDeathExplosion( bool sniper, bool disintegrated ) {
	return !sniper || disintegrated;
}

constexpr bool MarkSecondDeathPose( int roll ) {
	return roll > 5;
}

// The four live blaster barrels cycle. A dying salvo always uses the
// first blaster bolt and takes its direction from the falling pose.
constexpr int MarkBarrel( bool second, bool rocket, bool dying, int previous ) {
	return rocket ? 5 : second || dying ? 1 : previous % 4 + 1;
}

}
