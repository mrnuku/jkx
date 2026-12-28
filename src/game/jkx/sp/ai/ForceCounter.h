// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// A saber lock belongs to both participants. A third party's shove never
// breaks it through the automatic Jedi counter.
constexpr bool LockStopsThrowSP( bool sameOpponent, bool pull, int attack, int defense ) {
	return !sameOpponent || pull || attack < 3 || defense >= 3;
}

constexpr bool RunningCounterSP( bool academy, bool desannOrLuke, bool bossOrShadow, float speedSquared, int push,
								 int pull ) {
	return ( academy ? bossOrShadow : desannOrLuke ) && ( speedSquared > 10000.0f || push >= 3 || pull >= 3 );
}

constexpr bool CounterGrabSP( bool always, bool rankedClass, bool aboveCivilian, int level, bool drain, bool busy ) {
	return always || ( rankedClass && aboveCivilian && level < 2 && ( !drain || !busy ) );
}

// Academy draws again on normal difficulty, reducing the knockdown chance
// from one in three to one in four. Keep the first draw in the saved stream.
constexpr bool CounterSecondRollSP( bool academy, int skill ) {
	return academy && skill == 1;
}

constexpr bool CounterFallsSP( bool forced, bool pull, bool absorbed, int attack, int defense, int roll ) {
	return forced || ( !pull && !absorbed && attack > 2 && !roll && defense < 3 );
}

constexpr int CounterFallPoseSP( bool crouched, bool pull, float yawDot, bool strong ) {
	if ( crouched ) {
		return 4;
	}
	if ( ( yawDot > 0.2f ) != pull ) {
		return 3;
	}
	return strong ? 2 : 1;
}
}
