#include "../../Game_local.h"
#include "../OutcastRandom.h"
#include "AlertEvents.h"
#include "SightGrid.h"
#include "Waypoints.h"

namespace jkx {

static idStaticList<alertEvent_t, 32> alerts;
static int							  nextAlertId;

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

void ThrownSaberAlert( idActor &owner, const idVec3 &position, float bladeLength ) {
	if ( bladeLength > 0.0f && jk2::RandomInteger( gameLocal.random, 11 ) == 0 ) {
		AddAlertEvent( owner, position, 3.0f * bladeLength, alertLevel_t::DANGER, alertType_t::SIGHT, false, 100.0f );
	}
}

static void RemoveExpired( ) {
	while ( alerts.Num( ) && gameLocal.time - alerts[ 0 ].time > 200 ) {
		alerts.RemoveIndex( 0 );
	}
}

void PlayerFootstepAlert( idPlayer &player ) {
	if ( !gameLocal.world || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const idPhysics_Player &physics = *static_cast<idPhysics_Player *>( player.GetPlayerPhysics( ) );
	const idVec3			feet	= physics.GetOrigin( );
	const idVec3			origin	= feet - physics.GetGravityNormal( ) * 24.0f;
	if ( physics.OnLadder( ) ) {
		AddAlertEvent( player, origin, 128, alertLevel_t::MINOR, alertType_t::SOUND, true );
	} else if ( physics.GetWaterLevel( ) == WATERLEVEL_FEET ) {
		AddAlertEvent( player, origin, 384, alertLevel_t::SUSPICIOUS, alertType_t::SOUND );
		AddAlertEvent( player, origin, 512, alertLevel_t::MINOR, alertType_t::SIGHT );
	} else if ( physics.GetWaterLevel( ) == WATERLEVEL_WAIST ) {
		AddAlertEvent( player, origin, 256, alertLevel_t::MINOR, alertType_t::SOUND );
		AddAlertEvent( player, origin, 512, alertLevel_t::SUSPICIOUS, alertType_t::SIGHT );
	} else if ( physics.GetWaterLevel( ) == WATERLEVEL_NONE && physics.HasGroundContacts( ) &&
				!physics.IsCrouching( ) && ( player.usercmd.buttons & BUTTON_RUN ) &&
				( player.usercmd.forwardmove || player.usercmd.rightmove ) ) {
		AddAlertEvent( player, feet, 256, alertLevel_t::MINOR, alertType_t::SOUND, true );
	}
}

void AddAlertEvent( idEntity &owner, const idVec3 &position, float radius, alertLevel_t level, alertType_t type,
					bool needLOS, float addLight ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		return;
	}
	RemoveExpired( );
	if ( alerts.Num( ) == alerts.Max( ) ) {
		alerts.RemoveIndex( 0 );
	}
	const int		   id	 = AlertID( gameLocal.gameTitle, type, nextAlertId++ );
	const alertEvent_t event = { position, radius,		   level,	type,	 gameLocal.GetSpawnId( &owner ),
								 id,	   gameLocal.time, needLOS, addLight };
	alerts.Append( event );
	if ( !idStr::Cmp( ai_debugActions.GetString( ), "*" ) ) {
		gameLocal.Printf( "NPC_ALERT t=%d owner=%s id=%d type=%d level=%d radius=%g origin=%s\n", gameLocal.time,
						  owner.GetName( ), event.id, int( type ), int( level ), radius, position.ToString( ) );
	}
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
		return ( event.position - actor.GetPhysics( )->GetOrigin( ) ).LengthSqr( );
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

const alertEvent_t *CheckAlertEvents( idActor &actor, int ignoreAlert, alertLevel_t minimum, bool requireOwner,
									  alertSense_t sense ) {
	RemoveExpired( );
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !alerts.Num( ) || !player || player->health <= 0 ) {
		return NULL;
	}
	const float visrange = actor.spawnArgs.GetFloat( "vis_range", actor.spawnArgs.GetString( "visRange", "1024" ) );
	const listener_t listener = { actor, actor.spawnArgs.GetFloat( "earRange", "1024" ), visrange,
								  actor.spawnArgs.GetFloat( "fov", "180" ) * 0.5f,
								  actor.spawnArgs.GetFloat( "vfov", "120" ) * 0.5f };
	const alertQuery_t query	= { GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ), sense,
									actor.spawnArgs.GetInt( "lastAlertID", "-1" ), gameLocal.GetSpawnId( &actor ) };
	const int best = BestAlertEvent( listener, alerts, alerts.Num( ), ignoreAlert, minimum, requireOwner, query );
	if ( best >= 0 && query.variant == gameVariant_t::JK3SP ) {
		// G_RememberAlertEvent consumes the alert even if the caller later
		// decides its owner is friendly or the stimulus is too weak to pursue.
		actor.spawnArgs.SetInt( "lastAlertID", alerts[ best ].id );
	}
	return best >= 0 ? &alerts[ best ] : NULL;
}

void ClearAlertEvents( ) {
	jk2::ClearSightGrid( );
	jk2::ClearWaypoints( );
	alerts.Clear( );
	nextAlertId = 0;
}

void SaveAlertEvents( idSaveGame &save ) {
	RemoveExpired( );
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
