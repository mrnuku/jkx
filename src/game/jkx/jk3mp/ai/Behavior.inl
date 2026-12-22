#include "Behavior.h"

bool jkxNPC::ActivateOrderJK3MP( const char *name ) {
	int requested = 1;
	for ( ; requested < NumBehaviorOrders; ++requested ) {
		if ( jkx::BehaviorSlotJK3MP( requested ) && !idStr::Icmp( name, behaviorOrders[ requested ] ) ) {
			break;
		}
	}
	if ( requested == NumBehaviorOrders ) {
		return false;
	}
	const bool wampa = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "wampa" );
	const int  order = jkx::DispatchOrderJK3MP( requested, wampa );
	if ( order == 5 ) {
		// G_ActivateBehavior only selects BS_NOCLIP. Q3_SetBState is the
		// separate operation that actually disables collision on a client.
		ClearWaypointOrder( );
		ClearJumpOrder( );
		CancelEvents( &AI_CheckRemoval );
		spawnArgs.Set( "behavior", behaviorOrders[ order ] );
		WakeUp( );
	} else {
		SetBehaviorOrder( order );
	}
	if ( WaitingForOrder( ) ) {
		SetState( "State_WaitOrder" );
	}
	return true;
}

bool jkxNPC::RunBehaviorJK3MP( bool waiting ) {
	const bool				wampa = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "wampa" );
	if ( CinematicOrder( ) ) {
		UpdateGoalJK3MP( );
		return true;
	}
	const char *behavior = spawnArgs.GetString( "behavior" );
	if ( !idStr::Icmp( behavior, "bs_noclip" ) ) {
		UpdateGoalJK3MP( );
		if ( !move.goalEntity ) {
			physicsObj.SetLinearVelocity( vec3_origin );
		}
		return true;
	}
	if ( !wampa && waiting && !spawnArgs.FindKey( "searchHome" ) ) {
		return true;
	}
	const jkx::arenaOrder_t order =
		wampa ? jkx::ArenaOrderJK3MP( true, spawnArgs.GetInt( "spawnflags" ) & ~32, GetEnemy( ) != NULL )
		: !idStr::Icmp( behavior, "bs_search" ) ? jkx::arenaOrder_t::Search
		: !idStr::Icmp( behavior, "bs_wander" ) ? jkx::arenaOrder_t::Wander
												: jkx::arenaOrder_t::Default;
	if ( order == jkx::arenaOrder_t::Default ) {
		if ( spawnArgs.FindKey( "searchHome" ) ) {
			EndSearch( "bs_default" );
		}
		return false;
	}
	const bool search = order == jkx::arenaOrder_t::Search;
	if ( !spawnArgs.FindKey( "searchHome" ) ) {
		const int home = SearchNode( -1 );
		if ( home < 0 ) {
			// A marker-only graph can still be waiting for CalculatePaths.
			// Enemy checks do not require a valid home node.
			if ( search ) {
				CheckClassicEnemyJK3MP( );
			} else if ( spawnArgs.GetBool( "look_for_enemies", "1" ) && CheckEnemyJK3MP( ) && wampa ) {
				BeastRoarJK3MP( false );
				lookForNewEnemyJK3MP = gameLocal.time + 5000 + gameLocal.random.RandomInt( 10001 );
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
		if ( wampa ) {
			BeastRoarJK3MP( false );
		}
		lookForNewEnemyJK3MP = gameLocal.time + 5000 + gameLocal.random.RandomInt( 10001 );
		EndSearch( "bs_default" );
	}
	return !GetEnemy( );
}
