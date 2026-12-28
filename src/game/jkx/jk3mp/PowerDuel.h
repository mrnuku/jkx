// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
int DuelSpawnHealth( int slot );

enum class duelTeam_t {
	FREE,
	LONE,
	DOUBLE,
	UNASSIGNED
};

// player_die tests for another living double, not merely an occupied
// seat. A disconnected partner cannot keep a defeated side in play.
constexpr bool PowerDuelDecided( int seat, bool livingPartner ) {
	return seat == 0 || ( ( seat == 1 || seat == 2 ) && !livingPartner );
}

constexpr bool PowerDuelActive( bool connected, bool spectator, int health, bool eliminated ) {
	return connected && !spectator && health > 0 && !eliminated;
}

constexpr bool CanChangeDuelTeam( duelTeam_t current, duelTeam_t requested, int now, int switchDuelTeamTime ) {
	return requested >= duelTeam_t::FREE && requested <= duelTeam_t::DOUBLE && current != requested &&
		   now >= switchDuelTeamTime;
}

// AddPowerDuelPlayers skips dedicated scoreboard and follow spectators.
// The initial free spectator may enter the queue by choosing either role.
constexpr bool PowerDuelEntryJK3MP( duelTeam_t role, bool scoreboard, int followRank ) {
	return ( role == duelTeam_t::LONE || role == duelTeam_t::DOUBLE ) && !scoreboard && !followRank;
}

struct powerDuelCount_t {
	int loners	= 0;
	int doubles = 0;

	constexpr void Add( duelTeam_t team ) {
		if ( team == duelTeam_t::LONE ) {
			loners++;
		} else if ( team == duelTeam_t::DOUBLE ) {
			doubles++;
		}
	}

	// G_InitSessionData includes waiting players when balancing new arrivals.
	constexpr duelTeam_t InitialTeam( ) const {
		return !doubles || loners > doubles / 2 ? duelTeam_t::DOUBLE : duelTeam_t::LONE;
	}

	constexpr bool Complete( ) const {
		return loners >= 1 && doubles >= 2;
	}
};

// Input is the native spectator queue in arrival order. Return the queue
// index, so skipping a full role never changes the other players' priority.
constexpr int NextPowerDuelPlayer( powerDuelCount_t active, const duelTeam_t *queue, int length ) {
	powerDuelCount_t total = active;
	int				 next  = -1;
	for ( int i = 0; i < length; i++ ) {
		total.Add( queue[ i ] );
		if ( next < 0 && ( ( queue[ i ] == duelTeam_t::LONE && !active.loners ) ||
						   ( queue[ i ] == duelTeam_t::DOUBLE && active.doubles < 2 ) ) ) {
			next = i;
		}
	}
	return total.Complete( ) ? next : -1;
}

constexpr int PowerDuelHealth( duelTeam_t team, int wins, int limit, int startHealth, int endHealth ) {
	if ( team != duelTeam_t::LONE ) {
		return 100;
	}
	if ( limit <= 0 ) {
		return 150;
	}
	return static_cast<int>( startHealth - ( startHealth - endHealth ) * static_cast<float>( wins ) / limit );
}
}
