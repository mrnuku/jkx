// Copyright (C) 2026 JKX
#include "Squad.h"
#include "Group.h"
#include "Infantry.h"
#include "../../ai/AlertEvents.h"
#include "../../ai/SquadTactics.h"
#include "../../sp/ai/CombatPoint.inl"

static idCVar d_asynchronousGroupAI( "d_asynchronousGroupAI", "0", CVAR_GAME | CVAR_CHEAT | CVAR_BOOL,
									 "Run one Academy arena squad member's orders per turn" );

namespace jkx {
bool SquadRouteJK3MP( jkxNPC &actor, const idVec3 &destination, idEntity *target ) {
	idEntity *blocker = NULL;
	if ( ClearPathToGoalJK3MP( actor, destination, target, blocker ) ) {
		return true;
	}
	// Probe a distinct route so an unsuccessful candidate does not redirect
	// the mover or replace failed-edge state on its current route.
	arenaRoute_t route;
	route.instance = actor.GetInstance( );
	route.target   = target ? gameLocal.GetSpawnId( target ) : -1;
	idVec3 next;
	return FollowRouteJK3MP( actor, destination, target, route, next ) == routeResult_t::Step;
}

static void OrderJK3MP( jkxNPC &actor, jk2::squadState_t state ) {
	idDict &args = actor.spawnArgs;
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf(
			"JKX_SQUAD_ORDER t=%d actor=%s old=%d state=%d track=%d point=%d failed=%d stick=%d roam=%d\n",
			gameLocal.time, actor.GetName( ), args.GetInt( "squadState" ), static_cast<int>( state ),
			state == jk2::squadState_t::SCOUT && args.GetBool( "trackLastSpot" ), args.GetInt( "cp_point" ),
			args.GetInt( "cp_failed" ), args.GetInt( "stick" ), args.GetInt( "roamTime" ) );
	}
	SetSquadStateJK3MP( actor, static_cast<int>( state ) );
	args.SetBool( "infantryScout", state == jk2::squadState_t::SCOUT );
	if ( state != jk2::squadState_t::SCOUT ) {
		args.Delete( "trackLastSpot" );
		args.Delete( "trackPosition" );
		args.Delete( "trackSpeech" );
	}
}
}

// ST_Commander in codemp retained Outcast's contact windows, temporary
// goals and direct hunt. Academy SP uses a different steering contract.
void jkxNPC::SquadOrdersJK3MP( jk2::squad_t &group ) {
	using namespace jk2;
	idEntityPtr<idEntity> opponent;
	opponent.SetSpawnId( group.enemySpawnId );
	idEntity *target = opponent.GetEntity( );
	const int count	 = group.members.Num( );
	if ( !target || !target->IsType( idActor::Type ) || count == 0 || target->GetInstance( ) != GetInstance( ) ) {
		return;
	}
	const int				  now	   = gameLocal.time;
	const jkx::enemyContact_t contact  = jkx::SquadEnemyContact( now, group.lastSeenEnemyTime, false );
	const bool				  dissolve = contact == jkx::enemyContact_t::DISSOLVE;
	idEntityPtr<idEntity>	  officer;
	officer.SetSpawnId( group.commanderSpawnId );
	const int rank	= officer.GetEntity( ) ? officer.GetEntity( )->spawnArgs.GetInt( "rank" ) : 0;
	int		  first = 0;
	int		  end	= count;
	if ( !dissolve && d_asynchronousGroupAI.GetBool( ) ) {
		group.activeMemberNum = jkx::NextSquadMemberJK3MP( group.activeMemberNum, count );
		first				  = group.activeMemberNum;
		end					  = first + 1;
	}
	bool runner = group.stateCounts[ static_cast<int>( squadState_t::SCOUT ) ] ||
				  group.stateCounts[ static_cast<int>( squadState_t::TRANSITION ) ] ||
				  group.stateCounts[ static_cast<int>( squadState_t::RETREAT ) ];
	for ( int i = first; i < end; i++ ) {
		jkxNPC *member = jkx::GroupMemberJK3MP( group, i );
		if ( !member || member->GetEnemy( ) != target || member->aifl.scripted || member->WaitingForOrder( ) ||
			 member->ForcedMarch( ) || member->GetInstance( ) != GetInstance( ) ||
			 ( member->move.goalEntity && member->move.moveCommand != MOVE_TO_ENEMY &&
			   member->move.goalEntity.GetSpawnId( ) != member->spawnArgs.GetInt( "cp_point" ) ) ) {
			continue;
		}
		idDict &args = member->spawnArgs;
		if ( dissolve ) {
			if ( args.GetBool( "chaseEnemies", "1" ) ) {
				member->ReleaseCombatPoint( );
				member->StopMove( MOVE_STATUS_DONE );
				jkx::OrderJK3MP( *member, squadState_t::IDLE );
				member->ClearEnemy( false );
				// NPC_BSSearchStart prefers the opponent's reachable node.
				// Without a local node the trooper returns to its default patrol.
				const int own = member->SearchNode( -1 );
				if ( own >= 0 ) {
					jkx::arenaRoute_t route;
					route.instance = member->GetInstance( );
					route.target   = group.enemySpawnId;
					idVec3	   next;
					const bool connected = jkx::FollowRouteJK3MP( *member, target->GetPhysics( )->GetOrigin( ), target,
																  route, next ) == jkx::routeResult_t::Step;
					member->ActivateOrderJK3MP( "bs_search" );
					member->SearchStart( connected && route.to >= 0 ? route.to : own );
				} else {
					member->ActivateOrderJK3MP( "bs_default" );
				}
			}
			continue;
		}
		if ( !jkx::TimerDone( args, "flee", now ) || args.GetBool( "no_groups" ) ) {
			continue;
		}
		if ( rank < RANK_ENSIGN &&
			 member->DangerJK3MP( jkx::CheckAlertEvents( *member, -1, jkx::alertLevel_t::DANGER, false ), true ) ) {
			continue;
		}
		const jkx::weapon_t weapon = jkxWeaponFire::Equipped( *member );
		if ( !args.GetBool( "chaseEnemies", "1" ) || weapon == jkx::weapon_t::WP_NONE || !member->CanMove( ) ) {
			continue;
		}
		const squadState_t state   = static_cast<squadState_t>( args.GetInt( "squadState" ) );
		const bool		   point   = args.GetInt( "cp_point" ) != 0;
		const bool		   roaming = jkx::TimerDone( args, "roamTime", now );
		const bool		   exposed = jkx::TimerDone( args, "hideTime", now );
		const float distance = ( member->physicsObj.GetOrigin( ) - target->GetPhysics( )->GetOrigin( ) ).LengthSqr( );
		bool		retreat	 = false;
		bool		approach = false;
		int			flags	 = CP_ANY;
		if ( state != squadState_t::RETREAT ) {
			if ( roaming && exposed && member->health > 10 && !member->SharesPVS( *target ) ) {
				flags = CP_CLEAR | CP_COVER;
			} else if ( args.GetBool( "underFire" ) ) {
				flags =
					UnderFirePointFlags( jkxWeaponFire::Equipped( *target ), distance, member->health, rank, retreat );
			} else if ( jkx::AvoidCloseThreatJK3MP( member->SharesPVS( *target ), state == squadState_t::TRANSITION,
													jkx::InfantryRocketUnsafeJK3MP( weapon, distance ), exposed,
													jkx::HasActiveSaber( *target ), distance ) ) {
				flags = CP_AVOID_ENEMY | CP_CLEAR | CP_AVOID;
			}
		}
		args.Delete( "underFire" );
		if ( !flags && point && runner ) {
			if ( args.GetBool( "cp_arrived" ) ) {
				args.Delete( "duck" );
				args.Delete( "attackDelay" );
			}
			continue;
		}
		if ( !flags && state == squadState_t::SCOUT ) {
			// Do not renew stick on an outstanding temporary goal.
			continue;
		}
		if ( !flags && contact == jkx::enemyContact_t::SCOUT ) {
			// Only the first scout calls the chase. Save the cue until the
			// mover can actually take the route, after the stick delay.
			args.SetBool( "trackSpeech", !group.stateCounts[ static_cast<int>( squadState_t::SCOUT ) ] );
			args.SetInt( "attackDelay", now + DecisionDelay( 1000, 2000 ) );
			const int stick = now + DecisionDelay( 500, 1500 );
			args.SetInt( "stick", stick );
			args.Delete( "stand" );
			args.SetInt( "scoutTime", stick + DecisionDelay( 5000, 10000 ) );
			member->ReleaseCombatPoint( );
			args.SetBool( "trackLastSpot", true );
			args.SetVector( "trackPosition", group.enemyLastSeenPos - jkx::ArenaSenseOrigin( *target ) +
												 target->GetPhysics( )->GetOrigin( ) );
			jkx::OrderJK3MP( *member, squadState_t::SCOUT );
			runner = true;
			continue;
		}
		if ( !flags ) {
			if ( now - group.lastClearShotTime > 5000 ) {
				if ( !jkx::ApproachEnemyJK3MP( now - group.lastClearShotTime, roaming ) || DecisionDelay( 0, count ) ) {
					continue;
				}
				approach = true;
			} else if ( point ) {
				if ( !roaming ) {
					continue;
				}
				if ( i == 0 && group.morale >= count ) {
					if ( group.morale > count && !DecisionDelay( 0, 4 ) ) {
						flags = CP_CLEAR | CP_COVER | CP_FLANK | CP_APPROACH_ENEMY;
					} else {
						args.SetInt( "roamTime", now + DecisionDelay( 2000, 5000 ) );
						args.SetInt( "stick", now + DecisionDelay( 2000, 5000 ) );
						args.SetInt( "duck", now + DecisionDelay( 3000, 4000 ) );
						jkx::OrderJK3MP( *member, squadState_t::POINT );
						continue;
					}
				} else if ( LastMemberApproaches( i, count, group.morale ) ) {
					approach = true;
				} else if ( i > 0 && i == count - 1 && group.morale < count ) {
					args.SetInt( "roamTime", now + DecisionDelay( 2000, 5000 ) );
					args.SetInt( "stick", now + DecisionDelay( 2000, 5000 ) );
					continue;
				} else if ( i > 0 && i < count - 1 && group.morale >= count && DecisionDelay( 0, 4 ) ) {
					args.SetInt( "stick", now + DecisionDelay( 2000, 4000 ) );
					args.SetInt( "roamTime", now + DecisionDelay( 2000, 4000 ) );
					continue;
				}
			}
			if ( approach ) {
				args.SetInt( "attackDelay", now + DecisionDelay( 250, 500 ) );
				const int stick = now + DecisionDelay( 1000, 2000 );
				args.SetInt( "stick", stick );
				args.Delete( "stand" );
				args.SetInt( "scoutTime", stick + DecisionDelay( 5000, 10000 ) );
				member->ReleaseCombatPoint( );
				flags = CP_CLEAR | CP_CLOSEST;
			} else if ( !flags ) {
				const bool imperial =
					officer.GetEntity( ) == member && !idStr::Icmp( args.GetString( "npc_class" ), "imperial" );
				flags = SquadPointFlags( imperial, group.morale, count, gameLocal.random );
				if ( group.morale < 0 && !imperial ) {
					flags &= ~CP_CLEAR;
				}
			}
		}
		if ( args.GetBool( "cover_nearest" ) ) {
			flags &= ~( CP_FLANK | CP_APPROACH_ENEMY | CP_CLOSEST );
			flags |= CP_NEAREST;
		}
		if ( args.GetInt( "cp_point" ) ) {
			flags |= CP_AVOID;
		}
		if ( jkx::HasActiveSaber( *target ) ) {
			flags |= CP_AVOID_ENEMY;
		}
		if ( args.GetInt( "cp_retry" ) > now && !approach ) {
			continue;
		}
		args.SetInt( "squadPointFlags", flags );
		int		  cost = 0;
		idEntity *goal = member->FindCombatPoint( *target, cost );
		args.Delete( "squadPointFlags" );
		idVec3 destination;
		int	   area;
		if ( goal && goal->GetInstance( ) == GetInstance( ) &&
			 member->RouteToFreePoint( *goal, destination, area, cost ) &&
			 member->StartMove( MOVE_TO_POSITION, destination, area, goal, NULL, 8 ) &&
			 jkx::ReserveCombatPoint( *member, *goal, target ) ) {
			args.Delete( "cp_arrived" );
			// ST_CheckMoveState replaces the in-transit deadline with a
			// finite one at the first movement evaluation.
			args.SetInt( "roamTime", idMath::INT_MAX );
			args.SetInt( "verifyCP", now + DecisionDelay( 1000, 3000 ) );
			jkx::OrderJK3MP( *member, retreat ? squadState_t::RETREAT : squadState_t::TRANSITION );
			runner = true;
		} else if ( approach ) {
			// ST_HuntEnemy leaves attackDelay alone so repeated failed
			// approaches do not prevent firing forever.
			const int stick = now + DecisionDelay( 250, 1000 );
			args.SetInt( "stick", stick );
			args.SetInt( "scoutTime", stick + DecisionDelay( 5000, 10000 ) );
			args.SetBool( "trackLastSpot", false );
			jkx::OrderJK3MP( *member, squadState_t::SCOUT );
		} else {
			args.SetInt( "cp_retry", now + 500 );
		}
	}
	if ( dissolve ) {
		group.enemySpawnId = 0;
	}
}

bool jkxNPC::TransferMoveGoalJK3MP( jkxNPC &other ) {
	if ( &other == this || other.GetInstance( ) != GetInstance( ) || other.health <= 0 || !other.CanMove( ) ||
		 other.ForcedMarch( ) || !other.spawnArgs.GetBool( "chaseEnemies", "1" ) ||
		 !jkx::TimerDone( other.spawnArgs, "flee", gameLocal.time ) ||
		 ( other.move.goalEntity && other.move.moveCommand != MOVE_TO_ENEMY &&
		   other.move.goalEntity.GetSpawnId( ) != other.spawnArgs.GetInt( "cp_point" ) ) ) {
		return false;
	}
	const jk2::squad_t *group	= jkx::CurrentSquadJK3MP( *this );
	const bool			blocked = move.fl.blocked || physicsObj.GetMoveResult( ) == MM_BLOCKED;
	const bool scripted = aifl.scripted || WaitingForOrder( ) || other.aifl.scripted || other.WaitingForOrder( );
	if ( !jkx::PassSquadGoalJK3MP( blocked, scripted, group && group == jkx::CurrentSquadJK3MP( other ),
								   GetEnemy( ) && GetEnemy( ) == other.GetEnemy( ) ) ) {
		return false;
	}
	if ( spawnArgs.GetInt( "cp_point" ) ) {
		idEntityPtr<idEntity> ref;
		ref.SetSpawnId( spawnArgs.GetInt( "cp_point" ) );
		idEntity *point = ref.GetEntity( );
		idVec3	  destination;
		if ( !point || point->GetInstance( ) != GetInstance( ) || !jkx::OwnsCombatPoint( *this, *point ) ||
			 !other.CombatPointDestination( *point, destination ) ) {
			return false;
		}
		const int area = other.aas ? other.PointReachableAreaNum( destination ) : 0;
		if ( other.aas ) {
			aasPath_t	 path;
			const idVec3 origin = other.physicsObj.GetOrigin( );
			const int	 from	= other.PointReachableAreaNum( origin );
			if ( !from || !area || !other.PathToGoal( path, from, origin, area, destination ) ) {
				return false;
			}
		} else if ( !jkx::SquadRouteJK3MP( other, destination, point ) ) {
			return false;
		}
		if ( !other.StartMove( MOVE_TO_POSITION, destination, area, point, NULL, 8 ) ) {
			return false;
		}
		// Commit only after the receiving mover has a viable route.
		// ReleaseCombatPoint compares both spawn IDs before clearing a claim.
		const int pointId = gameLocal.GetSpawnId( point );
		other.ReleaseCombatPoint( );
		point->spawnArgs.SetInt( "cp_occupant", gameLocal.GetSpawnId( &other ) );
		other.spawnArgs.SetInt( "cp_point", pointId );
		other.spawnArgs.SetInt( "cp_enemy", gameLocal.GetSpawnId( GetEnemy( ) ) );
		jkx::FailCombatPoint( *this );
		other.spawnArgs.Delete( "cp_arrived" );
	} else if ( spawnArgs.GetBool( "infantryScout" ) ) {
		const bool	 tracking	 = spawnArgs.GetBool( "trackLastSpot" );
		const idVec3 destination = spawnArgs.GetVector( "trackPosition" );
		const bool	 accepted =
			tracking ? ( other.aas ? other.MoveTo( destination, 16 )
								   : jkx::SquadRouteJK3MP( other, destination, NULL ) &&
										 other.StartMove( MOVE_TO_POSITION, destination, 0, NULL, NULL, 16 ) )
					 : other.MoveToEnemy( );
		if ( !accepted ) {
			return false;
		}
		other.ReleaseCombatPoint( );
		other.spawnArgs.SetBool( "trackLastSpot", tracking );
		other.spawnArgs.SetVector( "trackPosition", destination );
	} else {
		return false;
	}
	// ST_TransferTimers reads "scout", but writes and clears "scoutTime".
	const char *const timers[] = { "attackDelay", "duck", "stick", "scoutTime", "roamTime", "stand" };
	for ( const char *timer : timers ) {
		other.spawnArgs.SetInt( timer, spawnArgs.GetInt( idStr::Cmp( timer, "scoutTime" ) ? timer : "scout" ) );
		spawnArgs.Delete( timer );
	}
	jkx::OrderJK3MP( other, static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) ) );
	spawnArgs.SetInt( "stand", gameLocal.time + DecisionDelay( 1000, 3000 ) );
	jkx::OrderJK3MP( *this, jk2::squadState_t::STAND_AND_SHOOT );
	StopMove( MOVE_STATUS_DONE );
	return true;
}

void jkxNPC::HoldPositionJK3MP( ) {
	if ( aifl.scripted || WaitingForOrder( ) ) {
		return;
	}
	if ( spawnArgs.GetInt( "squadState" ) == int( jk2::squadState_t::RETREAT ) ) {
		spawnArgs.Delete( "flee" );
	}
	spawnArgs.SetInt( "verifyCP", gameLocal.time + DecisionDelay( 1000, 3000 ) );
	jkx::FailCombatPoint( *this );
	StopMove( MOVE_STATUS_DONE );
	jkx::OrderJK3MP( *this, jk2::squadState_t::STAND_AND_SHOOT );
}

void jkxNPC::CheckScoutArrivalJK3MP( bool visible, bool clear, bool recovering ) {
	const int  now	   = gameLocal.time;
	const bool scout   = spawnArgs.GetBool( "infantryScout" );
	const int  pointId = spawnArgs.GetInt( "cp_point" );
	if ( !scout && !pointId ) {
		const jk2::squadState_t order = static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) );
		// ST_CheckMoveState drops a runner whose goal vanished. A weapon
		// pickup can also own TRANSITION without reserving a combat point.
		if ( !move.goalEntity && !spawnArgs.FindKey( "weaponGoalJK3MP" ) && !spawnArgs.GetBool( "fleeUnarmed" ) &&
			 ( order == jk2::squadState_t::RETREAT || order == jk2::squadState_t::TRANSITION ) ) {
			jkx::OrderJK3MP( *this, jk2::squadState_t::STAND_AND_SHOOT );
		}
		return;
	}
	idEntity			 *target = GetEnemy( );
	idEntityPtr<idEntity> ref;
	ref.SetSpawnId( pointId );
	idEntity *point = ref.GetEntity( );
	// A lone trooper can reach cover without belonging to a chase group.
	const bool retreating = point && spawnArgs.GetInt( "squadState" ) == int( jk2::squadState_t::RETREAT );
	if ( !target ||
		 ( !retreating && ( !jkx::CurrentSquadJK3MP( *this ) || !spawnArgs.GetBool( "chaseEnemies", "1" ) ) ) ||
		 ( pointId && ( !point || !jkx::OwnsCombatPoint( *this, *point ) || point->GetInstance( ) != GetInstance( ) ||
						spawnArgs.GetInt( "cp_enemy" ) != gameLocal.GetSpawnId( target ) ) ) ) {
		ReleaseCombatPoint( );
		if ( scout && !WaitingForOrder( ) && !aifl.scripted ) {
			StopMove( MOVE_STATUS_DONE );
		}
		jkx::OrderJK3MP( *this, jk2::squadState_t::IDLE );
		return;
	}
	if ( aifl.scripted || WaitingForOrder( ) || recovering || !CanMove( ) ||
		 ( scout && !jkx::TimerDone( spawnArgs, "stick", now ) ) ) {
		return;
	}
	const jk2::squadState_t state		= static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) );
	const bool				tracking	= scout && spawnArgs.GetBool( "trackLastSpot" );
	idVec3					destination = spawnArgs.GetVector( "trackPosition" );
	if ( point ) {
		if ( !CombatPointDestination( *point, destination ) ) {
			HoldPositionJK3MP( );
			return;
		}
		if ( spawnArgs.GetBool( "cp_arrived" ) ) {
			if ( state == jk2::squadState_t::POINT && jkx::TimerDone( spawnArgs, "stick", now ) ) {
				jkx::OrderJK3MP( *this, jk2::squadState_t::STAND_AND_SHOOT );
			}
			if ( !jkx::TimerDone( spawnArgs, "verifyCP", now ) ||
				 ( physicsObj.GetOrigin( ) - destination ).LengthSqr( ) <= Square( 64.0f ) ) {
				return;
			}
			spawnArgs.Delete( "cp_arrived" );
			jkx::OrderJK3MP( *this, jk2::squadState_t::TRANSITION );
		}
	}
	const bool	temporary = point || tracking;
	const bool	reached	  = temporary && ReachedPos( destination, MOVE_TO_POSITION, 16 );
	const float distance  = ( jkx::ArenaSenseOrigin( *target ) - jkx::OutcastActorOrigin( *this ) ).LengthSqr( );
	if ( point ? reached : jkx::ArrivedJK3MP( tracking, reached, visible, clear, distance ) ) {
		jk2::squadState_t next = jk2::squadState_t::STAND_AND_SHOOT;
		if ( point ) {
			spawnArgs.SetBool( "cp_arrived", true );
			const bool retreat = state == jk2::squadState_t::RETREAT;
			if ( retreat ) {
				spawnArgs.SetInt( "duck", now + Max( 0, spawnArgs.GetInt( "max_health" ) - health ) * 100 );
				spawnArgs.Delete( "flee" );
				next = jk2::squadState_t::COVER;
			}
			spawnArgs.SetInt( "hideTime",
							  now + ( retreat ? DecisionDelay( 3000, 7000 ) : DecisionDelay( 2000, 4000 ) ) );
		}
		if ( temporary ) {
			spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 250, 500 ) );
			spawnArgs.SetInt( "roamTime", now + DecisionDelay( 1000, 4000 ) );
		}
		StopMove( MOVE_STATUS_DONE );
		jkx::OrderJK3MP( *this, next );
		return;
	}
	const bool collision = physicsObj.GetMoveResult( ) == MM_BLOCKED && move.fl.moving && move.startTime < now;
	if ( collision || move.fl.blocked ) {
		idEntity  *blocker	   = collision ? physicsObj.GetSlideMoveEntity( ) : move.obstacle.GetEntity( );
		const bool transferred = blocker && blocker != target && blocker->IsType( jkxNPC::Type ) &&
								 TransferMoveGoalJK3MP( *static_cast<jkxNPC *>( blocker ) );
		if ( jkx::HoldPositionJK3MP( blocker == target, move.fl.blocked, transferred ) ) {
			HoldPositionJK3MP( );
			return;
		}
		if ( transferred ) {
			return;
		}
	}
	if ( temporary ) {
		spawnArgs.SetInt( "roamTime", now + DecisionDelay( 4000, 8000 ) );
	}
	if ( move.fl.moving && ( point		? move.goalEntity.GetSpawnId( ) == pointId
							 : tracking ? move.moveCommand == MOVE_TO_POSITION && move.moveDest.Compare( destination )
										: move.moveCommand == MOVE_TO_ENEMY ) ) {
		return;
	}
	bool started;
	if ( !temporary ) {
		started = MoveToEnemy( );
	} else if ( !aas ) {
		started = jkx::SquadRouteJK3MP( *this, destination, point ) &&
				  StartMove( MOVE_TO_POSITION, destination, 0, point, NULL, point ? 8 : 16 );
	} else if ( point ) {
		const int area = PointReachableAreaNum( destination );
		started		   = area && StartMove( MOVE_TO_POSITION, destination, area, point, NULL, 8 );
	} else {
		started = MoveTo( destination, 16 );
	}
	if ( !started ) {
		HoldPositionJK3MP( );
	} else if ( tracking && spawnArgs.GetBool( "trackSpeech" ) ) {
		spawnArgs.Delete( "trackSpeech" );
		jkxNPC	  *chief	= jkx::InvestigationCommanderJK3MP( *this );
		const bool imperial = chief && !idStr::Icmp( chief->spawnArgs.GetString( "npc_class" ), "imperial" );
		jkx::InvestigationSpeechJK3MP( imperial && !DecisionDelay( 0, 3 ) ? *chief : *this, "snd_chase", 3 );
	}
}
