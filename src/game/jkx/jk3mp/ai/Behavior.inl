// Copyright (C) 2026 JKX
#include "Behavior.h"

namespace jkx {

// NPC_ExecuteBState suppresses both attack buttons after dispatch. The
// native weapon calls fire immediately, so check before committing a shot.
static bool ProtectedTargetJK3MP( const jkxNPC &actor, const idEntity &target ) {
	return ProtectedOrderJK3MP( target.spawnArgs.GetBool( "no_npc_shots" ), ArenaNPCSide( actor ) == npcTeamMP_t::Enemy,
								target.IsType( jkxNPC::Type ), target.spawnArgs.GetInt( "surrenderTime" ),
								gameLocal.time, target.spawnArgs.GetBool( "forced_march" ) );
}

} // namespace jkx

static int OrderIndexJK3MP( const char *name ) {
	int requested = 1;
	for ( ; requested < NumBehaviorOrders; ++requested ) {
		if ( jkx::BehaviorSlotJK3MP( requested ) && !idStr::Icmp( name, behaviorOrders[ requested ] ) ) {
			break;
		}
	}
	return requested == NumBehaviorOrders ? 0 : requested;
}

bool jkxNPC::ActivateOrderJK3MP( const char *name ) {
	const int requested = OrderIndexJK3MP( name );
	if ( !requested ) {
		return false;
	}
	// G_ActivateBehavior clears the override but does not reset defaultBehavior.
	spawnArgs.Delete( "tempBehavior" );
	const int active = jkx::EffectiveOrderJK3MP( 1, requested, spawnArgs.GetInt( "defaultBehavior", "1" ) );
	spawnArgs.SetInt( "baseBehavior", active );
	return ApplyOrderJK3MP( active, false );
}

void jkxNPC::SetOrderJK3MP( const char *field, const char *name ) {
	const int requested = OrderIndexJK3MP( name );
	if ( !requested ) {
		return;
	}
	const bool normal	 = !idStr::Icmp( field, "SET_BEHAVIOR_STATE" );
	int		   active	 = spawnArgs.GetInt( "baseBehavior", "1" );
	int		   temporary = spawnArgs.GetInt( "tempBehavior", "1" );
	int		   fallback	 = spawnArgs.GetInt( "defaultBehavior", "1" );
	if ( normal ) {
		if ( ( requested == 9 || requested == 10 ) && SearchNode( -1 ) < 0 ) {
			// A failed script search preserves both the old order and its override.
			return;
		}
		temporary = 1;
		active	  = requested;
		if ( requested == 1 ) {
			fallback = 1;
		}
		touchedGoalJK3MP = NULL;
	} else if ( !idStr::Icmp( field, "SET_TEMP_BSTATE" ) ) {
		temporary = requested;
	} else {
		fallback = requested;
		spawnArgs.SetInt( "defaultBehavior", fallback );
		if ( active != 1 || temporary != 1 ) {
			return;
		}
	}
	const int next = jkx::EffectiveOrderJK3MP( temporary, active, fallback );
	spawnArgs.SetInt( "baseBehavior", temporary == 1 ? next : active );
	spawnArgs.SetInt( "defaultBehavior", fallback );
	if ( temporary == 1 ) {
		spawnArgs.Delete( "tempBehavior" );
	} else {
		spawnArgs.SetInt( "tempBehavior", temporary );
	}
	ApplyOrderJK3MP( next, normal );
}

bool jkxNPC::ApplyOrderJK3MP( int requested, bool scripted ) {
	const bool wampa = !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "wampa" );
	const int  pickup = spawnArgs.GetInt( "weaponGoalJK3MP" );
	if ( pickup && move.goalEntity.GetSpawnId( ) == pickup ) {
		StopMove( MOVE_STATUS_DONE );
	}
	spawnArgs.Delete( "weaponGoalJK3MP" );
	spawnArgs.Delete( "fleeUnarmed" );
	spawnArgs.Delete( "fleeDanger" );
	const int  order = jkx::DispatchOrderJK3MP( requested, wampa );
	if ( order == 5 && !scripted ) {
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
		if ( spawnArgs.FindKey( "noClipPreviousMoveType" ) ) {
			// The scripted SET path moves through CustomMove, not the ordinary nav goal.
			return true;
		}
		UpdateGoalJK3MP( );
		if ( !move.goalEntity ) {
			physicsObj.SetLinearVelocity( vec3_origin );
		}
		return true;
	}
	if ( AdvanceFightOrder( ) ) {
		UpdateAdvanceFight( );
		return true;
	}
	if ( !idStr::Icmp( behavior, "bs_sleep" ) && SleepJK3MP( ) ) {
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
				if ( CheckClassicEnemyJK3MP( ) ) {
					const bool temporary = spawnArgs.GetBool( "temporarySearch" );
					EndSearch( "bs_hunt_and_kill" );
					if ( !temporary ) {
						RunAndShootJK3MP( );
					}
					return true;
				}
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
	// A persistent search executes RunAndShoot itself on acquisition.
	// Keep the default specialist from taking a second decision this command.
	return search || !GetEnemy( );
}
