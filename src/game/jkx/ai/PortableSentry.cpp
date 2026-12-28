// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "PortableSentry.h"
#include "../../ai/AI_Manager.h"
#include "NPC.h"
#include "AlertEvents.h"
#include "../jk3mp/ai/NPCSpawn.h"
#include "SentryClock.h"
#include "../entity/ObjectDeath.h"
#include "../entity/ObjectMotion.h"
#include "../entity/Push.h"
#include "../../Projectile.h"
#include "../mp/Player.h"
#include "../mp/Deployable.h"
#include "../mp/ObjectTrajectory.h"
#include "../mp/TurretLaunch.h"
#include "../mp/TurretAim.h"

CLASS_DECLARATION( idAnimatedEntity, jkxPortableSentry )
EVENT( EV_Activate, jkxPortableSentry::Event_Activate )
END_CLASS

jkxPortableSentry::~jkxPortableSentry( ) {
	if ( received && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SENTRY_DELETE spawn=%d time=%d\n", gameLocal.GetSpawnId( this ), gameLocal.time );
	}
	if ( GetPhysics( ) == &body ) {
		SetPhysics( NULL );
	}
}

bool jkxPortableSentry::CheckPlacement( idPlayer &player, idVec3 &origin ) {
	// G_ItemUsable tests the full approach including 16 units beyond the deploy point.
	const idVec3 forward = idAngles( 0, player.viewAngles.yaw, 0 ).ToForward( );
	idVec3		 start	 = player.GetPhysics( )->GetOrigin( );
	start.z += player.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	origin = start + forward * 64.0f;
	trace_t		   trace;
	const idBounds bounds( idVec3( -8, -8, 0 ), idVec3( 8, 8, 24 ) );
	gameLocal.TraceBounds( &player, trace, start, origin + forward * 16.0f, bounds, MASK_PLAYERSOLID, &player );
	const idTraceModel hull( bounds );
	const idClipModel  clip( hull );
	return trace.fraction == 1.0f &&
		   !gameLocal.Contents( &player, start, &clip, mat3_identity, MASK_PLAYERSOLID, &player );
}

jkxPortableSentry *jkxPortableSentry::PlaceMP( idPlayer &player, const idVec3 &origin ) {
	if ( gameLocal.isClient ) {
		return NULL;
	}
	idDict args;
	args.SetVector( "origin", origin );
	args.Set( "title", jkx::GameTitleName( player.GetGameTitle( ) ) );
	idEntity *entity = gameLocal.SpawnEntityDef( "pas_mp", &args );
	if ( !entity || !entity->IsType( jkxPortableSentry::Type ) ) {
		return NULL;
	}
	jkxPortableSentry *sentry = static_cast<jkxPortableSentry *>( entity );
	sentry->SetInstance( player.GetInstance( ) );
	sentry->owner	  = &player;
	sentry->ownerTeam = player.team;
	sentry->deploymentSide = jkx::DeploymentSideMP( gameLocal.IsTeamGame( ), player.team == TEAM_MARINE );
	sentry->StartSound( "snd_startup", SND_CHANNEL_BODY, 0, true, NULL );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SENTRY_CREATE time=%d origin=%s\n", gameLocal.time, origin.ToString( 2 ) );
		gameLocal.Printf( "JKX_SENTRY_SPAWN id=%d owner=%d spawn=%d\n", sentry->entityNumber, player.entityNumber,
						  gameLocal.GetSpawnId( sentry ) );
	}
	return sentry;
}

bool jkxPortableSentry::Place( idPlayer &player ) {
	idVec3 origin = player.GetPhysics( )->GetOrigin( );
	origin.z += player.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	const idVec3 forward = idAngles( 0, player.viewAngles.yaw, 0 ).ToForward( );
	trace_t		 ahead;
	gameLocal.TracePoint( &player, ahead, origin, origin + 30.0f * forward, MASK_SHOT_BOUNDINGBOX, &player );
	const idVec3   start = ahead.endpos + idVec3( 0, 0, 20 );
	const idBounds footprint( idVec3( -9, -9, 0 ), idVec3( 9, 9, 0 ) );
	trace_t		   floor;
	gameLocal.TraceBounds( &player, floor, start, start - idVec3( 0, 0, 64 ), footprint, MASK_SHOT_BOUNDINGBOX,
						   &player );
	if ( floor.fraction <= 0.0f || floor.fraction >= 1.0f || floor.c.normal.z <= 0.9f ||
		 floor.c.entityNum != ENTITYNUM_WORLD ) {
		return false;
	}
	idDict args;
	args.Set( "classname", "PAS" );
	args.SetInt( "turret_protected_team", ActorSideSP( player ) );
	args.Set( "title", jkx::GameTitleName( player.GetGameTitle( ) ) );
	args.SetVector( "origin", floor.endpos );
	idEntity *entity = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &entity ) || !entity || !entity->IsType( jkxPortableSentry::Type ) ) {
		return false;
	}
	jkxPortableSentry &sentry = *static_cast<jkxPortableSentry *>( entity );
	sentry.owner			  = &player;
	sentry.GetPhysics( )->SetContents( sentry.GetPhysics( )->GetContents( ) | CONTENTS_PLAYERCLIP );
	player.StartSoundShader( declManager->FindSound( player.GetGameTitle( ) == jkx::GAME_JK3
														 ? "sound/jk3/player/use_sentry.wav"
														 : "sound/jk2/player/use_sentry.wav" ),
							 SND_CHANNEL_ITEM, 0, false, NULL );
	return true;
}

void jkxPortableSentry::Spawn( ) {
	count = spawnArgs.GetInt( "count" );
	if ( count == 0 ) {
		count = gameLocal.isMultiplayer ? 40 : 150;
	}
	health = spawnArgs.GetInt( "health" );
	if ( !health ) {
		health = 50;
	}
	fl.takedamage = true;
	if ( gameLocal.isMultiplayer ) {
		const idBounds bounds( idVec3( -8, -8, 0 ), idVec3( 8, 8, 24 ) );
		body.SetSelf( this );
		body.SetClipModel( new idClipModel( idTraceModel( bounds ) ), 1.0f );
		body.SetOrigin( GetPhysics( )->GetOrigin( ) );
		// ItemUse_Sentry starts in TR_GRAVITY. Unlike a dropped pickup,
		// the sentry never receives an item bounce coefficient.
		body.SetGravity( idVec3( 0, 0, -jkx::objectGravityMP ) );
		body.SetBouncyness( 0.0f );
		body.SetFriction( 0.0f, 0.0f, 0.0f );
		body.SetClipMask( MASK_SOLID );
		body.SetContents( CONTENTS_SOLID );
		SetPhysics( &body );
		body.Activate( );
		expireTime = gameLocal.time + 60000;
	} else {
		GetPhysics( )->SetClipBox( idBounds( idVec3( -8, -8, 0 ), idVec3( 8, 8, 18 ) ), 1.0f );
		GetPhysics( )->SetContents( CONTENTS_BODY | CONTENTS_PROJECTILECLIP );
	}
	animator.PlayAnim( ANIMCHANNEL_ALL, animator.GetAnim( "packed" ), gameLocal.time, 0 );
	deployAt	  = gameLocal.time + ( gameLocal.isMultiplayer ? 100 : 1000 );
	if ( !gameLocal.isMultiplayer && ( spawnArgs.GetInt( "spawnflags" ) & 1 ) ) {
		deployAt = -1;
	}
	uprightOrigin = GetPhysics( )->GetOrigin( );
	uprightAngles = GetPhysics( )->GetAxis( ).ToAngles( );
	BecomeActive( TH_THINK );
}

void jkxPortableSentry::Event_Activate( idEntity *activator ) {
	// place_portable_assault_sentry clears the use callback on a player deployment.
	if ( gameLocal.isMultiplayer || owner.GetSpawnId( ) || health <= 0 || toppleAt >= 0 || IsUseInactive( ) ) {
		return;
	}
	const int flags = spawnArgs.GetInt( "spawnflags" ) ^ 1;
	spawnArgs.SetInt( "spawnflags", flags );
	jkx::ToggleSentryClock( gameLocal.time, flags, deployAt, nextTrack );
}

void jkxPortableSentry::KnockDown( ) {
	if ( toppleAt >= 0 ) {
		return;
	}
	toppleAt = gameLocal.time;
	count	 = 0;
	deployAt = 0;
	StartSound( "snd_shutdown", SND_CHANNEL_BODY, 0, false, NULL );
	BecomeActive( TH_THINK );
}

bool jkxPortableSentry::ReadMuzzle( idVec3 &origin, idVec3 &direction ) {
	idMat3				axis;
	const jointHandle_t barrel = animator.GetJointHandle( spawnArgs.GetString( "turret_muzzle_joint" ) );
	if ( !GetJointWorldTransform( barrel, gameLocal.time, origin, axis ) ) {
		return false;
	}
	origin += spawnArgs.GetVector( "turret_muzzle_offset" ) * axis;
	direction = spawnArgs.GetVector( "turret_muzzle_forward" ) * axis;
	return true;
}

bool jkxPortableSentry::Visible( const idActor &actor, const idVec3 &muzzle, bool acquiring ) const {
	trace_t trace;
	if ( gameLocal.isMultiplayer ) {
		// pas_find_enemies traces between the two bases. pas_adjust_enemy
		// lowers only the target by 15 and accepts the final tenth of the ray.
		idVec3 end = actor.GetPhysics( )->GetOrigin( );
		end.z += actor.GetPhysics( )->GetBounds( )[ 0 ].z + ( acquiring ? 24.0f : 9.0f );
		gameLocal.TracePoint( this, trace, uprightOrigin, end, MASK_SHOT_BOUNDINGBOX | CONTENTS_CORPSE, this );
		return jkx::SentrySightMP( acquiring, trace.fraction, trace.c.entityNum == actor.entityNumber );
	}
	gameLocal.TracePoint( this, trace, muzzle, actor.GetEyePosition( ) - idVec3( 0, 0, 15 ), MASK_SHOT_BOUNDINGBOX,
						  this );
	return trace.fraction > 0.0f &&
		   ( trace.c.entityNum == actor.entityNumber || ( acquiring && trace.fraction == 1.0f ) );
}

static bool SentryEnemyMP( const idActor &actor, int ownerTeam, bool academy ) {
	if ( actor.IsType( idPlayer::Type ) ) {
		return !static_cast<const idPlayer &>( actor ).spectating &&
			   ( !gameLocal.IsTeamGame( ) || actor.team != ownerTeam );
	}
	// Academy NPCs have playerState clients too. pas_find_enemies excludes
	// vehicles and compares sessionTeam, independent of NPC faction.
	if ( !academy || !actor.IsType( jkxNPC::Type ) ||
		 !idStr::Icmp( actor.spawnArgs.GetString( "npc_class" ), "vehicle" ) ) {
		return false;
	}
	const idDict &args = actor.spawnArgs;
	if ( args.FindKey( "npc_session_team" ) ) {
		return args.GetInt( "npc_session_team" ) != ( ownerTeam == TEAM_MARINE ? 1 : 2 );
	}
	const int side =
		jkx::NPCTeamJK3MP( *args.GetString( "npc_map_team" ) != 0, args.GetInt( "npc_map_team" ),
						   args.GetInt( "teamowner" ), args.GetInt( "alliedTeam" ), args.GetInt( "teamnodmg" ) );
	return !gameLocal.IsTeamGame( ) || side != ( ownerTeam == TEAM_MARINE ? 1 : 2 );
}

idActor *jkxPortableSentry::FindEnemy( const idVec3 &muzzle ) {
	const idActor *deployer = owner.GetEntity( );
	// Older saves may only have the activator. New placements preserve
	// playerTeam at placement even if the deployer later changes sides.
	int protectedTeam = spawnArgs.GetInt( "turret_protected_team", "-1" );
	if ( !gameLocal.isMultiplayer ) {
		if ( deployer && !spawnArgs.FindKey( "turret_protected_team" ) ) {
			protectedTeam = ActorSideSP( *deployer );
		}
		protectedTeam = jkx::SentryProtectedSide( deployer != NULL, protectedTeam, AITEAM_NEUTRAL );
	}
	idActor			 *best			= NULL;
	const float		  configured	= spawnArgs.GetFloat( "radius" );
	const float		  radius		= gameLocal.isMultiplayer ? 800.0f : configured ? configured : 512.0f;
	float			  bestDistance	= Square( radius );
	const idVec3	  from			= gameLocal.isMultiplayer ? uprightOrigin : muzzle;
	const pvsHandle_t pvs			= gameLocal.pvs.SetupCurrentPVS( from );
	idList<idEntityPtr<jkxNPC>> threatened;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( idActor::Type ) || ent->health <= 0 || ent->fl.notarget || ent->IsHidden( ) ||
			 !ent->fl.takedamage ) {
			continue;
		}
		idActor *actor = static_cast<idActor *>( ent );
		if ( actor == deployer || actor->GetInstance( ) != GetInstance( ) ) {
			continue;
		}
		if ( gameLocal.isMultiplayer ? !SentryEnemyMP( *actor, ownerTeam, GetGameTitle( ) == jkx::GAME_JK3 )
									 : ActorSideSP( *actor ) == protectedTeam ) {
			continue;
		}
		idVec3 actorOrigin = actor->GetPhysics( )->GetOrigin( );
		actorOrigin.z += actor->GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
		const float distance = ( actorOrigin - uprightOrigin ).LengthSqr( );
		if ( actor->GetPhysics( )->GetAbsBounds( ).ShortestDistance( from ) >= Max( 1.0f, radius ) ||
			 !gameLocal.pvs.InCurrentPVS( pvs, actorOrigin ) || !Visible( *actor, muzzle, true ) ) {
			continue;
		}
		if ( !gameLocal.isMultiplayer && actor->IsType( jkxNPC::Type ) ) {
			// Both campaigns scare every visible NPC before comparing ranges.
			// Dispatch scripts after the scan so callbacks cannot invalidate its iterator.
			threatened.Append( idEntityPtr<jkxNPC>( static_cast<jkxNPC *>( actor ) ) );
		}
		if ( distance < bestDistance ) {
			best		 = actor;
			bestDistance = distance;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	idEntityPtr<idActor> selected( best );
	if ( threatened.Num( ) ) {
		jkx::alertEvent_t danger = { };
		danger.level			 = jkx::alertLevel_t::DANGER;
		danger.position			 = uprightOrigin;
		danger.ownerSpawnId		 = gameLocal.GetSpawnId( this );
		for ( int i = 0; i < threatened.Num( ); ++i ) {
			jkxNPC *npc = threatened[ i ].GetEntity( );
			if ( npc && npc->health > 0 ) {
				npc->StartFleeSP( danger, 3000, 5000 );
			}
		}
	}
	return selected.GetEntity( );
}

void jkxPortableSentry::Fire( const idVec3 &position, const idVec3 &direction ) {
	const idDict *def	 = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_projectile" ), false );
	idEntity	 *entity = NULL;
	if ( !def || !gameLocal.SpawnEntityDef( *def, &entity ) || !entity ) {
		return;
	}
	if ( !entity->IsType( idProjectile::Type ) ) {
		entity->PostEventMS( &EV_Remove, 0 );
		return;
	}
	idProjectile *bolt = static_cast<idProjectile *>( entity );
	if ( gameLocal.isMultiplayer ) {
		// ThinkMP validates the deployer before aiming and firing.
		jkx::LaunchTurretMP( *bolt, *owner.GetEntity( ), this, position, direction, false, 1.0f );
	} else {
		bolt->Create( this, position, direction );
		bolt->Launch( position, direction, vec3_origin );
		spawnArgs.SetInt( "lastShotTime", gameLocal.time );
	}
	if ( gameLocal.isMultiplayer && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SENTRY_FIRE target=%d ammo=%d time=%d\n", enemy.GetEntity( )->entityNumber, count,
						  gameLocal.time );
	}
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "PAS_FIRE t=%d target=%s ammo=%d muzzle=%s dir=%s\n", gameLocal.time,
						  enemy.GetEntity( )->GetName( ), count, position.ToString( 2 ), direction.ToString( 3 ) );
	}
}

void jkxPortableSentry::ApplyAim( ) {
	const idMat3 heading = idAngles( 0, yaw, 0 ).ToMat3( );
	animator.SetJointAxis( animator.GetJointHandle( "bone_hinge" ), JOINTMOD_WORLD, heading );
	const idMat3 incline = heading.Transpose( ) * idAngles( pitch, 0, 0 ).ToMat3( ) * heading;
	animator.SetJointAxis( animator.GetJointHandle( "Bone_barrel" ), JOINTMOD_WORLD, incline );
	animator.SetJointAxis( animator.GetJointHandle( "Bone_gback" ), JOINTMOD_WORLD, incline );
}

void jkxPortableSentry::TurnToward( float turn, float tilt ) {
	if ( idMath::Fabs( turn ) > 0.25f ) {
		yaw = idMath::AngleNormalize180( yaw + idMath::ClampFloat( -10, 10, turn ) );
	}
	if ( idMath::Fabs( tilt ) > 0.25f ) {
		pitch = idMath::AngleNormalize180( pitch + idMath::ClampFloat( -4, 4, tilt ) );
	}
	ApplyAim( );
}

void jkxPortableSentry::Track( ) {
	idVec3 muzzle;
	idVec3 forward;
	if ( !ReadMuzzle( muzzle, forward ) ) {
		return;
	}
	const int now	 = gameLocal.time;
	idActor	 *target = enemy.GetEntity( );
	if ( target ) {
		const jkx::sentryTrack_t track = jkx::SentryTrack(
			false, target->health > 0, target->health > 0 && Visible( *target, muzzle, false ), now, lostTargetUntil );
		if ( track == jkx::sentryTrack_t::Renew ) {
			lostTargetUntil = now + 500 + gameLocal.random.RandomFloat( ) * 150;
		} else if ( track == jkx::sentryTrack_t::Lose ) {
			target = NULL;
			enemy  = NULL;
			StartSound( "snd_shutdown", SND_CHANNEL_BODY, 0, false, NULL );
			pingUntil = now + 5000;
		}
	}
	if ( !target ) {
		if ( now < pingUntil && now > nextPing ) {
			StartSound( "snd_ping", SND_CHANNEL_VOICE, 0, false, NULL );
			nextPing = now + 1000;
		}
		target = FindEnemy( muzzle );
		enemy  = target;
		if ( target && attackDebounce + 2000 < now ) {
			StartSound( "snd_startup", SND_CHANNEL_BODY, 0, false, NULL );
			attackDebounce = now + 900 + gameLocal.random.RandomFloat( ) * 200;
		}
		const char *group = spawnArgs.GetString( "source_target2", spawnArgs.GetString( "target2" ) );
		if ( target && *group ) {
			idEntityPtr<idEntity> source( this );
			ActivateNamedTargets( group, GetName( ), this );
			if ( !source.GetEntity( ) || health <= 0 ) {
				return;
			}
			target = enemy.GetEntity( );
		}
	}
	float turn = -idMath::Sin( now * 0.0001f + count ) * 2.0f;
	float tilt = 0.0f;
	if ( target ) {
		const idAngles desired = ( target->GetEyePosition( ) - idVec3( 0, 0, 40 ) - uprightOrigin ).ToAngles( );
		const idAngles actual  = forward.ToAngles( );
		turn				   = idMath::AngleNormalize180( desired.yaw - actual.yaw );
		tilt				   = idMath::AngleNormalize180( desired.pitch - actual.pitch );
	}
	TurnToward( turn, tilt );
	if ( target && attackDebounce < now && gameLocal.random.RandomFloat( ) > 0.3f ) {
		--count;
		if ( count && ReadMuzzle( muzzle, forward ) ) {
			Fire( muzzle, forward );
		} else if ( !count ) {
			StartSound( "snd_shutdown", SND_CHANNEL_BODY, 0, false, NULL );
		}
	}
}

void jkxPortableSentry::RemoveMP( bool destroyed, idEntity *attacker ) {
	if ( removing || gameLocal.isClient ) {
		return;
	}
	removing	  = true;
	fl.takedamage = false;
	idEntityPtr<idEntity> self( this );
	const char			 *target = spawnArgs.GetString( "source_target" );
	if ( jkx::SentryUseTargets( destroyed, *target != 0 ) ) {
		ActivateNamedTargets( target, GetName( ), attacker );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	idActor	  *player	   = owner.GetEntity( );
	const bool hasDeployer = player && player->IsType( jkxMultiplayerPlayer::Type );
	const bool explode	   = jkx::SentryExplodes( destroyed, hasDeployer );
	if ( explode ) {
		health = 0;
		static_cast<jkxMultiplayerPlayer *>( player )->SendSentryExplosion( this );
		gameLocal.RadiusDamage( body.GetOrigin( ), this, player, this, this, spawnArgs.GetString( "def_damage" ) );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	if ( hasDeployer && owner.GetEntity( ) ) {
		static_cast<jkxMultiplayerPlayer *>( owner.GetEntity( ) )->SentryRemoved( this );
	}
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SENTRY_REMOVE reason=%s id=%d spawn=%d time=%d\n", explode ? "destroyed" : "owner",
						  entityNumber, gameLocal.GetSpawnId( this ), gameLocal.time );
	}
	PostEventMS( &EV_Remove, 0 );
}

bool jkxPortableSentry::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_DEPLOYMENT_SIDE && gameLocal.isMultiplayer ) {
		if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 32 ) {
			const int side = msg.ReadLong( );
			if ( jkx::ValidDeploymentSideMP( side ) ) {
				deploymentSide = side;
			}
		}
		return true;
	}
	return idAnimatedEntity::ClientReceiveEvent( event, time, msg );
}

bool jkxPortableSentry::ClientStale( ) {
	const bool discard = idAnimatedEntity::ClientStale( );
	if ( received && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SENTRY_STALE spawn=%d time=%d visible=%d linked=%d\n", gameLocal.GetSpawnId( this ),
						  gameLocal.time, int( GetModelDefHandle( ) >= 0 ), int( body.GetClipModel( )->IsLinked( ) ) );
	}
	return discard;
}

void jkxPortableSentry::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( gameLocal.isMultiplayer ) {
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_SENTRY_KILLED attacker=%d spawn=%d time=%d health=%d\n",
							  attacker ? attacker->entityNumber : -1, gameLocal.GetSpawnId( this ), gameLocal.time,
							  health );
		}
		RemoveMP( true, attacker );
		return;
	}
	if ( GetGameTitle( ) != jkx::GAME_JK2 && GetGameTitle( ) != jkx::GAME_JK3 ) {
		idAnimatedEntity::Killed( inflictor, attacker, damage, dir, location );
		return;
	}
	if ( !fl.takedamage ) {
		return;
	}
	// SP_PAS installs turret_die on both placed and map sentries. Switch
	// damage off before the blast so a chain cannot destroy this gun twice.
	fl.takedamage = false;
	health		  = 0;
	BecomeInactive( TH_THINK );
	StopSound( SND_CHANNEL_ANY, false );
	jkx::TurretExplosion( *this, idVec3( 0, 0, 1 ) );
	// Unlike the ceiling turret, the portable gun has no default splash.
	if ( spawnArgs.GetInt( "splashDamage" ) > 0 && spawnArgs.GetFloat( "splashRadius" ) > 0.0f ) {
		gameLocal.ExplosionDamage( *this, attacker, attacker, "ceiling_turret_splash", GetPhysics( )->GetOrigin( ) );
	}
	jkx::ObjectDie( *this, attacker );
}

void jkxPortableSentry::CheckSupportMP( ) {
	// Raven's pas_fire runs G_RunObject after launching a shot. The initial
	// SP_PAS call has zero elapsed time. Leave moving bodies to native physics.
	if ( !body.IsAtRest( ) || gameLocal.time <= gameLocal.previousTime ) {
		return;
	}
	const float elapsed = MS2SEC( gameLocal.time - gameLocal.previousTime );
	const float gravity = -gameLocal.GetGravity( ).z;
	const float lift	= jkx::ObjectLift( gravity, true );
	const float travel	= jkx::ObjectTravelMP( lift, elapsed );
	if ( travel == 0.0f ) {
		return;
	}
	const idVec3 oldOrigin = body.GetOrigin( );
	trace_t		trace;
	body.ClipTranslation( trace, idVec3( 0, 0, travel ), NULL );
	if ( trace.fraction > 0.0f ) {
		body.SetOrigin( trace.endpos );
		UpdateVisuals( );
	}
	if ( lift ) {
		// Only the lift supplies a nonzero trDelta at rest. A linear
		// Academy push can replace it before the clear-flight damping.
		body.SetLinearVelocity( idVec3( 0, 0, lift ) );
		jkxPush::MoverTouchPushTriggers( *this, oldOrigin );
	}
	const bool clear = trace.fraction == 1.0f;
	if ( !jkx::ObjectStopsMP( gravity, trace.fraction, clear ? 0.0f : trace.c.normal.z ) ) {
		// G_RunItem already moved the gun before pas_fire. Only this
		// extra, unobstructed sweep starts a spin and damps the lift.
		if ( clear && jkx::ObjectDrift( gravity, true ) ) {
			body.SetAngularVelocity( jkx::ObjectAngularVelocity( gameLocal.random ) );
		}
		if ( lift && clear ) {
			body.SetLinearVelocity( body.GetLinearVelocity( ) * jkx::ObjectFriction( gravity ) );
		}
		body.Activate( );
		return;
	}

	// Stop on supporting ground so prediction cannot carry the sentry
	// through it. The rigid-body snapshot carries the base tilt separately
	// from the turret's tracking joints.
	const idAngles angles = jkx::PitchRollForSlope( trace.c.normal, body.GetAxis( ).ToAngles( ) );
	body.SetAxis( angles.ToMat3( ) );
	body.PutToRest( );
	UpdateVisuals( );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SENTRY_SUPPORT spawn=%d time=%d normal=%s angles=%s\n", gameLocal.GetSpawnId( this ),
						  gameLocal.time, trace.c.normal.ToString( 3 ), angles.ToString( 2 ) );
	}
}

// pas_think leaves the body non-solid while a client is trapped inside
// the inset hull. Test it directly because a non-solid body won't touch.
static bool SentryTrappedMP( jkxPortableSentry &sentry ) {
	const idBounds inside = sentry.GetPhysics( )->GetAbsBounds( ).Expand( -4.0f );
	for ( int i = 0; i < gameLocal.numClients; ++i ) {
		idPlayer *other = gameLocal.GetClientByNum( i );
		if ( other && !other->spectating && other->GetInstance( ) == sentry.GetInstance( ) &&
			 inside.IntersectsBounds( other->GetPhysics( )->GetAbsBounds( ) ) ) {
			return true;
		}
	}
	return false;
}

void jkxPortableSentry::ThinkMP( ) {
	idActor *player = owner.GetEntity( );
	if ( !player || player->team != ownerTeam || player->GetInstance( ) != GetInstance( ) ||
		 ( player->IsType( idPlayer::Type ) && static_cast<idPlayer *>( player )->spectating ) ) {
		RemoveMP( false, NULL );
		return;
	}
	const int now = gameLocal.time;
	if ( shuttingDown ) {
		if ( now >= expireTime ) {
			RemoveMP( true, this );
		}
		return;
	}
	if ( now < nextTrack || now < deployAt ) {
		return;
	}
	nextTrack = now + 100;
	const bool trapped = SentryTrappedMP( *this );
	body.SetContents( trapped ? 0 : CONTENTS_SOLID );
	if ( trapped ) {
		return;
	}
	if ( deployAt ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, animator.GetAnim( "deploy" ), now, 0 );
		deployAt = 0;
		return;
	}
	uprightOrigin		= body.GetOrigin( );
	const idVec3 muzzle = uprightOrigin + idVec3( 0, 0, 24 );
	idActor		*target = enemy.GetEntity( );
	if ( now > expireTime ) {
		target = NULL;
	} else if ( target ) {
		// Session team and vehicle checks belong to acquisition only.
		const bool alive = target->health > 0 && !target->IsHidden( ) && target->GetInstance( ) == GetInstance( );
		const jkx::sentryTrack_t track =
			jkx::SentryTrack( true, alive, alive && Visible( *target, muzzle, false ), now, lostTargetUntil );
		if ( track == jkx::sentryTrack_t::Lose ) {
			lostTargetUntil = now + 500 + int( gameLocal.random.RandomFloat( ) * 150 );
			pingUntil		= now + 5000;
			StartSound( "snd_shutdown", SND_CHANNEL_BODY, 0, true, NULL );
			target = NULL;
		} else if ( track == jkx::sentryTrack_t::Clear ) {
			target = NULL;
		}
	}
	if ( !target && now <= expireTime ) {
		if ( now < pingUntil && now > nextPing ) {
			StartSound( "snd_ping", SND_CHANNEL_BODY, 0, true, NULL );
			nextPing = now + 1000;
		}
		target = FindEnemy( muzzle );
		if ( target && attackDebounce + 100 < now ) {
			StartSound( "snd_startup", SND_CHANNEL_BODY, 0, true, NULL );
			attackDebounce = now + 900 + int( gameLocal.random.RandomFloat( ) * 200 );
		}
	}
	enemy = target;
	if ( target ) {
		idVec3 direction = target->GetPhysics( )->GetOrigin( ) - muzzle;
		direction.z += target->GetPhysics( )->GetBounds( )[ 0 ].z + 48.0f;
		if ( direction.Normalize( ) > 0.0f ) {
			if ( attackDebounce < now ) {
				--count;
				if ( count > 0 ) {
					Fire( muzzle + direction * 16.0f, direction );
					CheckSupportMP( );
					attackDebounce = now + 200;
				}
			}
		}
	}
	if ( jkx::SentryExpiredMP( now, expireTime, count ) ) {
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_SENTRY_SHUTDOWN time=%d ammo=%d spawn=%d\n", now, count,
							  gameLocal.GetSpawnId( this ) );
		}
		shuttingDown = true;
		expireTime	 = now + 2000;
		StartSound( "snd_shutdown", SND_CHANNEL_BODY, 0, true, NULL );
	}
}

// The sentry shoots from its server trace, independently of the visible
// hinge. Keep the two angle channels instead of exposing an enemy slot.
void jkxPortableSentry::TurretClientRunMP( ) {
	if ( gameLocal.isClient && ( !received || !gameLocal.isNewFrame || aimFrame == gameLocal.framenum ) ) {
		return;
	}
	aimFrame = gameLocal.framenum;
	if ( !gameLocal.isClient ) {
		idActor *target = enemy.GetEntity( );
		if ( shuttingDown ) {
			// fireflag 2 freezes the last pose through the shutdown sound.
			idealYaw   = yaw;
			idealPitch = pitch;
			return;
		}
		if ( target && target->GetInstance( ) == GetInstance( ) ) {
			idVec3 aim = target->GetPhysics( )->GetOrigin( ) - body.GetOrigin( );
			aim.z += target->GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
			const idAngles desired = aim.ToAngles( );
			idealYaw			   = desired.yaw;
			idealPitch			   = desired.pitch;
		} else {
			// dustTrailTime advances only during idle, even across a lock.
			yaw		   = jkx::TurretIdleYawMP( yaw );
			idealYaw   = yaw + jkx::TurretIdleTurnMP( gameLocal.time, idleTime );
			idealPitch = 0;
			idleTime   = gameLocal.time;
		}
	}
	// The MD5 barrel rests horizontally. Raven's single hinge rests at
	// pitch 90, so enter its angle space before comparing and stepping.
	const float tilt = idealPitch + 90;
	yaw				 = jkx::CreepToPositionMP( idealYaw, yaw );
	pitch			 = jkx::CreepToPositionMP( tilt < 0 ? tilt + 360 : tilt, pitch + 90 ) - 90;
	// Both arena clients advance the angles on a clock rewind but skip
	// the hinge write for that frame (TurretClientRun).
	const int previousTime = lastAimTime;
	lastAimTime			   = gameLocal.time;
	if ( gameLocal.time < previousTime ) {
		return;
	}
	ApplyAim( );
}

void jkxPortableSentry::ClientPredictionThink( ) {
	TurretClientRunMP( );
	idAnimatedEntity::ClientPredictionThink( );
}

void jkxPortableSentry::WriteToSnapshot( idBitMsgDelta &msg ) const {
	body.WriteToSnapshot( msg );
	msg.WriteLong( owner.GetSpawnId( ) );
	msg.WriteLong( deployAt );
	msg.WriteFloat( idealYaw );
	msg.WriteFloat( idealPitch );
}

void jkxPortableSentry::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	body.ReadFromSnapshot( msg );
	const int ownerId  = msg.ReadLong( );
	const int deadline = msg.ReadLong( );
	const float turn	 = msg.ReadFloat( );
	const float tilt	 = msg.ReadFloat( );
	if ( msg.IsReadOverflowed( ) ) {
		return;
	}
	idealYaw   = turn;
	idealPitch = tilt;
	owner.SetSpawnId( ownerId );
	body.SetContents( SentryTrappedMP( *this ) ? 0 : CONTENTS_SOLID );
	if ( !received && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SENTRY_SPAWN id=%d owner=%d spawn=%d\n", entityNumber, ownerId & ( MAX_GENTITIES - 1 ),
						  gameLocal.GetSpawnId( this ) );
	}
	if ( !deadline && ( !received || deployAt ) ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, animator.GetAnim( "deploy" ), gameLocal.time, 0 );
	}
	received = true;
	deployAt = deadline;
	UpdateVisuals( );
}

void jkxPortableSentry::Think( ) {
	if ( gameLocal.isMultiplayer ) {
		RunPhysics( );
		if ( !gameLocal.isClient && !removing ) {
			ThinkMP( );
		}
		if ( !removing ) {
			TurretClientRunMP( );
		}
		UpdateAnimation( );
		Present( );
		return;
	}
	if ( toppleAt >= 0 ) {
		const float fraction = idMath::ClampFloat( 0.0f, 1.0f, ( gameLocal.time - toppleAt ) / 250.0f );
		SetOrigin( uprightOrigin + idVec3( 0, 0, 12.0f * fraction ) );
		SetAngles( uprightAngles + idAngles( 100.0f * fraction, 0, 0 ) );
		if ( fraction >= 1.0f ) {
			BecomeInactive( TH_THINK );
		}
	} else if ( deployAt > 0 && gameLocal.time >= deployAt ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, animator.GetAnim( "deploy" ), gameLocal.time, 0 );
		deployAt = 0;
		nextTrack = gameLocal.time + 1200;
	} else if ( health > 0 && count && nextTrack && gameLocal.time >= nextTrack ) {
		Track( );
		nextTrack = gameLocal.time + 100;
	}
	idAnimatedEntity::Think( );
}

void jkxPortableSentry::Save( idSaveGame *savefile ) const {
	owner.Save( savefile );
	enemy.Save( savefile );
	savefile->WriteInt( nextTrack );
	savefile->WriteInt( attackDebounce );
	savefile->WriteInt( lostTargetUntil );
	savefile->WriteInt( pingUntil );
	savefile->WriteInt( nextPing );
	savefile->WriteFloat( yaw );
	savefile->WriteFloat( pitch );
	savefile->WriteInt( count );
	savefile->WriteInt( deployAt );
	savefile->WriteInt( toppleAt );
	savefile->WriteVec3( uprightOrigin );
	savefile->WriteAngles( uprightAngles );
}

void jkxPortableSentry::Restore( idRestoreGame *savefile ) {
	owner.Restore( savefile );
	enemy.Restore( savefile );
	savefile->ReadInt( nextTrack );
	savefile->ReadInt( attackDebounce );
	savefile->ReadInt( lostTargetUntil );
	savefile->ReadInt( pingUntil );
	savefile->ReadInt( nextPing );
	savefile->ReadFloat( yaw );
	savefile->ReadFloat( pitch );
	savefile->ReadInt( count );
	savefile->ReadInt( deployAt );
	savefile->ReadInt( toppleAt );
	savefile->ReadVec3( uprightOrigin );
	savefile->ReadAngles( uprightAngles );
}
