// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr int rageImpulse	 = 45;
constexpr int protectImpulse = 46;
constexpr int absorbImpulse	 = 47;
constexpr int seeingImpulse = 49;

enum class auraMP_t {
	Yellow,
	Red,
	Blue,
	Green
};

constexpr auraMP_t SightAuraMP( bool teamGame, bool siege, bool red, bool blue, bool ally ) {
	if ( !teamGame || ( !red && !blue ) ) {
		return auraMP_t::Yellow;
	}
	if ( siege ) {
		return ally ? auraMP_t::Green : auraMP_t::Red;
	}
	return red ? auraMP_t::Red : auraMP_t::Blue;
}

constexpr bool SightDepthMP( int rank ) {
	return rank >= 2;
}

constexpr bool SightActorMP( bool stale, int instance, int viewerInstance, bool hidden, bool model ) {
	return !stale && instance == viewerInstance && !hidden && model;
}

constexpr int SeeingDuration( int rank ) {
	return rank >= 1 && rank <= 3 ? 10000 * rank : 0;
}

constexpr bool ForceSeeingMP( int rank, int now, int &energy, int &until, int cancelTime = -1 ) {
	const int duration = SeeingDuration( rank );
	if ( !duration ) {
		return false;
	}
	if ( until && until >= now ) {
		if ( now <= ( cancelTime >= 0 ? cancelTime : until - duration + 1500 ) ) {
			return false;
		}
		until = 0;
		return true;
	}
	if ( energy < 20 ) {
		return false;
	}
	energy -= 20;
	until = now + duration;
	return true;
}
}
