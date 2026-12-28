// Copyright (C) 2026 JKX
#pragma once
#include "../GameVariant.h"

namespace jkx {
// CG_NewClientInfo uses the local model except for Outcast's fixed team
// body. Never replace the server's posed collision rig on a listen host.
constexpr const char *ForcedModelMP( gameVariant_t variant, bool client, bool server, bool enabled, bool teamGame,
									 const char *model ) {
	if ( !client || server || !enabled || ( variant != gameVariant_t::JK2MP && variant != gameVariant_t::JK3MP ) ) {
		return "";
	}
	return ( teamGame && variant == gameVariant_t::JK2MP ) || !model || !model[ 0 ] ? "kyle" : model;
}

// One session chooses the base inventory for first spawn and every subsequent life.
constexpr const char *MultiplayerPlayerDefinition( gameVariant_t variant ) {
	if ( variant == gameVariant_t::JK3MP ) {
		return "player_academy_mp";
	}
	return variant == gameVariant_t::JK2MP ? "player_outcast_mp" : "player_marine_mp";
}

constexpr bool StartWithBryar( gameVariant_t variant, int weaponDisable ) {
	// WP_MELEE shifts the Academy disable mask by one relative to Outcast.
	const int pistol = variant == gameVariant_t::JK3MP ? 4 : 3;
	return !( weaponDisable & ( 1 << pistol ) );
}

constexpr int SpawnWeaponSlot( gameVariant_t variant, bool saber, bool bryar ) {
	if ( saber && variant == gameVariant_t::JK3MP ) {
		return 2;
	}
	return bryar ? 0 : ( saber ? 2 : 12 );
}

// CG_NewClientInfo never needs a placeholder for a resident appearance.
// A stale or freshly spawned actor must establish its own rig before binding equipment.
constexpr bool MayDeferModelMP( bool remote, bool forced, bool siege, bool teamCompatible ) {
	return remote && !forced && !siege && teamCompatible;
}

// CG_SetDeferredClientInfo scans slots in order. Only Outcast's free-for-all
// branch permits copying an appearance which is itself a placeholder.
constexpr bool DeferredDonorMP( bool academy, bool teams, bool deferred, bool sameTeam, bool sameSkin ) {
	return teams ? !deferred && sameTeam && sameSkin : !academy || !deferred;
}

// Both Svcmd_AddBot_f implementations require a named request, enabled
// bots and an active local host. The first second belongs to level setup.
constexpr bool DeferredBotLoadMP( bool listen, bool enabled, const char *name, int elapsed ) {
	return listen && enabled && name && name[ 0 ] && elapsed > 1000;
}

constexpr int DeferredPlayerFramesMP( int frames, bool visible ) {
	return visible ? ( frames < 11 ? frames + 1 : 11 ) : 0;
}

// CG_LoadDeferredPlayers posts one request, not a list of clients. Resolve
// the current roster at the next safe frame, after intervening userinfo.
struct deferredLoadMP_t {
	int	 frames	 = 0;
	bool pending = false;

	constexpr void Scoreboard( bool visible ) {
		frames = DeferredPlayerFramesMP( frames, visible );
		if ( frames > 10 ) {
			pending = true;
		}
	}

	constexpr bool Consume( bool newFrame ) {
		if ( !newFrame || !pending ) {
			return false;
		}
		pending = false;
		return true;
	}
};

struct spawnVitalsMP_t {
	int health;
	int armor;
};

// ClientSpawn applies these grants independently of weapon availability.
// The Academy Duel owner has already resolved the cap for this role and win count.
constexpr spawnVitalsMP_t SpawnVitalsMP( gameVariant_t variant, int maxHealth, bool duel ) {
	if ( variant == gameVariant_t::JK3MP ) {
		if ( duel ) {
			return { maxHealth, 0 };
		}
		if ( maxHealth > 100 ) {
			return { maxHealth < 125 ? 125 : maxHealth, maxHealth / 4 };
		}
	}
	return { maxHealth * 5 / 4, maxHealth / 4 };
}
} // namespace jkx
