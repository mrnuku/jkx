#include "../../Game_local.h"
#include "ThermalProjectile.h"
#include "../entity/WeaponShooter.h"
#include "../mp/Charge.h"
#include "../entity/ItemMotion.h"
#include "../entity/ObjectMotion.h"
#include "../entity/Push.h"
#include "../mp/ObjectContact.h"

static const idEventDef EV_ThermalThink( "<thermalThink>" );

CLASS_DECLARATION( idProjectile, jkxThermalProjectile )
EVENT( EV_ThermalThink, jkxThermalProjectile::ThermalThink )
END_CLASS

void jkxThermalProjectile::Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity,
								   float timeSinceFire, float power ) {
	const bool player = GetOwner( ) && GetOwner( )->IsType( idPlayer::Type );
	const bool fullDamage = player || jkxWeaponShooter::ArenaShooter( GetOwner( ) );
	const jkx::gameVariant_t variant	= gameLocal.GameVariant( );
	const bool				 arena		= variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP;
	idProjectile::Launch( start, dir, arena ? vec3_origin : pushVelocity, timeSinceFire,
						  fullDamage ? power : power * 0.6f );
	if ( g_debugWeapon.GetBool( ) ) {
		gameLocal.Printf( "THERMAL_EVENT %d %d launch %d\n", gameLocal.time, gameLocal.GetSpawnId( this ),
						  spawnArgs.GetBool( "thermal_alt" ) );
	}
	if ( arena ) {
		physicsObj.SetGravity( idVec3( 0, 0, -jkx::objectGravityMP ) );
		if ( variant == jkx::gameVariant_t::JK3MP ) {
			spawnArgs.Set( "def_damage", "damage_arena_thermal" );
		}
		// WP_FireThermalDetonator leaves the missile immune to splash damage.
		fl.takedamage = false;
		if ( !gameLocal.isClient ) {
			CancelEvents( &EV_Explode );
			PostEventMS( &EV_Explode, jkx::thermalRule_t::fuse );
			if ( !spawnArgs.GetBool( "thermal_alt" ) ) {
				// Particle::PutToRest clears TH_PHYSICS. The primary's support
				// check still runs until the fuse or an impact consumes it.
				BecomeActive( TH_THINK );
			}
		}
		return;
	}
	if ( player && !gameLocal.isClient && !spawnArgs.GetBool( "thermal_alt" ) ) {
		CancelEvents( &EV_Explode );
		spawnArgs.SetInt( "thermalDeadline", gameLocal.time + 4000 );
		PostEventMS( &EV_ThermalThink, 300 );
	}
}

void jkxThermalProjectile::Think( ) {
	idProjectile::Think( );
	const int frame = gameLocal.time - gameLocal.previousTime;
	if ( !gameLocal.isClient && state == LAUNCHED && !IsHidden( ) &&
		 jkx::ThermalSupportMP( gameLocal.GameVariant( ), spawnArgs.GetBool( "thermal_alt" ), physicsObj.IsAtRest( ),
								frame ) ) {
		CheckSupportMP( frame );
	}
	if ( driftRate != ang_zero && state == LAUNCHED && frame > 0 ) {
		// rvPhysics_Particle has no angular integration. Keep the
		// projectile's visual rotation independent of its collision hull.
		const idQuat start = rotation.GetCurrentValue( gameLocal.GetTime( ) );
		const idQuat end   = ( start.ToMat3( ).ToAngles( ) + driftRate * MS2SEC( frame ) ).ToQuat( );
		rotation.Init( gameLocal.GetTime( ), frame, start, end );
		UpdateVisuals( );
	}
}

void jkxThermalProjectile::CheckSupportMP( int frame ) {
	// Raven's thermalThinkStandard runs G_RunObject after G_RunMissile.
	// A moving missile already reached its trajectory endpoint. A settled
	// one restarts from the previous frame, even during the warning.
	const float gravity = -gameLocal.GetGravity( ).z;
	const float lift	= jkx::ObjectLift( gravity, true );
	const float elapsed = MS2SEC( frame );
	const float travel	= jkx::ObjectTravelMP( lift, elapsed );
	if ( travel == 0.0f ) {
		return;
	}
	const idVec3 oldOrigin = physicsObj.GetOrigin( );
	trace_t		 trace;
	physicsObj.ClipTranslation( trace, idVec3( 0, 0, travel ), NULL );
	if ( trace.fraction > 0.0f ) {
		physicsObj.SetOrigin( trace.endpos );
		UpdateVisuals( );
	}
	if ( lift ) {
		physicsObj.SetLinearVelocity( idVec3( 0, 0, lift ) );
		jkxPush::MoverTouchPushTriggers( *this, oldOrigin );
	}
	if ( trace.fraction == 1.0f ) {
		if ( jkx::ObjectDrift( gravity, driftRate == ang_zero ) ) {
			driftRate = jkx::ObjectSpin( gameLocal.random );
		}
		if ( gravity == 0.0f ) {
			physicsObj.SetLinearVelocity( physicsObj.GetLinearVelocity( ) * jkx::ObjectFriction( gravity ) );
		} else {
			physicsObj.SetLinearVelocity( idVec3( 0, 0, -jkx::objectGravityMP * elapsed ) );
		}
		return;
	}

	const int	 number = trace.c.entityNum;
	idEntity	*other	= number >= 0 && number < ENTITYNUM_MAX_NORMAL ? gameLocal.entities[ number ] : NULL;
	const idVec3 delta	= physicsObj.GetLinearVelocity( );
	if ( other && other != GetOwner( ) && ( trace.fraction > 0.0f || other->fl.takedamage ) ) {
		idEntityPtr<idEntity> self( this );
		jkx::ObjectContactMP( *this, *other, delta, gravity );
		if ( !self.GetEntity( ) || state != LAUNCHED || IsHidden( ) ) {
			return;
		}
	}
	if ( jkx::ObjectStopsMP( gravity, trace.fraction, trace.c.normal.z ) ) {
		driftRate			   = ang_zero;
		const idAngles facing  = rotation.GetCurrentValue( gameLocal.GetTime( ) ).ToMat3( ).ToAngles( );
		const idQuat   settled = jkx::PitchRollForSlope( trace.c.normal, facing ).ToQuat( );
		rotation.Init( gameLocal.GetTime( ), 0, settled, settled );
		physicsObj.PutToRest( );
		UpdateVisuals( );
		return;
	}
	// G_BounceObject halves the rebound on this secondary sweep. The
	// ordinary missile bounce retains the weapon's 0.65 coefficient.
	idVec3 velocity = vec3_origin;
	if ( trace.fraction > 0.0f ) {
		const int hit = int( frame * trace.fraction );
		velocity	  = delta;
		velocity.z -= jkx::objectGravityMP * MS2SEC( hit );
		velocity = jkx::BounceItem( velocity, trace.c.normal, 0.5f );
	}
	physicsObj.SetLinearVelocity( velocity );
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
			// Raven's WP_ThermalThink protects the thrower even if an
			// enemy earlier in the list already qualified for detonation.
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
	const jkx::gameVariant_t variant	 = gameLocal.GameVariant( );
	const bool				 multiplayer = variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP;
	// A terminal snapshot is the result of the server fuse or impact.
	// Never start a second warning countdown on the receiving client.
	if ( multiplayer && gameLocal.isClient ) {
		if ( g_debugWeapon.GetBool( ) && state != EXPLODED && state != IMPACTED ) {
			gameLocal.Printf( "THERMAL_EVENT %d %d confirmed\n", gameLocal.time, gameLocal.GetSpawnId( this ) );
		}
		idProjectile::Explode( collision, showExplodeFX, ignore, sndExplode );
		return;
	}
	if ( state != LAUNCHED ) {
		return;
	}
	CancelEvents( &EV_ThermalThink );
	if ( collision == NULL && !spawnArgs.GetBool( "thermalWarning" ) ) {
		spawnArgs.SetBool( "thermalWarning", true );
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "THERMAL_EVENT %d %d warning\n", gameLocal.time, gameLocal.GetSpawnId( this ) );
		}
		StartSound( "snd_warning", SND_CHANNEL_ITEM, 0, multiplayer, NULL );
		CancelEvents( &EV_Explode );
		PostEventMS( &EV_Explode, multiplayer ? jkx::thermalRule_t::warning : 800 );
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
