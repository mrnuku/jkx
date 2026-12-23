#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../../ai/AI_Manager.h"
#include "CeilingTurret.h"
#include "TurretPolicy.h"
#include "../sp/WeaponStats.h"
#include "../vehicle/Emplaced.h"
#include "../entity/ObjectDeath.h"
#include "NPC.h"
#include "AlertEvents.h"

// Copyright (C) 2026 DarkMatter Productions


static constexpr int CEILING_TURRET_SHOT_MASK = MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP;


CLASS_DECLARATION( idAnimatedEntity, jkxCeilingTurret )
EVENT( AI_SetNamedEnemy, jkxCeilingTurret::Event_SetNamedEnemy )
EVENT( EV_Activate, jkxCeilingTurret::Event_Toggle )
END_CLASS

bool jkxCeilingTurret::Turbo( ) const {
	return GetGameTitle( ) == jkx::GAME_JK3 && ( spawnArgs.GetInt( "spawnflags" ) & 4 ) &&
		   idStr::Icmp( spawnArgs.GetString( "source_class" ), "misc_ns_turret" );
}

void jkxCeilingTurret::PlayTurboAnim( const char *name ) {
	const int anim = GetAnimator( )->GetAnim( name );
	if ( anim ) {
		GetAnimator( )->PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time, 100 );
		BecomeActive( TH_ANIMATE );
	}
}

void jkxCeilingTurret::ResolveJoints( ) {
	pitchJoint	= GetAnimator( )->GetJointHandle( spawnArgs.GetString( "turret_pitch_joint", "Bone_body" ) );
	muzzleJoint = GetAnimator( )->GetJointHandle( spawnArgs.GetString( "turret_muzzle_joint" ) );
	muzzleDirection = spawnArgs.GetVector( "turret_muzzle_direction" );
}

void jkxCeilingTurret::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( ( spawnArgs.GetInt( "spawn_excluded_skills" ) & ( 1 << skill ) ) != 0 ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const bool	turbo	= Turbo( );
	const int	flags	= spawnArgs.GetInt( "spawnflags" );
	const char *binding = spawnArgs.GetString( "def_turret" );
	if ( binding[ 0 ] ) {
		const idDict *attachments = gameLocal.FindEntityDefDict( binding, false );
		if ( !attachments ) {
			gameLocal.Warning( "JKX_TURRET_UNBOUND %s: missing '%s'", GetName( ), binding );
			return;
		}
		spawnArgs.SetDefaults( attachments );
		idAngles angles( spawnArgs.GetVector( "source_angles" ) );
		if ( flags & 2 ) {
			angles.roll += 180.0f;
			SetOrigin( GetPhysics( )->GetOrigin( ) - idVec3( 0, 0, 22 ) );
		}
		SetAxis( angles.ToMat3( ) );
		pitchSign = ( flags & 2 ) ? 1.0f : -1.0f;
	} else {
		// Earlier inline bindings already include the floor mount transform.
		pitchSign = spawnArgs.GetBool( "turret_invert_pitch", "1" ) ? -1.0f : 1.0f;
	}
	if ( !turbo ) {
		// Raven still rolls the phase even though the idle sweep is disabled
		// because it could swing the barrel into a wall.
		spawnArgs.SetInt( "count", int( gameLocal.random.RandomFloat( ) * 9000.0f ) );
	}
	const int authoredWait = spawnArgs.GetInt( "wait", spawnArgs.GetString( "turret_wait_ms", "0" ) );
	shotInterval =
		jkx::TurretIntervalSP( authoredWait, turbo, !authoredWait && !turbo ? gameLocal.random.RandomFloat( ) : 0.0f );
	protectedTeam = turbo ? -1 : spawnArgs.GetInt( "turret_protected_team", "1" );
	radius		  = spawnArgs.GetFloat( "radius", spawnArgs.GetString( "turret_radius", "0" ) );
	if ( !radius ) {
		radius = turbo ? 32768.0f : 512.0f;
	}
	health = spawnArgs.GetInt( "health" );
	if ( !health ) {
		health = turbo ? 2000 : 100;
	}
	if ( !spawnArgs.GetInt( "splashDamage" ) ) {
		spawnArgs.SetInt( "splashDamage", turbo ? 200 : 10 );
	}
	if ( !spawnArgs.GetFloat( "splashRadius" ) ) {
		spawnArgs.SetFloat( "splashRadius", turbo ? 500 : 25 );
	}
	if ( !spawnArgs.GetInt( "damage" ) ) {
		spawnArgs.SetInt( "damage", spawnArgs.GetInt( "turret_damage", turbo ? "10" : "5" ) );
	}
	if ( turbo ) {
		if ( !spawnArgs.GetFloat( "random" ) ) {
			spawnArgs.SetFloat( "random", 2.0f );
		}
		if ( !spawnArgs.GetFloat( "shotspeed" ) ) {
			spawnArgs.SetFloat( "shotspeed", 4000.0f );
		}
		PlayTurboAnim( "idle" );
	}
	ResolveJoints( );
	if ( ( turbo &&
		   ( GetAnimator( )->GetJointHandle( spawnArgs.GetString( "turret_muzzle2_joint" ) ) == INVALID_JOINT ||
			 !spawnArgs.FindKey( "turret_muzzle2_offset" ) ||
			 spawnArgs.GetVector( "turret_muzzle2_direction" ).LengthSqr( ) < 0.99f ) ) ||
		 muzzleJoint == INVALID_JOINT || pitchJoint == INVALID_JOINT ||
		 !spawnArgs.GetVector( "turret_muzzle_offset", "0 0 0", muzzleOffset ) ||
		 muzzleDirection.LengthSqr( ) < 0.99f ||
		 gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_projectile" ), false ) == NULL ) {
		gameLocal.Warning( "JKX_TURRET_UNBOUND %s: missing aim joint, muzzle joint or projectile", GetName( ) );
		return;
	}
	const idBounds hull = turbo ? idBounds( idVec3( -128, -128, -120 ), idVec3( 128, 128, 120 ) )
								: idBounds( idVec3( -10, -10, -30 ), idVec3( 10, 10, 0 ) );
	// The clip shares the mount axis, including roll for inverted mounts.
	GetPhysics( )->SetClipBox( hull, 1.0f );
	fl.takedamage = !turbo;
	GetPhysics( )->SetContents( CONTENTS_BODY | CONTENTS_PROJECTILECLIP | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP );
	enabled		  = !( flags & 1 ) && !spawnArgs.GetBool( "turret_start_off" );
	nextSearch	  = gameLocal.time + jkx::TURRET_START_DELAY;
	nextFireCheck = 0;
	PublishState( );
	if ( enabled ) {
		BecomeActive( TH_THINK );
	}
}

void jkxCeilingTurret::Save( idSaveGame *savefile ) const {
	enemy.Save( savefile );
	savefile->WriteBool( enabled );
	savefile->WriteInt( protectedTeam );
	savefile->WriteInt( nextSearch );
	savefile->WriteInt( nextShot );
	savefile->WriteInt( nextFireCheck );
	savefile->WriteInt( lostTargetUntil );
	savefile->WriteInt( shotInterval );
	savefile->WriteInt( shots );
	savefile->WriteFloat( radius );
	savefile->WriteFloat( currentPitch );
	savefile->WriteFloat( pitchSign );
	savefile->WriteVec3( muzzleOffset );
	savefile->WriteBool( trackingSound );
	savefile->WriteInt( pingUntil );
	savefile->WriteInt( nextPing );
	savefile->WriteFloat( yawRate );
	savefile->WriteFloat( previousPitch );
	savefile->WriteInt( pitchTime );
}

void jkxCeilingTurret::Restore( idRestoreGame *savefile ) {
	enemy.Restore( savefile );
	savefile->ReadBool( enabled );
	savefile->ReadInt( protectedTeam );
	savefile->ReadInt( nextSearch );
	savefile->ReadInt( nextShot );
	savefile->ReadInt( nextFireCheck );
	savefile->ReadInt( lostTargetUntil );
	savefile->ReadInt( shotInterval );
	savefile->ReadInt( shots );
	savefile->ReadFloat( radius );
	savefile->ReadFloat( currentPitch );
	savefile->ReadFloat( pitchSign );
	savefile->ReadVec3( muzzleOffset );
	savefile->ReadBool( trackingSound );
	savefile->ReadInt( pingUntil );
	savefile->ReadInt( nextPing );
	savefile->ReadFloat( yawRate );
	savefile->ReadFloat( previousPitch );
	savefile->ReadInt( pitchTime );
	ResolveJoints( );
	if ( pitchJoint != INVALID_JOINT && health > 0 ) {
		ApplyBarrelPitch( );
	}
	PublishState( );
}

void jkxCeilingTurret::ApplyBarrelPitch( ) {
	// Bone_body is swizzled in the MD5 skeleton. Apply pitch around model Y.
	const float blend = idMath::ClampFloat( 0.0f, 1.0f, ( gameLocal.time - pitchTime ) / 100.0f );
	const float pitch = jkx::TurretPitch( pitchSign > 0.0f, previousPitch + ( currentPitch - previousPitch ) * blend );
	GetAnimator( )->SetJointAxis( pitchJoint, JOINTMOD_WORLD, idAngles( pitch, 0, 0 ).ToMat3( ) );
}

void jkxCeilingTurret::PublishState( ) {
	fl.notarget = !enabled;
	// Only SP_misc_turret enables shader frame switching on the base.
	const bool animated = idStr::Icmp( spawnArgs.GetString( "source_class" ), "misc_ns_turret" ) != 0;
	SetShaderParm( SHADERPARM_MODE, animated && !enabled ? 1.0f : 0.0f );
	spawnArgs.SetBool( "turret_enabled", enabled );
}

void jkxCeilingTurret::SetTrackingSound( bool tracking ) {
	if ( tracking == trackingSound ) {
		return;
	}
	trackingSound = tracking;
	if ( tracking ) {
		StartSound( "snd_move", SND_CHANNEL_BODY, 0, false, NULL );
	} else {
		StopSound( SND_CHANNEL_BODY, false );
	}
}

void jkxCeilingTurret::EndTracking( ) {
	if ( enemy.GetEntity( ) != NULL ) {
		if ( !idStr::Cmp( ai_debugActions.GetString( ), GetName( ) ) ) {
			gameLocal.Printf( "TURRET_LOST t=%d actor=%s target=%s\n", gameLocal.time, GetName( ),
							  enemy.GetEntity( )->GetName( ) );
		}
		pingUntil = gameLocal.time + jkx::TURRET_PING_DURATION;
		if ( Turbo( ) ) {
			PlayTurboAnim( "idle" );
		}
	}
	enemy = NULL;
	SetTrackingSound( false );
}

void jkxCeilingTurret::Event_Toggle( idEntity *activator ) {
	if ( ( !fl.takedamage && !Turbo( ) ) || health <= 0 ) {
		return;
	}
	enabled = !enabled;
	PublishState( );
	BecomeActive( TH_THINK );
}

bool jkxCeilingTurret::SetTurretEnemy( idEntity *target ) {
	if ( !target || target == this || target->GetInstance( ) != GetInstance( ) ) {
		return false;
	}
	if ( GetGameTitle( ) == jkx::GAME_JK3 && target->IsType( jkxEmplaced::Type ) ) {
		// G_SetEnemy follows an occupied gun to the actor controlling it.
		rvVehiclePosition *seat = static_cast<jkxEmplaced *>( target )->GetPosition( 0 );
		target					= seat ? seat->GetDriver( ) : NULL;
	}
	if ( !target || target->fl.notarget ) {
		return false;
	}
	enemy = target;
	return true;
}

void jkxCeilingTurret::Event_SetNamedEnemy( const char *target ) {
	if ( gameLocal.isMultiplayer || health <= 0 || !target[ 0 ] ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( !idStr::Icmp( target, "null" ) || !idStr::Icmp( target, "none" ) ) {
		enemy = NULL;
		idThread::ReturnInt( 1 );
		return;
	}
	const char *playerName	= gameLocal.CampaignTitle( ) == jkx::GAME_JK3 ? "player" : "kyle";
	idEntity   *destination = !idStr::Icmp( target, playerName ) ? gameLocal.GetLocalPlayer( ) : NULL;
	for ( int i = 0; !destination && i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *candidate = gameLocal.entities[ i ];
		if ( candidate && candidate->GetInstance( ) == GetInstance( ) &&
			 !idStr::Icmp( target, candidate->spawnArgs.GetString( "source_targetname" ) ) ) {
			destination = candidate;
		}
	}
	idThread::ReturnInt( SetTurretEnemy( destination ) );
}

bool jkxCeilingTurret::Friendly( const idEntity *entity ) const {
	const int team = protectedTeam < 0 ? AITEAM_NEUTRAL : protectedTeam;
	return entity != NULL && entity->IsType( idActor::Type ) && static_cast<const idActor *>( entity )->team == team;
}

bool jkxCeilingTurret::CanSee( idEntity &actor, bool acquiring ) const {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	const idVec3 other	= actor.GetPhysics( )->GetOrigin( );
	if ( actor.health <= 0 || ( other - origin ).LengthSqr( ) >= radius * radius ||
		 ( acquiring && ( actor.fl.notarget || !actor.fl.takedamage || actor.IsHidden( ) || Friendly( &actor ) ) ) ) {
		return false;
	}
	const bool		  floorMounted = pitchSign > 0.0f;
	const float		  displacement = acquiring ? 20.0f : 10.0f;
	const idVec3	  from		   = origin + idVec3( 0, 0, floorMounted ? displacement : -displacement );
	const pvsHandle_t pvs		   = gameLocal.pvs.SetupCurrentPVS( acquiring ? from : origin );
	const bool		  connected	   = gameLocal.pvs.InCurrentPVS( pvs, other );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( !connected ) {
		return false;
	}
	if ( Turbo( ) ) {
		return true;
	}
	idVec3 eye = actor.IsType( idActor::Type ) ? static_cast<idActor &>( actor ).GetEyePosition( ) : other;
	if ( acquiring ) {
		eye.z += jkx::TurretEyeOffset( floorMounted, true );
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, from, eye, CEILING_TURRET_SHOT_MASK, this );
	return trace.fraction > 0.0f &&
		   ( trace.c.entityNum == actor.entityNumber || ( acquiring && trace.fraction == 1.0f ) );
}

idActor *jkxCeilingTurret::FindEnemies( ) const {
	idActor		*target		  = NULL;
	float		 bestDistance = radius * radius;
	const idVec3 origin		  = GetPhysics( )->GetOrigin( );
	const idVec3 search		  = origin + idVec3( 0, 0, pitchSign * 20.0f );
	idEntity	*nearby[ MAX_GENTITIES ];
	const int	 count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( search ).Expand( radius ), MASK_ALL, nearby, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *candidate = nearby[ i ];
		if ( !candidate->IsType( idActor::Type ) ||
			 candidate->GetPhysics( )->GetAbsBounds( ).ShortestDistance( search ) >= radius ) {
			continue;
		}
		idActor	   *actor	 = static_cast<idActor *>( candidate );
		const float distance = ( actor->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( );
		// Raven turret_find_enemies keeps the current choice on a tie. A nearer
		// candidate only replaces it after the acquisition trace clears.
		if ( distance < bestDistance && CanSee( *actor, true ) ) {
			target		 = actor;
			bestDistance = distance;
		}
	}
	return target;
}

bool jkxCeilingTurret::GetMuzzle( idVec3 &position, idVec3 &direction ) {
	idMat3 axis;
	const bool			second = Turbo( ) && spawnArgs.GetBool( "turret_alt_fire" );
	const jointHandle_t joint =
		second ? GetAnimator( )->GetJointHandle( spawnArgs.GetString( "turret_muzzle2_joint" ) ) : muzzleJoint;
	if ( !GetJointWorldTransform( joint, gameLocal.time, position, axis ) ) {
		return false;
	}
	position += ( second ? spawnArgs.GetVector( "turret_muzzle2_offset" ) : muzzleOffset ) * axis;
	direction = ( second ? spawnArgs.GetVector( "turret_muzzle2_direction" ) : muzzleDirection ) * axis;
	return direction.Normalize( ) > 0.0f;
}

void jkxCeilingTurret::Think( ) {
	if ( health <= 0 ) {
		idAnimatedEntity::Think( );
		return;
	}
	if ( gameLocal.time - pitchTime <= 100 + gameLocal.msec ) {
		ApplyBarrelPitch( );
	}
	if ( yawRate != 0.0f ) {
		idAngles angles = GetPhysics( )->GetAxis( ).ToAngles( );
		angles.yaw += yawRate * MS2SEC( gameLocal.msec );
		SetAxis( angles.ToMat3( ) );
	}
	if ( gameLocal.time < nextSearch ) {
		idAnimatedEntity::Think( );
		return;
	}
	nextSearch		= gameLocal.time + 100;
	idEntity *target = enemy.GetEntity( );
	if ( !enabled ) {
		if ( target ) {
			StartSound( "snd_shutdown", SND_CHANNEL_ANY, 0, false, NULL );
		}
		EndTracking( );
		if ( yawRate == 0.0f ) {
			BecomeInactive( TH_THINK );
		}
		idAnimatedEntity::Think( );
		return;
	}
	bool visible = false;
	if ( !target ) {
		// Turbo lasers are script-directed. They never scan or ping for nearby clients.
		if ( Turbo( ) ) {
			SetTrackingSound( false );
			idAnimatedEntity::Think( );
			return;
		}
		if ( gameLocal.time < pingUntil && gameLocal.time > nextPing ) {
			StartSound( "snd_ping", SND_CHANNEL_VOICE, 0, false, NULL );
			nextPing = gameLocal.time + jkx::TURRET_PING_INTERVAL;
		}
		target = FindEnemies( );
		if ( target ) {
			visible = true;
			enemy	= target;
			if ( nextFireCheck < gameLocal.time ) {
				nextFireCheck = gameLocal.time + jkx::TURRET_FIRE_DELAY;
				StartSound( "snd_startup", SND_CHANNEL_ANY, 0, false, NULL );
			}
			if ( !idStr::Cmp( ai_debugActions.GetString( ), GetName( ) ) ) {
				gameLocal.Printf( "TURRET_ACQUIRE t=%d actor=%s target=%s ready=%d interval=%d\n", gameLocal.time,
								  GetName( ), target->GetName( ), nextFireCheck, shotInterval );
			}
			jkx::AddAlertEvent( *target, GetPhysics( )->GetOrigin( ), 256, jkx::alertLevel_t::DISCOVERED,
								jkx::alertType_t::SOUND );
			jkx::AddAlertEvent( *target, GetPhysics( )->GetOrigin( ), 512, jkx::alertLevel_t::DISCOVERED,
								jkx::alertType_t::SIGHT, false, 20.0f );
			const char *group = spawnArgs.GetString( "source_target2" );
			if ( group[ 0 ] ) {
				idEntityPtr<idEntity> source( this );
				ActivateNamedTargets( group, GetName( ), this );
				if ( !source.GetEntity( ) || health <= 0 ) {
					return;
				}
				target = enemy.GetEntity( );
			}
		}
	} else {
		visible = CanSee( *target, false );
		if ( jkx::TurretFireReady( gameLocal.time, nextShot, nextFireCheck ) ) {
			nextShot = gameLocal.time + shotInterval;
			idVec3 muzzle;
			idVec3 direction;
			if ( GetMuzzle( muzzle, direction ) ) {
				if ( Turbo( ) ) {
					// Even an obstructed shot advances the alternating barrels.
					spawnArgs.SetBool( "turret_alt_fire", !spawnArgs.GetBool( "turret_alt_fire" ) );
				}
				Fire( muzzle, direction );
			}
		}
	}
	if ( visible ) {
		lostTargetUntil = jkx::TurretLossDeadline( gameLocal.time, gameLocal.random.RandomFloat( ) );
	} else if ( target && gameLocal.time > lostTargetUntil ) {
		StartSound( "snd_shutdown", SND_CHANNEL_ANY, 0, false, NULL );
		EndTracking( );
		target = NULL;
	}
	idVec3 muzzle;
	idVec3 direction;
	if ( target && GetMuzzle( muzzle, direction ) ) {
		idVec3 aim = target->IsType( idActor::Type ) ? static_cast<idActor *>( target )->GetEyePosition( )
													 : target->GetPhysics( )->GetOrigin( );
		aim.z += jkx::TurretEyeOffset( pitchSign > 0.0f, false );
		const float	   maxYawSpeed	 = Turbo( ) ? 30.0f : 14.0f;
		const float	   maxPitchSpeed = Turbo( ) ? 15.0f : 3.0f;
		const idAngles desired	= ( aim - muzzle ).ToAngles( );
		const float	   yawError = idMath::AngleNormalize180( desired.yaw - GetPhysics( )->GetAxis( ).ToAngles( ).yaw );
		const float	   pitchError = idMath::AngleNormalize180( desired.pitch - currentPitch );
		if ( yawError != 0.0f ) {
			yawRate = 5.0f * idMath::ClampFloat( -maxYawSpeed, maxYawSpeed, yawError );
		}
		if ( pitchError != 0.0f ) {
			previousPitch = currentPitch;
			pitchTime	  = gameLocal.time;
			currentPitch += idMath::ClampFloat( -maxPitchSpeed, maxPitchSpeed, pitchError );
		}
		SetTrackingSound( yawError != 0.0f || pitchError != 0.0f );
	} else {
		SetTrackingSound( false );
	}
	idAnimatedEntity::Think( );
}

void jkxCeilingTurret::Fire( const idVec3 &muzzle, const idVec3 &forward ) {
	idVec3		 direction = forward;
	const idVec3 position = muzzle + 15.0f * direction;
	if ( gameLocal.Contents( this, position, NULL, mat3_identity, CEILING_TURRET_SHOT_MASK, this ) ) {
		return;
	}
	const idDict *def = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_projectile" ), false );
	if ( !def ) {
		return;
	}
	idEntity *entity = NULL;
	if ( !gameLocal.SpawnEntityDef( *def, &entity ) || entity == NULL || !entity->IsType( idProjectile::Type ) ) {
		if ( entity != NULL ) {
			entity->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "JKX_TURRET_PROJECTILE %s: could not spawn native projectile", GetName( ) );
		return;
	}
	idProjectile *projectile = static_cast<idProjectile *>( entity );
	projectile->spawnArgs.Set( "title", jkx::GameTitleName( GetGameTitle( ) ) );
	const bool	turbo  = Turbo( );
	const float spread = GetGameTitle( ) == jkx::GAME_JK3 ? spawnArgs.GetFloat( "random" ) : 0.0f;
	if ( spread ) {
		idAngles angles = forward.ToAngles( );
		angles.pitch += gameLocal.random.CRandomFloat( ) * spread;
		angles.yaw += gameLocal.random.CRandomFloat( ) * spread;
		direction = angles.ToForward( );
	}
	if ( turbo ) {
		projectile->spawnArgs.SetInt( "bounce_count", 8 );
		projectile->spawnArgs.SetFloat( "speed", spawnArgs.GetFloat( "shotspeed" ) );
		projectile->spawnArgs.SetInt( "splashDamage", spawnArgs.GetInt( "splashDamage" ) );
		projectile->spawnArgs.SetFloat( "splashRadius", spawnArgs.GetFloat( "splashRadius" ) );
		PlayTurboAnim( spawnArgs.GetBool( "turret_alt_fire" ) ? "fire2" : "fire1" );
	}
	projectile->Create( this, position, direction );
	projectile->Launch( position, direction, vec3_origin, 0.0f,
						spawnArgs.GetFloat( "damage" ) / ( turbo ? 10.0f : 5.0f ) );
	const idSoundShader *shot =
		declManager->FindSound( spawnArgs.GetString( "snd_fire", "ceiling_turret_fire" ), false );
	if ( shot ) {
		StartSoundShader( shot, SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT,
												 spawnArgs.GetString( "fx_turret_flash", "effects/jk2/e11_flash.fx" ),
												 false ),
						  muzzle, direction.ToMat3( ) );
	++shots;
	spawnArgs.SetInt( "lastShotTime", gameLocal.time );
	if ( !idStr::Cmp( ai_debugActions.GetString( ), GetName( ) ) ) {
		gameLocal.Printf( "TURRET_SHOT t=%d actor=%s direction=%s\n", gameLocal.time, GetName( ),
						  direction.ToString( 4 ) );
	}
	spawnArgs.SetInt( "turret_shots", shots );
	spawnArgs.SetVector( "turret_last_muzzle", position );
	spawnArgs.SetVector( "turret_last_direction", direction );
}

void jkxCeilingTurret::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							   const float damageScale, const int location ) {
	const idDict *definition = gameLocal.FindEntityDefDict( damageDefName, false );
	if ( !fl.takedamage || !definition ) {
		return;
	}
	const bool demp	  = definition->GetBool( "demp" );
	int		   amount = static_cast<int>( definition->GetInt( "damage" ) * damageScale * ( demp ? 6.0f : 1.0f ) );
	if ( amount <= 0 ) {
		return;
	}
	if ( attacker ) {
		attacker->DamageFeedback( this, inflictor, amount );
	}
	// This turret applies its own DEMP multiplier and skips idEntity::Damage.
	// G_Damage credits only the remaining health before the turret breaks.
	jkx::TrackWeaponUsageSP( attacker, inflictor, *this, damageDefName, jkx::WeaponDamageScoreSP( health, amount, 0 ) );
	ApplyDamage( inflictor, attacker, dir, amount, location );
	jkxNPC::RecordPlayerOpponent( attacker, *this, damageDefName );
	if ( health > 0 ) {
		const idBounds &bounds = GetPhysics( )->GetAbsBounds( );
		idVec3			point =
			inflictor && inflictor != gameLocal.world ? inflictor->GetPhysics( )->GetOrigin( ) : bounds.GetCenter( );
		point.Clamp( bounds[ 0 ], bounds[ 1 ] );
		idVec3 outward = point - GetPhysics( )->GetOrigin( );
		if ( outward.Normalize( ) == 0.0f ) {
			outward.Set( 0, 0, pitchSign );
		}
		const idDecl *sparks = declManager->FindType(
			DECL_EFFECT, spawnArgs.GetString( "fx_turret_pain", "effects/jk2/turret_pain" ), false );
		if ( demp ) {
			nextFireCheck = jkx::TurretDisruptedUntil( gameLocal.time, gameLocal.random.RandomFloat( ) );
			gameLocal.PlayEffect( sparks, point, outward.ToMat3( ) );
		}
		if ( jkx::TurretRetaliatesSP( GetGameTitle( ) == jkx::GAME_JK3, enemy.GetEntity( ) != NULL ) ) {
			SetTurretEnemy( attacker );
		}
		gameLocal.PlayEffect( sparks, point, outward.ToMat3( ) );
	}
}

void jkxCeilingTurret::ExplosionDamage( idEntity *attacker ) {
	gameLocal.ExplosionDamage( *this, attacker, attacker, spawnArgs.GetString( "def_turret_splash" ),
							   GetPhysics( )->GetOrigin( ) );
}

void jkxCeilingTurret::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !fl.takedamage ) {
		return;
	}
	health		  = 0;
	fl.takedamage = false;
	enabled		  = false;
	enemy		  = NULL;
	SetTrackingSound( false );
	const idVec3  forward( 0, 0, pitchSign > 0 ? 1.0f : -1.0f );
	jkx::TurretExplosion( *this, forward );
	ExplosionDamage( attacker );
	BecomeInactive( TH_THINK );
	const char *damagedModel = spawnArgs.GetString( "model2", spawnArgs.GetString( "turret_damaged_model" ) );
	if ( !damagedModel[ 0 ] ) {
		jkx::ObjectDie( *this, attacker );
		return;
	}
	SetModel( damagedModel );
	PublishState( );
	const char *group = spawnArgs.GetString( "source_target" );
	if ( group[ 0 ] ) {
		ActivateNamedTargets( group, GetName( ), attacker );
	}
}
