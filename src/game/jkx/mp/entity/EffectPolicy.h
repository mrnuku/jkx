// Copyright (C) 2026 JKX
#pragma once

#include "../../GameVariant.h"

namespace jkx {
enum {
	FX_STATE_OFF			= 0,
	FX_STATE_ONE_SHOT		= 1,
	FX_STATE_ONE_SHOT_LIMIT = 10,
	FX_STATE_CONTINUOUS		= 20
};

struct effectRunnerPolicy_t {
	int			link;
	int			first;
	int			delay;
	int			radius;
	const char *aim;
	const char *fire;
};

constexpr bool CampaignEffectRunner( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP;
}

constexpr effectRunnerPolicy_t EffectRunnerPolicy( gameVariant_t variant ) {
	return CampaignEffectRunner( variant ) || variant == gameVariant_t::JK3MP
			   ? effectRunnerPolicy_t{ 400, 200, 200, 32, "source_target", "source_target2" }
		   : variant == gameVariant_t::JK2MP ? effectRunnerPolicy_t{ 300, 100, 400, 8, "fxTarget", "source_target" }
											 : effectRunnerPolicy_t{ };
}

constexpr bool EffectStarts( int flags ) {
	return !( flags & ( 1 | 2 ) ); // STARTOFF and ONESHOT both wait for a use.
}

struct runnerLoopChange_t {
	bool stop;
	bool start;
};

constexpr runnerLoopChange_t RunnerLoopChange( bool playing, bool enabled, bool hasSound, bool sameSound ) {
	const bool wanted = enabled && hasSound;
	return { playing && ( !wanted || !sameSound ), wanted && ( !playing || !sameSound ) };
}

constexpr bool EffectUseReady( gameVariant_t variant, bool named, bool linked ) {
	return named && ( variant == gameVariant_t::JK2MP ||
					  ( ( CampaignEffectRunner( variant ) || variant == gameVariant_t::JK3MP ) && linked ) );
}

constexpr bool EffectDamage( gameVariant_t variant, int flags ) {
	return ( CampaignEffectRunner( variant ) || variant == gameVariant_t::JK3MP ) && ( flags & 4 );
}

constexpr int EffectShotState( int previous ) {
	// The server includes state 10 before wrapping, even though CG_Fx
	// uses a strict less-than comparison for the one-shot test.
	return previous >= FX_STATE_ONE_SHOT_LIMIT ? FX_STATE_ONE_SHOT : previous + 1;
}

constexpr int EffectDeadline( int now, int delay, float random, float draw ) {
	return static_cast<int>( now + delay + draw * random );
}
}
