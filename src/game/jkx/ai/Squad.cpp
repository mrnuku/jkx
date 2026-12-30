// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../../ai/AI_Manager.h"
#include "../gamesys/Timer.h"
#include "NPC.h"
#include "Stormtrooper.h"
#include "AlertEvents.h"
#include "ImperialProbe.h"
#include "Interrogator.h"
#include "Sentry.h"
#include "../../../aas/AASFile.h"
#include "Waypoints.h"
#include "../sp/ai/Scout.h"
#include "../weapon/SaberBlade.h"
#include "Squad.h"
#include "../jk3mp/ai/Squad.h"
#include "SquadTactics.h"
#include "StormtrooperTactics.h"
#include "../sp/ai/Companion.h"
#include "CombatPoint.inl"
#include "../jk2sp/ai/CombatPoint.h"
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
	if ( actor.spawnArgs.GetBool( "emplaced" ) ) {
		return false;
	}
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
	const bool	validate = gameLocal.time > group.memberValidateTime;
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

int squad_t::ClosestBuddy( const idEntity &member ) const {
	// The only Raven speech consumer is commented out. Derive a buddy
	// on demand for the squad report rather than saving unused references.
	for ( int i = 0; i < members.Num( ); ++i ) {
		const idEntity *other = Resolve( members[ i ] );
		if ( other && jkx::ClosestSquadBuddy(
						  ( member.GetPhysics( )->GetOrigin( ) - other->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) ) ) {
			return other->entityNumber;
		}
	}
	return ENTITYNUM_NONE;
}

jkxNPC *CurrentCommander( const idEntity &actor ) {
	// A killing blow can retire the enemy. Do not recruit a new group just for speech.
	const int id = gameLocal.GetSpawnId( &actor );
	for ( const squad_t &group : groups ) {
		if ( group.members.FindIndex( id ) >= 0 ) {
			idEntity *leader = Resolve( group.commanderSpawnId );
			return leader && leader->IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( leader ) : NULL;
		}
	}
	return NULL;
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

void CurrentSquadStats( int &count, int &largest ) {
	// Read occupied slots without Refresh, which can change morale and consume random draws.
	count = largest = 0;
	for ( const squad_t &group : groups ) {
		if ( group.members.Num( ) ) {
			++count;
			largest = Max( largest, group.members.Num( ) );
		}
	}
}

static void OfficerKilled( squad_t &group, const jkxNPC &officer ) {
	const int rank = officer.spawnArgs.GetInt( "rank" );
	if ( !OfficerLoss( officer.GetGameTitle( ) == jkx::GAME_JK2, rank ) ) {
		return;
	}
	group.moraleAdjust -= rank;
	bool panic = Resolve( group.commanderSpawnId ) == &officer;
	for ( int i = 0; i < group.members.Num( ); ++i ) {
		const int id	 = group.members[ i ];
		idEntity *member = Resolve( id );
		if ( !member || member == &officer || member->health <= 0 ) {
			continue;
		}
		idDict &args = member->spawnArgs;
		// An ensign loses aim too. Only a higher officer prevents panic.
		if ( args.GetInt( "rank" ) > RANK_ENSIGN ) {
			panic = false;
		} else {
			args.SetInt( "aggression",
						 TrooperAggression( args.GetInt( "aggression", "3" ), -1, group.team == AITEAM_MARINE ) );
			args.SetInt( "currentAim", args.GetInt( "currentAim" ) - RandomInteger( gameLocal.random, 11 ) );
		}
	}
	if ( !panic ) {
		return;
	}
	// A flee script can release a member or change its enemy during this pass.
	const idStaticList<int, 31> members = group.members;
	const int					enemyId = group.enemySpawnId;
	for ( int i = 0; i < members.Num( ); ++i ) {
		const int id	 = members[ i ];
		idEntity *member = Resolve( id );
		if ( !member || member == &officer || member->health <= 0 || !member->IsType( jkxNPC::Type ) ) {
			continue;
		}
		const int memberRank = member->spawnArgs.GetInt( "rank" );
		if ( memberRank < RANK_ENSIGN ) {
			idEntity	 *opponent = Resolve( enemyId );
			const idVec3 &position = member->GetPhysics( )->GetOrigin( );
			const float	  distance =
				opponent ? ( position - opponent->GetPhysics( )->GetOrigin( ) ).LengthSqr( ) : idMath::INFINITY;
			const bool flee =
				OfficerPanic( distance, ( position - officer.GetPhysics( )->GetOrigin( ) ).LengthSqr( ) ) ||
				RandomInteger( gameLocal.random, rank + 1 ) > memberRank;
			static_cast<jkxNPC *>( member )->OfficerResponseJK2( opponent, flee );
			member = Resolve( id );
			if ( !member ) {
				continue;
			}
			member->spawnArgs.SetInt( "currentAim", member->spawnArgs.GetInt( "currentAim" ) - 1 -
														RandomInteger( gameLocal.random, 15 ) );
		}
		// Outcast rolls this second penalty independently, even for an ensign.
		member->spawnArgs.SetInt( "currentAim", member->spawnArgs.GetInt( "currentAim" ) - 1 -
													RandomInteger( gameLocal.random, 15 ) );
	}
}

void SquadMemberKilled( jkxNPC &actor ) {
	const int id = gameLocal.GetSpawnId( &actor );
	for ( squad_t &group : groups ) {
		if ( group.members.FindIndex( id ) < 0 ) {
			continue;
		}
		OfficerKilled( group, actor );
		const int index = group.members.FindIndex( id );
		if ( index < 0 ) {
			return;
		}
		if ( index < group.activeMemberNum ) {
			--group.activeMemberNum;
		}
		group.members.RemoveIndex( index );
		group.commanderSpawnId = 0;
		int highest			   = -1;
		for ( int i = 0; i < group.members.Num( ); ++i ) {
			const int		candidate = group.members[ i ];
			const idEntity *member	  = Resolve( candidate );
			if ( member && member->health > 0 && member->spawnArgs.GetInt( "rank" ) > highest ) {
				group.commanderSpawnId = candidate;
				highest				   = member->spawnArgs.GetInt( "rank" );
			}
		}
		return;
	}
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
	if ( matching ) {
		// AI_TryJoinPreviousGroup appends without reordering earlier members.
		matching->members.Append( id );
		idEntity *commander = Resolve( matching->commanderSpawnId );
		if ( !commander || self.spawnArgs.GetInt( "rank" ) > commander->spawnArgs.GetInt( "rank" ) ) {
			matching->commanderSpawnId = id;
		}
		return matching;
	}
	if ( !available ) {
		return NULL;
	}
	matching					 = available;
	matching->enemySpawnId		 = targetId;
	matching->team				 = self.team;
	matching->enemyLastSeenPos	 = target->GetPhysics( )->GetOrigin( );
	matching->lastSeenEnemyTime	 = gameLocal.time;
	matching->lastClearShotTime	 = gameLocal.time;
	matching->nextDecision		 = gameLocal.time;
	matching->activeMemberNum	 = 0;
	matching->morale			 = 0;
	matching->moraleAdjust		 = 0;
	matching->moraleDebounce	 = 0;
	matching->commanderSpawnId	 = id;
	matching->memberValidateTime = gameLocal.time + 2000;
	// AI_GetGroup collects same-enemy actors and unalerted actors in the
	// enemy's PVS. Joining never assigns an enemy to an unalerted member.
	const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( target->GetPVSAreas( ), target->GetNumPVSAreas( ) );
	// Raven's AI_SortGroupByPathCostToEnemy looks up the ENEMY's node
	// for each member as well as the goal. Costs therefore tie, even
	// without a graph. The original slot order includes the creator.
	for ( int i = 0; i < gameLocal.num_entities && matching->members.Num( ) < matching->members.Max( ); ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || !entity->IsType( jkxNPC::Type ) ) {
			continue;
		}
		jkxNPC *candidate = static_cast<jkxNPC *>( entity );
		if ( !Eligible( *candidate ) || candidate->team != self.team ||
			 ( candidate->GetEnemy( )
				   ? candidate->GetEnemy( ) != target
				   : !gameLocal.pvs.InCurrentPVS( pvs, candidate->GetPVSAreas( ), candidate->GetNumPVSAreas( ) ) ) ) {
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
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	Refresh( *matching );
	return matching->members.FindIndex( id ) >= 0 ? matching : NULL;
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

void jkxNPC::UpdateSquadContact( jk2::squad_t &group ) {
	if ( !enemy.ent || !enemy.ent->IsType( idActor::Type ) ||
		 gameLocal.GetSpawnId( enemy.ent.GetEntity( ) ) != group.enemySpawnId ) {
		return;
	}
	idActor &target = *static_cast<idActor *>( enemy.ent.GetEntity( ) );
	// NPC_BSST_Attack reports sight even outside the firing cone and
	// independently of the observer's fire delay. PVS alone only updates
	// personal contact, never the position the squad sends a scout to.
	const bool visible = TargetVisibleSP( target, false );
	if ( visible || SharesPVS( target ) ) {
		spawnArgs.SetInt( "enemyInPVSTime", gameLocal.time );
	}
	if ( visible ) {
		group.lastSeenEnemyTime = gameLocal.time;
		group.enemyLastSeenPos				= target.GetPhysics( )->GetOrigin( );
		idVec3				direction		= group.enemyLastSeenPos - physicsObj.GetOrigin( );
		const float			distance		= direction.Normalize( );
		const float			distanceSquared = distance * distance;
		const jkx::weapon_t weapon			= jkxWeaponFire::Equipped( *this );
		const char		   *attack =
			spawnArgs.GetString( "weapon_attack", spawnArgs.FindKey( "def_attack_bryar" ) ? "bryar" : "e11" );
		if ( weapon != jkx::weapon_t::WP_NONE && !spawnArgs.GetBool( "weapon_none" ) &&
			 jk2::InTrooperFiringCone( distanceSquared, direction * viewAxis[ 0 ] ) &&
			 jkx::SquadShotSafe( weapon, UsesAlternateFire( attack ), AcademyBehavior( ), distanceSquared,
								 gameLocal.time - move.lastMoveTime ) &&
			 HasRifleShot( target, InfantryMuzzle( attack ) ) ) {
			group.lastClearShotTime = gameLocal.time;
			spawnArgs.SetInt( "clearShotEnemy", group.enemySpawnId );
			spawnArgs.SetVector( "clearShotPosition", group.enemyLastSeenPos );
		}
	}
	if ( DebugActions( ) && gameLocal.time >= spawnArgs.GetInt( "squadReportTime" ) ) {
		idEntityPtr<idEntity> commander;
		commander.SetSpawnId( group.commanderSpawnId );
		gameLocal.Printf( "ST_SQUAD t=%d actor=%s enemy=%s visible=%d commander=%s rank=%d members=%d morale=%d "
						  "goal=%s state=%d point=%d lastSeen=%d clearShot=%d buddy=%d\n",
						  gameLocal.time, GetName( ), enemy.ent->GetName( ), int( visible ),
						  commander.GetEntity( ) ? commander.GetEntity( )->GetName( ) : "none",
						  spawnArgs.GetInt( "rank" ), group.members.Num( ), group.morale,
						  move.goalEntity.GetEntity( ) ? move.goalEntity.GetEntity( )->GetName( ) : "none",
						  spawnArgs.GetInt( "squadState" ), spawnArgs.GetInt( "cp_point" ), group.lastSeenEnemyTime,
						  group.lastClearShotTime, group.ClosestBuddy( *this ) );
		spawnArgs.SetInt( "squadReportTime", gameLocal.time + 1000 );
	}
}

void jkxNPC::OfficerResponseJK2( idEntity *opponent, bool flee ) {
	if ( flee ) {
		jkx::alertEvent_t danger = { };
		danger.level			 = jkx::alertLevel_t::DANGER_GREAT;
		danger.position			 = physicsObj.GetOrigin( );
		danger.ownerSpawnId		 = opponent ? gameLocal.GetSpawnId( opponent ) : 0;
		StartFleeSP( danger, 3000, 5000 );
	} else {
		spawnArgs.SetBool( "underFire", true );
		spawnArgs.SetInt( "attackDelay", gameLocal.time + DecisionDelay( 500, 2500 ) );
		spawnArgs.SetInt( "aggression",
						  jk2::TrooperAggression( spawnArgs.GetInt( "aggression", "3" ), -3, team == AITEAM_MARINE ) );
	}
	if ( jk2::CurrentSquadSize( *this ) > 1 ) {
		PlayCombatVoice( "cover" );
	}
}

void jkxNPC::Commander( jk2::squad_t &group ) {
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

// ST_HoldPosition. A failed route relinquishes the point, unlike arrival
// at cover. Never clear a scripted move here.
static void HoldTrooperPosition( jkxNPC &actor ) {
	idDict &args = actor.spawnArgs;
	if ( args.GetInt( "squadState" ) == static_cast<int>( jk2::squadState_t::RETREAT ) ) {
		args.Delete( "flee" );
	}
	args.SetInt( "verifyCP", gameLocal.time + 1000 + jk2::RandomInteger( gameLocal.random, 2001 ) );
	jkx::FailCombatPoint( actor );
	args.Delete( "scoutGoal" );
	args.Delete( "scoutStopAtLOS" );
	args.Delete( "scoutPending" );
	args.SetInt( "squadState", static_cast<int>( jk2::squadState_t::STAND_AND_SHOOT ) );
}

bool jkxNPC::TransferMoveGoal( jk2::squad_t &group ) {
	const bool collision =
		physicsObj.GetMoveResult( ) == MM_BLOCKED && move.fl.moving && move.startTime < gameLocal.time;
	idEntity *blocker = collision ? physicsObj.GetSlideMoveEntity( ) : move.obstacle.GetEntity( );
	if ( !jkx::CanTransferPointJK2SP( GetGameTitle( ), gameLocal.isMultiplayer, move.fl.blocked || collision,
									  aifl.scripted || WaitingForOrder( ) ) ||
		 !blocker || blocker == this || !blocker->IsType( jkxNPC::Type ) ||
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
	if ( spawnArgs.GetInt( "cp_point" ) ) {
		if ( !point || !jkx::OwnsCombatPoint( *this, *point ) ) {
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
		// Commit the handoff only after the receiving actor has a route.
		jkx::FailCombatPoint( *this );
		if ( !jkx::ReserveCombatPoint( *other, *point, GetEnemy( ) ) ) {
			other->StopMove( MOVE_STATUS_DONE );
			return false;
		}
		other->spawnArgs.SetInt( "cp_retry", gameLocal.time + 500 );
	} else if ( ( move.moveCommand == MOVE_TO_POSITION && other->MoveTo( move.moveDest, move.range ) ) ||
				( move.moveCommand == MOVE_TO_ENEMY && other->MoveToEnemy( ) ) ||
				( move.moveCommand == MOVE_TO_ENTITY && move.goalEntity.GetEntity( ) &&
				  other->MoveToEntity( move.goalEntity.GetEntity( ), move.range ) ) ) {
		other->ReleaseCombatPoint( );
	} else {
		return false;
	}
	if ( move.moveCommand == MOVE_TO_POSITION && spawnArgs.FindKey( "scoutGoal" ) ) {
		other->spawnArgs.SetVector( "scoutGoal", move.moveDest );
		spawnArgs.Delete( "scoutGoal" );
	}
	other->spawnArgs.SetInt( "squadState", spawnArgs.GetInt( "squadState" ) );
	const char *const timers[] = { "attackDelay", "duck", "stick", "scoutTime", "roamTime", "stand" };
	for ( const char *timer : timers ) {
		// Outcast reads "scout" but writes and clears "scoutTime".
		const char *source = idStr::Cmp( timer, "scoutTime" ) == 0 ? "scout" : timer;
		other->spawnArgs.SetInt( timer, spawnArgs.GetInt( source ) );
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
	if ( ( gameLocal.isMultiplayer &&
		   ( GetInstance( ) != point.GetInstance( ) || jkx::OwnsCombatPoint( *this, point ) ) ) ||
		 !jkx::CombatPointFree( *this, point ) ) {
		return false;
	}
	if ( !CombatPointDestination( point, destination ) ) {
		return false;
	}
	if ( !aas ) {
		area = 0;
		cost = 0;
		return gameLocal.isMultiplayer && jkx::SquadRouteJK3MP( *this, destination, &point );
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
		if ( ( gameLocal.isMultiplayer && point->GetInstance( ) != GetInstance( ) ) ||
			 !point->spawnArgs.GetBool( "combat_point" ) || ( point->spawnArgs.GetInt( "spawnflags" ) & 8 ) ) {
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
	return jkx::ReserveCombatPoint( *this, *best, GetEnemy( ) );
}

idEntity *jkxNPC::FindCombatPoint( const idEntity &target, int &cost ) {
	if ( !spawnArgs.FindKey( "squadPointFlags" ) ) {
		return idAI::FindCombatPoint( target, cost );
	}
	return FindSquadPoint( target, cost, true );
}

idEntity *jkxNPC::FindSquadPoint( const idEntity &target, int &cost, bool requireRoute ) {
	using namespace jk2;
	const idVec3 enemyPosition = target.GetPhysics( )->GetOrigin( );
	const idVec3 origin		   = physicsObj.GetOrigin( );
	const idVec3 away		   = origin - enemyPosition;
	const float	 range		   = away.LengthSqr( );
	int			 bestPass	   = idMath::INT_MAX;
	float		 bestScore	   = 0;
	idEntity	*best		   = NULL;
	const bool	 ranked		   = !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK2 &&
								 ( spawnArgs.GetInt( "squadPointFlags" ) & CP_NEAREST );
	const int waypoint = ranked ? NearestWaypoint( *this, -1 )
						 : gameLocal.isMultiplayer && ( spawnArgs.GetInt( "squadPointFlags" ) & CP_NEAREST )
							 ? jkx::SearchNodeJK3MP( *this )
							 : -1;
	for ( idEntity *point = gameLocal.spawnedEntities.Next( ); point; point = point->spawnNode.Next( ) ) {
		if ( ( gameLocal.isMultiplayer && point->GetInstance( ) != GetInstance( ) ) ||
			 !point->spawnArgs.GetBool( "combat_point" ) ) {
			continue;
		}
		const idVec3 position = point->GetPhysics( )->GetOrigin( );
		const idVec3 offset	  = position - enemyPosition;
		const float	 distance = offset.LengthSqr( );
		const int	 marker	  = point->spawnArgs.GetInt( "spawnflags" );
		// Academy SP collects around the squad member. The enemy remains
		// the reference for approach, flank and retreat tests.
		const float collectionDistance = AcademyBehavior( ) ? ( position - origin ).LengthSqr( ) : distance;
		if ( collectionDistance >= Square( 512.0f ) || ( marker & 8 ) ||
			 spawnArgs.GetInt( "cp_failed" ) == gameLocal.GetSpawnId( point ) ) {
			continue;
		}
		int routeCost = 0;
		idVec3 routed;
		int	   area;
		// Academy MP checks the requested flags in NPC_FindCombatPoint.
		// The SDK's unconditional closer-to-enemy test would reject retreat.
		if ( !requireRoute && !gameLocal.isMultiplayer ) {
			// RT_CheckJump's second pass can fly over an unreachable edge.
			// Keep the marker and landing tests even without a ground path.
			if ( !jkx::CombatPointFree( *this, *point ) || !CombatPointDestination( *point, routed ) ) {
				continue;
			}
		} else if ( gameLocal.isMultiplayer ? !RouteToFreePoint( *point, routed, area, routeCost )
											: !EvaluateCombatPoint( *point, target, routeCost ) ) {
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
			routeCost = gameLocal.isMultiplayer ? jkx::CombatRouteCostJK3MP( *this, waypoint, destination )
												: WaypointPathCost( waypoint, destination );
			if ( routeCost >= InfiniteWaypointCost ) {
				continue;
			}
		}
		const bool	pathRank = ranked || ( gameLocal.isMultiplayer && waypoint >= 0 && destination >= 0 );
		const float score	 = pathRank && ( flags & CP_NEAREST ) ? float( routeCost ) : collectionDistance;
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
		HoldTrooperPosition( *this );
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
	// Raven's Academy ST_Commander starts scouting after seven seconds even though
	// its comment still says ten. Outcast uses ten and also tracks clear shots.
	const bool academy	   = GetGameTitle( ) == jkx::GAME_JK3;
	const int  now		   = gameLocal.time;
	const int  stateBefore = spawnArgs.GetInt( "squadState" );
	if ( !academy && !hitFlags && spawnArgs.GetInt( "cp_point" ) && !move.fl.moving &&
		 stateBefore == static_cast<int>( jk2::squadState_t::STAND_AND_SHOOT ) &&
		 !jkx::TimerDone( spawnArgs, "verifyCP", now ) ) {
		return;
	}
	if ( !hitFlags && !academy && stateBefore == static_cast<int>( jk2::squadState_t::SCOUT ) &&
		 ( spawnArgs.FindKey( "scoutPending" ) || move.moveCommand == MOVE_TO_ENEMY ||
		   move.moveCommand == MOVE_TO_POSITION || move.moveStatus == MOVE_STATUS_DONE ) ) {
		return;
	}
	if ( !hitFlags && spawnArgs.GetInt( "cp_point" ) &&
		 spawnArgs.GetInt( "cp_enemy" ) == gameLocal.GetSpawnId( enemy.ent ) &&
		 ( stateBefore == static_cast<int>( jk2::squadState_t::TRANSITION ) ||
		   stateBefore == static_cast<int>( jk2::squadState_t::RETREAT ) ) &&
		 !move.fl.moving && move.moveStatus == MOVE_STATUS_DONE ) {
		return;
	}
	// ST_Commander has a stationary member cover a runner once at its assigned point.
	const bool runner = group.stateCounts[ static_cast<int>( jk2::squadState_t::SCOUT ) ] ||
						group.stateCounts[ static_cast<int>( jk2::squadState_t::TRANSITION ) ] ||
						group.stateCounts[ static_cast<int>( jk2::squadState_t::RETREAT ) ];
	if ( !hitFlags && runner && !move.fl.moving && !spawnArgs.GetBool( "cp_arrived" ) ) {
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
	if ( !hitFlags && jkx::SquadEnemyContact( now, group.lastSeenEnemyTime, academy ) == jkx::enemyContact_t::SCOUT &&
		 ( !academy || jkx::InSameRegionJK3( *this, enemy.ent->GetPhysics( )->GetOrigin( ) ) ) ) {
		// Academy passes the live origin to ST_TrackEnemy despite the older
		// last-sighting comment. Outcast really does use the squad report.
		const idVec3 goal = academy ? enemy.ent->GetPhysics( )->GetOrigin( ) : group.enemyLastSeenPos;
		spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 1000, 2000 ) );
		const int stick = now + DecisionDelay( 500, 1500 );
		spawnArgs.SetInt( "stick", stick );
		spawnArgs.Delete( "stand" );
		spawnArgs.SetInt( "scoutTime", stick + DecisionDelay( 5000, 10000 ) );
		ReleaseCombatPoint( );
		StopMove( MOVE_STATUS_DONE );
		// Academy does not assign SQUAD_SCOUT here. Its commander can
		// retarget the order on the next visit to this group member.
		if ( !academy ) {
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::SCOUT ) );
		}
		if ( academy && !jk2::RandomInteger( gameLocal.random, 4 ) ) {
			spawnArgs.SetBool( "scoutStopAtLOS", true );
		}
		spawnArgs.SetVector( "scoutGoal", goal );
		spawnArgs.SetInt( "scoutPending", gameLocal.GetSpawnId( enemy.ent ) );
		return;
	}
	bool approach = false;
	if ( !hitFlags && !academy && ( !runner || !spawnArgs.GetInt( "cp_point" ) ) ) {
		const bool ready = jkx::TimerDone( spawnArgs, "roamTime", now );
		if ( group.lastClearShotTime < now - 5000 ) {
			// A protected target warrants one volunteer, even without
			// a fresh sighting. The draw includes numGroup itself.
			if ( !ready || jk2::RandomInteger( gameLocal.random, group.members.Num( ) + 1 ) ) {
				return;
			}
			approach = true;
		} else if ( ready && spawnArgs.GetInt( "cp_point" ) ) {
			approach = jk2::LastMemberApproaches( group.activeMemberNum, group.members.Num( ), group.morale );
		}
		if ( approach ) {
			spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 250, 500 ) );
			const int stick = now + DecisionDelay( 1000, 2000 );
			spawnArgs.SetInt( "stick", stick );
			spawnArgs.Delete( "stand" );
			spawnArgs.SetInt( "scoutTime", stick + DecisionDelay( 5000, 10000 ) );
			hitFlags = jk2::CP_CLEAR | jk2::CP_CLOSEST;
		}
	}
	if ( hitFlags || ( academy && spawnArgs.FindKey( "scoutGoal" ) ) ) {
		spawnArgs.Delete( "scoutPending" );
		spawnArgs.Delete( "scoutGoal" );
		spawnArgs.Delete( "scoutStopAtLOS" );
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
	const int previous = spawnArgs.GetInt( "cp_point" );
	if ( UpdateCombatPoint( true ) ) {
		if ( !academy && previous != spawnArgs.GetInt( "cp_point" ) ) {
			spawnArgs.SetInt( "verifyCP", now + DecisionDelay( 1000, 3000 ) );
		}
		if ( academy && previous != spawnArgs.GetInt( "cp_point" ) ) {
			const int flags = spawnArgs.GetInt( "squadPointFlags" );
			spawnArgs.SetBool( "cp_stopAtLOS", jkx::MayStopAtSightJK3( flags & jk2::CP_FLANK, flags & jk2::CP_COVER,
																	   flags & jk2::CP_CLEAR ) &&
												   !jk2::RandomInteger( gameLocal.random, 4 ) );
		}
		if ( spawnArgs.GetBool( "cp_arrived" ) ) {
			return;
		}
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
	} else if ( approach ) {
		// ST_HuntEnemy intentionally leaves attackDelay alone. Retrying
		// the hunt must not continually prevent firing.
		const int stick = now + DecisionDelay( 250, 1000 );
		spawnArgs.SetInt( "stick", stick );
		spawnArgs.Delete( "stand" );
		spawnArgs.SetInt( "scoutTime", stick + DecisionDelay( 5000, 10000 ) );
		ReleaseCombatPoint( );
		if ( RangedChaseEnabled( ) ) {
			StopMove( MOVE_STATUS_DONE );
			spawnArgs.SetInt( "scoutPending", gameLocal.GetSpawnId( enemy.ent ) );
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::SCOUT ) );
		}
	} else if ( !move.fl.moving || spawnArgs.GetInt( "squadState" ) != static_cast<int>( jk2::squadState_t::SCOUT ) ) {
		// A failed combat-point search leaves the existing scout route in progress.
		spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::IDLE ) );
	}
}

// ST_CheckMoveState distinguishes a direct hunt from scouting the last sighting.
void jkxNPC::CheckScoutArrival( ) {
	if ( !CanAcceptSquadGoal( ) || !enemy.ent->IsType( idActor::Type ) ) {
		return;
	}
	const bool				academy = GetGameTitle( ) == jkx::GAME_JK3;
	const int				now		= gameLocal.time;
	const jk2::squadState_t state	= static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) );
	const bool scout = state == jk2::squadState_t::SCOUT || ( academy && spawnArgs.FindKey( "scoutGoal" ) );
	const bool point = ( state == jk2::squadState_t::TRANSITION || state == jk2::squadState_t::RETREAT ) &&
					   spawnArgs.GetInt( "cp_point" ) &&
					   spawnArgs.GetInt( "cp_enemy" ) == gameLocal.GetSpawnId( enemy.ent );
	if ( ( !scout && !point ) || ( academy && !physicsObj.HasGroundContacts( ) &&
								   !idStr::Icmp( spawnArgs.GetString( "npc_class" ), "rockettrooper" ) ) ) {
		return;
	}
	idActor			 &target  = *static_cast<idActor *>( enemy.ent.GetEntity( ) );
	// The order is assigned immediately, but Outcast's stick timer holds
	// the scout in place. Starting Q4 steering earlier would move it while
	// ST_CheckMoveState still expects it to stand there and fire.
	if ( scout && jk2::ScoutWaiting( academy, spawnArgs.GetInt( "stick" ), now ) ) {
		return;
	}
	if ( scout && spawnArgs.FindKey( "scoutPending" ) ) {
		const bool current = spawnArgs.GetInt( "scoutPending" ) == gameLocal.GetSpawnId( &target );
		spawnArgs.Delete( "scoutPending" );
		if ( !current || move.fl.moving ) {
			spawnArgs.Delete( "scoutGoal" );
			spawnArgs.Delete( "scoutStopAtLOS" );
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::IDLE ) );
			return;
		}
		const bool tracking = spawnArgs.FindKey( "scoutGoal" ) != NULL;
		const bool started =
			tracking ? MoveTo( spawnArgs.GetVector( "scoutGoal" ), jk2::TrackingRadius( academy ) ) : MoveToEnemy( );
		if ( !started ) {
			HoldTrooperPosition( *this );
			return;
		}
	}
	const bool		  visible = TargetVisibleSP( target, false );
	jk2::squadState_t next	  = jk2::squadState_t::STAND_AND_SHOOT;
	if ( move.moveCommand == MOVE_TO_ENEMY && move.goalEntity == enemy.ent ) {
		const char *attack =
			spawnArgs.GetString( "weapon_attack", spawnArgs.FindKey( "def_attack_bryar" ) ? "bryar" : "e11" );
		const bool clear =
			scout && !academy && visible && InInfantryFiringCone( ) && HasRifleShot( target, InfantryMuzzle( attack ) );
		if ( !jk2::StopDirectHunt( academy, visible, clear ) ) {
			return;
		}
	} else {
		const bool moving = move.moveCommand == MOVE_TO_POSITION;
		if ( !moving && move.moveStatus != MOVE_STATUS_DONE ) {
			return;
		}
		const float distance = ( target.GetPhysics( )->GetOrigin( ) - physicsObj.GetOrigin( ) ).LengthSqr( );
		// Academy STEER::GoTo may stop within 100 units. Its independent
		// ST_CheckMoveState test still uses 16 or the optional LOS stop.
		const int	radius = 16;
		const bool	reached =
			moving ? ReachedPos( move.moveDest, MOVE_TO_POSITION, radius )
				   : point || ( spawnArgs.FindKey( "scoutGoal" ) &&
								ReachedPos( spawnArgs.GetVector( "scoutGoal" ), MOVE_TO_POSITION, radius ) );
		if ( !moving && !reached && !( academy && spawnArgs.FindKey( "scoutGoal" ) ) ) {
			spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::IDLE ) );
			return;
		}
		const bool stopAtSight =
			jk2::StopScoutAtSight( academy, scout, spawnArgs.GetBool( point ? "cp_stopAtLOS" : "scoutStopAtLOS" ) );
		if ( !jkx::ScoutReachedSP( academy, reached, visible && stopAtSight, stopAtSight, distance ) ) {
			spawnArgs.SetInt( "roamTime",
							  now + ( academy ? DecisionDelay( 8000, 9000 ) : DecisionDelay( 4000, 8000 ) ) );
			return;
		}
		if ( point ) {
			spawnArgs.SetBool( "cp_arrived", true );
			if ( state == jk2::squadState_t::RETREAT ) {
				spawnArgs.SetInt( "duck", now + Max( 0, spawnArgs.GetInt( "health" ) - health ) * 100 );
				spawnArgs.SetInt( "hideTime", now + DecisionDelay( 3000, 7000 ) );
				spawnArgs.Delete( "flee" );
				next = jk2::squadState_t::COVER;
			} else {
				spawnArgs.SetInt( "hideTime", now + DecisionDelay( 2000, 4000 ) );
			}
		}
		spawnArgs.SetInt( "attackDelay", now + DecisionDelay( 250, 500 ) );
		spawnArgs.SetInt( "roamTime", now + ( academy ? DecisionDelay( 8000, 15000 ) : DecisionDelay( 1000, 4000 ) ) );
		if ( academy && !jk2::RandomInteger( gameLocal.random, 4 ) ) {
			spawnArgs.SetInt( "duck", now + DecisionDelay( 5000, 10000 ) );
		}
	}
	if ( DebugActions( ) ) {
		gameLocal.Printf( "ST_SCOUT_STOP actor=%s point=%d state=%d roam=%d\n", GetName( ),
						  spawnArgs.GetInt( "cp_point" ), static_cast<int>( next ), spawnArgs.GetInt( "roamTime" ) );
	}
	StopMove( MOVE_STATUS_DONE );
	spawnArgs.Delete( "scoutGoal" );
	spawnArgs.Delete( "scoutStopAtLOS" );
	spawnArgs.SetInt( "squadState", static_cast<int>( next ) );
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
	const jk2::squadState_t state = static_cast<jk2::squadState_t>( spawnArgs.GetInt( "squadState" ) );
	if ( state != jk2::squadState_t::SCOUT && GetGameTitle( ) == jkx::GAME_JK2 &&
		 spawnArgs.FindKey( "scoutPending" ) ) {
		spawnArgs.Delete( "scoutPending" );
		spawnArgs.Delete( "scoutGoal" );
	}
	const bool ordered = spawnArgs.FindKey( "scoutGoal" ) || state == jk2::squadState_t::SCOUT ||
						 state == jk2::squadState_t::TRANSITION || state == jk2::squadState_t::RETREAT;
	if ( ordered && enemy.ent && IsType( jkxStormtrooper::Type ) && !gameLocal.isMultiplayer ) {
		const bool advancing = move.fl.moving && move.startTime < gameLocal.time &&
							   ( move.moveCommand == MOVE_TO_POSITION || move.moveCommand == MOVE_TO_ENEMY );
		const bool failed	 = move.moveStatus == MOVE_STATUS_DEST_NOT_FOUND ||
							   move.moveStatus == MOVE_STATUS_DEST_UNREACHABLE ||
							   ( advancing && physicsObj.GetMoveResult( ) == MM_BLOCKED );
		const bool hit		 = advancing && physicsObj.GetSlideMoveEntity( ) == enemy.ent.GetEntity( );
		if ( jk2::HoldAfterMove( GetGameTitle( ) == jkx::GAME_JK3, failed, hit, !CanAcceptSquadGoal( ) ) ) {
			if ( failed && group && !hit ) {
				TransferMoveGoal( *group );
			}
			HoldTrooperPosition( *this );
			StopMove( MOVE_STATUS_DONE );
			TurnToward( enemy.lastKnownPosition );
			UpdateAction( );
			return;
		}
	}
	if ( group ) {
		Commander( *group );
		if ( !enemy.ent ) {
			return;
		}
		UpdateSquadContact( *group );
	} else if ( IsType( jkxStormtrooper::Type ) && static_cast<jkxStormtrooper *>( this )->CheckCombatDanger( ) ) {
		return;
	}
	TurnToward( enemy.lastKnownPosition );
	if ( !RangedChaseEnabled( ) || IsHoldingPosition( ) ) {
		if ( move.fl.moving ) {
			StopMove( MOVE_STATUS_DONE );
		}
	} else if ( !spawnArgs.FindKey( "scoutPending" ) && spawnArgs.GetBool( "cover_nearest" ) && UpdateCombatPoint( ) ) {
		combat.tacticalCurrent = AITACTICAL_RANGED;
	} else if ( !group && !spawnArgs.FindKey( "scoutPending" ) && !enemy.fl.visible &&
				move.moveCommand != MOVE_TO_ENEMY && CanAcceptSquadGoal( ) && !spawnArgs.GetInt( "cp_point" ) &&
				MoveToEnemy( ) ) {
		spawnArgs.SetInt( "squadState", static_cast<int>( jk2::squadState_t::SCOUT ) );
	}
	CheckScoutArrival( );
	UpdateAction( );
}
