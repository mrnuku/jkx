// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/mp/DuelSession.h"
#include "../../../src/game/jkx/mp/Spectator.h"

// Cmd_FollowCycle_f advances before wrapping. A ranked follow cursor is
// negative, so follow2 advances to the last slot rather than the first.
static_assert( jkx::FollowCycleFirstMP( 0, 1, 4 ) == 1 );
static_assert( jkx::FollowCycleFirstMP( 0, -1, 4 ) == 3 );
static_assert( jkx::FollowCycleFirstMP( 3, 1, 4 ) == 0 );
static_assert( jkx::FollowCycleFirstMP( -1, 1, 4 ) == 0 );
static_assert( jkx::FollowCycleFirstMP( -2, 1, 4 ) == 3 );
static_assert( jkx::FollowCycleFirstMP( -1, -1, 4 ) == 3 );
static_assert( jkx::FollowCycleFirstMP( -2, -1, 4 ) == 3 );
static_assert( jkx::FollowCycleFirstMP( 0, -1, 1 ) == 0 );
static_assert( jkx::FollowCycleFirstMP( 0, 1, 0 ) == -1 );

// CalculateRanks can assign a connected spectator a ranked slot only
// in Academy duels. Camera disclosure still applies to that slot.
static_assert( jkx::FollowRankSlotMP( true, true, true ) );
static_assert( !jkx::FollowRankSlotMP( false, true, true ) );
static_assert( !jkx::FollowRankSlotMP( true, false, true ) );
static_assert( !jkx::FollowRankSlotMP( false, false, true ) );
static_assert( jkx::FollowRankSlotMP( false, true, false ) );
static_assert( jkx::FollowRankSlotMP( false, false, false ) );
static_assert( jkx::FollowRankSlotMP( true, true, false ) );
static_assert( jkx::FollowRankSlotMP( true, false, false ) );

constexpr bool CheckDuelSession( jkx::gameVariant_t variant, jkx::gameVariant_t other, bool power ) {
	const jkx::duelSession_t saved = { { 3, variant, 1, power, 2 }, 5, 6, jkx::duelTeam_t::LONE, true };
	jkx::duelSession_t		 slot  = saved;
	if ( !slot.Take( { 3, variant, 1, power } ) || slot.Take( { 3, variant, 1, power } ) || slot.wins != 5 ||
		 slot.losses != 6 || slot.role != jkx::duelTeam_t::LONE ) {
		return false;
	}
	slot = saved;
	if ( slot.Take( { 4, variant, 1, power } ) || slot.Take( { 3, variant, 1, power } ) ) {
		return false;
	}
	slot = saved;
	if ( slot.Take( { 3, other, 1, power } ) ) {
		return false;
	}
	slot = saved;
	if ( slot.Take( { 3, variant, 2, power } ) ) {
		return false;
	}
	slot = saved;
	return !slot.Take( { 3, variant, 1, !power } );
}

static_assert( CheckDuelSession( jkx::gameVariant_t::JK2MP, jkx::gameVariant_t::JK3MP, false ) );
static_assert( CheckDuelSession( jkx::gameVariant_t::JK3MP, jkx::gameVariant_t::JK2MP, false ) );
static_assert( CheckDuelSession( jkx::gameVariant_t::JK3MP, jkx::gameVariant_t::JK2MP, true ) );
static_assert( CheckDuelSession( jkx::gameVariant_t::JK2MP, jkx::gameVariant_t::JK2SP, false ) );
static_assert( CheckDuelSession( jkx::gameVariant_t::JK3MP, jkx::gameVariant_t::JK3SP, false ) );

constexpr bool CheckSessionIdentityMP( jkx::gameVariant_t variant ) {
	const int rules[] = {
		jkx::SessionRulesMP( false, false, false, false ), jkx::SessionRulesMP( true, false, false, false ),
		jkx::SessionRulesMP( false, true, false, false ), jkx::SessionRulesMP( false, false, true, false ),
		jkx::SessionRulesMP( false, false, false, true ) };
	if ( rules[ 0 ] != 0 ) {
		return false;
	}
	for ( int i = 0; i < 5; ++i ) {
		const jkx::saberSession_t previous = { 7, variant, 1, rules[ i ], 3, false, 21 };
		jkx::saberSession_t		  retained = previous;
		retained.saberLevel				   = 0;
		for ( int j = 0; j < 5; ++j ) {
			retained.special = rules[ j ];
			if ( previous.Matches( retained ) != ( i == j ) ) {
				return false;
			}
		}
	}
	const jkx::saberSession_t human	 = { 7, variant, 1, 0, 3, false, 21 };
	jkx::saberSession_t		  stance = human;
	if ( stance.Begin( human, 0 ) != 3 || stance.Begin( human, 0 ) != 0 ) {
		return false;
	}
	jkx::saberSession_t replacement = human;
	replacement.bot					= true;
	if ( human.Matches( replacement ) ) {
		return false;
	}
	replacement = human;
	++replacement.generation;
	stance = human;
	if ( stance.Begin( replacement, 2 ) || stance.Begin( replacement, 0 ) ) {
		return false;
	}
	jkx::duelSession_t saved = { human, 4, 1, jkx::duelTeam_t::UNASSIGNED, true };
	// A mismatched handoff consumes the record too. A later client cannot
	// recover it by returning to the former slot identity.
	return !human.Matches( replacement ) && !saved.Take( replacement ) && !saved.Take( human );
}

static_assert( CheckSessionIdentityMP( jkx::gameVariant_t::JK2MP ) );
static_assert( CheckSessionIdentityMP( jkx::gameVariant_t::JK3MP ) );
constexpr jkx::saberSession_t outcastCampaignSession = { 7, jkx::gameVariant_t::JK2SP, 1 };
constexpr jkx::saberSession_t academyCampaignSession = { 7, jkx::gameVariant_t::JK3SP, 1 };
static_assert( !outcastCampaignSession.Matches( outcastCampaignSession ) );
static_assert( !academyCampaignSession.Matches( academyCampaignSession ) );
static_assert( !jkx::saberSession_t( ).Matches( jkx::saberSession_t( ) ) );
