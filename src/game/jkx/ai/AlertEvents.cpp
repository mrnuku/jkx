#include "../../Game_local.h"
#include "../OutcastRandom.h"
#include "AlertEvents.h"
#include "SightGrid.h"

namespace jk2 {

static idStaticList<alertEvent_t, 32> alerts;
static int							  nextAlertId;

void ThrownSaberAlert( idActor &owner, const idVec3 &position, float bladeLength ) {
	if ( bladeLength > 0.0f && RandomInteger( gameLocal.random, 11 ) == 0 ) {
		AddAlertEvent( owner, position, 3.0f * bladeLength, alertLevel_t::DANGER, alertType_t::SIGHT );
	}
}

static void RemoveExpired( ) {
	while ( alerts.Num( ) && gameLocal.time - alerts[ 0 ].time > 200 ) {
		alerts.RemoveIndex( 0 );
	}
}

void AddAlertEvent( idEntity &owner, const idVec3 &position, float radius, alertLevel_t level, alertType_t type,
					bool needLOS ) {
	if ( gameLocal.isMultiplayer || !gameLocal.world ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) ) {
		return;
	}
	RemoveExpired( );
	if ( alerts.Num( ) == alerts.Max( ) ) {
		alerts.RemoveIndex( 0 );
	}
	const alertEvent_t event = { position,		radius,			level,	type, gameLocal.GetSpawnId( &owner ),
								 nextAlertId++, gameLocal.time, needLOS };
	alerts.Append( event );
}

struct listener_t {
	const idActor &actor;
	float		   earshot;
	float		   visrange;
	float		   horizontalFov;
	float		   verticalFov;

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
		return trace.fraction == 1.0f;
	}
};

const alertEvent_t *CheckAlertEvents( const idActor &actor, int lastId, bool soundsOnly ) {
	RemoveExpired( );
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !alerts.Num( ) || !player || player->health <= 0 ) {
		return NULL;
	}
	const float visrange = actor.spawnArgs.GetFloat( "vis_range", actor.spawnArgs.GetString( "visRange", "1024" ) );
	const listener_t listener = { actor, actor.spawnArgs.GetFloat( "earRange", "1024" ), visrange,
								  actor.spawnArgs.GetFloat( "fov", "180" ) * 0.5f,
								  actor.spawnArgs.GetFloat( "vfov", "120" ) * 0.5f };
	int				 skipIndex = -1;
	for ( int i = 0; lastId >= 0 && i < alerts.Num( ); ++i ) {
		if ( alerts[ i ].id == lastId ) {
			skipIndex = i;
			break;
		}
	}
	const int best = BestAlertEvent( listener, alerts, alerts.Num( ), skipIndex, soundsOnly );
	return best >= 0 ? &alerts[ best ] : NULL;
}

void ClearAlertEvents( ) {
	ClearSightGrid( );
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
	}
}

void RestoreAlertEvents( idRestoreGame &save ) {
	ClearAlertEvents( );
	save.ReadInt( nextAlertId );
	int count;
	save.ReadInt( count );
	if ( count < 0 || count > alerts.Max( ) ) {
		save.Error( "Invalid JK2 alert event count %d", count );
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
		alerts.Append( event );
	}
}
}
