// Copyright (C) 2026 JKX
#pragma once

#include "EffectLoop.h"

namespace jkx {
// A fixed actor, declaration and joint identify each of these finite
// loops. Save the two clocks alongside the existing actor state, never
// a renderer handle or a second persistent effect.
inline void StopBoltLoopJK3SP( idDict &args, const char *endKey, const char *nextKey ) {
	args.Delete( endKey );
	args.Delete( nextKey );
}

inline void RestoreBoltLoopJK3SP( idDict &args, const char *endKey, const char *nextKey ) {
	const int stop = args.GetInt( endKey );
	const int next = args.GetInt( nextKey );
	if ( stop && next > 0 ) {
		args.SetInt( endKey, RestoredLoopStopJK3SP( gameLocal.time, next, stop ) );
		args.Delete( nextKey );
	}
}

inline bool BoltPulseJK3SP( idDict &args, const char *endKey, const char *nextKey, int interval ) {
	const int stop = args.GetInt( endKey );
	if ( !stop || !gameLocal.isNewFrame ) {
		return false;
	}
	const effectPulseJK3SP_t pulse = EffectPulseJK3SP( gameLocal.time, interval, args.GetInt( nextKey ), stop );
	if ( pulse.play ) {
		if ( pulse.next ) {
			args.SetInt( nextKey, pulse.next );
		} else {
			StopBoltLoopJK3SP( args, endKey, nextKey );
		}
	}
	return pulse.play;
}
} // namespace jkx
