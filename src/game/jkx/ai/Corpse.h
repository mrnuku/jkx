// Copyright (C) 2026 JKX
#pragma once

#include "../GameVariant.h"

namespace jkx {

enum class corpseKind_t {
	ORDINARY,
	PROTOCOL,
	DROID,
	EXPLODES,
	MARK1,
	INTERROGATOR,
	GALAK
};

constexpr bool CorpseVariant( gameVariant_t variant ) {
	return variant == gameVariant_t::JK2SP || variant == gameVariant_t::JK3SP || variant == gameVariant_t::JK3MP;
}

constexpr bool HideDeadDroid( corpseKind_t kind ) {
	return kind == corpseKind_t::DROID || kind == corpseKind_t::EXPLODES;
}

// BodyRemovalPadTime precedes the second, much shorter NPC_RemoveBody
// delay. Protocol droids share the humanoid delay and visibility test.
constexpr int BodyRemovalPadTime( gameVariant_t variant, corpseKind_t kind, int seconds ) {
	if ( HideDeadDroid( kind ) || kind == corpseKind_t::INTERROGATOR || kind == corpseKind_t::MARK1 ) {
		return 0;
	}
	if ( variant != gameVariant_t::JK3SP ) {
		return 10000;
	}
	return seconds <= 0 || seconds > 2147483 ? -1 : seconds * 1000;
}

constexpr int CorpseRetireDelay( gameVariant_t variant, corpseKind_t kind ) {
	if ( kind == corpseKind_t::EXPLODES || kind == corpseKind_t::INTERROGATOR ) {
		return variant == gameVariant_t::JK3SP ? 50 : 100;
	}
	return HideDeadDroid( kind ) ? 800 : 400;
}

constexpr bool KeepSolidCorpse( corpseKind_t kind, int elapsed ) {
	return elapsed <= 500 || kind == corpseKind_t::MARK1 || kind == corpseKind_t::INTERROGATOR;
}

constexpr bool CheckCorpseView( gameVariant_t variant, corpseKind_t kind, bool enemyTeam ) {
	return variant != gameVariant_t::JK3MP && ( enemyTeam || kind == corpseKind_t::PROTOCOL );
}

constexpr bool CorpseInView( float pitch, float yaw ) {
	return pitch >= -90 && pitch <= 90 && yaw >= -110 && yaw <= 110;
}

constexpr bool KeepCorpse( gameVariant_t variant, corpseKind_t kind, bool hadEnemy, bool healsRosh ) {
	if ( kind == corpseKind_t::EXPLODES || kind == corpseKind_t::INTERROGATOR ) {
		return false;
	}
	// Raven treats a body without an opponent as placed by the designer.
	return !hadEnemy || kind == corpseKind_t::GALAK || ( variant == gameVariant_t::JK3SP && healsRosh );
}

} // namespace jkx
