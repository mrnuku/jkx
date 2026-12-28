// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "ArenaTurret.h"
#include "ArenaTurretHead.h"
#include "NPCSpawn.h"
#include "../../ai/NPC.h"
#include "../../vehicle/Mount.h"
#include "../../weapon/WeaponFire.h"
#include "../../weapon/TurretBolt.h"
#include "../../mp/BrushDamage.h"
#include "../Dispenser.h"
#include "../../mp/SiegeBrush.h"
#include "../../mp/TurretLaunch.h"
#include "../../entity/ObjectDeath.h"
#include "../../weapon/WeaponIdentity.h"

CLASS_DECLARATION( idAnimatedEntity, jkxArenaTurret )
EVENT( EV_Activate, jkxArenaTurret::Event_Toggle )
END_CLASS

static constexpr int TURRET_MASK = MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP;

static int TurretValue( const idDict &args, const char *key, int fallback ) {
	const int value = args.GetInt( key );
	return value ? value : fallback;
}

void jkxArenaTurret::Spawn( ) {
	if ( !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ) {
		if ( !gameLocal.isClient ) {
			PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	flags								   = spawnArgs.GetInt( "spawnflags" );
	enabled								   = !( flags & 1 );
	const bool hoth						   = !idStr::Icmp( spawnArgs.GetString( "source_class" ), "misc_turret" );
	kind								   = hoth ? jkx::TURRET_HOTH : flags & 8 ? jkx::TURRET_TURBO : jkx::TURRET_G2;
	floorMounted						   = !hoth && ( flags & 2 );
	const jkx::turretSettingsMP_t defaults = jkx::TurretSettingsMP( kind );
	initialHealth						   = TurretValue( spawnArgs, "health", defaults.health );
	health								   = initialHealth;
	shotDamage							   = TurretValue( spawnArgs, "damage", defaults.damage );
	shotSpeed							   = TurretValue( spawnArgs, "shotspeed", defaults.shotSpeed );
	radius								   = TurretValue( spawnArgs, "radius", defaults.radius );
	spawnArgs.SetInt( "splashRadius", TurretValue( spawnArgs, "splashRadius", defaults.splashRadius ) );
	spawnArgs.SetInt( "splashDamage", TurretValue( spawnArgs, "splashDamage", defaults.splashDamage ) );
	spawnArgs.SetInt( "teamnodmg", TurretValue( spawnArgs, "teamnodmg", spawnArgs.GetInt( "source_team" ) ) );
	wait				= spawnArgs.GetInt( "wait" );
	const idVec3 angles = spawnArgs.GetVector( "source_angles" );
	baseAngles.Set( angles.x, angles.y, angles.z );
	idBounds bounds;
	int		 contents = CONTENTS_BODY;
	GetPhysics( )->SetAxis( mat3_identity );
	if ( hoth ) {
		bounds = idBounds( idVec3( -32, -32, 0 ), idVec3( 32, 32, 128 ) );
		if ( !gameLocal.isClient ) {
			phase = int( gameLocal.random.RandomFloat( ) * 9000 );
		}
		turnSpeed = TurretValue( spawnArgs, "speed", 20 );
	} else {
		const int customScale = spawnArgs.GetInt( "customscale" );
		scale				  = customScale ? idMath::ClampInt( 1, 1023, customScale ) / 100.0f : 1.0f;
		spread				  = spawnArgs.GetFloat( "random" );
		if ( !spread ) {
			spread = 2.0f;
		}
		if ( floorMounted ) {
			baseAngles.roll += 180;
			GetPhysics( )->SetOrigin( GetPhysics( )->GetOrigin( ) - idVec3( 0, 0, 22 ) );
		}
		if ( kind == jkx::TURRET_TURBO ) {
			bounds = idBounds( idVec3( -64, -64, -30 ), idVec3( 64, 64, 30 ) );
		} else {
			bounds = idBounds( idVec3( -10, -10, floorMounted ? 0 : -30 ), idVec3( 10, 10, floorMounted ? 30 : 0 ) );
		}
		bounds[ 0 ] *= scale;
		bounds[ 1 ] *= scale;
		contents |= CONTENTS_PLAYERCLIP | CONTENTS_MONSTERCLIP | CONTENTS_PROJECTILECLIP;
		const idDict *binding = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_turret" ), false );
		if ( !binding ) {
			gameLocal.Warning( "Missing turret binding for %s", GetName( ) );
			return;
		}
		pitchJoint = GetAnimator( )->GetJointHandle( binding->GetString( "turret_pitch_joint" ) );
		for ( int i = 0; i < ( kind == jkx::TURRET_TURBO ? 2 : 1 ); ++i ) {
			muzzleJoint[ i ] = GetAnimator( )->GetJointHandle(
				binding->GetString( i ? "turret_muzzle2_joint" : "turret_muzzle_joint" ) );
			muzzleOffset[ i ]	 = binding->GetVector( i ? "turret_muzzle2_offset" : "turret_muzzle_offset" );
			muzzleDirection[ i ] = binding->GetVector( i ? "turret_muzzle2_direction" : "turret_muzzle_direction" );
		}
	}
	// Hoth draws its sweep phase before the random shot interval.
	if ( !gameLocal.isClient && !wait ) {
		wait = jkx::TurretIntervalMP( kind, kind == jkx::TURRET_TURBO ? 0.0f : gameLocal.random.RandomFloat( ) );
	}
	GetPhysics( )->SetClipBox( bounds, 1 );
	GetPhysics( )->SetContents( contents );
	fl.takedamage = true;
	aim			  = baseAngles;
	Animate( 0, gameLocal.time );
	ApplyPose( );
	nextThink = gameLocal.time + jkx::TURRET_START_DELAY;
	BecomeActive( TH_THINK );
}

jkxArenaTurretHead *jkxArenaTurret::Head( ) const {
	if ( kind != jkx::TURRET_HOTH ) {
		return NULL;
	}
	idEntity *part = gameLocal.FindEntity( va( "%s_head", GetName( ) ) );
	return part && part->GetInstance( ) == GetInstance( ) && part->IsType( jkxArenaTurretHead::Type )
			   ? static_cast<jkxArenaTurretHead *>( part )
			   : NULL;
}

bool jkxArenaTurret::TryHeal( idPlayer &actor ) {
	// Both turret spawners set maxHealth only when showhealth is enabled.
	// The separate respawn health alone does not qualify a gun for repair.
	return !gameLocal.isClient && spawnArgs.GetInt( "showhealth" ) &&
		   jkx::TryHealJK3MP( actor, *this, initialHealth, Head( ) );
}

bool jkxArenaTurret::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin			= vec3_origin;
	idAngles angles = baseAngles;
	if ( kind != jkx::TURRET_HOTH ) {
		angles.yaw = aim.yaw;
	}
	axis = angles.ToMat3( ) * scale;
	return true;
}

void jkxArenaTurret::ApplyPose( ) {
	if ( jkxArenaTurretHead *part = Head( ) ) {
		part->SetPose( aim, health );
	}
	if ( health > 0 && pitchJoint != INVALID_JOINT ) {
		// Native joint overrides use model space. Ghoul2's Bone_body pitch
		// and turbo's local roll both elevate the muzzle about model Y.
		// G2Tur_SetBoneAngles supplies 100 ms, but Ghoul2's POSTMULT path
		// applies the matrix directly. Fire samples this pose in the same tick.
		const float pitch = jkx::TurretPitch( floorMounted, aim.pitch );
		GetAnimator( )->SetJointAxis( pitchJoint, JOINTMOD_WORLD, idAngles( pitch, 0, 0 ).ToMat3( ) );
	}
	if ( kind == jkx::TURRET_G2 ) {
		SetShaderParm( SHADERPARM_MODE, enabled && health > 0 ? 0.0f : 1.0f );
	}
	UpdateVisuals( );
}

void jkxArenaTurret::Animate( int anim, int startTime ) {
	if ( kind != jkx::TURRET_TURBO || ( animState == anim && animTime == startTime ) ) {
		return;
	}
	animState	   = anim;
	animTime	   = startTime;
	const int clip = GetAnimator( )->GetAnim( anim == 1 ? "fire1" : anim == 2 ? "fire2" : "idle" );
	if ( clip ) {
		GetAnimator( )->PlayAnim( ANIMCHANNEL_ALL, clip, startTime, 100 );
	}
}

void jkxArenaTurret::SetMoving( bool moving ) {
	if ( tracking != moving ) {
		tracking = moving;
		if ( moving ) {
			StartSound( "snd_move", SND_CHANNEL_BODY, 0, false, NULL );
		} else {
			StopSound( SND_CHANNEL_BODY, false );
		}
	}
}

void jkxArenaTurret::SetBroken( bool broken ) {
	fl.takedamage = !broken;
	if ( kind == jkx::TURRET_G2 && !broken && !spawnArgs.GetBool( "turretRespawned" ) ) {
		// turretG2_respawn always sets shouldtarget, even without showhealth.
		// A short wreck phase can fall between two snapshots. Publish the
		// first transition only. Health still suppresses tint on every wreck.
		spawnArgs.SetBool( "turretRespawned", true );
		if ( gameLocal.isServer && !DisplayMaximum( ) ) {
			ServerSendInstanceEvent( EVENT_TURRET_RESPAWN, NULL, false, -1 );
		}
	}
	if ( kind == jkx::TURRET_TURBO ) {
		if ( broken && gameLocal.isClient ) {
			GetPhysics( )->SetContents( 0 );
			Hide( );
		}
	} else {
		SetModel( spawnArgs.GetString( broken ? "model2" : "model" ) );
	}
	ApplyPose( );
}

void jkxArenaTurret::ReplayRespawnJK3MP( int clientNum ) const {
	static_assert( EVENT_TURRET_RESPAWN < 256 );
	if ( kind != jkx::TURRET_G2 || DisplayMaximum( ) || !spawnArgs.GetBool( "turretRespawned" ) ) {
		return;
	}
	// ServerApplySnapshot verified this client's instance, PVS and generation.
	byte	 buffer[ 16 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
	msg.WriteLong( gameLocal.GetSpawnId( this ) );
	msg.WriteByte( EVENT_TURRET_RESPAWN );
	msg.WriteLong( gameLocal.time );
	msg.WriteBits( 0, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
	networkSystem->ServerSendReliableMessage( clientNum, msg );
}

bool jkxArenaTurret::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_TURRET_RESPAWN ) {
		if ( gameLocal.isClient && kind == jkx::TURRET_G2 && !msg.GetRemainingReadBits( ) ) {
			spawnArgs.SetBool( "turretRespawned", true );
		}
		return true;
	}
	return idAnimatedEntity::ClientReceiveEvent( event, time, msg );
}

void jkxArenaTurret::Event_Toggle( idEntity *activator ) {
	if ( !gameLocal.isClient && health > 0 ) {
		// In g_turret.c the Hoth use callback only toggles the flag.
		// It cannot restart a base that already set nextthink to -1.
		enabled = !enabled;
		ApplyPose( );
	}
}

void jkxArenaTurret::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteLong( health );
	msg.WriteBits( enabled, 1 );
	msg.WriteBits( tracking, 1 );
	msg.WriteFloat( aim.pitch );
	msg.WriteFloat( aim.yaw );
	if ( kind == jkx::TURRET_TURBO ) {
		msg.WriteBits( animState, 2 );
		msg.WriteLong( animTime );
	}
}

void jkxArenaTurret::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	const bool broken = health <= 0;
	health			  = msg.ReadLong( );
	enabled			  = msg.ReadBits( 1 ) != 0;
	SetMoving( msg.ReadBits( 1 ) != 0 );
	aim.pitch = msg.ReadFloat( );
	aim.yaw	  = msg.ReadFloat( );
	if ( kind == jkx::TURRET_TURBO ) {
		const int anim	= msg.ReadBits( 2 );
		const int start = msg.ReadLong( );
		Animate( anim, start );
	}
	if ( broken != ( health <= 0 ) ) {
		SetBroken( !broken );
	} else if ( msg.HasChanged( ) ) {
		ApplyPose( );
	}
}

void jkxArenaTurret::ClientPredictionThink( ) {
	UpdateAnimation( );
	Present( );
}

static bool TurretSpectator( const idEntity &other ) {
	if ( !other.IsType( idPlayer::Type ) ) {
		return false;
	}
	const idPlayer &player = static_cast<const idPlayer &>( other );
	// OpenJK also drops temporary spectators while waiting for the Siege wave.
	return player.spectating || gameLocal.mpGame.SiegeWaitingJK3MP( player );
}

static bool TurretClientMP( const idEntity &other ) {
	return other.IsType( idPlayer::Type ) || other.IsType( jkxNPC::Type ) || other.IsType( jkxMount::Type );
}

static bool HothWalkerMP( const idEntity &other ) {
	return other.IsType( jkxMount::Type ) && !idStr::Icmp( other.spawnArgs.GetString( "veh_name" ), "atst_vehicle" );
}

static int TurretSessionTeamMP( const idEntity &other ) {
	if ( other.IsType( idPlayer::Type ) ) {
		return gameLocal.IsTeamGame( ) ? ( static_cast<const idPlayer &>( other ).team == TEAM_MARINE ? 1 : 2 ) : 0;
	}
	// NPC_spawn assigns sessionTeam from the authored NPC, independent of
	// faction and of any player who later takes the controls of a vehicle.
	return jkx::ActorSessionTeamJK3MP( other.spawnArgs );
}

static idVec3 TurretTargetOrigin( const idEntity &other ) {
	idVec3 origin = other.GetPhysics( )->GetOrigin( );
	if ( other.IsType( jkxNPC::Type ) ) {
		origin.z += other.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	} else if ( other.IsType( idPlayer::Type ) || other.IsType( jkxMount::Type ) ) {
		origin.z += 24.0f;
	}
	return origin;
}

static idVec3 TurretTarget( idEntity &other, bool hoth ) {
	idVec3 point = other.GetPhysics( )->GetOrigin( );
	if ( hoth ) {
		const float height = other.GetPhysics( )->GetBounds( )[ 1 ].z;
		point.z += jkx::TurretAimHeightMP( height, TurretTargetOrigin( other ).z - point.z );
	} else if ( other.IsType( idPlayer::Type ) ) {
		point = static_cast<idPlayer &>( other ).GetEyePosition( );
	} else if ( TurretClientMP( other ) ) {
		point = TurretTargetOrigin( other );
		point.z += jkx::TurretClientEyeMP( other.spawnArgs.GetBool( "crouch_hull_applied" ) );
	}
	return point;
}

bool jkxArenaTurret::CanSee( idEntity &other, bool acquiring ) const {
	const bool		headTrace = acquiring && kind == jkx::TURRET_HOTH;
	const idEntity *part	  = headTrace ? Head( ) : NULL;
	const idVec3	origin	  = part ? part->GetPhysics( )->GetOrigin( ) : GetPhysics( )->GetOrigin( );
	const idVec3	target	  = TurretTargetOrigin( other );
	if ( !acquiring && ( target - origin ).LengthSqr( ) >= radius * radius ) {
		return false;
	}
	idVec3 from	 = origin;
	idVec3 point = TurretTarget( other, headTrace );
	if ( !headTrace ) {
		from.z += ( flags & 2 ? 1 : -1 ) * ( acquiring ? 20 : 10 );
		if ( acquiring ) {
			point.z += jkx::TurretEyeOffset( floorMounted, true );
		}
	}
	const pvsHandle_t pvs		= gameLocal.pvs.SetupCurrentPVS( acquiring ? from : origin );
	const bool		  connected = gameLocal.pvs.InCurrentPVS( pvs, target );
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( !connected ) {
		return false;
	}
	trace_t trace;
	gameLocal.TracePoint( this, trace, from, point, TURRET_MASK, part ? part : this );
	return trace.fraction > 0 && ( trace.c.entityNum == other.entityNumber || ( acquiring && trace.fraction == 1 ) );
}

bool jkxArenaTurret::FindEnemies( ) {
	const int  now	= gameLocal.time;
	const bool hoth = kind == jkx::TURRET_HOTH;
	if ( !hoth && pingUntil > now && painDebounceTime < now ) {
		if ( kind == jkx::TURRET_G2 ) {
			StartSound( "snd_ping", SND_CHANNEL_ANY, 0, true, NULL );
		}
		painDebounceTime = now + jkx::TURRET_PING_INTERVAL;
	}
	const idEntity *part = Head( );
	if ( hoth && !part ) {
		return false;
	}
	const int	 alliedTeam = spawnArgs.GetInt( "alliedteam" );
	const idVec3 origin		= part ? part->GetPhysics( )->GetOrigin( ) : GetPhysics( )->GetOrigin( );
	const idVec3 center		= origin + idVec3( 0, 0, hoth ? 0 : floorMounted ? 20 : -20 );
	idEntity	*nearby[ MAX_GENTITIES ];
	const int	 count =
		gameLocal.EntitiesTouchingBounds( this, idBounds( center ).Expand( radius ), MASK_ALL, nearby, MAX_GENTITIES );
	float	  best		  = radius * radius;
	idEntity *candidate	  = NULL;
	bool	  foundClient = false;
	for ( int i = 0; i < count; ++i ) {
		idEntity &other = *nearby[ i ];
		if ( !other.fl.takedamage || other.health <= 0 || other.fl.notarget || other.IsHidden( ) ||
			 TurretSpectator( other ) ) {
			continue;
		}
		// G_RadiusList checks the nearest point of the hull first. Using
		// the bounding cube alone lets the first client win from a corner.
		if ( other.GetPhysics( )->GetAbsBounds( ).ShortestDistance( center ) >= radius ) {
			continue;
		}
		const bool client = TurretClientMP( other );
		if ( client ) {
			if ( alliedTeam && TurretSessionTeamMP( other ) == alliedTeam ) {
				continue;
			}
		} else {
			if ( hoth || !other.IsType( jkxSiegeBrush::Type ) ||
				 ( alliedTeam && other.spawnArgs.GetInt( "teamnodmg" ) == alliedTeam ) ) {
				continue;
			}
			const char *restriction = other.spawnArgs.GetString( "npc_targetname" );
			const char *name		= spawnArgs.GetString( "source_targetname" );
			if ( restriction[ 0 ] && name[ 0 ] && idStr::Icmp( restriction, name ) ) {
				continue;
			}
		}
		const float distance = ( TurretTargetOrigin( other ) - origin ).LengthSqr( );
		const bool	prefer	 = hoth ? jkx::HothCandidateMP( distance, best, HothWalkerMP( other ), candidate != NULL,
															candidate && HothWalkerMP( *candidate ) )
									: jkx::TurretCandidateMP( distance, best, client, foundClient );
		if ( prefer && CanSee( other, true ) ) {
			candidate = &other;
			best	  = distance;
			foundClient |= client;
		}
	}
	if ( !candidate ) {
		return false;
	}
	if ( attackDebounceTime < now ) {
		if ( kind == jkx::TURRET_G2 ) {
			StartSound( "snd_startup", SND_CHANNEL_ANY, 0, true, NULL );
		}
		attackDebounceTime = now + jkx::TURRET_FIRE_DELAY;
	}
	enemy				= candidate;
	const char *targets = spawnArgs.GetString( "source_target2" );
	if ( *targets ) {
		ActivateNamedTargets( targets, GetName( ), this );
	}
	return true;
}

bool jkxArenaTurret::Muzzle( idVec3 &position, idVec3 &direction ) {
	if ( kind == jkx::TURRET_HOTH ) {
		const idEntity *part = Head( );
		if ( !part ) {
			return false;
		}
		position  = part->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 8 );
		direction = aim.ToForward( );
		return true;
	}
	const int barrel = alternate ? 1 : 0;
	idMat3	  axis;
	if ( muzzleJoint[ barrel ] == INVALID_JOINT ||
		 !GetJointWorldTransform( muzzleJoint[ barrel ], gameLocal.time, position, axis ) ) {
		return false;
	}
	position += muzzleOffset[ barrel ] * axis;
	direction = muzzleDirection[ barrel ] * axis;
	return direction.Normalize( ) > 0;
}

void jkxArenaTurret::Aim( ) {
	const bool hoth	   = kind == jkx::TURRET_HOTH;
	const bool turbo   = kind == jkx::TURRET_TURBO;
	idEntity  *target  = enemy.GetEntity( );
	idAngles   desired = aim;
	if ( target ) {
		idVec3 position;
		idVec3 direction;
		if ( !Muzzle( position, direction ) ) {
			return;
		}
		idVec3 point = TurretTarget( *target, hoth );
		if ( hoth ) {
			position.z -= 8;
		} else {
			point.z += jkx::TurretEyeOffset( floorMounted, false );
			if ( ( flags & 16 ) && shotSpeed > 0 ) {
				const float flight = ( point - GetPhysics( )->GetOrigin( ) ).Length( ) / shotSpeed;
				point += target->GetPhysics( )->GetLinearVelocity( ) * flight;
			}
		}
		desired = ( point - position ).ToAngles( );
		desired.Normalize180( );
		if ( hoth ) {
			desired.pitch = idMath::ClampFloat( -40, 40, desired.pitch );
		}
	} else if ( hoth ) {
		desired.pitch = 0;
		desired.yaw	  = baseAngles.yaw + idMath::Sin( gameLocal.time * 0.0001f + phase ) * 60;
	}
	const float step	 = target ? turnSpeed : 1;
	const float maxYaw	 = hoth ? step : turbo ? 30 : 14;
	const float maxPitch = hoth ? step : turbo ? 15 : 3;
	const float yaw		 = idMath::ClampFloat( -maxYaw, maxYaw, idMath::AngleDelta( desired.yaw, aim.yaw ) );
	const float pitch	 = idMath::ClampFloat( -maxPitch, maxPitch, idMath::AngleDelta( desired.pitch, aim.pitch ) );
	if ( hoth ) {
		yawRate	  = yaw * 10;
		pitchRate = pitch * 10;
	} else {
		// G2 yaw uses a linear trajectory. Pitch is a direct bone update.
		if ( yaw ) {
			yawRate = yaw * 5;
		}
		aim.pitch += pitch;
		ApplyPose( );
	}
	SetMoving( yaw || pitch );
}

void jkxArenaTurret::Fire( ) {
	if ( !jkx::TurretFireReady( gameLocal.time, setTime, attackDebounceTime ) ) {
		return;
	}
	setTime = gameLocal.time + wait;
	idVec3 muzzle;
	idVec3 dir;
	if ( !Muzzle( muzzle, dir ) ) {
		return;
	}
	const bool turbo = kind == jkx::TURRET_TURBO;
	if ( turbo ) {
		alternate = !alternate;
	}
	const idVec3 start = muzzle + dir * 15;
	idEntity	*owner = kind == jkx::TURRET_HOTH ? static_cast<idEntity *>( Head( ) ) : this;
	if ( gameLocal.Contents( this, start, NULL, mat3_identity, TURRET_MASK, owner ) ) {
		return;
	}
	if ( spread ) {
		idAngles angles = dir.ToAngles( );
		angles.pitch += gameLocal.random.CRandomFloat( ) * spread;
		angles.yaw += gameLocal.random.CRandomFloat( ) * spread;
		dir = angles.ToForward( );
	}
	idDict args;
	if ( !turbo ) {
		args.Set( "mins", "-1.5 -1.5 -1.5" );
		args.Set( "maxs", "1.5 1.5 1.5" );
	}
	args.SetFloat( "speed", shotSpeed );
	args.SetInt( "teamnodmg", spawnArgs.GetInt( "teamnodmg" ) );
	const int splash = kind == jkx::TURRET_HOTH ? shotDamage : spawnArgs.GetInt( "splashDamage" );
	args.SetInt( "splashDamage", splash );
	args.SetInt( "splashRadius", jkx::TurretSplashRadiusMP( kind, splash, spawnArgs.GetInt( "splashRadius" ) ) );
	idEntity *bolt = gameLocal.SpawnEntityDef( spawnArgs.GetString( "def_projectile" ), &args );
	if ( !bolt || !bolt->IsType( jkxTurretBolt::Type ) ) {
		if ( bolt ) {
			bolt->PostEventMS( &EV_Remove, 0 );
		}
		gameLocal.Warning( "Missing arena turret shot for %s", GetName( ) );
		return;
	}
	idProjectile *shot = static_cast<idProjectile *>( bolt );
	jkx::LaunchTurretMP( *shot, *owner, NULL, start, dir, turbo, shotDamage );
	gameLocal.PlayEffect( spawnArgs, "fx_turret_flash", muzzle, dir.ToMat3( ), false, vec3_origin, true );
	if ( kind == jkx::TURRET_G2 ) {
		StartSound( "snd_fire", SND_CHANNEL_ANY, 0, true, NULL );
	} else if ( turbo ) {
		Animate( alternate ? 2 : 1, gameLocal.time );
	}
}

void jkxArenaTurret::TurnOff( ) {
	if ( !enemy.GetEntity( ) ) {
		return;
	}
	if ( kind == jkx::TURRET_G2 ) {
		StartSound( "snd_shutdown", SND_CHANNEL_ANY, 0, true, NULL );
	}
	Animate( 0, gameLocal.time );
	pingUntil = gameLocal.time + jkx::TURRET_PING_DURATION;
	enemy	  = NULL;
}

void jkxArenaTurret::BaseThink( ) {
	const int now = gameLocal.time;
	nextThink	  = now + 100;
	if ( health <= 0 ) {
		if ( respawnTime && respawnTime < now ) {
			respawnTime = 0;
			health		= initialHealth;
			SetBroken( false );
		}
		return;
	}
	const bool hoth = kind == jkx::TURRET_HOTH;
	fl.notarget		= !enabled;
	if ( !enabled ) {
		TurnOff( );
		if ( hoth ) {
			SetMoving( false );
			yawRate	  = 0;
			pitchRate = 0;
			BecomeInactive( TH_THINK );
		} else {
			Aim( );
		}
		return;
	}
	if ( !hoth && enemy.GetEntity( ) && enemy.GetEntity( )->health < 0 ) {
		enemy = NULL;
	}
	const bool			  search = hoth ? !enemy.GetEntity( ) : lastMoveTime < now;
	idEntityPtr<idEntity> source( this );
	bool				  visible = search && FindEnemies( );
	if ( !source.GetEntity( ) || health <= 0 ) {
		return;
	}
	idEntity *target = enemy.GetEntity( );
	if ( visible && !hoth && target ) {
		lastMoveTime = jkx::TurretRescanMP( now, TurretClientMP( *target ) );
	}
	if ( target && TurretSpectator( *target ) ) {
		enemy	= NULL;
		visible = false;
	} else if ( target && !visible ) {
		visible = ( !hoth || target->health > 0 ) && CanSee( *target, false );
		// Hoth checks the previous head pose before changing aim and can
		// still shoot during the grace period after losing sight.
		if ( hoth ) {
			Fire( );
		}
	}
	if ( visible ) {
		lostTargetUntil = jkx::TurretLossDeadline( now, gameLocal.random.RandomFloat( ) );
	} else if ( lostTargetUntil < now ) {
		TurnOff( );
	}
	Aim( );
	if ( !hoth && visible && enemy.GetEntity( ) ) {
		Fire( );
	}
}

void jkxArenaTurret::Think( ) {
	if ( !gameLocal.isClient ) {
		if ( health > 0 && ( yawRate || pitchRate ) ) {
			const float dt = MS2SEC( gameLocal.time - gameLocal.previousTime );
			aim.yaw		   = idMath::AngleNormalize180( aim.yaw + yawRate * dt );
			aim.pitch += pitchRate * dt;
			ApplyPose( );
		}
		if ( gameLocal.time >= nextThink ) {
			idEntityPtr<idEntity> source( this );
			BaseThink( );
			if ( !source.GetEntity( ) ) {
				return;
			}
		}
	}
	UpdateAnimation( );
	Present( );
}

void jkxArenaTurret::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
							 float damageScale, int location ) {
	if ( gameLocal.isClient || !fl.takedamage || jkx::ProtectedBrush( *this, attacker ) ) {
		return;
	}
	const int previous = health;
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	if ( health <= 0 || previous == health ) {
		return;
	}
	if ( kind == jkx::TURRET_HOTH ) {
		// TurretBasePain mirrors health to the head. TurretPain writes its
		// retaliation and DEMP timers on that head, but base_think only
		// reads the base's own target and fire deadlines.
		ApplyPose( );
		return;
	}
	const char *target = spawnArgs.GetString( "paintarget" );
	if ( *target && painTargetTime < gameLocal.time ) {
		painTargetTime = gameLocal.time + spawnArgs.GetInt( "painwait" );
		idEntityPtr<idEntity> source( this );
		ActivateNamedTargets( target, GetName( ), this );
		if ( !source.GetEntity( ) || health <= 0 ) {
			return;
		}
	}
	if ( attacker &&
		 ( ( attacker->IsType( idPlayer::Type ) &&
			 jkx::CampaignWeapon( static_cast<idPlayer *>( attacker )->GetCurrentWeapon( ), true ) ==
				 jkx::weapon_t::WP_DEMP2 ) ||
		   ( attacker->IsType( jkxNPC::Type ) && jkxWeaponFire::Equipped( *attacker ) == jkx::weapon_t::WP_DEMP2 ) ) ) {
		attackDebounceTime = jkx::TurretDisruptedUntil( gameLocal.time, gameLocal.random.RandomFloat( ), 2000 );
		painDebounceTime   = attackDebounceTime;
	}
	if ( !enemy.GetEntity( ) && attacker && attacker != this && attacker != gameLocal.world ) {
		enemy = attacker;
	}
}

void jkxArenaTurret::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( gameLocal.isClient || !fl.takedamage ) {
		return;
	}
	health	  = 0;
	enemy	  = NULL;
	yawRate	  = 0;
	pitchRate = 0;
	SetMoving( false );
	SetBroken( true );
	const idEntity *part   = Head( );
	const idVec3	origin = part ? part->GetPhysics( )->GetOrigin( ) : GetPhysics( )->GetOrigin( );
	const idVec3	normal( 0, 0, floorMounted || part ? 1 : -1 );
	gameLocal.PlayEffect( spawnArgs, "fx_turret_explode", origin + normal * ( part ? 8 : 12 ), normal.ToMat3( ), false,
						  vec3_origin, true );
	gameLocal.ExplosionDamage( *this, attacker, attacker, spawnArgs.GetString( "def_turret_splash" ), origin );
	if ( kind == jkx::TURRET_TURBO ) {
		jkx::ObjectDie( *this, attacker );
		return;
	}
	respawnTime = jkx::TurretRespawnMP( kind, flags, gameLocal.time, spawnArgs.GetInt( "count" ) );
	if ( !respawnTime ) {
		BecomeInactive( TH_THINK );
	}
	// The separate Hoth head doesn't inherit the base's destruction target.
	const char *targets = spawnArgs.GetString( "source_target" );
	if ( kind != jkx::TURRET_HOTH && *targets ) {
		ActivateNamedTargets( targets, GetName( ), attacker );
	}
}
