#include "../../../Game_local.h"
#include "../../ai/NPC.h"
#include "../../entity/ObjectMotion.h"
#include "../../entity/Push.h"
#include "../../weapon/SaberBlade.h"
#include "../../jk3sp/entity/ModelThrow.h"
#include "BreakableModel.h"
#include "ObjectImpact.h"
#include "ThrownModel.h"

CLASS_DECLARATION( idMoveable, jkxThrownModel )
EVENT( EV_Activate, jkxThrownModel::Event_Activate )
EVENT( EV_SetUseScript, jkxThrownModel::Event_SetUseScript )
END_CLASS

namespace jkx {
static void ObjectSound( idEntity &object, const char *key ) {
	const char *name = gameLocal.world->spawnArgs.GetString( key );
	// Outcast requests objectHurt in addition to objectHit. The original
	// archives omit the former, so only play it when a binding exists.
	if ( name[ 0 ] ) {
		const idSoundShader *sound = declManager->FindSound( name, false );
		if ( sound ) {
			object.StartSoundShader( sound, SND_CHANNEL_ANY, 0, false, NULL );
		}
	}
}

static void ObjectImpact( idEntity &object, idEntity *other, const idVec3 &position, const idVec3 &normal,
						  const idVec3 &velocity, float fraction, bool moved ) {
	const objectImpactCue_t cue =
		ObjectImpactCue( GameVariant( object.GetGameTitle( ), gameLocal.isMultiplayer ), fraction, moved,
						 other && other->fl.takedamage, object.spawnArgs.GetFloat( "mass" ) );
	if ( !cue.hit ) {
		return;
	}
	if ( cue.hurt ) {
		ObjectSound( object, "snd_object_hurt" );
	}
	if ( cue.kick || cue.silent ) {
		// Academy aims back along the trajectory when striking a damageable
		// target. Only a hit against scenery uses the plane normal.
		idVec3 direction = normal;
		if ( cue.kick ) {
			direction = -velocity;
			direction.Normalize( );
		}
		const char *key	 = cue.kick ? "fx_kick_impact" : "fx_kick_impact_silent";
		const char *name = gameLocal.world->spawnArgs.GetString( key );
		if ( name[ 0 ] ) {
			// This is an unconditional cue. Avoid a random effect-chance
			// draw on the gameplay stream before resolving impact damage.
			const idDecl *effect = declManager->FindType( DECL_EFFECT, name, false );
			if ( effect ) {
				gameLocal.PlayEffect( effect, position, direction.ToMat3( ) );
			}
		}
	}
	ObjectSound( object, cue.heavy ? "snd_object_hit_heavy" : "snd_object_hit" );
}

void ObjectImpact( idEntity &object, const trace_t &trace, const idVec3 &velocity ) {
	const int number = trace.c.entityNum;
	idEntity *other	 = number >= 0 && number < ENTITYNUM_NONE ? gameLocal.entities[ number ] : NULL;
	ObjectImpact( object, other, trace.endpos, trace.c.normal, velocity, trace.fraction, true );
}
}

void jkxThrownModel::Spawn( ) {
	const int  flags   = spawnArgs.GetInt( "source_spawnflags" );
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( flags & 128 ) {
		fl.usable = true;
		spawnArgs.SetBool( "player_use_brush", true );
	}
	if ( !spawnArgs.GetBool( "solid" ) ) {
		physicsObj.SetContents( health > 0 ? CONTENTS_PROJECTILECLIP | CONTENTS_RENDERMODEL : 0 );
	}
	float mass = spawnArgs.GetFloat( "mass" );
	if ( spawnArgs.GetFloat( "source_gravity" ) ) {
		const idBounds &bounds = physicsObj.GetBounds( );
		mass				   = jkx::ObjectMass( academy, mass, bounds[ 0 ].Length( ) + bounds[ 1 ].Length( ) );
		spawnArgs.SetFloat( "mass", mass );
		physicsObj.SetClipMask( MASK_SOLID | CONTENTS_BODY | CONTENTS_MONSTERCLIP );
		// The grab or Use may arrive before the first physics tick. Resolve
		// the spawn floor now so a deferred drop cannot erase that launch.
		idVec3 top	  = physicsObj.GetOrigin( );
		idVec3 bottom = top;
		top.z += 1.0f;
		bottom.z = MIN_WORLD_COORD;
		trace_t trace;
		gameLocal.TraceBounds( this, trace, top, bottom, bounds, MASK_MONSTERSOLID, this );
		if ( trace.fraction > 0.0f && trace.fraction < 1.0f ) {
			physicsObj.SetOrigin( trace.endpos );
			if ( g_gravity.GetFloat( ) > 0.0f && trace.c.normal.z >= 0.7f ) {
				Settle( trace.c.normal );
			} else {
				physicsObj.Activate( );
			}
		} else {
			physicsObj.Activate( );
		}
		if ( !g_gravity.GetFloat( ) ) {
			physicsObj.SetLinearVelocity( idVec3( 0, 0, 100 ) );
		}
	}
	if ( mass > 0.0f ) {
		physicsObj.SetMass( mass );
	}
	physicsObj.SetFriction( 0, 0, 0 );
	if ( academy && ( flags & 4096 ) ) {
		Hide( );
		physicsObj.SetClipMask( 0 );
	}
}

void jkxThrownModel::Event_SetUseScript( float selection ) {
	idThread::ReturnInt( jkx::SetModelUseScript( *this, selection ) );
}

void jkxThrownModel::Event_Activate( idEntity *activator ) {
	const char *target = spawnArgs.GetString( "source_target4" );
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		idMoveable::Event_Activate( activator );
		return;
	}
	// misc_model_use returns even if the lookup fails, before the broken
	// model's target3 or a hidden model's ordinary show-on-use behavior.
	if ( GetGameTitle( ) == jkx::GAME_JK3 && *target ) {
		ThrowAtTarget4( activator, target );
		return;
	}
	jkx::UseModel( *this, activator );
}

void jkxThrownModel::ThrowAtTarget4( idEntity *activator, const char *targetName ) {
	idEntity *target = NULL;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( other && other->GetInstance( ) == GetInstance( ) &&
			 !idStr::Icmp( targetName, other->spawnArgs.GetString( "source_targetname" ) ) ) {
			target = other;
			break;
		}
	}
	if ( !target ) {
		return;
	}
	const idVec3 destination = target->IsType( idActor::Type )
								   ? jkx::OutcastActorOrigin( *static_cast<idActor *>( target ) )
								   : target->GetPhysics( )->GetOrigin( );
	idVec3		 pushDir	 = destination - physicsObj.GetOrigin( );
	const float	 knockback	 = jkx::ThrowKnockbackJK3( pushDir.Normalize( ) );
	const float	 mass		 = spawnArgs.GetFloat( "mass" );
	const float	 scale		 = g_knockback.GetFloat( );
	const bool	 gravity	 = g_gravity.GetFloat( ) > 0.0f;
	const idVec3 prior		 = physicsObj.GetLinearVelocity( );
	idVec3		 velocity	 = prior + pushDir * jkx::ThrowHorizontalJK3( knockback, scale, mass, gravity );
	if ( gravity ) {
		velocity.z = jkx::ThrowVerticalJK3( prior.z, pushDir.z, knockback, scale, mass );
	}
	physicsObj.SetLinearVelocity( velocity );
	if ( !spawnArgs.GetFloat( "source_gravity" ) ) {
		// G_RunObject owns spin on gravity models. Otherwise Raven adds yaw
		// alone because rolling changes the apparent center of rotation.
		const int yaw = gameLocal.random.RandomInt( 1601 ) - 800;
		physicsObj.SetAngularVelocity( idVec3( 0, 0, DEG2RAD( float( yaw ) ) ) );
	}
	spawnArgs.SetInt( "forcePushTime", gameLocal.time + 600 );
	spawnArgs.SetInt( "forcePuller", activator ? gameLocal.GetSpawnId( activator ) : 0 );
	lastAttacker = activator;
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_MODEL_THROW model=%s target=%s velocity=%s spin=%.2f solid=%d time=%d until=%d\n",
						  GetName( ), target->GetName( ), physicsObj.GetLinearVelocity( ).ToString( 2 ),
						  RAD2DEG( physicsObj.GetAngularVelocity( ).z ), physicsObj.GetContents( ) & CONTENTS_SOLID,
						  gameLocal.time, spawnArgs.GetInt( "forcePushTime" ) );
	}
}

bool jkxThrownModel::Collide( const trace_t &collision, const idVec3 &velocity ) {
	// Both SDK solvers still own the body and its active clip at this
	// callback. Finish the contact after RunPhysics returns, before the
	// next movement step, including damage that can remove either actor.
	if ( impactNormal == vec3_origin ) {
		impactNormal   = collision.c.normal;
		impactEnd	   = collision.endpos;
		impactFraction = collision.fraction;
		impactVelocity = velocity;
		impactTarget   = collision.c.entityNum >= 0 && collision.c.entityNum < ENTITYNUM_NONE
							 ? gameLocal.entities[ collision.c.entityNum ]
							 : NULL;
		impactHurt	   = !( collision.c.material && ( collision.c.material->GetSurfaceFlags( ) & SURF_NODAMAGE ) );
	}
	return true;
}

void jkxThrownModel::Settle( const idVec3 &normal ) {
	const idAngles angles = jkx::PitchRollForSlope( normal, physicsObj.GetAxis( ).ToAngles( ) );
	physicsObj.SetAxis( angles.ToMat3( ) );
	physicsObj.EvaluateContacts( );
	physicsObj.PutToRest( );
	UpdateVisuals( );
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "JKX_MODEL_REST model=%s origin=%s angles=%s mass=%.2f\n", GetName( ),
						  physicsObj.GetOrigin( ).ToString( 2 ), physicsObj.GetAxis( ).ToAngles( ).ToString( 2 ),
						  spawnArgs.GetFloat( "mass" ) );
	}
}

void jkxThrownModel::Think( ) {
	impactNormal.Zero( );
	const idVec3 oldOrigin = physicsObj.GetOrigin( );
	// The SDK callback supplies relative contact velocity for damage and
	// bounce. Keep the object's own incoming trajectory for the kick effect.
	const idVec3 incoming = physicsObj.GetLinearVelocity( );
	idMoveable::Think( );
	jkxPush::MoverTouchPushTriggers( *this, oldOrigin );
	if ( impactNormal == vec3_origin || spawnArgs.GetBool( "broken" ) ) {
		return;
	}
	idEntityPtr<jkxThrownModel> self( this );
	jkx::ObjectImpact( *this, impactTarget.GetEntity( ), impactEnd, impactNormal, incoming, impactFraction,
					   impactEnd != oldOrigin );
	if ( impactTarget.GetEntity( ) ) {
		DoImpact( *impactTarget.GetEntity( ) );
	}
	if ( !self.GetEntity( ) || spawnArgs.GetBool( "broken" ) ) {
		return;
	}
	// A breakable model's own death handler clears takedamage and owns
	// its explosion. G_RunObject must not add another break sound then.
	if ( fl.takedamage && health <= 0 ) {
		jkx::ObjectSound( *this, "snd_object_break" );
		return;
	}
	if ( g_gravity.GetFloat( ) > 0.0f && impactNormal.z >= 0.7f ) {
		Settle( impactNormal );
	} else {
		const float	 dot	= impactVelocity * impactNormal;
		const float	 factor = jkx::ObjectBounceFactor( spawnArgs.GetFloat( "mass" ) );
		const idVec3 bounce = impactVelocity - impactNormal * ( 2.0f * dot * factor );
		physicsObj.SetLinearVelocity( bounce * 0.5f );
	}
}

void jkxThrownModel::DoImpact( idEntity &other ) {
	jkx::DoObjectImpact( *this, other, impactVelocity, impactHurt );
}

void jkx::DoObjectImpact( idEntity &object, idEntity &other, const idVec3 &trajectory, bool damageSelf ) {
	const jkx::gameVariant_t variant  = jkx::GameVariant( object.GetGameTitle( ), false );
	const bool				 brush	  = other.spawnArgs.GetBool( "breakable" ) && !other.IsType( jkxThrownModel::Type );
	const int				 material = other.spawnArgs.GetInt( "q3_material" );
	const bool				 glass	  = other.spawnArgs.GetBool( "breakable_glass" ) || material == 1;
	const bool				 grate	  = other.spawnArgs.GetBool( "breakable_grate" ) || material == 12;
	const int				 flags	  = brush ? other.spawnArgs.GetInt( "q3_spawnflags" ) : 0;
	const bool	fragile = jkx::EasyBreakBrush( variant, glass || material == 6, grate, flags, other.health );
	const float				 mass	  = object.spawnArgs.GetFloat( "mass" );
	idVec3					 velocity = trajectory;
	velocity.z						  = ObjectImpactVerticalSpeed( trajectory.z, g_gravity.GetFloat( ) );
	const float magnitude	 = jkx::ObjectMagnitude( velocity.Length( ), mass, fragile );
	float		force		 = 0.0f;
	const bool	architecture = !glass && brush;
	if ( magnitude >= 100.0f && other.entityNumber < ENTITYNUM_WORLD ) {
		idVec3 direction = velocity;
		direction.Normalize( );
		idVec3 toward = other.IsType( idActor::Type ) ? jkx::OutcastActorOrigin( static_cast<idActor &>( other ) )
													  : other.GetPhysics( )->GetOrigin( );
		if ( toward == vec3_origin ) {
			toward = direction;
		} else {
			toward -= object.GetPhysics( )->GetOrigin( );
			toward.Normalize( );
		}
		const idVec3 top = other.GetPhysics( )->GetAbsBounds( )[ 1 ];
		const bool	 water =
			( gameLocal.Contents( &object, top, NULL, mat3_identity, MASK_WATER, &other ) & MASK_WATER ) != 0;
		force = jkx::ImpactForce( variant, magnitude, direction * toward, water );
		idEntityPtr<idEntity> puller;
		puller.SetSpawnId( object.spawnArgs.GetInt( "forcePuller" ) );
		const bool recent =
			puller.GetEntity( ) == &other && object.spawnArgs.GetInt( "forcePushTime" ) > gameLocal.time - 1000;
		const int harm = jkx::ObjectImpactDamage( force, other.IsType( idPlayer::Type ), recent );
		if ( harm > 0 && other.fl.takedamage ) {
			idEntityPtr<idEntity>		self( &object );
			idEntityPtr<idEntity>		victim( &other );
			other.Damage( &object, &object, velocity, "damage_impact", float( harm ), INVALID_JOINT );
			if ( !self.GetEntity( ) ) {
				return;
			}
			if ( variant == jkx::gameVariant_t::JK3SP && victim.GetEntity( ) && other.health > 0 &&
				 other.IsType( idActor::Type ) && puller.GetEntity( ) && puller.GetEntity( )->IsType( idActor::Type ) &&
				 mass > 50 + gameLocal.random.RandomInt( 51 ) ) {
				jkxNPC::StaffKnockdown( static_cast<idActor &>( other ), toward, true,
										float( 200 + gameLocal.random.RandomInt( 201 ) ), puller.GetEntity( ) );
			}
		}
	}
	if ( damageSelf && object.fl.takedamage && !object.spawnArgs.GetBool( "no_impact_damage" ) ) {
		const int injury = jkx::ObjectImpactInjury( variant, magnitude, object.health, force, architecture );
		if ( injury > 0 ) {
			object.Damage( NULL, NULL, vec3_origin, "damage_impact", float( injury ), INVALID_JOINT );
		}
	}
}

void jkxThrownModel::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							 float damageScale, int location ) {
	if ( !jkx::BreakableAttacker( *this, attacker ) ) {
		return;
	}
	// Keep the native moveable's impact credit. idDamagable would send a
	// second paintarget with the attacker in place of the model activator.
	lastAttacker = inflictor;
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxThrownModel::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	return jkx::ModelPain( *this );
}

void jkxThrownModel::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	jkx::ModelDie( *this, attacker );
}
