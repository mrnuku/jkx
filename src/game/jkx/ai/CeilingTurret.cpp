#include "../../Game_local.h"
#include "../../Projectile.h"
#include "../../ai/AI_Manager.h"
#include "CeilingTurret.h"
#include "NPC.h"
#include "AlertEvents.h"

// Copyright (C) 2026 DarkMatter Productions


static constexpr int CEILING_TURRET_SHOT_MASK = MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP;


CLASS_DECLARATION( idAnimatedEntity, jkxCeilingTurret )
EVENT( EV_Activate, jkxCeilingTurret::Event_Toggle )
END_CLASS

void jkxCeilingTurret::ResolveJoints( ) {
	pitchJoint	= GetAnimator( )->GetJointHandle( spawnArgs.GetString( "turret_pitch_joint", "Bone_body" ) );
	muzzleJoint = GetAnimator( )->GetJointHandle( spawnArgs.GetString( "turret_muzzle_joint" ) );
	muzzleDirection = spawnArgs.GetVector( "turret_muzzle_direction" );
}

void jkxCeilingTurret::Spawn( ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK2 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int skill = idMath::ClampInt( 0, 2, g_skill.GetInteger( ) );
	if ( ( spawnArgs.GetInt( "spawn_excluded_skills" ) & ( 1 << skill ) ) != 0 ) {
		spawnArgs.Delete( "source_targetname" );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	radius				   = spawnArgs.GetFloat( "turret_radius", "512" );
	const int authoredWait = spawnArgs.GetInt( "turret_wait_ms", "0" );
	// Outcast rolls its shot interval once at spawn, then checks it on FRAMETIME ticks.
	if ( authoredWait > 0 ) {
		shotInterval = authoredWait;
	} else {
		shotInterval = 150 + int( gameLocal.random.RandomFloat( ) * 55.0f );
	}
	protectedTeam = spawnArgs.GetInt( "turret_protected_team", "1" );
	pitchSign	  = spawnArgs.GetBool( "turret_invert_pitch", "1" ) ? -1.0f : 1.0f;
	ResolveJoints( );
	if ( muzzleJoint == INVALID_JOINT || pitchJoint == INVALID_JOINT ||
		 !spawnArgs.GetVector( "turret_muzzle_offset", "0 0 0", muzzleOffset ) ||
		 muzzleDirection.LengthSqr( ) < 0.99f ||
		 gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_projectile" ), false ) == NULL ) {
		gameLocal.Warning( "JKX_TURRET_UNBOUND %s: missing aim joint, muzzle joint or projectile", GetName( ) );
		return;
	}
	const idBounds hull( idVec3( -10, -10, -30 ), idVec3( 10, 10, 0 ) );
	// The clip shares the mount axis, including roll for inverted mounts.
	GetPhysics( )->SetClipBox( hull, 1.0f );
	health		  = spawnArgs.GetInt( "health", "100" );
	fl.takedamage = true;
	GetPhysics( )->SetContents( CONTENTS_BODY | CONTENTS_PROJECTILECLIP | CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP );
	enabled		  = !spawnArgs.GetBool( "turret_start_off" );
	nextSearch = gameLocal.time + 500;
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
	const float pitch = -( previousPitch + ( currentPitch - previousPitch ) * blend ) * pitchSign;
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
		if ( !idStr::Cmp( ai_debugActions.GetString( ), GetName( ) ) ) {
			gameLocal.Printf( "TURRET_LOST t=%d actor=%s target=%s\n", gameLocal.time, GetName( ),
							  enemy.GetEntity( )->GetName( ) );
		}
		pingUntil = gameLocal.time + 5000;
	}
	enemy = NULL;
	SetTrackingSound( false );
}

void jkxCeilingTurret::Event_Toggle( idEntity *activator ) {
	if ( !fl.takedamage || health <= 0 ) {
		return;
	}
	enabled = !enabled;
	PublishState( );
	BecomeActive( TH_THINK );
}

bool jkxCeilingTurret::Friendly( const idEntity *entity ) const {
	const int team = protectedTeam < 0 ? AITEAM_NEUTRAL : protectedTeam;
	return entity != NULL && entity->IsType( idActor::Type ) && static_cast<const idActor *>( entity )->team == team;
}

bool jkxCeilingTurret::CanSee( idActor &actor, bool acquiring ) const {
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
	idVec3 eye = actor.GetEyePosition( );
	if ( acquiring ) {
		eye.z += floorMounted ? -15.0f : 5.0f;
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
	if ( !GetJointWorldTransform( muzzleJoint, gameLocal.time, position, axis ) ) {
		return false;
	}
	position += muzzleOffset * axis;
	direction = muzzleDirection * axis;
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
	idActor *target = enemy.GetEntity( );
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
		if ( gameLocal.time < pingUntil && gameLocal.time > nextPing ) {
			StartSound( "snd_ping", SND_CHANNEL_VOICE, 0, false, NULL );
			nextPing = gameLocal.time + 1000;
		}
		target = FindEnemies( );
		if ( target ) {
			visible = true;
			enemy	= target;
			if ( nextFireCheck < gameLocal.time ) {
				nextFireCheck = gameLocal.time + 1400;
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
				ActivateNamedTargets( group, GetName( ), this );
			}
		}
	} else {
		visible = CanSee( *target, false );
		if ( gameLocal.time > nextShot && gameLocal.time > nextFireCheck ) {
			nextShot = gameLocal.time + shotInterval;
			idVec3 muzzle;
			idVec3 direction;
			if ( GetMuzzle( muzzle, direction ) ) {
				Fire( muzzle, direction );
			}
		}
	}
	if ( visible ) {
		lostTargetUntil = gameLocal.time + 2000 + int( gameLocal.random.RandomFloat( ) * 150.0f );
	} else if ( target && gameLocal.time > lostTargetUntil ) {
		StartSound( "snd_shutdown", SND_CHANNEL_ANY, 0, false, NULL );
		EndTracking( );
		target = NULL;
	}
	idVec3 muzzle;
	idVec3 direction;
	if ( target && GetMuzzle( muzzle, direction ) ) {
		idVec3 aim = target->GetEyePosition( );
		aim.z -= pitchSign > 0 ? 15.0f : 5.0f;
		const idAngles desired	= ( aim - muzzle ).ToAngles( );
		const float	   yawError = idMath::AngleNormalize180( desired.yaw - GetPhysics( )->GetAxis( ).ToAngles( ).yaw );
		const float	   pitchError = idMath::AngleNormalize180( desired.pitch - currentPitch );
		if ( yawError != 0.0f ) {
			yawRate = 5.0f * idMath::ClampFloat( -14.0f, 14.0f, yawError );
		}
		if ( pitchError != 0.0f ) {
			previousPitch = currentPitch;
			pitchTime	  = gameLocal.time;
			currentPitch += idMath::ClampFloat( -3.0f, 3.0f, pitchError );
		}
		SetTrackingSound( yawError != 0.0f || pitchError != 0.0f );
	} else {
		SetTrackingSound( false );
	}
	idAnimatedEntity::Think( );
}

void jkxCeilingTurret::Fire( const idVec3 &muzzle, const idVec3 &direction ) {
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
	projectile->Create( this, position, direction );
	projectile->Launch( position, direction, vec3_origin, 0.0f, spawnArgs.GetFloat( "turret_damage", "5" ) / 5.0f );
	const idSoundShader *shot = declManager->FindSound( "ceiling_turret_fire", false );
	if ( shot != NULL ) {
		StartSoundShader( shot, SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, "effects/jk2/e11_flash.fx", false ), muzzle,
						  direction.ToMat3( ) );
	++shots;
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
		const idDecl *sparks = declManager->FindType( DECL_EFFECT, "effects/jk2/turret_pain", false );
		if ( demp ) {
			nextFireCheck = gameLocal.time + 800 + int( gameLocal.random.RandomFloat( ) * 500.0f );
			gameLocal.PlayEffect( sparks, point, outward.ToMat3( ) );
		}
		gameLocal.PlayEffect( sparks, point, outward.ToMat3( ) );
	}
}

void jkxCeilingTurret::ExplosionDamage( idEntity *attacker ) {
	const char	 *name = spawnArgs.GetString( "def_turret_splash" );
	const idDict *def  = gameLocal.FindEntityDefDict( name, false );
	if ( !def ) {
		return;
	}
	const float base   = def->GetFloat( "damage" );
	const float damage = spawnArgs.GetFloat( "splashDamage", def->GetString( "damage" ) );
	const float range  = spawnArgs.GetFloat( "splashRadius", def->GetString( "radius" ) );
	if ( damage <= 0 || base <= 0 || range <= 0 ) {
		return;
	}
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	idEntity	*nearby[ MAX_GENTITIES ];
	const int	 count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( origin ).Expand( range ), MASK_ALL, nearby, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *victim = nearby[ i ];
		if ( victim == attacker || !victim->fl.takedamage ) {
			continue;
		}
		const float distance = victim->GetPhysics( )->GetAbsBounds( ).ShortestDistance( origin );
		idVec3		point;
		if ( distance >= range || !victim->CanDamage( origin, point, this ) ) {
			continue;
		}
		idVec3 direction = victim->GetPhysics( )->GetOrigin( ) - origin;
		direction.z += 24;
		direction.Normalize( );
		victim->Damage( this, attacker, direction, name, damage * ( 1.0f - distance / range ) / base, INVALID_JOINT );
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
	const idVec3  forward( 0, 0, pitchSign > 0 ? 1.0f : -1.0f );
	const idVec3  center = GetPhysics( )->GetOrigin( ) + 12.0f * forward;
	const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jk2/turret_explosion", false );
	gameLocal.PlayEffect( effect, center, forward.ToMat3( ) );
	gameLocal.ProjectDecal( center, -forward, 32.0f, true, 32.0f + gameLocal.random.RandomFloat( ) * 8.0f,
							"jk2/turret/scorch" );
	StartSoundShader( declManager->FindSound( "thermal_explode" ), SND_CHANNEL_BODY, 0, false, NULL );
	ExplosionDamage( attacker );
	BecomeInactive( TH_THINK );
	const char *damagedModel = spawnArgs.GetString( "turret_damaged_model" );
	if ( damagedModel[ 0 ] != '\0' ) {
		SetModel( damagedModel );
		const char *group = spawnArgs.GetString( "source_target" );
		if ( group[ 0 ] ) {
			ActivateNamedTargets( group, GetName( ), attacker );
		}
	}
	PublishState( );
}
