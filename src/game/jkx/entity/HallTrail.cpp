#include "../../Game_local.h"
#include "../../../framework/GameDirPolicy.h"
#include "../../Projectile.h"
#include "../../vehicle/VehicleStatic.h"
#include "HallTrail.h"
#include "HallTrailPulse.h"


CLASS_DECLARATION( idTarget, jkxHallTrail )
EVENT( EV_Activate, jkxHallTrail::Event_Activate )
END_CLASS

void jkxHallTrail::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		return;
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 aim;
	if ( !spawnArgs.GetVector( "trail_aim", NULL, aim ) ) {
		gameLocal.Warning( "JKX hall trail '%s' has no authored aim point", GetName( ) );
		return;
	}
	idVec3		direction = aim - origin;
	const float distance  = direction.Normalize( );
	if ( !( distance > 0.01f && distance < 65536.0f ) ) {
		gameLocal.Warning( "JKX hall trail '%s' has an invalid aim direction", GetName( ) );
		return;
	}
	int active = 0;
	for ( int i = 0; i < gameLocal.num_entities; ++i ) {
		const idEntity			  *entity = gameLocal.entities[ i ];
		const jkxHallTrailPulse	  *pulse  = entity != NULL && entity->IsType( jkxHallTrailPulse::Type )
												? static_cast<const jkxHallTrailPulse *>( entity )
												: NULL;
		if ( pulse != NULL && pulse->BelongsTo( this ) ) {
			++active;
		}
	}
	if ( active >= 16 ) {
		gameLocal.Warning( "JKX hall trail '%s' exceeded 16 simultaneous instances", GetName( ) );
		return;
	}
	idDict args;
	args.Set( "classname", "post_hall_trail_pulse" );
	args.SetVector( "origin", origin );
	args.Set( "fx_trail_pulse", spawnArgs.GetString( "fx_trail_pulse" ) );
	idEntity *spawned = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &spawned ) || spawned == NULL ||
		 !spawned->IsType( jkxHallTrailPulse::Type ) ) {
		if ( spawned != NULL ) {
			spawned->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX hall trail '%s' could not spawn a native pulse", GetName( ) );
		return;
	}
	static_cast<jkxHallTrailPulse *>( spawned )->Start( this, origin, direction );
}
