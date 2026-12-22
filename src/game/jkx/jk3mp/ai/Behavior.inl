#include "Behavior.h"

bool jkxNPC::RunBehaviorJK3MP( ) {
	const bool				wampa = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "wampa" );
	const jkx::arenaOrder_t order =
		jkx::ArenaOrderJK3MP( wampa, spawnArgs.GetInt( "spawnflags" ), GetEnemy( ) != NULL );
	if ( order == jkx::arenaOrder_t::Default ) {
		if ( spawnArgs.FindKey( "searchHome" ) ) {
			EndSearch( "bs_default" );
		}
		return false;
	}
	if ( order == jkx::arenaOrder_t::Cinematic ) {
		if ( !CinematicOrder( ) ) {
			spawnArgs.Set( "behavior", "bs_cinematic" );
			SetState( "State_WaitOrder" );
		}
		return true;
	}
	const bool search = order == jkx::arenaOrder_t::Search;
	if ( !spawnArgs.FindKey( "searchHome" ) ) {
		const int home = SearchNode( -1 );
		if ( home < 0 ) {
			// A marker-only graph can still be waiting for CalculatePaths.
			// Enemy checks do not require a valid home node.
			if ( search ) {
				CheckClassicEnemyJK3MP( );
			} else if ( spawnArgs.GetBool( "look_for_enemies", "1" ) ) {
				CheckEnemyJK3MP( );
			}
			return !GetEnemy( );
		}
		StopMove( MOVE_STATUS_DONE );
		spawnArgs.Set( "behavior", search ? "bs_search" : "bs_wander" );
		SearchStart( home );
		SetState( "State_WaitOrder" );
	}
	// The native wait state also services this order. nextSearchThink
	// prevents a second decision when both paths run in the same frame.
	UpdateWaypointOrder( );
	if ( !search && spawnArgs.GetBool( "look_for_enemies", "1" ) && CheckEnemyJK3MP( ) ) {
		lookForNewEnemyJK3MP = gameLocal.time + 5000 + gameLocal.random.RandomInt( 10001 );
		EndSearch( "bs_default" );
	}
	return !GetEnemy( );
}
