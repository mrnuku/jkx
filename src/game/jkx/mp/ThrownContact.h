// Copyright (C) 2026 JKX
#pragma once
#include "Player.h"
#include "DuelContact.h"
#include "DamageContact.h"
#include "SiegeBrush.h"
#include "../combat/HitLocation.h"
#include "../entity/SeveredLimb.h"
#include "../weapon/SaberImpact.h"

namespace jkx {
inline bool ThrownSaberVisibleMP( const idVec3 &position, const idVec3 &origin ) {
	const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( position );
	const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, origin );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	return visible;
}

// CheckThrownSaberDamaged treats Academy NPCs as clients. They share
// player reach, duel isolation, guard and damage.
struct thrownContactMP_t {
	idActor *guard	 = NULL;
	int		 defense = 0;
};

inline bool ThrownContactMP( idActor &owner, const saberFlight_t &flight, int touched, bool spinning,
							 const idDict *primary, thrownContactMP_t &contact ) {
	const bool			  academy = owner.GetGameTitle( ) == GAME_JK3;
	const bool			  direct  = touched != ENTITYNUM_NONE;
	jkxMultiplayerPlayer *thrower =
		owner.IsType( jkxMultiplayerPlayer::Type ) ? static_cast<jkxMultiplayerPlayer *>( &owner ) : NULL;
	const float radius = spinning || flight.turnTime == gameLocal.time ? 50.0f : 30.0f;
	// thrownSaberTouch addresses only its collision partner. The separate
	// radius pass scans entity numbers until a hit consumes the wound clock.
	const int end = direct ? touched + 1 : gameLocal.num_entities;
	for ( int i = direct ? touched : 0; i >= 0 && i < end && i < ENTITYNUM_WORLD; ++i ) {
		idEntity *target = gameLocal.entities[ i ];
		if ( !target || target == &owner || !target->fl.takedamage || target->health <= 0 ||
			 target->GetInstance( ) != owner.GetInstance( ) ) {
			continue;
		}
		idPlayer  *player = target->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( target ) : NULL;
		jkxNPC	  *npc	  = academy && target->IsType( jkxNPC::Type ) && target->GetGameTitle( ) == GAME_JK3
								? static_cast<jkxNPC *>( target )
								: NULL;
		const bool client = player || npc;
		if ( ( player && player->spectating ) || ( client && DuelIsolatedMP( owner, *target ) ) ) {
			continue;
		}
		idVec3 origin =
			client ? OutcastActorOrigin( static_cast<idActor &>( *target ) ) : target->GetPhysics( )->GetOrigin( );
		const float gap = ( origin - flight.position ).Length( );
		if ( thrower && player && cvarSystem->GetCVarBool( "d_predictionLog" ) && gameLocal.isNewFrame ) {
			gameLocal.Printf( "JKX_REACH time=%d target=%d x=%.1f vx=%.1f gap=%.1f radius=%.1f replay=%d\n",
							  gameLocal.time, i, origin.x, target->GetPhysics( )->GetLinearVelocity( ).x, gap, radius,
							  gameLocal.RemotePredictionTics( ) );
		}
		const bool visible = gap < ( direct ? 256.0f : radius ) && ThrownSaberVisibleMP( flight.position, origin );
		if ( !jkx::ThrowReachMP( academy, direct, client, gap, radius, visible ) ) {
			continue;
		}
		const bool mover = target->IsType( idMover::Type ) || target->IsType( idMover_Binary::Type ) ||
						   target->IsType( idMover_Periodic::Type ) || target->IsType( jkxSiegeBrush::Type );
		if ( academy && mover ) {
			origin = target->GetPhysics( )->GetAbsBounds( ).GetCenter( );
		}
		trace_t sight;
		gameLocal.TracePoint( &owner, sight, flight.position, origin, MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE, &owner );
		if ( sight.fraction < 1 && sight.c.entityNum != i ) {
			continue;
		}
		if ( gameLocal.isClient ) {
			// Client prediction may turn the flight but cannot decide a hit.
			return true;
		}
		const saberImpact_t impact( owner, 0, *target, SaberImpulseFlagsMP( owner, 0 ) );
		idVec3				direction = sight.endpos - ( academy && !client ? origin : flight.position );
		if ( !direction.Normalize( ) && client ) {
			direction.Set( 0, 1, 0 );
		}
		if ( client ) {
			// A Master throw bypasses the victim's guard. Brush contacts
			// below still use the ordinary non-client damage.
			const bool			  master = thrower && thrower->IsJediMasterMP( );
			jkxMultiplayerPlayer *guard	 = player && player->IsType( jkxMultiplayerPlayer::Type )
											   ? static_cast<jkxMultiplayerPlayer *>( player )
											   : NULL;
			if ( !master && guard && guard->BlockThrownSaber( sight.endpos ) ) {
				contact.guard	= guard;
				contact.defense = guard->ForceRank( "saber_defense" );
			} else if ( !master && npc && npc->JediCanBlockJK3MP( sight.endpos, 999 ) ) {
				npc->RecordParryJK3MP( sight.endpos );
				contact.guard	= npc;
				contact.defense = npc->spawnArgs.GetInt( "saber_defense" );
				if ( thrower ) {
					thrower->SaberClash( sight.endpos );
				} else if ( owner.IsType( jkxNPC::Type ) ) {
					static_cast<jkxNPC &>( owner ).SaberClash( sight.endpos, *npc );
				}
			} else {
				const idDict *def = gameLocal.FindEntityDefDict( "damage_saber_1", false );
				if ( !def || def->GetFloat( "damage" ) <= 0 ) {
					continue;
				}
				const int	   before = target->health;
				const hitLoc_t region = player ? GetHitLocation( *player, INVALID_JOINT, &sight.endpos ) : HL_NONE;
				const int	   damage = MasterBladeDamageMP( 30, academy, master );
				DamageAtContactMP( *target, &owner, &owner, direction, "damage_saber_1",
								   damage / def->GetFloat( "damage" ), INVALID_JOINT, sight.endpos );
				if ( thrower ) {
					thrower->SaberHitMP( *target, sight.endpos, sight.c.normal, damage, true );
				}
				if ( player && player->health <= 0 && ( !primary || !primary->GetBool( "noDismemberment" ) ) ) {
					jkxSeveredLimb::CheckForDismembermentMP( *player, region, sight.endpos, before - player->health,
															 NULL );
				}
			}
			if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
				gameLocal.Printf( "JKX_THROW_CONTACT slot=%d time=%d target=%d block=%d hp=%d\n", owner.entityNumber,
								  gameLocal.time, i, int( contact.guard != NULL ), target->health );
			}
		} else {
			target->Damage( &owner, &owner, direction, "damage_saber_brush", 5.0f, INVALID_JOINT );
			if ( thrower ) {
				thrower->SaberHitMP( *target, sight.endpos, sight.c.normal, 5, true );
			}
		}
		return true;
	}
	return false;
}
}
