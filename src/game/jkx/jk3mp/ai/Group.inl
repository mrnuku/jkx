// Copyright (C) 2026 JKX
#include "Group.h"

namespace jkx {

static idCVar d_noGroupAI( "d_noGroupAI", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
						   "disable Academy arena NPC group decisions" );

// Each Q4 instance corresponds to a separate Raven level. Campaign
// squads are serialized independently. Arena members use spawn IDs.
static jk2::squad_t arenaSquads[ MAX_INSTANCES ][ 32 ];

static idEntity *SquadEntityJK3MP( int id ) {
	idEntityPtr<idEntity> ref;
	return id && ref.SetSpawnId( id ) ? ref.GetEntity( ) : NULL;
}

jkxNPC *GroupMemberJK3MP( const jk2::squad_t &group, int index ) {
	if ( index < 0 || index >= group.members.Num( ) ) {
		return NULL;
	}
	idEntity *member = SquadEntityJK3MP( group.members[ index ] );
	return member && member->IsType( jkxNPC::Type ) ? static_cast<jkxNPC *>( member ) : NULL;
}

void ClearSquadsJK3MP( ) {
	for ( int i = 0; i < MAX_INSTANCES; ++i ) {
		for ( jk2::squad_t &group : arenaSquads[ i ] ) {
			group.members.Clear( );
		}
	}
}

void ShiftSquadsJK3MP( int msec ) {
	if ( gameLocal.world ) {
		idDict			 &args	= gameLocal.world->spawnArgs;
		const idKeyValue *entry = NULL;
		while ( ( entry = args.MatchPrefix( "groupSpeechDebounceTime", entry ) ) != NULL ) {
			const char *key		 = entry->GetKey( );
			const int	deadline = args.GetInt( key );
			if ( deadline ) {
				args.SetInt( key, mpMatchAddMillisecondsClamped( deadline, msec ) );
			}
		}
	}
	for ( int i = 0; i < MAX_INSTANCES; ++i ) {
		for ( jk2::squad_t &group : arenaSquads[ i ] ) {
			if ( !group.members.Num( ) ) {
				continue;
			}
			group.memberValidateTime = mpMatchAddMillisecondsClamped( group.memberValidateTime, msec );
			if ( group.moraleDebounce ) {
				group.moraleDebounce = mpMatchAddMillisecondsClamped( group.moraleDebounce, msec );
			}
			if ( group.enemySpawnId ) {
				group.lastSeenEnemyTime = mpMatchAddMillisecondsClamped( group.lastSeenEnemyTime, msec );
				group.lastClearShotTime = mpMatchAddMillisecondsClamped( group.lastClearShotTime, msec );
			}
		}
	}
}

static bool SquadActorJK3MP( const jkxNPC &actor ) {
	return gameLocal.isMultiplayer && gameLocal.isServer && actor.GetGameTitle( ) == GAME_JK3 &&
		   actor.GetInstance( ) >= 0 && actor.GetInstance( ) < MAX_INSTANCES && !d_noGroupAI.GetBool( );
}

static jk2::squad_t *MemberSquadJK3MP( const jkxNPC &self ) {
	const int id = gameLocal.GetSpawnId( &self );
	for ( jk2::squad_t &group : arenaSquads[ self.GetInstance( ) ] ) {
		if ( group.members.FindIndex( id ) >= 0 ) {
			return &group;
		}
	}
	return NULL;
}

jk2::squad_t *CurrentSquadJK3MP( const jkxNPC &self ) {
	if ( !SquadActorJK3MP( self ) || self.spawnArgs.GetBool( "no_groups" ) || self.health <= 0 ) {
		return NULL;
	}
	jk2::squad_t *group = MemberSquadJK3MP( self );
	if ( !group || group->team != int( ArenaNPCSide( self ) ) ) {
		return NULL;
	}
	idEntity *enemy = self.GetEnemy( );
	if ( enemy && ( group->enemySpawnId != gameLocal.GetSpawnId( enemy ) ||
					!RecentSquadEnemyJK3MP( gameLocal.time, self.spawnArgs.GetInt( "enemyLastSeenTime" ) ) ) ) {
		return NULL;
	}
	return group;
}

static bool SquadEligibleJK3MP( const jkxNPC &member ) {
	const idDict &args = member.spawnArgs;
	if ( member.health <= 0 || member.IsHidden( ) || args.GetBool( "no_groups" ) || args.GetBool( "emplaced" ) ||
		 args.GetInt( "mind_trick_until" ) > gameLocal.time || !TimerDone( args, "interrogating", gameLocal.time ) ||
		 !SquadWeaponJK3MP( jkxWeaponFire::Equipped( member ) ) ) {
		return false;
	}
	const char *const excluded[] = { "atst",		 "probe",		"seeker", "remote", "sentry",
									 "interrogator", "minemonster", "howler", "mark1",	"mark2" };
	const char		 *kind		 = args.GetString( "npc_class" );
	for ( const char *name : excluded ) {
		if ( !idStr::Icmp( kind, name ) ) {
			return false;
		}
	}
	return true;
}

static bool SquadAcceptsJK3MP( const jk2::squad_t &group, jkxNPC &member, idEntity *enemy ) {
	if ( int( ArenaNPCSide( member ) ) != group.team || !SquadEligibleJK3MP( member ) ) {
		return false;
	}
	idEntity *target = member.GetEnemy( );
	if ( enemy ) {
		return SquadGoalJK3MP( target == enemy, target != NULL, !target && member.SharesPVS( *enemy ) );
	}
	idEntity *center = SquadEntityJK3MP( group.commanderSpawnId );
	if ( !center ) {
		center = GroupMemberJK3MP( group, 0 );
	}
	return !target && center &&
		   IdleSquadJK3MP( ( ArenaSenseOrigin( member ) - ArenaSenseOrigin( *center ) ).LengthSqr( ),
						   member.SharesPVS( *center ) );
}

void SetSquadStateJK3MP( jkxNPC &self, int state ) {
	if ( state < 0 || state >= int( jk2::squadState_t::COUNT ) ) {
		return;
	}
	const int previous = self.spawnArgs.GetInt( "squadState" );
	if ( previous == state ) {
		return;
	}
	jk2::squad_t *group = SquadActorJK3MP( self ) ? MemberSquadJK3MP( self ) : NULL;
	if ( group ) {
		if ( previous >= 0 && previous < int( jk2::squadState_t::COUNT ) && group->stateCounts[ previous ] > 0 ) {
			--group->stateCounts[ previous ];
		}
		++group->stateCounts[ state ];
	}
	self.spawnArgs.SetInt( "squadState", state );
}

static void CountMemberJK3MP( jk2::squad_t &group, jkxNPC &member ) {
	const int state = member.spawnArgs.GetInt( "squadState" );
	if ( state >= 0 && state < int( jk2::squadState_t::COUNT ) ) {
		++group.stateCounts[ state ];
	}
	idEntity *commander = SquadEntityJK3MP( group.commanderSpawnId );
	if ( !commander || member.spawnArgs.GetInt( "rank" ) > commander->spawnArgs.GetInt( "rank" ) ) {
		group.commanderSpawnId = gameLocal.GetSpawnId( &member );
	}
}

static void AddMemberJK3MP( jk2::squad_t &group, jkxNPC &member ) {
	group.members.Append( gameLocal.GetSpawnId( &member ) );
	CountMemberJK3MP( group, member );
}

static void EraseMemberJK3MP( jk2::squad_t &group, int index ) {
	if ( index < group.activeMemberNum ) {
		--group.activeMemberNum;
	}
	group.members.RemoveIndex( index );
}

static void RefreshGroupJK3MP( jk2::squad_t &group, int instance, idEntity *enemy ) {
	const bool validate	   = gameLocal.time > group.memberValidateTime;
	group.commanderSpawnId = 0;
	memset( group.stateCounts, 0, sizeof( group.stateCounts ) );
	group.morale = group.moraleAdjust;
	for ( int i = 0; i < group.members.Num( ); ) {
		jkxNPC *member = GroupMemberJK3MP( group, i );
		if ( !member || member->health <= 0 || member->GetInstance( ) != instance ||
			 ( validate && !SquadAcceptsJK3MP( group, *member, enemy ) ) ) {
			EraseMemberJK3MP( group, i );
			continue;
		}
		CountMemberJK3MP( group, *member );
		const int rank = member->spawnArgs.GetInt( "rank" );
		group.morale += rank < jk2::RANK_ENSIGN ? 1 : rank;
		++i;
	}
	if ( validate ) {
		group.memberValidateTime = gameLocal.time + 500 + jk2::RandomInteger( gameLocal.random, 2001 );
	}
	if ( enemy ) {
		group.morale += jk2::EnemyMorale( enemy->health, SquadMoraleWeaponJK3MP( jkxWeaponFire::Equipped( *enemy ) ) );
	}
	if ( group.moraleDebounce < gameLocal.time ) {
		group.moraleAdjust += group.moraleAdjust > 0 ? -1 : ( group.moraleAdjust < 0 ? 1 : 0 );
		group.moraleDebounce = gameLocal.time + 1000;
	}
	group.nextDecision = 0;
}

void RefreshSquadsJK3MP( ) {
	if ( !gameLocal.isMultiplayer || !gameLocal.isServer || d_noGroupAI.GetBool( ) ) {
		return;
	}
	for ( int instance = 0; instance < MAX_INSTANCES; ++instance ) {
		for ( jk2::squad_t &group : arenaSquads[ instance ] ) {
			if ( !group.members.Num( ) ) {
				continue;
			}
			idEntity *enemy = SquadEntityJK3MP( group.enemySpawnId );
			if ( group.enemySpawnId && ( !enemy || enemy->GetInstance( ) != instance || enemy->health <= 0 ) ) {
				group.members.Clear( );
				continue;
			}
			// AI_RefreshGroup merges into earlier slots. Idle patrols
			// still require proximity and PVS for each transferring actor.
			for ( jk2::squad_t &earlier : arenaSquads[ instance ] ) {
				if ( &earlier == &group || !group.members.Num( ) ) {
					break;
				}
				if ( !earlier.members.Num( ) || earlier.team != group.team ||
					 earlier.enemySpawnId != group.enemySpawnId ||
					 !MergeSquadsJK3MP( earlier.members.Num( ), group.members.Num( ) ) ) {
					continue;
				}
				for ( int i = 0; i < group.members.Num( ); ) {
					jkxNPC *member = GroupMemberJK3MP( group, i );
					if ( member && member->GetInstance( ) == instance &&
						 SquadAcceptsJK3MP( earlier, *member, enemy ) ) {
						AddMemberJK3MP( earlier, *member );
						EraseMemberJK3MP( group, i );
					} else {
						++i;
					}
				}
			}
			if ( group.members.Num( ) ) {
				RefreshGroupJK3MP( group, instance, enemy );
			}
		}
	}
}

jk2::squad_t *CombatSquadJK3MP( jkxNPC &self ) {
	if ( !SquadActorJK3MP( self ) || !SquadEligibleJK3MP( self ) ) {
		return NULL;
	}
	if ( MemberSquadJK3MP( self ) ) {
		return CurrentSquadJK3MP( self );
	}
	idEntity *enemy = self.GetEnemy( );
	if ( enemy && ( !enemy->IsType( idActor::Type ) || enemy->GetInstance( ) != self.GetInstance( ) ||
					!RecentSquadEnemyJK3MP( gameLocal.time, self.spawnArgs.GetInt( "enemyLastSeenTime" ) ) ) ) {
		return NULL;
	}
	const int	  target	= enemy ? gameLocal.GetSpawnId( enemy ) : 0;
	jk2::squad_t *available = NULL;
	for ( jk2::squad_t &group : arenaSquads[ self.GetInstance( ) ] ) {
		if ( !group.members.Num( ) ) {
			if ( !available ) {
				available = &group;
			}
		} else if ( group.enemySpawnId == target && group.members.Num( ) < group.members.Max( ) &&
					SquadAcceptsJK3MP( group, self, enemy ) ) {
			AddMemberJK3MP( group, self );
			return &group;
		}
	}
	if ( !available ) {
		return NULL;
	}
	jk2::squad_t &group		 = *available;
	group.enemySpawnId		 = target;
	group.team				 = int( ArenaNPCSide( self ) );
	group.commanderSpawnId	 = gameLocal.GetSpawnId( &self );
	group.activeMemberNum	 = 0;
	group.memberValidateTime = gameLocal.time + 2000;
	group.morale = group.moraleAdjust = group.moraleDebounce = 0;
	group.nextDecision										 = 0;
	group.lastSeenEnemyTime = group.lastClearShotTime = enemy ? gameLocal.time : 0;
	group.enemyLastSeenPos							  = enemy ? ArenaSenseOrigin( *enemy ) : vec3_origin;
	memset( group.stateCounts, 0, sizeof( group.stateCounts ) );
	// Raven looks up the enemy waypoint for both ends of each path.
	// Costs tie, so keep entity order, including the initiating actor.
	for ( int i = 0; i < gameLocal.num_entities && group.members.Num( ) < group.members.Max( ); ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( !entity || entity->GetInstance( ) != self.GetInstance( ) || !entity->IsType( jkxNPC::Type ) ) {
			continue;
		}
		jkxNPC &member = *static_cast<jkxNPC *>( entity );
		if ( !MemberSquadJK3MP( member ) && SquadAcceptsJK3MP( group, member, enemy ) ) {
			AddMemberJK3MP( group, member );
		}
	}
	return group.members.FindIndex( gameLocal.GetSpawnId( &self ) ) < 0 ? NULL : &group;
}

void CommandSquadJK3MP( jkxNPC &self ) {
	jk2::squad_t *group = CurrentSquadJK3MP( self );
	if ( !group || !group->enemySpawnId || group->nextDecision ) {
		return;
	}
	// ST_Commander runs on the first attacking member, not necessarily
	// the highest rank. AI_UpdateGroups releases this latch each frame.
	group->nextDecision = gameLocal.framenum + 1;
	self.SquadOrdersJK3MP( *group );
}

void SquadContactJK3MP( jkxNPC &self, bool inPVS, bool visible, bool clearShot ) {
	idEntity *enemy = self.GetEnemy( );
	if ( !enemy ) {
		return;
	}
	const squadContactMP_t contact = SquadContactKindJK3MP( inPVS, visible, clearShot );
	if ( contact != squadContactMP_t::None ) {
		self.spawnArgs.SetInt( "enemyLastSeenTime", gameLocal.time );
	}
	jk2::squad_t *group = CurrentSquadJK3MP( self );
	if ( !group ) {
		return;
	}
	if ( contact == squadContactMP_t::Visible || contact == squadContactMP_t::ClearShot ) {
		group->lastSeenEnemyTime = gameLocal.time;
		group->enemyLastSeenPos	 = ArenaSenseOrigin( *enemy );
	}
	if ( contact == squadContactMP_t::ClearShot ) {
		group->lastClearShotTime = gameLocal.time;
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) &&
		 gameLocal.time >= self.spawnArgs.GetInt( "squadReportTime" ) ) {
		idEntity *commander = SquadEntityJK3MP( group->commanderSpawnId );
		gameLocal.Printf(
			"JKX_SQUAD t=%d actor=%s commander=%s members=%d morale=%d buddy=%d contact=%d lastSeen=%d clearShot=%d\n",
			gameLocal.time, self.GetName( ), commander ? commander->GetName( ) : "none", group->members.Num( ),
			group->morale, group->ClosestBuddy( self ), int( contact ), group->lastSeenEnemyTime,
			group->lastClearShotTime );
		self.spawnArgs.SetInt( "squadReportTime", gameLocal.time + 1000 );
	}
}

static void DropAggressionJK3MP( jkxNPC &actor, int amount ) {
	const bool friendly = ArenaNPCSide( actor ) == npcTeamMP_t::Player;
	actor.spawnArgs.SetInt( "aggression",
							jk2::TrooperAggression( actor.spawnArgs.GetInt( "aggression", "3" ), -amount, friendly ) );
}

static void OfficerLossJK3MP( jk2::squad_t &group, jkxNPC &officer, int rank ) {
	group.moraleAdjust -= rank;
	bool steady = false;
	for ( int i = 0; i < group.members.Num( ); ++i ) {
		jkxNPC *actor = GroupMemberJK3MP( group, i );
		if ( !actor || actor == &officer || actor->health <= 0 ) {
			continue;
		}
		idDict &args = actor->spawnArgs;
		if ( SteadyOfficerJK3MP( args.GetInt( "rank" ) ) ) {
			steady = true;
		} else {
			DropAggressionJK3MP( *actor, 1 );
			args.SetInt( "currentAim", args.GetInt( "currentAim" ) - jk2::RandomInteger( gameLocal.random, 11 ) );
		}
	}
	const bool commander = group.commanderSpawnId == gameLocal.GetSpawnId( &officer );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SQUAD_LOSS t=%d actor=%s rank=%d commander=%d steady=%d moraleAdjust=%d\n",
						  gameLocal.time, officer.GetName( ), rank, int( commander ), int( steady ),
						  group.moraleAdjust );
	}
	if ( steady || !commander ) {
		return;
	}
	// BSET_FLEE may remove a member or replace its enemy mid-pass.
	const idStaticList<int, 31> members	 = group.members;
	const int					enemyId	 = group.enemySpawnId;
	const idVec3				position = ArenaSenseOrigin( officer );
	officer.spawnArgs.Delete( "squadSpeech" );
	for ( int i = 0; i < members.Num( ); ++i ) {
		const int id	= members[ i ];
		jkxNPC	 *actor = GroupMemberJK3MP( group, group.members.FindIndex( id ) );
		if ( !actor || actor == &officer || actor->health <= 0 ) {
			continue;
		}
		idDict	 &args		 = actor->spawnArgs;
		const int memberRank = args.GetInt( "rank" );
		if ( memberRank < jk2::RANK_ENSIGN ) {
			idEntity	*enemy	  = SquadEntityJK3MP( enemyId );
			const idVec3 origin	  = ArenaSenseOrigin( *actor );
			const float	 distance = enemy ? ( origin - ArenaSenseOrigin( *enemy ) ).LengthSqr( ) : idMath::INFINITY;
			const bool	 nearby	  = jk2::OfficerPanic( distance, ( origin - position ).LengthSqr( ) );
			const int	 roll	  = nearby ? 0 : jk2::RandomInteger( gameLocal.random, rank + 1 );
			if ( SquadPanicJK3MP( memberRank, nearby, roll ) ) {
				actor->StartFleeJK3MP( enemy, origin, 3000, 5000 );
				if ( SquadEntityJK3MP( id ) != actor || actor->health <= 0 ) {
					continue;
				}
			} else {
				args.SetBool( "underFire", true );
				args.SetInt( "attackDelay", gameLocal.time + 500 + jk2::RandomInteger( gameLocal.random, 2001 ) );
				DropAggressionJK3MP( *actor, 3 );
			}
			// Both ST_StartFlee and ST_MarkToCover recheck membership.
			// BSET_FLEE may have detached this actor since the decision.
			if ( group.members.Num( ) > 1 && MemberSquadJK3MP( *actor ) == &group ) {
				InvestigationSpeechJK3MP( *actor, "snd_cover", 5 );
			}
			args.SetInt( "currentAim", args.GetInt( "currentAim" ) - 1 - jk2::RandomInteger( gameLocal.random, 15 ) );
		}
		// The grunt penalty deliberately stacks with this second loss.
		args.SetInt( "currentAim", args.GetInt( "currentAim" ) - 1 - jk2::RandomInteger( gameLocal.random, 15 ) );
	}
}

void SquadMemberKilledJK3MP( jkxNPC &self ) {
	if ( !SquadActorJK3MP( self ) ) {
		return;
	}
	jk2::squad_t *group = MemberSquadJK3MP( self );
	if ( !group ) {
		return;
	}
	const int id   = gameLocal.GetSpawnId( &self );
	const int rank = self.spawnArgs.GetInt( "rank" );
	if ( rank >= jk2::RANK_ENSIGN ) {
		OfficerLossJK3MP( *group, self, rank );
	}
	const int index = group->members.FindIndex( id );
	if ( index < 0 ) {
		return;
	}
	const bool commanderDied = group->commanderSpawnId == id;
	EraseMemberJK3MP( *group, index );
	group->commanderSpawnId = 0;
	memset( group->stateCounts, 0, sizeof( group->stateCounts ) );
	for ( int i = 0; i < group->members.Num( ); ++i ) {
		jkxNPC *member = GroupMemberJK3MP( *group, i );
		if ( member ) {
			CountMemberJK3MP( *group, *member );
		}
	}
	// Speech belongs to the group, even when its speaker changes.
	idEntity *commander = SquadEntityJK3MP( group->commanderSpawnId );
	if ( commander && commanderDied && SquadEntityJK3MP( id ) == &self ) {
		commander->spawnArgs.SetInt( "squadSpeech", self.spawnArgs.GetInt( "squadSpeech" ) );
	}
}

} // namespace jkx
