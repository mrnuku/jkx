// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "../OutcastRandom.h"
#include "AlertEvents.h"
#include "../jk3mp/ai/Perception.h"
#include "SightGrid.h"
#include "Waypoints.h"
#include "NPC.h"
#include "../weapon/WeaponFire.h"
#include "../sp/Inventory.h"
#include "../sp/DamagePolicy.h"
#include "../weapon/SaberBlade.h"
#include "../weapon/ThermalProjectile.h"

namespace jkx {

using alertPool_t = idStaticList<alertEvent_t, 32>;
static alertPool_t alerts;
static int		   nextAlertId;
static alertPool_t arenaAlerts[ MAX_INSTANCES ];
static int		   arenaId[ MAX_INSTANCES ];
static int		   arenaClearTime;

// g_active saves lastAngles before pmove. NPC_CheckEnemyStealth uses signed
// pitch and yaw deltas from that command, including cancellation between axes.
void RecordSightTurn( idActor &actor, const idAngles &before, const idAngles &after ) {
	if ( before.pitch == after.pitch && before.yaw == after.yaw ) {
		if ( actor.spawnArgs.FindKey( "sightTurnFrame" ) ) {
			actor.spawnArgs.Delete( "sightTurnFrame" );
			actor.spawnArgs.Delete( "sightTurnRatio" );
		}
		return;
	}
	const float turn =
		( idMath::AngleDelta( after.pitch, before.pitch ) + idMath::AngleDelta( after.yaw, before.yaw ) ) / 180.0f;
	actor.spawnArgs.SetInt( "sightTurnFrame", gameLocal.framenum );
	actor.spawnArgs.SetFloat( "sightTurnRatio", turn );
}

float SightTurn( const idActor &actor ) {
	const int frame = actor.spawnArgs.GetInt( "sightTurnFrame", "-2" );
	return frame >= gameLocal.framenum - 1 && frame <= gameLocal.framenum ? actor.spawnArgs.GetFloat( "sightTurnRatio" )
																		  : 0.0f;
}

void LitSaberAlert( idActor &owner, const idVec3 &position, float bladeLength ) {
	// G_CheckSpecialPersistentEvents publishes the lit blade every frame,
	// independently of the 200 ms corpse and missile debouncer.
	if ( !gameLocal.isMultiplayer && gameLocal.isNewFrame && bladeLength > 0.0f ) {
		AddAlertEvent( owner, position, 512, alertLevel_t::DISCOVERED, alertType_t::SIGHT );
	}
}

void ThrownSaberAlert( idActor &owner, const idVec3 &position, float bladeLength ) {
	LitSaberAlert( owner, position, bladeLength );
	if ( bladeLength > 0.0f && jk2::RandomInteger( gameLocal.random, 11 ) == 0 ) {
		AddAlertEvent( owner, position, 3.0f * bladeLength, alertLevel_t::DANGER, alertType_t::SIGHT, false, 100.0f );
	}
}

static void RemoveExpired( alertPool_t &pool ) {
	while ( pool.Num( ) && gameLocal.time - pool[ 0 ].time > alertClearTime ) {
		pool.RemoveIndex( 0 );
	}
}

void PlayerFootstepAlert( idPlayer &player, footfall_t contact, int water ) {
	const idPhysics &physics = *player.GetPlayerPhysics( );
	const idVec3	&feet	 = physics.GetOrigin( );
	const idVec3	 origin	 = feet - physics.GetGravityNormal( ) * 24.0f;
	if ( contact == footfall_t::LADDER ) {
		AddAlertEvent( player, origin, 128, alertLevel_t::MINOR, alertType_t::SOUND, true );
	} else if ( contact == footfall_t::RUN ) {
		AddAlertEvent( player, feet, 256, alertLevel_t::MINOR, alertType_t::SOUND, true );
	} else if ( contact == footfall_t::SPLASH || contact == footfall_t::WADE ) {
		// Water height selects the sound, but the AI alert pair follows
		// the sampled depth. A knee-high wade may still be waterlevel 1.
		if ( water == WATERLEVEL_FEET ) {
			AddAlertEvent( player, origin, 384, alertLevel_t::SUSPICIOUS, alertType_t::SOUND );
			AddAlertEvent( player, origin, 512, alertLevel_t::MINOR, alertType_t::SIGHT );
		} else {
			AddAlertEvent( player, origin, 256, alertLevel_t::MINOR, alertType_t::SOUND );
			AddAlertEvent( player, origin, 512, alertLevel_t::SUSPICIOUS, alertType_t::SIGHT );
		}
	}
}

static void PublishAlert( alertPool_t &pool, int id, idEntity &owner, const idVec3 &position, float radius,
						  alertLevel_t level, alertType_t type, bool needLOS, float addLight ) {
	RemoveExpired( pool );
	if ( pool.Num( ) == pool.Max( ) ) {
		pool.RemoveIndex( 0 );
	}
	const alertEvent_t event = { position, radius,		   level,	type,	 gameLocal.GetSpawnId( &owner ),
								 id,	   gameLocal.time, needLOS, addLight };
	pool.Append( event );
	if ( !idStr::Cmp( ai_debugActions.GetString( ), "*" ) ) {
		gameLocal.Printf( "NPC_ALERT t=%d owner=%s id=%d type=%d level=%d radius=%g origin=%s\n", gameLocal.time,
						  owner.GetName( ), event.id, int( type ), int( level ), radius, position.ToString( ) );
	}
}

void AddAlertEvent( idEntity &owner, const idVec3 &position, float radius, alertLevel_t level, alertType_t type,
					bool needLOS, float addLight ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return;
	}
	PublishAlert( alerts, AlertID( gameLocal.gameTitle, type, nextAlertId++ ), owner, position, radius, level, type,
				  needLOS, addLight );
}

void AddAlertEventJK3MP( idEntity &owner, const idVec3 &position, float radius, alertLevel_t level, alertType_t type,
						 bool needLOS, float addLight ) {
	// Keep SP-only weapon and movement notices out of the arena. Only the
	// authoritative MP producers use this path. Both MP senses post-increment.
	const int instance = owner.GetInstance( );
	if ( !gameLocal.isServer || gameLocal.GameVariant( ) != gameVariant_t::JK3MP || instance < 0 ||
		 instance >= MAX_INSTANCES ) {
		return;
	}
	PublishAlert( arenaAlerts[ instance ], arenaId[ instance ]++, owner, position, radius, level, type, needLOS,
				  addLight );
}

struct listener_t {
	const idActor &actor;
	float		   earshot;
	float		   visrange;
	float		   horizontalFov;
	float		   verticalFov;

	bool HasOwner( const alertEvent_t &event ) const {
		idEntityPtr<idEntity> owner;
		owner.SetSpawnId( event.ownerSpawnId );
		return owner.GetEntity( ) != NULL;
	}

	float DistanceSquared( const alertEvent_t &event ) const {
		return ( event.position - OutcastActorOrigin( actor ) ).LengthSqr( );
	}

	bool InFOV( const alertEvent_t &event ) const {
		const idAngles direction = ( event.position - actor.GetEyePosition( ) ).ToAngles( );
		const idAngles facing	 = actor.viewAxis.ToAngles( );
		return idMath::Fabs( idMath::AngleNormalize180( direction.yaw - facing.yaw ) ) <= horizontalFov &&
			   idMath::Fabs( idMath::AngleNormalize180( direction.pitch - facing.pitch ) ) <= verticalFov;
	}

	bool ClearLOS( const alertEvent_t &event ) const {
		trace_t trace;
		gameLocal.TracePoint( &actor, trace, actor.GetEyePosition( ), event.position, MASK_OPAQUE, &actor );
		if ( !idStr::Cmp( ai_debugActions.GetString( ), actor.GetName( ) ) ) {
			gameLocal.Printf( "NPC_ALERT_LOS actor=%s id=%d fraction=%g hit=%d end=%s\n", actor.GetName( ), event.id,
							  trace.fraction, trace.c.entityNum, trace.endpos.ToString( ) );
		}
		return trace.fraction == 1.0f;
	}
};

static listener_t AlertListener( const idActor &actor ) {
	const idDict &args	= actor.spawnArgs;
	const float	  range = args.GetFloat( "vis_range", args.GetString( "visRange", "1024" ) );
	// NPC_stats already halved the authored vertical angle. InFOV
	// compares each stored stat directly to the absolute angular delta.
	const float horizontal = args.FindKey( "hfov" ) ? args.GetFloat( "hfov" ) : args.GetFloat( "fov", "180" ) * 0.5f;
	return { actor, args.GetFloat( "earshot", args.GetString( "earRange", "1024" ) ), range, horizontal,
			 args.GetFloat( "vfov", "60" ) };
}

void AlertTeam( idActor &victim, idActor &attacker, float radius, float soundDist ) {
	if ( gameLocal.isClient || victim.GetInstance( ) != attacker.GetInstance( ) ) {
		return;
	}
	const idVec3 origin = OutcastActorOrigin( victim );
	idEntity	*nearby[ 128 ];
	const int count = gameLocal.EntitiesTouchingBounds( &victim, idBounds( origin ).Expand( radius ), MASK_MONSTERSOLID,
														nearby, 128 );
	const alertEvent_t event = { origin };
	for ( int i = 0; i < count; ++i ) {
		idEntity *entity = nearby[ i ];
		if ( entity == &victim || entity == &attacker || !entity->IsType( jkxNPC::Type ) ||
			 entity->GetInstance( ) != victim.GetInstance( ) || entity->health <= 0 ) {
			continue;
		}
		jkxNPC &npc = *static_cast<jkxNPC *>( entity );
		if ( npc.team != victim.team || npc.GetEnemy( ) || npc.spawnArgs.GetBool( "ignore_alerts" ) ||
			 !npc.spawnArgs.GetBool( "look_for_enemies", "1" ) || npc.spawnArgs.GetBool( "no_groups" ) ||
			 ( !gameLocal.isMultiplayer && npc.combat.fl.ignoreEnemies ) ) {
			continue;
		}
		const listener_t listener = AlertListener( npc );
		const float		 distance = listener.DistanceSquared( event );
		// Near sounds can pass through doors. Release the PVS handle before
		// SetEnemy, which can send an anger alert to the next group.
		if ( TeamAlertNeedsPVS( distance ) ) {
			const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( origin );
			const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, OutcastActorOrigin( npc ) );
			gameLocal.pvs.FreeCurrentPVS( pvs );
			if ( !visible ) {
				continue;
			}
		}
		if ( TeamAlertNeedsSight( distance, soundDist ) &&
			 ( !listener.InFOV( event ) || !listener.ClearLOS( event ) ) ) {
			continue;
		}
		npc.SetEnemy( &attacker );
	}
}

void DeathAlert( idActor &victim, idEntity *attacker, const char *damage, bool head, bool cliff ) {
	if ( !attacker || !attacker->IsType( idActor::Type ) || gameLocal.isClient ) {
		return;
	}
	const gameVariant_t variant = GameVariant( victim.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == gameVariant_t::NONE || variant == gameVariant_t::JK2MP ||
		 ( gameLocal.isMultiplayer && &victim == attacker ) ) {
		return;
	}
	const bool quiet  = variant == gameVariant_t::JK3SP &&
						( !idStr::Icmp( damage, "damage_force_drain" ) || !idStr::Icmp( damage, "noghri_gas_damage" ) );
	const bool sniper = !idStr::Icmp( damage, "disruptor_alt_damage" );
	const bool held	  = victim.spawnArgs.GetInt( "force_grip_until" ) > gameLocal.time ||
						victim.spawnArgs.GetInt( "force_drained_until" ) > gameLocal.time ||
						!idStr::Icmp( damage, "damage_force_grip" );
	const bool silent =
		head && !NonLocationSpecificDamage( victim.GetGameTitle( ), damage ) && idStr::Icmp( damage, "thermal_direct" );
	const int sound = DeathSoundRange( variant, quiet, sniper, silent, held, cliff );
	AlertTeam( victim, *static_cast<idActor *>( attacker ), 512, float( sound ) );
}

const alertEvent_t *CheckAlertEvents( idActor &actor, int ignoreAlert, alertLevel_t minimum, bool requireOwner,
									  alertSense_t sense ) {
	const bool arena	= gameLocal.isMultiplayer;
	const int  instance = actor.GetInstance( );
	if ( arena &&
		 ( !gameLocal.isServer || actor.GetGameTitle( ) != GAME_JK3 || instance < 0 || instance >= MAX_INSTANCES ) ) {
		return NULL;
	}
	alertPool_t &pool = arena ? arenaAlerts[ instance ] : alerts;
	RemoveExpired( pool );
	// Academy MP retains Raven's client zero check even on a dedicated
	// server, where there is no local player.
	const idEntity *player = arena ? gameLocal.entities[ 0 ] : gameLocal.GetLocalPlayer( );
	if ( !pool.Num( ) || !player || player->health <= 0 ) {
		return NULL;
	}
	const listener_t   listener = AlertListener( actor );
	const alertQuery_t query	= { GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ), sense,
									actor.spawnArgs.GetInt( "lastAlertID", "-1" ), gameLocal.GetSpawnId( &actor ) };
	const int		   best = BestAlertEvent( listener, pool, pool.Num( ), ignoreAlert, minimum, requireOwner, query );
	if ( best >= 0 && query.variant == gameVariant_t::JK3SP ) {
		// G_RememberAlertEvent consumes the alert even if the caller later
		// decides its owner is friendly or the stimulus is too weak to pursue.
		actor.spawnArgs.SetInt( "lastAlertID", pool[ best ].id );
		RegisterDangerSenseJK3( actor, pool[ best ] );
	}
	return best >= 0 ? &pool[ best ] : NULL;
}

static bool DangerousTo( const idActor &actor, const alertEvent_t &event ) {
	idEntityPtr<idEntity> owner;
	owner.SetSpawnId( event.ownerSpawnId );
	const idEntity *source = owner.GetEntity( );
	const bool		client = source && source->IsType( idActor::Type );
	return HostileDanger( event.level, client, source == &actor,
						  client && ( gameLocal.isMultiplayer
										  ? ArenaNPCSide( *source ) == ArenaNPCSide( actor )
										  : static_cast<const idActor *>( source )->team == actor.team ) );
}

bool DangerMusicJK2( const idPlayer &player ) {
	// Both dynamic scores ask. Academy G_RememberAlertEvent rejects a
	// non-NPC before either sense can return a result to the player.
	if ( gameLocal.isMultiplayer || player.GetGameTitle( ) != GAME_JK2 || player.health <= 0 ) {
		return false;
	}
	RemoveExpired( alerts );
	const listener_t listener = { player, 1024, 1024, 80, 80 };
	const int		 best	  = BestAlertEvent( listener, alerts, alerts.Num( ), -1, alertLevel_t::SUSPICIOUS );
	return best >= 0 && DangerousTo( player, alerts[ best ] );
}

dangerReaction_t CheckForDanger( jkxNPC &actor, const alertEvent_t *event ) {
	if ( !event || !DangerousTo( actor, *event ) ) {
		return dangerReaction_t::Ignore;
	}
	const gameVariant_t variant	 = GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer );
	const weapon_t		weapon	 = jkxWeaponFire::Equipped( actor );
	const bool			ranged	 = weapon != weapon_t::WP_NONE && weapon != weapon_t::WP_MELEE;
	const bool			dontFlee = actor.spawnArgs.GetBool( "no_flee" );
	const bool			randomChoice =
		variant == gameVariant_t::JK3SP && event->level == alertLevel_t::DANGER && ranged && !dontFlee;
	return DangerResponse( variant, event->level, dontFlee, ranged,
						   randomChoice ? jk2::RandomInteger( gameLocal.random, 11 ) : 0 );
}

void UpdateAlerts( bool paused ) {
	if ( !gameLocal.world || gameLocal.gameTitle == TITLE_UNSET || gameLocal.isClient ) {
		return;
	}
	const bool arena = gameLocal.isMultiplayer;
	if ( arena ) {
		if ( gameLocal.GameVariant( ) != gameVariant_t::JK3MP ) {
			return;
		}
		for ( alertPool_t &pool : arenaAlerts ) {
			if ( paused ) {
				for ( int i = 0; i < pool.Num( ); ++i ) {
					pool[ i ].time += gameLocal.msec;
				}
			} else {
				RemoveExpired( pool );
			}
		}
		if ( paused ) {
			arenaClearTime += gameLocal.msec;
			return;
		}
		if ( !AlertRenewalDue( gameLocal.time, arenaClearTime ) ) {
			return;
		}
		arenaClearTime = gameLocal.time + alertClearTime;
	} else {
		RemoveExpired( alerts );
		idDict &world = gameLocal.world->spawnArgs;
		if ( !AlertRenewalDue( gameLocal.time, world.GetInt( "alertClearTime" ) ) ) {
			return;
		}
		// OpenJK restored the missing Outcast debounce update. Persist its
		// phase in the world dictionary so a reload cannot create a fresh pulse.
		world.SetInt( "alertClearTime", gameLocal.time + alertClearTime );
	}
	idPlayer *player = gameLocal.GetLocalPlayer( );
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent->IsHidden( ) || !ent->GetPhysics( ) ) {
			continue;
		}
		const idVec3 &position = ent->GetPhysics( )->GetOrigin( );
		if ( ent->IsType( jkxNPC::Type ) && ent->health <= 0 ) {
			idEntityPtr<idEntity> enemy;
			enemy.SetSpawnId( ent->spawnArgs.GetInt( "corpseAlertEnemy" ) );
			if ( enemy.GetEntity( ) && enemy.GetEntity( )->GetInstance( ) == ent->GetInstance( ) ) {
				if ( arena ) {
					AddAlertEventJK3MP( *enemy.GetEntity( ), position, 384, alertLevel_t::DISCOVERED,
										alertType_t::SIGHT );
				} else {
					AddAlertEvent( *enemy.GetEntity( ), position, 384, alertLevel_t::DISCOVERED, alertType_t::SIGHT );
				}
			}
		}
		if ( arena ) {
			continue;
		}
		if ( ent->IsType( jkxThermalProjectile::Type ) && ent->GetPhysics( )->IsAtRest( ) &&
			 !ent->spawnArgs.GetBool( "thermalRolling" ) ) {
			// A rolling thermal uses TR_INTERPOLATE, not TR_STATIONARY.
			idEntity	 *owner = static_cast<jkxThermalProjectile *>( ent )->GetOwner( );
			const idDict *splash =
				gameLocal.FindEntityDefDict( ent->spawnArgs.GetString( "def_splash_damage" ), false );
			if ( owner && splash ) {
				const float radius = splash->GetFloat( "radius" ) * 2.0f;
				AddAlertEvent( *owner, position, radius, alertLevel_t::DANGER, alertType_t::SOUND );
				AddAlertEvent( *owner, position, radius, alertLevel_t::DANGER, alertType_t::SIGHT );
			}
		}
		if ( player && ent->spawnArgs.GetInt( "forcePushTime" ) >= gameLocal.time ) {
			// Raven intentionally attributes every pushed object to the player.
			const bool key = ent->IsType( idItem::Type ) && *SecurityKeyName( ent->spawnArgs );
			AddAlertEvent( *player, position, 128, key ? alertLevel_t::DISCOVERED : alertLevel_t::SUSPICIOUS,
						   alertType_t::SIGHT );
		}
	}
}

void ClearAlertEvents( ) {
	jk2::ClearSightGrid( );
	jk2::ClearWaypoints( );
	ClearWaypointsJK3( );
	alerts.Clear( );
	nextAlertId = 0;
	arenaClearTime = 0;
	for ( int i = 0; i < MAX_INSTANCES; ++i ) {
		arenaAlerts[ i ].Clear( );
		arenaId[ i ] = 0;
	}
}

void SaveAlertEvents( idSaveGame &save ) {
	RemoveExpired( alerts );
	save.WriteInt( nextAlertId );
	save.WriteInt( alerts.Num( ) );
	for ( int i = 0; i < alerts.Num( ); ++i ) {
		const alertEvent_t &event = alerts[ i ];
		save.WriteVec3( event.position );
		save.WriteFloat( event.radius );
		save.WriteInt( static_cast<int>( event.level ) );
		save.WriteInt( static_cast<int>( event.type ) );
		save.WriteInt( event.ownerSpawnId );
		save.WriteInt( event.id );
		save.WriteInt( event.time );
		save.WriteBool( event.needLOS );
		save.WriteFloat( event.addLight );
	}
}

void RestoreAlertEvents( idRestoreGame &save ) {
	ClearAlertEvents( );
	save.ReadInt( nextAlertId );
	int count;
	save.ReadInt( count );
	if ( count < 0 || count > alerts.Max( ) ) {
		save.Error( "Invalid mission alert event count %d", count );
		return;
	}
	for ( int i = 0; i < count; ++i ) {
		alertEvent_t event;
		int			 level;
		int			 type;
		save.ReadVec3( event.position );
		save.ReadFloat( event.radius );
		save.ReadInt( level );
		save.ReadInt( type );
		if ( level < 0 || level > static_cast<int>( alertLevel_t::DANGER_GREAT ) || type < 0 ||
			 type > static_cast<int>( alertType_t::SIGHT ) ) {
			save.Error( "Invalid JK2 alert event level/type %d/%d", level, type );
			return;
		}
		event.level = static_cast<alertLevel_t>( level );
		event.type	= static_cast<alertType_t>( type );
		save.ReadInt( event.ownerSpawnId );
		save.ReadInt( event.id );
		save.ReadInt( event.time );
		save.ReadBool( event.needLOS );
		save.ReadFloat( event.addLight );
		alerts.Append( event );
	}
}
}
