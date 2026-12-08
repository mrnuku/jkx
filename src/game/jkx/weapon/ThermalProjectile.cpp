#include "../../Game_local.h"
#include "ThermalProjectile.h"

static const idEventDef EV_ThermalThink( "<thermalThink>" );

CLASS_DECLARATION( idProjectile, jkxThermalProjectile )
EVENT( EV_ThermalThink, jkxThermalProjectile::ThermalThink )
END_CLASS

void jkxThermalProjectile::Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity,
								   float timeSinceFire, float power ) {
	const bool player = GetOwner( ) && GetOwner( )->IsType( idPlayer::Type );
	idProjectile::Launch( start, dir, pushVelocity, timeSinceFire, player ? power : power * 0.6f );
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "THERMAL_EVENT %d %d launch %d\n", gameLocal.time, gameLocal.GetSpawnId( this ),
						  spawnArgs.GetBool( "thermal_alt" ) );
	}
	if ( player && !gameLocal.isClient && !spawnArgs.GetBool( "thermal_alt" ) ) {
		CancelEvents( &EV_Explode );
		spawnArgs.SetInt( "thermalDeadline", gameLocal.time + 4000 );
		PostEventMS( &EV_ThermalThink, 300 );
	}
}

bool jkxThermalProjectile::Collide( const trace_t &collision, const idVec3 &velocity, bool &hitTeleporter ) {
	if ( g_debugWeapon.GetBool( ) && state == LAUNCHED && GetOwner( ) && GetOwner( )->IsType( idAI::Type ) ) {
		const idEntity *hit = gameLocal.GetTraceEntity( collision );
		gameLocal.Printf( "THERMAL_TOUCH id=%d hit=%s\n", gameLocal.GetSpawnId( this ), hit ? hit->GetName( ) : "" );
	}
	const bool handled = idProjectile::Collide( collision, velocity, hitTeleporter );
	if ( state == LAUNCHED && !hitTeleporter && !spawnArgs.GetBool( "thermal_alt" ) &&
		 collision.c.contents & CONTENTS_SOLID ) {
		spawnArgs.SetBool( "hasBounced", true );
	}
	return handled;
}

void jkxThermalProjectile::ThermalThink( ) {
	if ( state != LAUNCHED || spawnArgs.GetBool( "thermalWarning" ) ) {
		return;
	}
	if ( gameLocal.time >= spawnArgs.GetInt( "thermalDeadline" ) ) {
		PostEventMS( &EV_Explode, 50 );
		return;
	}
	if ( spawnArgs.GetBool( "hasBounced" ) ) {
		const idVec3 origin = GetPhysics( )->GetOrigin( );
		const float	 radius = 128.0f * 0.8f;
		idEntity	*targets[ MAX_GENTITIES ];
		const int	 count =
			gameLocal.EntitiesTouchingBounds( this, idBounds( origin ).Expand( radius ), -1, targets, MAX_GENTITIES );
		bool blow = false;
		for ( int i = 0; i < count; ++i ) {
			idEntity *target = targets[ i ];
			if ( !target->IsType( idActor::Type ) || !target->fl.takedamage ||
				 ( target->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( ) >= radius * radius ) {
				continue;
			}
			if ( target == GetOwner( ) ) {
				blow = false;
				break;
			}
			if ( target->health > 0 ) {
				blow = true;
			}
		}
		if ( blow ) {
			CancelEvents( &EV_Explode );
			PostEventMS( &EV_Explode, 50 );
			return;
		}
	}
	PostEventMS( &EV_ThermalThink, 300 );
}

void jkxThermalProjectile::Killed( idEntity *, idEntity *, int, const idVec3 &, int ) {
	Explode( NULL, true, NULL, "snd_explode" );
}

void jkxThermalProjectile::Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore,
									const char *sndExplode ) {
	if ( state != LAUNCHED ) {
		return;
	}
	CancelEvents( &EV_ThermalThink );
	if ( collision == NULL && !spawnArgs.GetBool( "thermalWarning" ) ) {
		spawnArgs.SetBool( "thermalWarning", true );
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "THERMAL_EVENT %d %d warning\n", gameLocal.time, gameLocal.GetSpawnId( this ) );
		}
		StartSound( "snd_warning", SND_CHANNEL_ITEM, 0, false, NULL );
		CancelEvents( &EV_Explode );
		PostEventMS( &EV_Explode, 800 );
		return;
	}
	if ( collision == NULL ) {
		// thermalDetonatorExplode uses the full splash even for an NPC throw.
		damagePower = 1.0f;
	}
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "THERMAL_EVENT %d %d %s\n", gameLocal.time, gameLocal.GetSpawnId( this ),
						  collision == NULL ? "fuse" : "impact" );
	}
	idProjectile::Explode( collision, showExplodeFX, ignore, sndExplode );
}
