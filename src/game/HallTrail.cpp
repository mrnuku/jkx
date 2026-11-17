#include "Game_local.h"
#include "../framework/GameDirPolicy.h"
#include "Projectile.h"
#include "vehicle/VehicleStatic.h"
#include "HallTrail.h"
#include "HallTrailPulse.h"


CLASS_DECLARATION( idTarget, idTarget_JKXHallTrail )
EVENT( EV_Activate, idTarget_JKXHallTrail::Event_Activate )
END_CLASS

void idTarget_JKXHallTrail::Event_Activate( idEntity *activator ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "jkx_title" ), "jk2" ) != 0 ) {
		return;
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idVec3		 aim;
	if ( !spawnArgs.GetVector( "jkx_trail_aim", NULL, aim ) ) {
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
		const idJKXHallTrailPulse *pulse  = entity != NULL && entity->IsType( idJKXHallTrailPulse::Type )
												? static_cast<const idJKXHallTrailPulse *>( entity )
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
	args.Set( "classname", "jkx_post_hall_trail_pulse" );
	args.SetVector( "origin", origin );
	args.Set( "fx_trail_pulse", spawnArgs.GetString( "fx_trail_pulse" ) );
	idEntity *spawned = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &spawned ) || spawned == NULL ||
		 !spawned->IsType( idJKXHallTrailPulse::Type ) ) {
		if ( spawned != NULL ) {
			spawned->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX hall trail '%s' could not spawn a native pulse", GetName( ) );
		return;
	}
	static_cast<idJKXHallTrailPulse *>( spawned )->Start( this, origin, direction );
}
