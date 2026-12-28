// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "ThermalProjectile.h"
#include "ThermalCylinder.h"
#include "ThermalShockwave.h"
#include "../movement/Trajectory.h"
#include "../entity/WeaponShooter.h"
#include "../mp/Charge.h"
#include "../entity/ItemMotion.h"
#include "../entity/ObjectMotion.h"
#include "../entity/Push.h"
#include "../mp/ObjectContact.h"
#include "../sp/weapon/ThermalRoll.h"
#include "../ai/AlertEvents.h"
#include "../ai/Capture.h"

#include "ThermalShockwave.inl"

static const idEventDef EV_ThermalThink( "<thermalThink>" );

CLASS_DECLARATION( idProjectile, jkxThermalProjectile )
EVENT( EV_ThermalThink, jkxThermalProjectile::ThermalThink )
END_CLASS

void jkxThermalProjectile::Launch( const idVec3 &start, const idVec3 &dir, const idVec3 &pushVelocity,
								   float timeSinceFire, float power ) {
	const bool				 player		= GetOwner( ) && GetOwner( )->IsType( idPlayer::Type );
	const bool				 fullDamage = player || jkxWeaponShooter::ArenaShooter( GetOwner( ) );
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
	if ( !gameLocal.isMultiplayer ) {
		// FinishProjectile may still adjust the throw. Capture the segment
		// on the first sweep, after the caller has supplied the final lift.
		spawnArgs.SetInt( "thermalLaunch", gameLocal.time );
		spawnArgs.Delete( "thermalBase" );
		spawnArgs.Delete( "thermalDelta" );
	}
	if ( !spawnArgs.GetBool( "thermal_alt" ) && !gameLocal.isMultiplayer ) {
		spawnArgs.SetInt( "thermalDeadline", gameLocal.time + 4000 );
		spawnArgs.SetBool( "thermalProximity", player );
		// idProjectile::Collide plays the bounce through its ricochet channel.
		const char *bounce = spawnArgs.GetString( "snd_bounce" );
		if ( *bounce ) {
			spawnArgs.Set( "snd_ricochet", bounce );
		}
	}
	if ( player && !gameLocal.isClient && !spawnArgs.GetBool( "thermal_alt" ) ) {
		CancelEvents( &EV_Explode );
		PostEventMS( &EV_ThermalThink, 300 );
	}
}

void jkxThermalProjectile::ThermalAlertSP( ) {
	idEntity *source = GetOwner( );
	if ( !source ) {
		return;
	}
	// Only player primaries set delay. NPCs schedule the fuse directly
	// and G_MissileAddAlerts sees their zero delay even on the first bounce.
	const int  delay	 = spawnArgs.GetBool( "thermalProximity" ) ? spawnArgs.GetInt( "thermalDeadline" ) : 0;
	const int  remaining = delay - gameLocal.time;
	const bool danger =
		GetGameTitle( ) == jkx::GAME_JK3 && ( remaining < 2000 || spawnArgs.GetBool( "thermalRolling" ) );
	const jkx::alertLevel_t level	 = !danger			 ? jkx::alertLevel_t::DISCOVERED
									   : remaining < 500 ? jkx::alertLevel_t::DANGER_GREAT
														 : jkx::alertLevel_t::DANGER;
	const idVec3		   &position = physicsObj.GetOrigin( );
	jkx::AddAlertEvent( *source, position, danger ? 256.0f : 128.0f, level, jkx::alertType_t::SOUND );
	jkx::AddAlertEvent( *source, position, 256.0f, level, jkx::alertType_t::SIGHT, false, danger ? 20.0f : 40.0f );
}

bool jkxThermalProjectile::ThermalImpactSP( const trace_t &trace, const idVec3 &velocity ) {
	// A shield reflection and a teleport each take ownership of the new
	// trajectory. Do not bounce again after either of them.
	const int reflections = spawnArgs.GetInt( "shield_reflections" );
	bool	  teleported  = false;
	return Collide( trace, velocity, teleported ) || teleported || state != LAUNCHED || IsHidden( ) ||
		   reflections != spawnArgs.GetInt( "shield_reflections" );
}

void jkxThermalProjectile::StartFlightSP( int epoch ) {
	const idVec3 base  = physicsObj.GetOrigin( );
	const idVec3 delta = physicsObj.GetLinearVelocity( );
	spawnArgs.SetInt( "thermalEpoch", epoch );
	spawnArgs.Set( "thermalBase", va( "%.9g %.9g %.9g", base.x, base.y, base.z ) );
	spawnArgs.Set( "thermalDelta", va( "%.9g %.9g %.9g", delta.x, delta.y, delta.z ) );
}

idVec3 jkxThermalProjectile::FlightDeltaSP( ) const {
	idVec3 delta;
	return spawnArgs.GetVector( "thermalDelta", NULL, delta ) ? delta : physicsObj.GetLinearVelocity( );
}

void jkxThermalProjectile::AccelerateSP( ) {
	// ForceThrow scales trDelta in place. It doesn't start a new trajectory
	// or multiply the gravity accumulated since launch.
	const idVec3 delta = FlightDeltaSP( ) * 1.25f;
	if ( !spawnArgs.FindKey( "thermalBase" ) ) {
		physicsObj.SetLinearVelocity( delta );
		return;
	}
	spawnArgs.Set( "thermalDelta", va( "%.9g %.9g %.9g", delta.x, delta.y, delta.z ) );
}

idVec3 jkxThermalProjectile::ImpactVelocitySP( ) const {
	const int elapsed = gameLocal.time - spawnArgs.GetInt( "thermalEpoch" );
	return jkx::GravityDelta( FlightDeltaSP( ), physicsObj.GetGravity( ), MS2SEC( elapsed ) );
}

static idActor *SandHolderJK3SP( const idDict &args ) {
	idEntityPtr<idEntity> holder;
	if ( holder.SetSpawnId( args.GetInt( "sandHolder" ) ) && holder && holder->IsType( idActor::Type ) ) {
		return static_cast<idActor *>( holder.GetEntity( ) );
	}
	return NULL;
}

void jkxThermalProjectile::RunProjectilePhysics( ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( ( variant != jkx::gameVariant_t::JK2SP && variant != jkx::gameVariant_t::JK3SP ) || state != LAUNCHED ) {
		idProjectile::RunProjectilePhysics( );
		return;
	}
	if ( variant == jkx::gameVariant_t::JK3SP && spawnArgs.GetInt( "sandHolder" ) ) {
		// G_RunMissile follows the mouth while the fuse still thinks.
		idActor *holder = SandHolderJK3SP( spawnArgs );
		idVec3	 point;
		idMat3	 axis;
		if ( holder && jkx::MonsterJointJK3( *holder, "mouth", point, axis ) ) {
			physicsObj.SetOrigin( point );
			UpdateVisuals( );
		}
		return;
	}
	const int frame = gameLocal.time - Max( gameLocal.previousTime, spawnArgs.GetInt( "thermalLaunch" ) );
	if ( frame <= 0 ) {
		return;
	}
	if ( spawnArgs.GetBool( "thermalRolling" ) ) {
		RollMissileSP( frame );
		return;
	}

	idVec3 base;
	if ( !spawnArgs.GetVector( "thermalBase", NULL, base ) ) {
		// Saved throws which only carry the contact remainder resume here.
		StartFlightSP( gameLocal.time - frame - spawnArgs.GetInt( "thermalBounceLead" ) );
		spawnArgs.Delete( "thermalBounceLead" );
		base = physicsObj.GetOrigin( );
	}
	const int	 epoch	 = spawnArgs.GetInt( "thermalEpoch" );
	const idVec3 gravity = gameLocal.GetCurrentGravity( this );
	if ( gravity != physicsObj.GetGravity( ) ) {
		physicsObj.SetGravity( gravity );
	}
	const idVec3 start	 = physicsObj.GetOrigin( );
	const idVec3 delta	 = FlightDeltaSP( );
	const float	 elapsed = MS2SEC( gameLocal.time - epoch );
	const idVec3 end	 = jkx::ThermalPositionSP( base, delta, gravity, elapsed );
	trace_t		 trace;
	// idProjectile::Think owns liquid crossings over the complete displacement.
	const int mask = physicsObj.GetClipMask( ) & ~MASK_WATER;
	gameLocal.TraceBounds( this, trace, start, end, physicsObj.GetBounds( ), mask, this );
	if ( trace.fraction == 1.0f ) {
		physicsObj.SetOrigin( end );
		physicsObj.SetLinearVelocity( jkx::GravityDelta( delta, gravity, elapsed ) );
	} else {
		const int	 hit	= jkx::ThermalHitTimeSP( gameLocal.previousTime, gameLocal.time, trace.fraction );
		const idVec3 impact = jkx::GravityDelta( delta, gravity, MS2SEC( hit - epoch ) );
		physicsObj.SetOrigin( trace.endpos );
		if ( ThermalImpactSP( trace, impact ) ) {
			if ( state == LAUNCHED && !IsHidden( ) ) {
				StartFlightSP( gameLocal.time );
			}
			return;
		}
		const idVec3 rebound = BounceThermalSP( trace, impact );
		if ( jkx::ThermalRollSP( trace.c.normal.z, rebound.z ) ) {
			// A rolling missile ignores itself rather than the thrower.
			spawnArgs.SetBool( "thermalRolling", true );
			physicsObj.GetClipModel( )->SetOwner( this );
			visualAngles  = rotation.GetCurrentValue( gameLocal.time ).ToMat3( ).ToAngles( );
			applyRotation = false;
		} else {
			StartFlightSP( gameLocal.time - jkx::ThermalLeadSP( frame, trace.fraction ) );
		}
		ThermalAlertSP( );
	}
	UpdateVisuals( );
}

idVec3 jkxThermalProjectile::BounceThermalSP( const trace_t &trace, const idVec3 &velocity ) {
	const idVec3 rebound = jkx::BounceItem( velocity, trace.c.normal, 0.5f );
	physicsObj.SetOrigin( trace.endpos + trace.c.normal );
	physicsObj.SetLinearVelocity( rebound );
	spawnArgs.SetBool( "hasBounced", true );
	return rebound;
}

// G_RollMissile clips both the displacement velocity and the velocity at
// the end of the gravity step. A third opposing plane stops the grenade.
static bool ClipThermalPlanes( const idVec3 *planes, int count, float bounce, idVec3 &move, idVec3 &end ) {
	for ( int i = 0; i < count; ++i ) {
		if ( move * planes[ i ] >= 0.1f ) {
			continue;
		}
		idVec3 clipped		 = move;
		idVec3 finalVelocity = end;
		clipped.ProjectOntoPlane( planes[ i ], bounce );
		finalVelocity.ProjectOntoPlane( planes[ i ], bounce );
		for ( int j = 0; j < count; ++j ) {
			if ( i == j || clipped * planes[ j ] >= 0.1f ) {
				continue;
			}
			clipped.ProjectOntoPlane( planes[ j ], bounce );
			finalVelocity.ProjectOntoPlane( planes[ j ], bounce );
			if ( clipped * planes[ i ] >= 0.0f ) {
				continue;
			}
			idVec3 crease = planes[ i ].Cross( planes[ j ] );
			crease.Normalize( );
			clipped		  = crease * ( crease * move );
			finalVelocity = crease * ( crease * end );
			for ( int k = 0; k < count; ++k ) {
				if ( k != i && k != j && clipped * planes[ k ] < 0.1f ) {
					return false;
				}
			}
		}
		move = clipped;
		end	 = finalVelocity;
		break;
	}
	end *= jkx::ThermalRollDampingSP( false );
	return true;
}

void jkxThermalProjectile::RollMissileSP( int frame ) {
	const idVec3   start   = physicsObj.GetOrigin( );
	const idBounds bounds  = physicsObj.GetBounds( );
	const int	   mask	   = physicsObj.GetClipMask( ) & ~MASK_WATER;
	const float	   elapsed = MS2SEC( frame );
	idVec3		   move	   = physicsObj.GetLinearVelocity( );
	idVec3		   end	   = move + gameLocal.GetGravity( ) * elapsed;
	idVec3		   planes[ 5 ];
	int			   count = 0;
	trace_t		   trace;
	gameLocal.TraceBounds( this, trace, start, start - idVec3( 0, 0, 0.25f ), bounds, mask, this );
	const bool support = trace.fraction < 1.0f && trace.c.normal.LengthSqr( ) > 0.0f &&
						 jkx::ThermalSupportSP( trace.fraction, move.z, move * trace.c.normal );
	move.z			   = ( move.z + end.z ) * 0.5f;
	if ( support ) {
		planes[ count++ ] = trace.c.normal;
		move.ProjectOntoPlane( trace.c.normal, jkx::ThermalOverbounceSP( false ) );
		move *= jkx::ThermalRollDampingSP( true );
	}

	float  remaining = elapsed;
	idVec3 position	 = start;
	for ( int bump = 0; bump < 4; ++bump ) {
		gameLocal.TraceBounds( this, trace, position, position + move * remaining, bounds, mask, this );
		if ( trace.fraction == 1.0f ) {
			position = trace.endpos;
			break;
		}
		idEntity  *other = gameLocal.GetTraceEntity( trace );
		const bool actor = other && other->IsType( idActor::Type );
		// Check a live body before handling a sweep starting inside it.
		if ( other && other->fl.takedamage && ( !actor || other->health > 0 ) && ThermalImpactSP( trace, move ) ) {
			return;
		}
		if ( trace.c.normal.LengthSqr( ) == 0.0f ) {
			end	  = move;
			end.z = 0.0f;
			break;
		}
		position = trace.endpos;
		remaining *= 1.0f - trace.fraction;
		if ( count >= 5 ) {
			end.Zero( );
			break;
		}
		int plane = 0;
		while ( plane < count && trace.c.normal * planes[ plane ] <= 0.99f ) {
			++plane;
		}
		if ( plane < count ) {
			move += trace.c.normal;
			continue;
		}
		planes[ count++ ] = trace.c.normal;
		if ( !ClipThermalPlanes( planes, count, jkx::ThermalOverbounceSP( actor ), move, end ) ) {
			end.Zero( );
			break;
		}
	}
	// G_RunMissile retraces the complete displacement after the slide.
	gameLocal.TraceBounds( this, trace, start, position, bounds, mask, this );
	physicsObj.SetOrigin( trace.endpos );
	physicsObj.SetLinearVelocity( end );
	if ( trace.fraction < 1.0f ) {
		if ( ThermalImpactSP( trace, end ) ) {
			return;
		}
		BounceThermalSP( trace, end );
		ThermalAlertSP( );
	} else if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		ThermalAlertSP( );
	}
	// Only the visual model rolls. The native sweep keeps the launch hull.
	applyRotation	 = false;
	const idMat3 yaw = idAngles( 0, visualAngles.yaw, 0 ).ToMat3( );
	idVec3		 rate( yaw[ 0 ] * end, 0.0f, -( yaw[ 1 ] * end ) );
	if ( rate.Normalize( ) > 0.0f ) {
		visualAngles += idAngles( rate.x, 0, rate.z ) * ( end.Length( ) * 4.0f * elapsed );
	}
	const idQuat orientation = visualAngles.ToQuat( );
	rotation.Init( gameLocal.time, 0, orientation, orientation );
	UpdateVisuals( );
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
		velocity.z	  = jkx::GravityDelta( velocity.z, -jkx::objectGravityMP, MS2SEC( hit ) );
		velocity	  = jkx::BounceItem( velocity, trace.c.normal, 0.5f );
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
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP && spawnArgs.GetInt( "sandHolder" ) ) {
		idActor *holder = SandHolderJK3SP( spawnArgs );
		if ( !holder || holder->health <= 0 || gameLocal.time >= holder->spawnArgs.GetInt( "sandAttackEnd" ) ) {
			PostEventMS( &EV_Explode, 50 + gameLocal.random.RandomInt( 1951 ) );
		} else {
			PostEventMS( &EV_ThermalThink, 300 );
		}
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
		if ( state != EXPLODED && state != IMPACTED && state != FIZZLED ) {
			jkxThermalShockwave::Detonate( *this, collision ? collision->endpos : GetPhysics( )->GetOrigin( ) );
		}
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
	if ( variant == jkx::gameVariant_t::JK3SP && spawnArgs.GetInt( "sandHolder" ) ) {
		// thermalDetonatorExplode substitutes TD_ALT_DAMAGE to the holder
		// for the normal warning and radius damage, even on a primary throw.
		fl.takedamage	= false;
		idActor *holder = SandHolderJK3SP( spawnArgs );
		if ( holder ) {
			holder->Damage( this, GetOwner( ), vec3_origin, spawnArgs.GetString( "def_damage" ), 1, INVALID_JOINT );
		}
		spawnArgs.Set( "def_splash_damage", "" );
		jkxThermalShockwave::Detonate( *this, physicsObj.GetOrigin( ) );
		idProjectile::Explode( collision, showExplodeFX, ignore, sndExplode );
		return;
	}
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
	jkxThermalShockwave::Detonate( *this, collision ? collision->endpos : GetPhysics( )->GetOrigin( ) );
	idProjectile::Explode( collision, showExplodeFX, ignore, sndExplode );
}
