#include "../../Game_local.h"
#include "../../Projectile.h"
#include "CeilingTurret.h"
#include "NPC.h"

// Copyright (C) 2026 DarkMatter Productions


static constexpr int CEILING_TURRET_SHOT_MASK = MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP;


CLASS_DECLARATION( idAnimatedEntity, jkxCeilingTurret )
EVENT( EV_Activate, jkxCeilingTurret::Event_Toggle )
END_CLASS

void jkxCeilingTurret::ResolveJoints( ) {
	pitchJoint	= GetAnimator( )->GetJointHandle( spawnArgs.GetString( "turret_pitch_joint", "Bone_body" ) );
	muzzleJoint = GetAnimator( )->GetJointHandle( spawnArgs.GetString( "turret_muzzle_joint" ) );
}

void jkxCeilingTurret::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer ||
		 idStr::Icmp( gameLocal.world->spawnArgs.GetString( "title" ), "jk2" ) != 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( ( spawnArgs.GetInt( "spawn_excluded_skills" ) & ( 1 << skill ) ) != 0 ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	radius				   = idMath::ClampFloat( 1.0f, 4096.0f, spawnArgs.GetFloat( "turret_radius", "512" ) );
	const int authoredWait = spawnArgs.GetInt( "turret_wait_ms", "0" );
	// Match the historical JKX default: one 150 to 205 ms roll per turret.
	if ( authoredWait > 0 ) {
		shotInterval = idMath::ClampInt( 1, 10000, authoredWait );
	} else {
		shotInterval = 150 + gameLocal.random.RandomInt( 56 );
	}
	protectedTeam = spawnArgs.GetInt( "turret_protected_team", "1" );
	pitchSign	  = spawnArgs.GetBool( "turret_invert_pitch", "1" ) ? -1.0f : 1.0f;
	ResolveJoints( );
	if ( muzzleJoint == INVALID_JOINT || pitchJoint == INVALID_JOINT ||
		 !spawnArgs.GetVector( "turret_muzzle_offset", "0 0 0", muzzleOffset ) ||
		 gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_projectile" ), false ) == NULL ) {
		gameLocal.Warning( "JKX_TURRET_UNBOUND %s: missing aim joint, muzzle joint or projectile", GetName( ) );
		return;
	}
	const idBounds hull( idVec3( -10, -10, -30 ), idVec3( 10, 10, 0 ) );
	// The clip shares the mount axis, including roll for inverted mounts.
	GetPhysics( )->SetClipBox( hull, 1.0f );
	health		  = idMath::ClampInt( 1, 10000, spawnArgs.GetInt( "health", "100" ) );
	fl.takedamage = true;
	GetPhysics( )->SetContents( CONTENTS_BODY | CONTENTS_PROJECTILECLIP | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP );
	enabled		  = !spawnArgs.GetBool( "turret_start_off" );
	nextSearch = gameLocal.time + 500;
	nextFireCheck = gameLocal.time + 500;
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
	ResolveJoints( );
	if ( pitchJoint != INVALID_JOINT && health > 0 ) {
		ApplyBarrelPitch( );
	}
	PublishState( );
}

void jkxCeilingTurret::ApplyBarrelPitch( ) {
	// Bone_body is swizzled in the MD5 skeleton. Apply pitch around model Y.
	const float pitch = -currentPitch * pitchSign;
	GetAnimator( )->SetJointAxis( pitchJoint, JOINTMOD_WORLD, idAngles( pitch, 0.0f, 0.0f ).ToMat3( ) );
}

void jkxCeilingTurret::PublishState( ) {
	fl.notarget = !enabled;
	SetShaderParm( SHADERPARM_MODE, enabled ? 0.0f : 1.0f );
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
		pingUntil = gameLocal.time + 5000;
	}
	enemy = NULL;
	SetTrackingSound( false );
}

void jkxCeilingTurret::Event_Toggle( idEntity *activator ) {
	if ( !fl.takedamage || health <= 0 ) {
		return;
	}
	enabled			= !enabled;
	EndTracking( );
	lostTargetUntil = 0;
	nextSearch		= gameLocal.time;
	nextShot		= gameLocal.time;
	nextFireCheck	= gameLocal.time;
	PublishState( );
	if ( enabled ) {
		BecomeActive( TH_THINK );
	} else {
		StartSound( "snd_shutdown", SND_CHANNEL_ANY, 0, false, NULL );
		BecomeInactive( TH_THINK );
	}
}

bool jkxCeilingTurret::Friendly( const idEntity *entity ) const {
	return protectedTeam >= 0 && entity != NULL && entity->IsType( idActor::Type ) &&
		   static_cast<const idActor *>( entity )->team == protectedTeam;
}

bool jkxCeilingTurret::CanSee( idActor &actor, const idVec3 &from ) const {
	if ( actor.health <= 0 || actor.fl.notarget || !actor.fl.takedamage || actor.IsHidden( ) || Friendly( &actor ) ||
		 ( actor.GetPhysics( )->GetOrigin( ) - GetPhysics( )->GetOrigin( ) ).LengthSqr( ) >= radius * radius ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, from, actor.GetEyePosition( ), CEILING_TURRET_SHOT_MASK, this );
	return trace.fraction > 0.0f && ( trace.fraction == 1.0f || trace.c.entityNum == actor.entityNumber );
}

bool jkxCeilingTurret::MuzzleClear( const idVec3 &mount, const idVec3 &muzzle ) const {
	// A long barrel can put the muzzle beyond a nearby wall.
	trace_t trace;
	gameLocal.TracePoint( this, trace, mount, muzzle, CEILING_TURRET_SHOT_MASK, this );
	return trace.fraction == 1.0f;
}

idActor *jkxCeilingTurret::FindTarget( const idVec3 &from ) const {
	idActor		*target		  = NULL;
	float		 bestDistance = radius * radius;
	const idVec3 origin		  = GetPhysics( )->GetOrigin( );
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *candidate = gameLocal.entities[ i ];
		if ( candidate == NULL || !candidate->IsType( idActor::Type ) ) {
			continue;
		}
		idActor	   *actor	 = static_cast<idActor *>( candidate );
		const float distance = ( actor->GetPhysics( )->GetOrigin( ) - origin ).LengthSqr( );
		if ( distance < bestDistance && CanSee( *actor, from ) ) {
			target		 = actor;
			bestDistance = distance;
		}
	}
	return target;
}

bool jkxCeilingTurret::GetMuzzle( idVec3 &position ) {
	idMat3 axis;
	if ( !GetJointWorldTransform( muzzleJoint, gameLocal.time, position, axis ) ) {
		return false;
	}
	position += muzzleOffset * axis;
	return true;
}

void jkxCeilingTurret::Think( ) {
	if ( !enabled || health <= 0 ) {
		idAnimatedEntity::Think( );
		return;
	}
	// The historical SDK checked firing on a 100 ms control tick.
	const bool fireOpportunity = gameLocal.time >= nextFireCheck;
	if ( fireOpportunity ) {
		nextFireCheck = gameLocal.time + 100;
	}
	idVec3 muzzle;
	if ( !GetMuzzle( muzzle ) ) {
		idAnimatedEntity::Think( );
		return;
	}
	idActor *target = enemy.GetEntity( );
	const idVec3 mount	= GetPhysics( )->GetOrigin( );
	if ( target == NULL && gameLocal.time >= nextSearch ) {
		if ( gameLocal.time < pingUntil && gameLocal.time >= nextPing ) {
			StartSound( "snd_ping", SND_CHANNEL_VOICE, 0, false, NULL );
			nextPing = gameLocal.time + 1000;
		}
		nextSearch = gameLocal.time + 100;
		target	   = FindTarget( mount );
		if ( target != NULL ) {
			enemy	 = target;
			nextShot = gameLocal.time + 1400;
			StartSound( "snd_startup", SND_CHANNEL_ANY, 0, false, NULL );
		}
	}
	if ( target != NULL && CanSee( *target, mount ) ) {
		lostTargetUntil			  = gameLocal.time + 2000;
		const idAngles desired	  = ( target->GetEyePosition( ) - muzzle ).ToAngles( );
		const idAngles current	  = GetPhysics( )->GetAxis( ).ToAngles( );
		const float	   seconds	  = MS2SEC( gameLocal.msec );
		const float	   yawStep	  = 140.0f * seconds;
		const float	   pitchStep  = 60.0f * seconds;
		const float	   yawError	  = idMath::AngleNormalize180( desired.yaw - current.yaw );
		const float	   pitchError = idMath::AngleNormalize180( desired.pitch - currentPitch );
		const bool	   tracking	  = fabsf( yawError ) > 0.01f || fabsf( pitchError ) > 0.01f;
		SetTrackingSound( tracking );
		if ( tracking ) {
			SetAxis( idAngles( 0.0f, current.yaw + idMath::ClampFloat( -yawStep, yawStep, yawError ), current.roll )
						 .ToMat3( ) );
			currentPitch += idMath::ClampFloat( -pitchStep, pitchStep, pitchError );
			ApplyBarrelPitch( );
		}
		if ( fireOpportunity && gameLocal.time >= nextShot && fabsf( yawError ) < 4.0f && fabsf( pitchError ) < 4.0f ) {
			// A rejected muzzle or projectile trace consumes the authored wait too.
			nextShot = gameLocal.time + shotInterval;
			if ( GetMuzzle( muzzle ) && MuzzleClear( mount, muzzle ) && CanSee( *target, muzzle ) ) {
				Fire( muzzle, *target );
			}
		}
	} else {
		SetTrackingSound( false );
		if ( target != NULL && gameLocal.time >= lostTargetUntil ) {
			EndTracking( );
			StartSound( "snd_shutdown", SND_CHANNEL_ANY, 0, false, NULL );
		}
	}
	idAnimatedEntity::Think( );
}

void jkxCeilingTurret::Fire( const idVec3 &position, idActor &target ) {
	const idDict *def = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_projectile" ), false );
	if ( def == NULL ) {
		return;
	}
	const idVec3 aim	   = target.GetEyePosition( );
	idVec3		 direction = aim - position;
	if ( direction.Normalize( ) <= 0.001f ) {
		return;
	}
	// The point trace can clear a corner while the bolt clips it.
	const idBounds bounds( def->GetVector( "mins" ), def->GetVector( "maxs" ) );
	const int	   mask = CEILING_TURRET_SHOT_MASK | CONTENTS_LARGESHOTCLIP;
	trace_t		   trace;
	gameLocal.TraceBounds( this, trace, position, aim, bounds, mask, this );
	if ( trace.fraction < 1.0f && trace.c.entityNum != target.entityNumber ) {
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
	projectile->Create( this, position, direction );
	projectile->Launch( position, direction, vec3_origin );
	const idSoundShader *shot = declManager->FindSound( "ceiling_turret_fire", false );
	if ( shot != NULL ) {
		StartSoundShader( shot, SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	++shots;
	spawnArgs.SetInt( "turret_shots", shots );
	spawnArgs.SetVector( "turret_last_muzzle", position );
}

void jkxCeilingTurret::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							   const float damageScale, const int location ) {
	if ( !Friendly( attacker ) ) {
		const int previousHealth = health;
		idAnimatedEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
		if ( health < previousHealth ) {
			jkxNPC::RecordPlayerOpponent( attacker, *this, damageDefName );
		}
	}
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
	const idVec3  center = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/explosions/surface/medium.fx", false );
	gameLocal.PlayEffect( effect, center, GetPhysics( )->GetAxis( ) );
	const char *splash = spawnArgs.GetString( "def_turret_splash" );
	if ( splash[ 0 ] != '\0' ) {
		gameLocal.RadiusDamage( GetPhysics( )->GetOrigin( ), this, attacker, attacker, attacker, splash );
	}
	BecomeInactive( TH_THINK );
	const char *damagedModel = spawnArgs.GetString( "turret_damaged_model" );
	if ( damagedModel[ 0 ] != '\0' ) {
		SetModel( damagedModel );
	}
	PublishState( );
}
