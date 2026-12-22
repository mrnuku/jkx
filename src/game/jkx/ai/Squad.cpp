#include "../../Game_local.h"
#include "../gamesys/Timer.h"
#include "NPC.h"
#include "Stormtrooper.h"
#include "ImperialProbe.h"
#include "Interrogator.h"
#include "Sentry.h"
#include "../../../aas/AASFile.h"
#include "Waypoints.h"
#include "../weapon/SaberBlade.h"
#include "Squad.h"
#include "SquadTactics.h"
#include "../sp/ai/Companion.h"
#include "../weapon/WeaponFire.h"
#include "../OutcastRandom.h"

namespace jk2 {
namespace {
squad_t groups[ 32 ];
int		refreshFrame = -1;

idEntity *Resolve( int spawnId ) {
	idEntityPtr<idEntity> reference;
	return reference.SetSpawnId( spawnId ) ? reference.GetEntity( ) : NULL;
}

bool Eligible( const jkxNPC &actor ) {
	if ( jkx::GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP ) {
		const jkx::weapon_t weapon = jkxWeaponFire::Equipped( actor );
		if ( weapon == jkx::weapon_t::WP_TUSKEN_STAFF || weapon == jkx::weapon_t::WP_TUSKEN_RIFLE ||
			 !idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "bobafett" ) ||
			 actor.spawnArgs.GetInt( "jetPackTime" ) ) {
			return false;
		}
	}
	// The specialized flying droids have their own AI and do not join infantry squads.
	const char *const excluded[] = { "atst",		 "probe",		"seeker", "remote", "sentry",
									 "interrogator", "minemonster", "howler", "mark1",	"mark2" };
	const char		 *npcClass	 = actor.spawnArgs.GetString( "npc_class" );
	for ( const char *name : excluded ) {
		if ( !idStr::Icmp( npcClass, name ) ) {
			return false;
		}
	}
	return !actor.IsType( jkxImperialProbe::Type ) && !actor.IsType( jkxInterrogator::Type ) &&
		   !actor.IsType( jkxSentry::Type ) && actor.health > 0 && !actor.IsHidden( ) &&
		   !actor.spawnArgs.GetBool( "no_groups" ) && actor.spawnArgs.GetInt( "mind_trick_until" ) <= gameLocal.time &&
		   jkx::TimerDone( actor.spawnArgs, "interrogating", gameLocal.time ) &&
		   AllowsSquadWeapon( jkxWeaponFire::Equipped( actor ) );
}

void Refresh( squad_t &group ) {
	if ( !group.members.Num( ) ) {
		return;
	}
	idEntity *target = Resolve( group.enemySpawnId );
	if ( !target || target->health <= 0 ) {
		group.members.Clear( );
		return;
	}
	const bool	validate = gameLocal.time >= group.memberValidateTime;
	pvsHandle_t pvs;
	if ( validate ) {
		group.memberValidateTime = gameLocal.time + 500 + jk2::RandomInteger( gameLocal.random, 2001 );
		pvs					 = gameLocal.pvs.SetupCurrentPVS( target->GetPVSAreas( ), target->GetNumPVSAreas( ) );
	}
	memset( group.stateCounts, 0, sizeof( group.stateCounts ) );
	group.commanderSpawnId = 0;
	group.morale	= group.moraleAdjust + EnemyMorale( target->health, jkxWeaponFire::Equipped( *target ) );
	int rank		= -1;
	for ( int i = 0; i < group.members.Num( ); ) {
		idEntity		*entity = Resolve( group.members[ i ] );
		jkxNPC			*actor	= entity && entity->IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( entity ) : NULL;
		if ( !actor || actor->health <= 0 ||
			 ( validate && ( !Eligible( *actor ) || actor->team != group.team ||
							 ( actor->GetEnemy( ) ? actor->GetEnemy( ) != target
												  : !gameLocal.pvs.InCurrentPVS( pvs, actor->GetPVSAreas( ),
																				 actor->GetNumPVSAreas( ) ) ) ) ) ) {
			if ( actor && actor->health <= 0 ) {
				group.moraleAdjust -= actor->spawnArgs.GetInt( "rank" );
			}
			if ( i < group.activeMemberNum ) {
				--group.activeMemberNum;
			}
			group.members.RemoveIndex( i );
			continue;
		}
		const int memberRank = actor->spawnArgs.GetInt( "rank" );
		const int state		 = actor->spawnArgs.GetInt( "squadState" );
		if ( state >= 0 && state < static_cast<int>( squadState_t::COUNT ) ) {
			++group.stateCounts[ state ];
		}
		group.morale += memberRank < 2 ? 1 : memberRank;
		if ( memberRank > rank ) {
			rank			= memberRank;
			group.commanderSpawnId = group.members[ i ];
		}
		++i;
	}
	if ( validate ) {
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	if ( gameLocal.time > group.moraleDebounce ) {
		group.moraleAdjust += group.moraleAdjust > 0 ? -1 : ( group.moraleAdjust < 0 ? 1 : 0 );
		group.moraleDebounce = gameLocal.time + 1000;
	}
}
}

int CurrentSquadSize( const idEntity &actor ) {
	const int id = gameLocal.GetSpawnId( &actor );
	for ( const squad_t &group : groups ) {
		if ( group.members.FindIndex( id ) >= 0 ) {
			return group.members.Num( );
		}
	}
	return 0;
}

squad_t *CombatSquad( jkxNPC &self ) {
	idEntity *target = self.GetEnemy( );
	if ( !target || !target->IsType( idActor::Type ) || !Eligible( self ) ) {
		return NULL;
	}
	const int id		= gameLocal.GetSpawnId( &self );
	const int targetId	= gameLocal.GetSpawnId( target );
	squad_t	 *available = NULL;
	squad_t	 *matching	= NULL;
	if ( refreshFrame != gameLocal.framenum ) {
		refreshFrame = gameLocal.framenum;
		for ( squad_t &group : groups ) {
			Refresh( group );
		}
	}
	for ( squad_t &group : groups ) {
		if ( group.members.FindIndex( id ) >= 0 ) {
			if ( group.enemySpawnId == targetId && group.team == self.team ) {
				return &group;
			}
			group.members.Remove( id );
			group.memberValidateTime = 0;
		}
		if ( !available && !group.members.Num( ) ) {
			available = &group;
		} else if ( !matching && group.members.Num( ) && group.enemySpawnId == targetId && group.team == self.team &&
					group.members.Num( ) < group.members.Max( ) ) {
			matching = &group;
		}
	}
	const bool creating = !matching;
	if ( creating ) {
		if ( !available ) {
			return NULL;
		}
		matching				 = available;
		matching->enemySpawnId		 = targetId;
		matching->team			 = self.team;
		matching->enemyLastSeenPos	 = target->GetPhysics( )->GetOrigin( );
		matching->lastSeenEnemyTime	 = gameLocal.time;
		matching->lastClearShotTime	 = gameLocal.time;
		matching->nextDecision	 = gameLocal.time;
		matching->activeMemberNum	 = 0;
		matching->morale		 = 0;
		matching->moraleAdjust	 = 0;
		matching->moraleDebounce = 0;
		matching->commanderSpawnId	 = id;
		matching->memberValidateTime = gameLocal.time + 2000;
	}
	matching->members.Append( id );
	idEntity *commander = Resolve( matching->commanderSpawnId );
	if ( !commander || self.spawnArgs.GetInt( "rank" ) > commander->spawnArgs.GetInt( "rank" ) ) {
		matching->commanderSpawnId = id;
	}
	if ( creating ) {
		// AI_GetGroup collects same-enemy actors and unalerted actors in the
		// enemy's PVS. Joining never assigns an enemy to an unalerted member.
		const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( target->GetPVSAreas( ), target->GetNumPVSAreas( ) );
		idList<int>		  candidates;
		for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity; entity = entity->spawnNode.Next( ) ) {
			if ( entity != &self && entity->IsType( jkxNPC::Type ) ) {
				candidates.Append( entity->entityNumber );
			}
		}
		candidates.Sort( );
		for ( int i = 0; i < candidates.Num( ) && matching->members.Num( ) < matching->members.Max( ); ++i ) {
			jkxNPC *candidate = static_cast<jkxNPC *>( gameLocal.entities[ candidates[ i ] ] );
			if ( !Eligible( *candidate ) || candidate->team != self.team ||
				 ( candidate->GetEnemy( ) ? candidate->GetEnemy( ) != target
										  : !gameLocal.pvs.InCurrentPVS( pvs, candidate->GetPVSAreas( ),
																		 candidate->GetNumPVSAreas( ) ) ) ) {
				continue;
			}
			const int candidateId = gameLocal.GetSpawnId( candidate );
			bool	  grouped	  = false;
			for ( const squad_t &group : groups ) {
				if ( group.members.FindIndex( candidateId ) >= 0 ) {
					grouped = true;
					break;
				}
			}
			if ( !grouped ) {
				matching->members.Append( candidateId );
				if ( candidate->spawnArgs.GetInt( "rank" ) >
					 Resolve( matching->commanderSpawnId )->spawnArgs.GetInt( "rank" ) ) {
					matching->commanderSpawnId = candidateId;
				}
			}
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
		Refresh( *matching );
	}
	return matching;
}

void ClearSquads( ) {
	refreshFrame = -1;
	for ( squad_t &group : groups ) {
		group.members.Clear( );
	}
}

void SaveSquads( idSaveGame &save ) {
	for ( const squad_t &group : groups ) {
		save.WriteInt( group.members.Num( ) );
		if ( !group.members.Num( ) ) {
			continue;
		}
		save.WriteInt( group.enemySpawnId );
		save.WriteInt( group.commanderSpawnId );
		save.WriteInt( group.team );
		save.WriteInt( group.memberValidateTime );
		save.WriteInt( group.nextDecision );
		save.WriteInt( group.activeMemberNum );
		save.WriteInt( group.lastSeenEnemyTime );
		save.WriteInt( group.lastClearShotTime );
		save.WriteInt( group.morale );
		save.WriteInt( group.moraleAdjust );
		save.WriteInt( group.moraleDebounce );
		save.WriteVec3( group.enemyLastSeenPos );
		for ( int i = 0; i < group.members.Num( ); ++i ) {
			save.WriteInt( group.members[ i ] );
		}
	}
}

void RestoreSquads( idRestoreGame &save ) {
	ClearSquads( );
	for ( squad_t &group : groups ) {
		int count;
		save.ReadInt( count );
		if ( count < 0 || count > group.members.Max( ) ) {
			save.Error( "Invalid stormtrooper squad size %d", count );
			return;
		}
		if ( !count ) {
			continue;
		}
		save.ReadInt( group.enemySpawnId );
		save.ReadInt( group.commanderSpawnId );
		save.ReadInt( group.team );
		save.ReadInt( group.memberValidateTime );
		save.ReadInt( group.nextDecision );
		save.ReadInt( group.activeMemberNum );
		save.ReadInt( group.lastSeenEnemyTime );
		save.ReadInt( group.lastClearShotTime );
		save.ReadInt( group.morale );
		save.ReadInt( group.moraleAdjust );
		save.ReadInt( group.moraleDebounce );
		save.ReadVec3( group.enemyLastSeenPos );
		for ( int i = 0; i < count; ++i ) {
			int member;
			save.ReadInt( member );
			group.members.Append( member );
		}
	}
}
}

void jkxNPC::Commander( jk2::squad_t &group ) {
	if ( enemy.fl.visible ) {
		group.lastSeenEnemyTime = gameLocal.time;
		group.enemyLastSeenPos	= enemy.lastKnownPosition;
		spawnArgs.Delete( "enemyInPVSTime" );
	} else {
		// NPC_BSST_Attack refreshes personal sight time in PVS. The group still
		// needs actual sight, and the last clear firing point stays where it was.
		const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas( ), GetNumPVSAreas( ) );
		if ( gameLocal.pvs.InCurrentPVS( pvs, enemy.ent->GetPVSAreas( ), enemy.ent->GetNumPVSAreas( ) ) ) {
			spawnArgs.SetInt( "enemyInPVSTime", gameLocal.time );
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	if ( DebugActions( ) && gameLocal.time >= spawnArgs.GetInt( "squadReportTime" ) ) {
		idEntityPtr<idEntity> commander;
		commander.SetSpawnId( group.commanderSpawnId );
		gameLocal.Printf( "ST_SQUAD t=%d actor=%s enemy=%s visible=%d commander=%s rank=%d members=%d morale=%d "
						  "goal=%s state=%d point=%d lastSeen=%d clearShot=%d\n",
						  gameLocal.time, GetName( ), enemy.ent->GetName( ), int( enemy.fl.visible ),
						  commander.GetEntity( ) ? commander.GetEntity( )->GetName( ) : "none",
						  spawnArgs.GetInt( "rank" ), group.members.Num( ), group.morale,
						  move.goalEntity.GetEntity( ) ? move.goalEntity.GetEntity( )->GetName( ) : "none",
						  spawnArgs.GetInt( "squadState" ), spawnArgs.GetInt( "cp_point" ), group.lastSeenEnemyTime,
						  group.lastClearShotTime );
		spawnArgs.SetInt( "squadReportTime", gameLocal.time + 1000 );
	}
	if ( gameLocal.time < group.nextDecision ) {
		return;
	}
	group.nextDecision = gameLocal.time + 100;
	if ( jkx::SquadEnemyContact( gameLocal.time, group.lastSeenEnemyTime, GetGameTitle( ) == jkx::GAME_JK3 ) ==
		 jkx::enemyContact_t::DISSOLVE ) {
		// The commander can clear its own enemy before the other members run.
		idEntity *opponent	= enemy.ent.GetEntity( );
		int		  enemyNode = -1;
		for ( int i = 0; i < group.members.Num( ); ++i ) {
			idEntityPtr<idEntity> reference;
			reference.SetSpawnId( group.members[ i ] );
			idEntity *member = reference.GetEntity( );
			if ( member && member->IsType( jkxNPC::Type ) ) {
				jkxNPC *actor = static_cast<jkxNPC *>( member );
				if ( !actor->AcademyBehavior( ) && enemyNode < 0 && opponent && opponent->IsType( idActor::Type ) ) {
					enemyNode = jk2::NearestWaypoint( *static_cast<idActor *>( opponent ), -1 );
				}
				actor->StartLostEnemySearch( enemyNode, DebugActions( ) );
			}
		}
		group.members.Clear( );
		group.enemySpawnId = 0;
		return;
	}
	group.activeMemberNum = ( group.activeMemberNum + 1 ) % group.members.Num( );
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( group.members[ group.activeMemberNum ] );
	idEntity *member = reference.GetEntity( );
	if ( member && member->IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC *>( member )->AssignManeuver( group );
	}
}

bool jkxNPC::CanAcceptSquadGoal( ) const {
	return health > 0 && !aifl.scripted && !WaitingForOrder( ) && !ForcedMarch( ) && !CinematicOwnsBehavior( ) &&
		   !LeaderOwnsMovement( ) && !IsHoldingPosition( ) && !spawnArgs.GetInt( "navgoal_riding_goal" ) &&
		   RangedChaseEnabled( );
}

void jkxNPC::StartLostEnemySearch( int enemyNode, bool traceGroup ) {
	if ( !CanAcceptSquadGoal( ) ) {
		return;
	}
	const idVec3 lastKnown = enemy.lastKnownPosition;
	ReleaseCombatPoint( );
	ClearEnemy( );
	StopMove( MOVE_STATUS_DONE );
	spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::IDLE ) );
	const bool academy = AcademyBehavior( );
	const int  own	   = academy ? SearchNode( -1 ) : jk2::NearestWaypoint( *this, -1, enemyNode );
	int		   home	   = own;
	if ( academy ) {
		const int area = aas ? PointReachableAreaNum( lastKnown ) : 0;
		aasPath_t path;
		// Search handles can name designer nodes. Only AAS areas may enter PathToGoal.
		const int start = aas ? PointReachableAreaNum( physicsObj.GetOrigin( ) ) : 0;
		if ( start > 0 && area > 0 && PathToGoal( path, start, physicsObj.GetOrigin( ), area, lastKnown ) ) {
			home = SearchNodeJK3( -1, lastKnown );
		}
	} else if ( jk2::WaypointPathCost( own, enemyNode ) < jk2::InfiniteWaypointCost ) {
		home = enemyNode;
	}
	if ( home >= 0 ) {
		SearchStart( home );
		spawnArgs.SetBool( "temporarySearch", true );
	} else {
		SetBehaviorOrder( 1 );
	}
	if ( traceGroup || DebugActions( ) ) {
		gameLocal.Printf( "ST_SEARCH t=%d actor=%s home=%d enemyNode=%d ownNode=%d\n", gameLocal.time, GetName( ), home,
						  enemyNode, own );
	}
}

bool jkxNPC::TransferMoveGoal( jk2::squad_t &group ) {
	idEntity *blocker = move.obstacle.GetEntity( );
	if ( !move.fl.blocked || !blocker || !blocker->IsType( jkxNPC::Type ) ||
		 group.members.FindIndex( gameLocal.GetSpawnId( blocker ) ) < 0 ) {
		return false;
	}
	jkxNPC *other = static_cast<jkxNPC *>( blocker );
	if ( !other->CanAcceptSquadGoal( ) || other->enemy.ent != enemy.ent || other->spawnArgs.GetBool( "weapon_none" ) ) {
		return false;
	}
	idEntityPtr<idEntity> reference;
	reference.SetSpawnId( spawnArgs.GetInt( "cp_point" ) );
	idEntity *point = reference.GetEntity( );
	if ( point ) {
		if ( point->spawnArgs.GetInt( "cp_occupant" ) != gameLocal.GetSpawnId( this ) ) {
			return false;
		}
		idVec3 destination;
		if ( !other->CombatPointDestination( *point, destination ) ) {
			return false;
		}
		const int area = other->PointReachableAreaNum( destination );
		if ( !area || !other->StartMove( MOVE_TO_POSITION, destination, area, point, NULL, 12 ) ) {
			return false;
		}
		other->ReleaseCombatPoint( );
		ReleaseCombatPoint( );
		point->spawnArgs.SetInt( "cp_occupant", gameLocal.GetSpawnId( other ) );
		other->spawnArgs.SetInt( "cp_point", gameLocal.GetSpawnId( point ) );
		other->spawnArgs.SetInt( "cp_enemy", gameLocal.GetSpawnId( enemy.ent ) );
		other->spawnArgs.SetInt( "cp_retry", gameLocal.time + 500 );
	} else if ( move.moveCommand == MOVE_TO_POSITION && other->MoveTo( move.moveDest, move.range ) ) {
		other->ReleaseCombatPoint( );
	} else {
		return false;
	}
	other->spawnArgs.SetInt( "squadState", spawnArgs.GetInt( "squadState" ) );
	const char *const timers[] = { "attackDelay", "duck", "stick", "scoutTime", "roamTime", "stand" };
	for ( const char *timer : timers ) {
		other->spawnArgs.SetInt( timer, spawnArgs.GetInt( timer ) );
		spawnArgs.Delete( timer );
	}
	spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::STAND_AND_SHOOT ) );
	spawnArgs.SetInt( "stand", gameLocal.time + ( 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) ) );
	StopMove( MOVE_STATUS_DONE );
	return true;
}

// A reservation stays valid while occupied by this living actor and reachable.
// Other members cannot take it unless its owner dies, leaves, or transfers it.
bool jkxNPC::EvaluateCombatPoint( idEntity &point, const idEntity &target, int &cost ) {
	if ( !spawnArgs.FindKey( "squadPointFlags" ) ) {
		return idAI::EvaluateCombatPoint( point, target, cost );
	}
	idVec3 destination;
	int	   area;
	return RouteToFreePoint( point, destination, area, cost );
}

bool jkxNPC::RouteToFreePoint( idEntity &point, idVec3 &destination, int &area, int &cost ) {
	idEntityPtr<idEntity> occupant;
	occupant.SetSpawnId( point.spawnArgs.GetInt( "cp_occupant" ) );
	if ( occupant.GetEntity( ) && occupant.GetEntity( ) != this && occupant.GetEntity( )->health > 0 &&
		 !occupant.GetEntity( )->IsHidden( ) ) {
		return false;
	}
	if ( !aas || !CombatPointDestination( point, destination ) ) {
		return false;
	}
	const idVec3 origin	  = physicsObj.GetOrigin( );
	const int	 from	  = PointReachableAreaNum( origin );
	area				  = PointReachableAreaNum( destination );
	idReachability *reach = NULL;
	return from && area && aas->RouteToGoalArea( from, origin, area, move.travelFlags, cost, &reach );
}

// NPC_StartFlee searches for routed cover outside the threat's PVS first.
// The remaining three searches drop PVS, minimum displacement, then cover.
bool jkxNPC::MoveToRetreatPoint( bool reselect, const idVec3 *danger, bool requireHidden ) {
	if ( !danger && !enemy.ent ) {
		return false;
	}
	const bool		  academy	  = AcademyBehavior( );
	const idVec3	  actorOrigin = physicsObj.GetOrigin( );
	const idVec3	  threat	  = danger ? *danger : enemy.ent->GetPhysics( )->GetOrigin( );
	const pvsHandle_t pvs		  = gameLocal.pvs.SetupCurrentPVS( academy ? actorOrigin : threat );
	idEntity		 *best	 = NULL;
	idVec3			  bestDestination;
	int				  bestArea	   = 0;
	int				  bestPass	   = 4;
	float			  bestDistance = 0.0f;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( !point->spawnArgs.GetBool( "combat_point" ) || ( point->spawnArgs.GetInt( "spawnflags" ) & 8 ) ) {
			continue;
		}
		const idVec3 origin	  = point->GetPhysics( )->GetOrigin( );
		const float	 threatDistance = ( origin - threat ).LengthSqr( );
		const float	 actorDistance	= ( origin - actorOrigin ).LengthSqr( );
		const float	 distance		= academy ? actorDistance : threatDistance;
		if ( distance >= Square( reselect ? 512.0f : 2048.0f ) ) {
			continue;
		}
		trace_t trace;
		gameLocal.TracePoint( this, trace, origin, threat, MASK_OPAQUE, this );
		const bool cover	 = trace.fraction < 1.0f && gameLocal.GetTraceEntity( trace ) != enemy.ent;
		const bool displaced = ( academy ? threatDistance : actorDistance ) >= Square( 128.0f );
		// NPC_StartFlee relaxes the initial search. NPC_BSFlee never relaxes cover.
		if ( reselect && !jkx::EscapePointJK3( actorDistance, threatDistance, cover ) ) {
			continue;
		}
		const int pass = reselect
							 ? 0
							 : jk2::RetreatPointPass( distance, cover, displaced,
													  !requireHidden || gameLocal.pvs.InCurrentPVS( pvs, origin ) );
		if ( pass == 4 || pass > bestPass || ( pass == bestPass && distance >= bestDistance ) ) {
			continue;
		}
		idVec3 destination;
		int	   area;
		int	   cost;
		if ( RouteToFreePoint( *point, destination, area, cost ) ) {
			if ( reselect && ( actorOrigin - threat ).LengthSqr( ) > Square( 128.0f ) &&
				 !SafePathExistsJK3( area, destination, threat, Square( 128.0f ) ) ) {
				continue;
			}
			if ( academy && gameLocal.Translation( this, trace, destination, destination, physicsObj.GetClipModel( ),
												   physicsObj.GetAxis( ), physicsObj.GetClipMask( ), this ) ) {
				continue;
			}
			best			= point;
			bestDestination = destination;
			bestArea		= area;
			bestPass		= pass;
			bestDistance	= distance;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( academy && DebugActions( ) ) {
		gameLocal.Printf( "NPC_ESCAPE actor=%s retry=%d point=%s pass=%d distance=%.1f\n", GetName( ), reselect,
						  best ? best->GetName( ) : "none", bestPass, idMath::Sqrt( bestDistance ) );
	}
	if ( !best || !StartMove( MOVE_TO_POSITION, bestDestination, bestArea, best, NULL, 8 ) ) {
		return false;
	}
	best->spawnArgs.SetInt( "cp_occupant", gameLocal.GetSpawnId( this ) );
	spawnArgs.SetInt( "cp_point", gameLocal.GetSpawnId( best ) );
	spawnArgs.SetInt( "cp_enemy", enemy.ent ? gameLocal.GetSpawnId( enemy.ent ) : 0 );
	return true;
}

idEntity *jkxNPC::FindCombatPoint( const idEntity &target, int &cost ) {
	using namespace jk2;
	if ( !spawnArgs.FindKey( "squadPointFlags" ) ) {
		return idAI::FindCombatPoint( target, cost );
	}
	const idVec3 enemyPosition = target.GetPhysics( )->GetOrigin( );
	const idVec3 origin		   = physicsObj.GetOrigin( );
	const idVec3 away		   = origin - enemyPosition;
	const float	 range		   = away.LengthSqr( );
	int			 bestPass	   = idMath::INT_MAX;
	float		 bestScore	   = 0;
	idEntity	*best		   = NULL;
	const bool	 ranked		   = !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 &&
								 ( spawnArgs.GetInt( "squadPointFlags" ) & CP_NEAREST );
	const int	 waypoint	   = ranked ? NearestWaypoint( *this, -1 ) : -1;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( !point->spawnArgs.GetBool( "combat_point" ) ) {
			continue;
		}
		const idVec3 position = point->GetPhysics( )->GetOrigin( );
		const idVec3 offset	  = position - enemyPosition;
		const float	 distance = offset.LengthSqr( );
		const int	 marker	  = point->spawnArgs.GetInt( "spawnflags" );
		if ( distance >= Square( 512.0f ) || ( marker & 8 ) ) {
			continue;
		}
		int routeCost = 0;
		if ( !EvaluateCombatPoint( *point, target, routeCost ) ) {
			continue;
		}
		trace_t sight;
		gameLocal.TracePoint( this, sight, position, enemyPosition, MASK_OPAQUE, this );
		const bool cover		  = sight.fraction < 1.0f && gameLocal.GetTraceEntity( sight ) != &target;
		const bool clear		  = CanSeeFrom( position, &target, false );
		idVec3	   flank		  = offset;
		idVec3	   enemyDirection = away;
		idVec3	   pointDirection = origin - position;
		flank.Normalize( );
		enemyDirection.Normalize( );
		pointDirection.Normalize( );
		int rejected = 0;
		if ( !cover ) {
			rejected |= CP_COVER;
		}
		if ( !clear ) {
			rejected |= CP_CLEAR;
		}
		if ( marker & 1 ) {
			rejected |= CP_DUCK;
		}
		if ( marker & 2 ) {
			rejected |= CP_FLEE;
		}
		if ( distance > range ) {
			rejected |= CP_APPROACH_ENEMY;
		}
		if ( distance < range ) {
			rejected |= CP_RETREAT;
		}
		if ( flank * enemyDirection >= 0.4f ) {
			rejected |= CP_FLANK;
		}
		if ( ( position - origin ).LengthSqr( ) < Square( 128.0f ) ) {
			rejected |= CP_AVOID;
		}
		if ( pointDirection * enemyDirection >= 0.75f || distance < Square( 256.0f ) ) {
			rejected |= CP_AVOID_ENEMY;
		}
		int flags = spawnArgs.GetInt( "squadPointFlags" );
		int pass  = 0;
		while ( flags & rejected ) {
			flags = RelaxPointFlags( flags );
			++pass;
		}
		// CP_NEAREST ranks the path from the actor, not the distance from
		// the enemy. Keep the native reachability check above for occupied
		// or inaccessible points even when the authored graph has a rank.
		const int destination = point->spawnArgs.GetInt( "combat_waypoint", "-1" );
		if ( ( flags & CP_NEAREST ) && waypoint >= 0 && destination >= 0 ) {
			routeCost = WaypointPathCost( waypoint, destination );
			if ( routeCost >= InfiniteWaypointCost ) {
				continue;
			}
		}
		const float score = flags & CP_NEAREST ? float( routeCost ) : distance;
		if ( pass < bestPass || ( pass == bestPass && score < bestScore ) ) {
			best	  = point;
			bestScore = score;
			bestPass  = pass;
			cost	  = routeCost;
		}
	}
	return best;
}

void jkxNPC::AssignManeuver( jk2::squad_t &group ) {
	if ( !enemy.ent || !CanAcceptSquadGoal( ) || spawnArgs.GetBool( "weapon_none" ) ||
		 !jkx::TimerDone( spawnArgs, "flee", gameLocal.time ) ) {
		return;
	}
	// Raven's ST_TransferMoveGoal leaves a pending script task with its original actor.
	// Keep this after CanAcceptSquadGoal so the squad can only hand off autonomous moves.
	if ( TransferMoveGoal( group ) ) {
		return;
	}
	const bool duck =
		!jkx::TimerDone( spawnArgs, "duck", gameLocal.time ) && jkx::TimerDone( spawnArgs, "stand", gameLocal.time );
	if ( duck && !move.fl.moving && !move.fl.crouching ) {
		SetCombatPointCrouch( true );
		spawnArgs.SetBool( "squadDuck", true );
	} else if ( !duck && spawnArgs.GetBool( "squadDuck" ) ) {
		spawnArgs.Delete( "squadDuck" );
		if ( !spawnArgs.GetBool( "cp_crouched" ) ) {
			SetCombatPointCrouch( false );
		}
	}
	bool retreat  = false;
	int	 hitFlags = jk2::CP_ANY;
	if ( spawnArgs.GetBool( "underFire" ) ) {
		spawnArgs.Delete( "underFire" );
		if ( spawnArgs.GetInt( "squadState" ) != static_cast<int>( jk2::squadState_t::RETREAT ) ) {
			idEntityPtr<idEntity> commander;
			commander.SetSpawnId( group.commanderSpawnId );
			const int		  rank = commander.GetEntity( ) ? commander.GetEntity( )->spawnArgs.GetInt( "rank" ) : 0;
			const pvsHandle_t pvs  = gameLocal.pvs.SetupCurrentPVS( GetPVSAreas( ), GetNumPVSAreas( ) );
			const bool		  inPVS =
				gameLocal.pvs.InCurrentPVS( pvs, enemy.ent->GetPVSAreas( ), enemy.ent->GetNumPVSAreas( ) );
			gameLocal.pvs.FreeCurrentPVS( pvs );
			if ( !inPVS && health > 10 && jkx::TimerDone( spawnArgs, "roamTime", gameLocal.time ) &&
				 jkx::TimerDone( spawnArgs, "hideTime", gameLocal.time ) ) {
				hitFlags = jk2::CP_CLEAR | jk2::CP_COVER;
			} else {
				const float distance =
					( enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( );
				hitFlags =
					jk2::UnderFirePointFlags( jkxWeaponFire::Equipped( *enemy.ent ), distance, health, rank, retreat );
			}
		}
	}
	// ST_Commander has a stationary member cover a runner once at its assigned point.
	const bool runner = group.stateCounts[ static_cast<int>( jk2::squadState_t::SCOUT ) ] ||
						group.stateCounts[ static_cast<int>( jk2::squadState_t::TRANSITION ) ] ||
						group.stateCounts[ static_cast<int>( jk2::squadState_t::RETREAT ) ];
	if ( !hitFlags && runner && !move.fl.moving ) {
		idEntityPtr<idEntity> point;
		if ( point.SetSpawnId( spawnArgs.GetInt( "cp_point" ) ) && point.GetEntity( ) &&
			 ( physicsObj.GetOrigin( ) - point.GetEntity( )->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) <=
				 Square( 64.0f ) ) {
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::STAND_AND_SHOOT ) );
			spawnArgs.Delete( "duck" );
			spawnArgs.Delete( "attackDelay" );
			return;
		}
	}
	// Raven's Academy ST_Commander starts scouting after seven seconds even though
	// its comment still says ten. Outcast uses ten and also tracks clear shots.
	if ( !hitFlags && jkx::SquadEnemyContact( gameLocal.time, group.lastSeenEnemyTime,
											  GetGameTitle( ) == jkx::GAME_JK3 ) == jkx::enemyContact_t::SCOUT ) {
		ReleaseCombatPoint( );
		if ( move.moveCommand != MOVE_TO_POSITION || !move.moveDest.Compare( group.enemyLastSeenPos, 0.01f ) ) {
			if ( MoveTo( group.enemyLastSeenPos, 16 ) ) {
				spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::SCOUT ) );
			}
		}
		return;
	}
	if ( !hitFlags && GetGameTitle( ) == jkx::GAME_JK2 && group.lastClearShotTime < gameLocal.time - 5000 &&
		 !spawnArgs.GetInt( "cp_point" ) &&
		 ( !jkx::TimerDone( spawnArgs, "roamTime", gameLocal.time ) ||
		   jk2::RandomInteger( gameLocal.random, group.members.Num( ) + 1 ) ) ) {
		return;
	}
	if ( hitFlags ) {
		ReleaseCombatPoint( );
	}
	if ( !spawnArgs.GetInt( "cp_point" ) && gameLocal.time >= spawnArgs.GetInt( "cp_retry" ) ) {
		const bool officer = group.commanderSpawnId == gameLocal.GetSpawnId( this ) &&
							 !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "imperial" );
		int		   flags =
			hitFlags ? hitFlags : jk2::SquadPointFlags( officer, group.morale, group.members.Num( ), gameLocal.random );
		if ( spawnArgs.GetBool( "cover_nearest" ) ) {
			flags &= ~( jk2::CP_FLANK | jk2::CP_APPROACH_ENEMY | jk2::CP_CLOSEST );
			flags |= jk2::CP_NEAREST;
		}
		if ( jkx::HasActiveSaber( *enemy.ent ) ) {
			flags |= jk2::CP_AVOID_ENEMY;
		}
		spawnArgs.SetInt( "squadPointFlags", flags );
	}
	if ( UpdateCombatPoint( true ) ) {
		jk2::squadState_t state = jk2::squadState_t::STAND_AND_SHOOT;
		if ( move.fl.moving ) {
			const bool retreating =
				retreat || spawnArgs.GetInt( "squadState" ) == static_cast<int>( jk2::squadState_t::RETREAT );
			state = retreating ? jk2::squadState_t::RETREAT : jk2::squadState_t::TRANSITION;
		}
		if ( DebugActions( ) && spawnArgs.GetInt( "squadState" ) != static_cast<int>( state ) ) {
			gameLocal.Printf( "ST_ORDER t=%d member=%s commander=%d point=%d state=%d\n", gameLocal.time, GetName( ),
							  group.commanderSpawnId, spawnArgs.GetInt( "cp_point" ), static_cast<int>( state ) );
		}
		spawnArgs.SetInt( "squadState", static_cast<int>( state ) );
	} else if ( !move.fl.moving || spawnArgs.GetInt( "squadState" ) != static_cast<int>( jk2::squadState_t::SCOUT ) ) {
		// A failed combat-point search leaves the existing scout route in progress.
		spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::IDLE ) );
	}
}

// ST_CheckMoveState distinguishes a direct hunt from scouting the last sighting.
void jkxNPC::CheckScoutArrival( ) {
	if ( !enemy.fl.visible || !enemy.ent->IsType( idActor::Type ) || !CanAcceptSquadGoal( ) ||
		 spawnArgs.GetInt( "cp_point" ) ||
		 spawnArgs.GetInt( "squadState" ) != static_cast<int>( jk2::squadState_t::SCOUT ) ) {
		return;
	}
	if ( move.moveCommand == MOVE_TO_ENEMY && move.goalEntity == enemy.ent ) {
		const char *attack =
			spawnArgs.GetString( "weapon_attack", spawnArgs.FindKey( "def_attack_bryar" ) ? "bryar" : "e11" );
		if ( !InInfantryFiringCone( ) ||
			 !HasRifleShot( *static_cast<idActor *>( enemy.ent.GetEntity( ) ), InfantryMuzzle( attack ) ) ) {
			return;
		}
	} else if ( move.moveCommand == MOVE_TO_POSITION && !move.goalEntity ) {
		if ( ( enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( ) > Square( 100.0f ) ) {
			return;
		}
		spawnArgs.SetInt( "attackDelay", gameLocal.time + DecisionDelay( 250, 500 ) );
		spawnArgs.SetInt( "roamTime", gameLocal.time + DecisionDelay( 1000, 4000 ) );
	} else {
		return;
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "ST_SCOUT_STOP actor=%s reason=%s distance=%.1f\n", GetName( ),
						  move.moveCommand == MOVE_TO_ENEMY ? "clear-shot" : "visible-near-sighting",
						  ( enemy.ent->GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).Length( ) );
	}
	StopMove( MOVE_STATUS_DONE );
	spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::STAND_AND_SHOOT ) );
}

// Only persistent BS_SEARCH transitions invoke NPC_BSRunAndShoot. The
// standalone BS_STAND_AND_SHOOT function has no dispatcher in either game.
void jkxNPC::RunAndShootSP( ) {
	if ( gameLocal.isMultiplayer || !jkxNPC::CheckForEnemy( true, true ) || !enemy.ent ) {
		return;
	}
	const bool duck = spawnArgs.GetInt( "duckDebounceTime" ) > gameLocal.time;
	if ( duck && !move.fl.crouching ) {
		SetCombatPointCrouch( true );
		spawnArgs.SetBool( "squadDuck", true );
	}
	// NPC_StandTrackAndShoot is called with canDuck=false here. A preexisting
	// duck alone relaxes the stationary test. NPC_CheckCanAttack never raises
	// cantHitEnemyCounter, so its monitor cannot initiate pursuit on a miss.
	CanAttackEnemy( *enemy.ent.GetEntity( ), !duck );
}

void jkxNPC::UpdateInfantryCombat( ) {
	jk2::squad_t *group = jk2::CombatSquad( *this );
	if ( group ) {
		Commander( *group );
		if ( !enemy.ent ) {
			return;
		}
	} else if ( IsType( jkxStormtrooper::Type ) && static_cast<jkxStormtrooper *>( this )->CheckCombatDanger( ) ) {
		return;
	}
	TurnToward( enemy.lastKnownPosition );
	if ( !RangedChaseEnabled( ) || IsHoldingPosition( ) ) {
		if ( move.fl.moving ) {
			StopMove( MOVE_STATUS_DONE );
		}
	} else if ( spawnArgs.GetBool( "cover_nearest" ) && UpdateCombatPoint( ) ) {
		combat.tacticalCurrent = AITACTICAL_RANGED;
	} else if ( !group && !enemy.fl.visible && move.moveCommand != MOVE_TO_ENEMY && CanAcceptSquadGoal( ) &&
				!spawnArgs.GetInt( "cp_point" ) && MoveToEnemy( ) ) {
		spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::SCOUT ) );
	}
	CheckScoutArrival( );
	UpdateAction( );
}
