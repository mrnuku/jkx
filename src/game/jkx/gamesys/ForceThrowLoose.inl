#include "../ai/AlertEvents.h"
#include "../entity/Glass.h"
#include "../jk3sp/entity/ModelThrow.h"
#include "../sp/entity/ThrownModel.h"
#include "../sp/entity/TieBomb.h"
#include "../sp/force/ThrowObject.h"
#include "../weapon/ThermalProjectile.h"

static bool IsLooseForceTarget( const idEntity &entity ) {
	return entity.IsType( jkxSeveredLimb::Type ) || entity.IsType( jkxTieBomb::Type ) ||
		   ( entity.IsType( jkxThrownModel::Type ) && entity.spawnArgs.GetFloat( "source_gravity" ) != 0.0f ) ||
		   ( entity.IsType( idItem::Type ) &&
			 ( entity.spawnArgs.GetBool( "dropped" ) || entity.spawnArgs.FindKey( "rack_parent" ) ||
			   entity.spawnArgs.FindKey( "corpse_key" ) || jkx::IsLooseCampaignItem( entity.spawnArgs ) ) ) ||
		   ( entity.IsType( idActor::Type ) && entity.health <= 0 &&
			 static_cast<const idActor &>( entity ).IsActiveAF( ) );
}

static idEntity *FindAimedLooseTarget( const idVec3 &eye, const idVec3 &forward, float distance, idEntity *nearest ) {
	// Pickup triggers and ragdoll bodies are outside the ordinary shot mask.
	// Only consider intersections in front of the first ordinary obstruction.
	for ( idEntity *entity = gameLocal.spawnedEntities.Next( ); entity != NULL; entity = entity->spawnNode.Next( ) ) {
		if ( !IsLooseForceTarget( *entity ) || entity->IsHidden( ) || entity->GetBindMaster( ) ||
			 entity->spawnArgs.GetBool( "force_immune" ) ) {
			continue;
		}
		idPhysics *physics = entity->GetPhysics( );
		for ( int i = 0; i < physics->GetNumClipModels( ); ++i ) {
			const idClipModel *clip = physics->GetClipModel( i );
			float			   entry;
			if ( clip != NULL &&
				 clip->GetBounds( ).RayIntersection( ( eye - clip->GetOrigin( ) ) * clip->GetAxis( ).Transpose( ),
													 forward * clip->GetAxis( ).Transpose( ), entry ) &&
				 entry >= 0.0f && entry < distance ) {
				distance = entry;
				nearest	 = entity;
			}
		}
	}
	return nearest;
}

static bool ThrowLooseTarget( idPlayer &player, idEntity &entity, bool pull, int rank ) {
	idPhysics	*physics   = entity.GetPhysics( );
	const bool	 item	   = entity.IsType( idItem::Type );
	const bool	 key	   = item && *jkx::SecurityKeyName( entity.spawnArgs );
	const bool	 academy   = jkx::AcademyForce( player );
	const idVec3 up		   = -player.GetPhysics( )->GetGravityNormal( );
	const idVec3 origin	   = player.GetPhysics( )->GetOrigin( ) + up * 24.0f;
	const idVec3 point	   = physics->GetOrigin( );
	idVec3		 direction = pull ? origin - point : point - origin;
	if ( item && pull ) {
		// Raven's maxs.z is relative to the waist, not the feet.
		direction += up * ( ( player.GetPhysics( )->GetBounds( )[ 1 ].z - 24.0f ) / 3.0f );
	} else if ( academy && !item ) {
		idActor *enemy = jkx::PlayerLookEnemy( player );
		if ( enemy && enemy != &entity ) {
			const idVec3 aim = enemy->GetPhysics( )->GetOrigin( ) - enemy->GetPhysics( )->GetGravityNormal( ) * 24.0f;
			if ( jkx::AimObjectJK3( pull ? player.spawnArgs.GetInt( "force_push_level" ) : rank, pull,
									jkx::ForceFacingSP( point - origin, player.viewAngles ),
									jkx::ForceFacingSP( aim - origin, player.viewAngles ),
									jkx::ForceFacingSP( point - aim, enemy->viewAxis.ToAngles( ) ) ) ) {
				direction = aim - point;
			}
		}
	}
	const float distance = direction.Normalize( );
	if ( distance <= 0.0f ) {
		return false;
	}
	const float knockback = jkx::ThrowStrengthSP( pull, key, distance );
	const bool	model	  = entity.IsType( jkxThrownModel::Type );
	const float mass	  = model && entity.spawnArgs.GetFloat( "mass" ) ? entity.spawnArgs.GetFloat( "mass" ) : 200.0f;
	const float scale	  = g_knockback.GetFloat( );
	const bool	gravity	  = g_gravity.GetFloat( ) > 0.0f;
	idVec3		prior	  = physics->GetLinearVelocity( );
	if ( model ) {
		idVec3 delta;
		if ( entity.spawnArgs.GetVector( "object_delta", NULL, delta ) ) {
			prior = delta;
		}
	}
	idVec3 velocity = prior + direction * jkx::ThrowHorizontalJK3( knockback, scale, mass, gravity );
	if ( gravity ) {
		velocity.z = jkx::ThrowVerticalJK3( prior.z, direction.z, knockback, scale, mass );
	}
	entity.spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
	if ( academy ) {
		entity.spawnArgs.SetInt( "forcePuller", gameLocal.GetSpawnId( &player ) );
	}
	if ( model ) {
		entity.ProcessEvent( &EV_SetLinearVelocity, velocity );
	} else if ( entity.IsType( jkxTieBomb::Type ) ) {
		static_cast<jkxTieBomb &>( entity ).ThrowSP( velocity );
	} else if ( entity.IsType( idActor::Type ) ) {
		// An articulated corpse has no single trajectory. Give each body the
		// same velocity change without disturbing its relative motion.
		for ( int i = 0; i < physics->GetNumClipModels( ); ++i ) {
			physics->ApplyImpulse( i, physics->GetAbsBounds( i ).GetCenter( ),
								   ( velocity - prior ) * physics->GetMass( i ) );
		}
	} else {
		// Only yaw changes. Rolling an asymmetric model shifts its apparent center.
		const float yaw = float( gameLocal.random.RandomInt( 1601 ) - 800 );
		if ( entity.IsType( jkxSeveredLimb::Type ) ) {
			static_cast<jkxSeveredLimb &>( entity ).ThrowSP( velocity, yaw );
		} else {
			if ( item ) {
				entity.spawnArgs.SetBool( "itemThrown", true );
				entity.spawnArgs.Delete( "itemFlightTime" );
				if ( entity.spawnArgs.FindKey( "corpse_key" ) ) {
					entity.spawnArgs.SetFloat( "physicsBounce", 0.0f );
					if ( !entity.spawnArgs.GetBool( "spin" ) ) {
						entity.BecomeInactive( TH_THINK );
					}
				}
				entity.spawnArgs.Delete( "corpse_key" );
				physics->SetGravity( gameLocal.GetCurrentGravity( &entity ) );
			}
			physics->SetLinearVelocity( velocity );
			if ( entity.IsType( idMoveableItem::Type ) ) {
				physics->SetAngularVelocity( idVec3( 0, 0, DEG2RAD( yaw ) ) );
			}
		}
	}
	jkx::AddAlertEvent( player, point, 128, key ? jkx::alertLevel_t::DISCOVERED : jkx::alertLevel_t::SUSPICIOUS,
						jkx::alertType_t::SIGHT );
	return true;
}

static bool ForceMissileSP( idPlayer &player, idProjectile &missile ) {
	const bool massive = jkxPush::MassiveMissile( missile ) || missile.IsType( jkxDeployedCharge::Type ) ||
						 jk2::SaberMissileWeapon( missile.spawnArgs ) == jkx::weapon_t::WP_FLECHETTE;
	return jkx::ThrowableMissileSP( jkx::AcademyForce( player ), massive, missile.GetOwner( ) == &player,
									missile.IsType( jkxThermalProjectile::Type ), missile.IsMovingMissile( ) );
}

static bool ThrowMissileSP( idPlayer &player, idProjectile &missile, bool pull, int rank ) {
	idPhysics	*physics  = missile.GetPhysics( );
	const idVec3 point	  = physics->GetOrigin( );
	const idVec3 origin	  = player.GetPhysics( )->GetOrigin( ) - player.GetPhysics( )->GetGravityNormal( ) * 24.0f;
	idVec3		 velocity = physics->GetLinearVelocity( );
	const bool	 resting  = missile.IsType( jkxThermalProjectile::Type ) &&
							( !missile.IsMovingMissile( ) || missile.spawnArgs.GetBool( "thermalRolling" ) );
	jkxThermalProjectile *thermal = missile.IsType( jkxThermalProjectile::Type ) && !resting
										? static_cast<jkxThermalProjectile *>( &missile )
										: NULL;
	if ( thermal ) {
		velocity = thermal->FlightDeltaSP( );
	}
	const jkx::missileThrowSP_t action = jkx::MissileThrowSP( pull, resting, velocity * ( origin - point ) );
	if ( action == jkx::missileThrowSP_t::Toss ) {
		return ThrowLooseTarget( player, missile, pull, rank );
	}
	// Academy applies the rocket damage floor even after the empty Pull branch.
	if ( jkx::AcademyForce( player ) &&
		 !idStr::Icmp( missile.spawnArgs.GetString( "def_splash_damage" ), "rocket_damage" ) ) {
		missile.spawnArgs.SetBool( "force_pushed", true );
	}
	if ( action == jkx::missileThrowSP_t::Ignore ) {
		return false;
	}
	if ( missile.IsType( jkxDeployedCharge::Type ) ) {
		static_cast<jkxDeployedCharge &>( missile ).ForcePushSP( );
	}
	if ( action == jkx::missileThrowSP_t::Accelerate ) {
		if ( thermal ) {
			thermal->AccelerateSP( );
		} else {
			physics->SetLinearVelocity( velocity * 1.25f );
		}
		return true;
	}
	const float		speed	 = velocity.Normalize( );
	jkxWeaponSaber *saber	 = player.weapon && player.weapon->IsType( jkxWeaponSaber::Type )
								   ? static_cast<jkxWeaponSaber *>( player.weapon )
								   : NULL;
	const idVec3	outgoing = jkxSaberMoveController::ReflectedMissileDirection(
		player, jkx::PlayerLookEnemy( player ), missile.GetOwner( ), point, velocity, player.viewAngles.ToForward( ),
		player.spawnArgs.GetInt( "saber_defense" ), saber ? saber->HeldMoves( ).Current( ) : jkx::LS_READY,
		saber != NULL, player.spawnArgs.GetBool( "saber_inflight" ), false );
	missile.RedirectForceMissile( player, outgoing, speed );
	if ( thermal ) {
		thermal->StartFlightSP( gameLocal.time - 10 );
	}
	return true;
}
