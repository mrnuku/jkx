// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {
enum class clientSound_t {
	NONE,
	HACK,
	HEAL,
	SUPPLY,
	FRY
};

constexpr clientSound_t ClientSound( gameVariant_t variant, bool hazard, bool hacking, int healedUntil,
									 int suppliedUntil, int now ) {
	// G_SetClientSound owns one loop. Academy's active interactions take
	// precedence over the liquid under the client, including on the last tick.
	if ( variant == gameVariant_t::JK3MP ) {
		if ( hacking ) {
			return clientSound_t::HACK;
		}
		if ( healedUntil > now ) {
			return clientSound_t::HEAL;
		}
		if ( suppliedUntil > now ) {
			return clientSound_t::SUPPLY;
		}
	}
	return ( variant == gameVariant_t::JK2MP || variant == gameVariant_t::JK3MP ) && hazard ? clientSound_t::FRY
																							: clientSound_t::NONE;
}

struct clientSoundChange_t {
	bool stop;
	bool start;
};

constexpr clientSoundChange_t ClientSoundChange( clientSound_t previous, clientSound_t next, bool newFrame ) {
	if ( !newFrame || previous == next ) {
		return { false, false };
	}
	return { previous != clientSound_t::NONE, next != clientSound_t::NONE };
}

constexpr const char *ClientSoundName( clientSound_t cue ) {
	switch ( cue ) {
		case clientSound_t::HACK:
			return "hacking";
		case clientSound_t::HEAL:
			return "supp_healed";
		case clientSound_t::SUPPLY:
			return "supp_supplied";
		case clientSound_t::FRY:
			return "fry";
		default:
			return "";
	}
}
}
