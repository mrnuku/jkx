#include "../../Game_local.h"
#include "Stormtrooper.h"
#include "Squad.h"
#include "SquadTactics.h"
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

bool Eligible( const jkxStormtrooper &actor ) {
	return actor.health > 0 && !actor.IsHidden( ) && !actor.spawnArgs.GetBool( "no_groups" ) &&
		   actor.spawnArgs.GetInt( "mind_trick_until" ) <= gameLocal.time &&
		   actor.spawnArgs.GetInt( "interrogating" ) <= gameLocal.time &&
		   AllowsSquadWeapon( jkxWeaponFire::Equipped( actor ) );
}

void Refresh( squad_t &group ) {
	if ( !group.members.Num( ) ) {
		return;
	}
	idEntity *target = Resolve( group.target );
	if ( !target || target->health <= 0 ) {
		group.members.Clear( );
		return;
	}
	const bool validate = gameLocal.time >= group.nextValidation;
	pvsHandle_t pvs;
	if ( validate ) {
		group.nextValidation = gameLocal.time + 500 + jk2::RandomInteger( gameLocal.random, 2001 );
		pvs					 = gameLocal.pvs.SetupCurrentPVS( target->GetPVSAreas( ), target->GetNumPVSAreas( ) );
	}
	memset( group.stateCounts, 0, sizeof( group.stateCounts ) );
	group.commander = 0;
	group.morale	= group.moraleAdjust + EnemyMorale( target->health, jkxWeaponFire::Equipped( *target ) );
	int rank		= -1;
	for ( int i = 0; i < group.members.Num( ); ) {
		idEntity		*entity = Resolve( group.members[ i ] );
		jkxStormtrooper *actor =
			entity && entity->IsType( jkxStormtrooper::Type ) ? static_cast<jkxStormtrooper *>( entity ) : NULL;
		if ( !actor || actor->health <= 0 ||
			 ( validate && ( !Eligible( *actor ) || actor->team != group.team ||
							 ( actor->GetEnemy( ) ? actor->GetEnemy( ) != target
												  : !gameLocal.pvs.InCurrentPVS( pvs, actor->GetPVSAreas( ),
																				 actor->GetNumPVSAreas( ) ) ) ) ) ) {
			if ( actor && actor->health <= 0 ) {
				group.moraleAdjust -= actor->spawnArgs.GetInt( "rank" );
			}
			if ( i < group.activeMember ) {
				--group.activeMember;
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
			group.commander = group.members[ i ];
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

squad_t *CombatSquad( jkxStormtrooper &self ) {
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
			if ( group.target == targetId && group.team == self.team ) {
				return &group;
			}
			group.members.Remove( id );
			group.nextValidation = 0;
		}
		if ( !available && !group.members.Num( ) ) {
			available = &group;
		} else if ( !matching && group.members.Num( ) && group.target == targetId && group.team == self.team &&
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
		matching->target		 = targetId;
		matching->team			 = self.team;
		matching->lastPosition	 = target->GetPhysics( )->GetOrigin( );
		matching->lastSeen		 = gameLocal.time;
		matching->lastClearShot	 = gameLocal.time;
		matching->nextDecision	 = gameLocal.time;
		matching->activeMember	 = 0;
		matching->morale		 = 0;
		matching->moraleAdjust	 = 0;
		matching->moraleDebounce = 0;
		matching->commander		 = id;
		matching->nextValidation = gameLocal.time + 2000;
	}
	matching->members.Append( id );
	idEntity *commander = Resolve( matching->commander );
	if ( !commander || self.spawnArgs.GetInt( "rank" ) > commander->spawnArgs.GetInt( "rank" ) ) {
		matching->commander = id;
	}
	if ( creating ) {
		// AI_GetGroup collects same-enemy actors and unalerted actors in the
		// enemy's PVS. Joining never assigns an enemy to an unalerted member.
		const pvsHandle_t pvs = gameLocal.pvs.SetupCurrentPVS( target->GetPVSAreas( ), target->GetNumPVSAreas( ) );
		idList<int>		  candidates;
		for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity; entity = entity->spawnNode.Next( ) ) {
			if ( entity != &self && entity->IsType( jkxStormtrooper::Type ) ) {
				candidates.Append( entity->entityNumber );
			}
		}
		candidates.Sort( );
		for ( int i = 0; i < candidates.Num( ) && matching->members.Num( ) < matching->members.Max( ); ++i ) {
			jkxStormtrooper *candidate = static_cast<jkxStormtrooper *>( gameLocal.entities[ candidates[ i ] ] );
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
					 Resolve( matching->commander )->spawnArgs.GetInt( "rank" ) ) {
					matching->commander = candidateId;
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
		save.WriteInt( group.target );
		save.WriteInt( group.commander );
		save.WriteInt( group.team );
		save.WriteInt( group.nextValidation );
		save.WriteInt( group.nextDecision );
		save.WriteInt( group.activeMember );
		save.WriteInt( group.lastSeen );
		save.WriteInt( group.lastClearShot );
		save.WriteInt( group.morale );
		save.WriteInt( group.moraleAdjust );
		save.WriteInt( group.moraleDebounce );
		save.WriteVec3( group.lastPosition );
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
		save.ReadInt( group.target );
		save.ReadInt( group.commander );
		save.ReadInt( group.team );
		save.ReadInt( group.nextValidation );
		save.ReadInt( group.nextDecision );
		save.ReadInt( group.activeMember );
		save.ReadInt( group.lastSeen );
		save.ReadInt( group.lastClearShot );
		save.ReadInt( group.morale );
		save.ReadInt( group.moraleAdjust );
		save.ReadInt( group.moraleDebounce );
		save.ReadVec3( group.lastPosition );
		for ( int i = 0; i < count; ++i ) {
			int member;
			save.ReadInt( member );
			group.members.Append( member );
		}
	}
}
}
