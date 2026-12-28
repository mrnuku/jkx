// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Weapon.h"
#include "../../../Projectile.h"
#include "../../mp/Player.h"
#include "../../mp/vehicle/EmplacedPolicy.h"
#include "../ExPhysics.h"
#include "EWeb.h"
#include "EWebPolicy.h"

CLASS_DECLARATION( idAnimatedEntity, jkxEWeb )
END_CLASS

static idBounds EWebBounds( ) {
	return idBounds( idVec3( -32, -32, -24 ), idVec3( 32, 32, 24 ) );
}

static const idDict *EWebBinding( ) {
	const char *def = gameLocal.world ? gameLocal.world->spawnArgs.GetString( "def_eweb" ) : "";
	return def[ 0 ] ? gameLocal.FindEntityDefDict( def, false ) : NULL;
}

jkxMultiplayerPlayer *jkxEWeb::ResolveOwner( ) const {
	idEntityPtr<idEntity> ref;
	if ( !ownerSpawnId || !ref.SetSpawnId( ownerSpawnId ) ) {
		return NULL;
	}
	idEntity *entity = ref.GetEntity( );
	if ( !entity || !entity->IsType( jkxMultiplayerPlayer::Type ) || entity->GetInstance( ) != GetInstance( ) ) {
		return NULL;
	}
	jkxMultiplayerPlayer *player = static_cast<jkxMultiplayerPlayer *>( entity );
	return player->predicted.life == ownerLife ? player : NULL;
}

jkxEWeb *jkxEWeb::Current( const jkxMultiplayerPlayer &player ) {
	const int			  id = player.spawnArgs.GetInt( "using_eweb" );
	idEntityPtr<idEntity> ref;
	if ( !id || !ref.SetSpawnId( id ) ) {
		return NULL;
	}
	idEntity *entity = ref.GetEntity( );
	if ( !entity || !entity->IsType( jkxEWeb::Type ) ) {
		return NULL;
	}
	jkxEWeb *gun = static_cast<jkxEWeb *>( entity );
	return !gun->removed && gun->ResolveOwner( ) == &player ? gun : NULL;
}

bool jkxEWeb::Active( const jkxMultiplayerPlayer &player ) {
	return Current( player ) != NULL;
}

const char *jkxEWeb::Legs( const jkxMultiplayerPlayer &player ) {
	const jkxEWeb *gun = Current( player );
	if ( !gun || !gun->strafe ) {
		return NULL;
	}
	return gun->strafe < 0 ? "BOTH_STRAFE_LEFT1" : "BOTH_STRAFE_RIGHT1";
}

void jkxEWeb::Reset( jkxMultiplayerPlayer &player ) {
	jkxEWeb *gun = Current( player );
	if ( gun && gameLocal.isServer ) {
		if ( player.health <= 0 ) {
			gun->Killed( gun, gun, 999, vec3_origin, INVALID_JOINT );
		} else {
			gun->Disattach( );
		}
	}
	player.spawnArgs.Delete( "using_eweb" );
	player.spawnArgs.Delete( "eweb_health" );
	player.spawnArgs.Delete( "eweb_time" );
}

bool jkxEWeb::Use( jkxMultiplayerPlayer &player ) {
	if ( !gameLocal.isServer || player.GetGameTitle( ) != jkx::GAME_JK3 || player.health <= 0 || player.spectating ) {
		return false;
	}
	const bool busy = player.SaberBusy( ) || ( player.weapon && player.weapon->GetNextAttackTime( ) > gameLocal.time );
	if ( !jkx::EWebUseReady( gameLocal.time, player.spawnArgs.GetInt( "eweb_time" ), busy,
							 player.predicted.hand != jkx::handExtend_t::None,
							 player.UsingEmplaced( ) || player.IsInVehicle( ) ) ) {
		return false;
	}
	// A rejected placement still uses up the one-second use interval.
	player.spawnArgs.SetInt( "eweb_time", gameLocal.time + 1000 );
	jkxEWeb *current = Current( player );
	if ( current ) {
		current->Disattach( );
		return true;
	}
	return Create( player );
}

bool jkxEWeb::Create( jkxMultiplayerPlayer &player ) {
	const idDict *binding = EWebBinding( );
	if ( !binding ) {
		gameLocal.Warning( "E-Web requires a converted def_eweb binding" );
		return false;
	}
	const idPhysics *body  = player.GetPhysics( );
	idVec3			 start = body->GetOrigin( );
	start.z += body->GetBounds( )[ 0 ].z + 24 + 12;
	const idVec3   position = start + idAngles( 0, player.viewAngles.yaw, 0 ).ToForward( ) * 48;
	const idBounds bounds	= EWebBounds( );
	trace_t		   trace;
	gameLocal.TraceBounds( &player, trace, start, position, bounds, MASK_PLAYERSOLID, &player );
	const idTraceModel hull( bounds );
	const idClipModel  clip( hull );
	bool			   valid =
		trace.fraction == 1 && !gameLocal.Contents( &player, start, &clip, mat3_identity, MASK_PLAYERSOLID, &player );
	if ( valid ) {
		gameLocal.TraceBounds( &player, trace, position, position - idVec3( 0, 0, 18 ), bounds, MASK_PLAYERSOLID,
							   &player );
		valid = trace.fraction > 0 && trace.fraction < 1 && trace.c.entityNum == ENTITYNUM_WORLD;
	}
	if ( !valid ) {
		const char *sound = binding->GetString( "snd_failed" );
		if ( *sound ) {
			player.StartSoundShader( declManager->FindSound( sound, false ), SND_CHANNEL_ANY, 0, true, NULL );
		}
		return false;
	}
	idDict args;
	args.SetVector( "origin", trace.endpos );
	args.Set( "title", jkx::GameTitleName( player.GetGameTitle( ) ) );
	idEntity *entity = gameLocal.SpawnEntityDef( "arena_eweb", &args );
	if ( !entity || !entity->IsType( jkxEWeb::Type ) ) {
		return false;
	}
	jkxEWeb &gun = *static_cast<jkxEWeb *>( entity );
	if ( gun.removed ) {
		return false;
	}
	gun.SetInstance( player.GetInstance( ) );
	gun.ownerSpawnId = gameLocal.GetSpawnId( &player );
	gun.ownerLife	 = player.predicted.life;
	gun.health		 = jkx::EWebHealth( player.spawnArgs.GetInt( "eweb_health" ) );
	gun.baseYaw		 = player.viewAngles.yaw;
	gun.readyTime	 = gameLocal.time + 500;
	gun.SetBoneAnim( 2, gameLocal.time );
	gun.Attach( player );
	gun.UpdateVisuals( );
	return true;
}

void jkxEWeb::Spawn( ) {
	const idDict *binding = EWebBinding( );
	if ( !binding || !gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 ) {
		Disattach( );
		return;
	}
	SetModel( binding->GetString( "model" ) );
	seat	   = GetAnimator( )->GetJointHandle( binding->GetString( "seat_bone" ) );
	cannon	   = GetAnimator( )->GetJointHandle( "cannon_Xrot" );
	muzzle	   = GetAnimator( )->GetJointHandle( binding->GetString( "muzzle1_bone" ) );
	offset	   = binding->GetVector( "muzzle1_offset" );
	muzzleAxis = binding->GetMatrix( "muzzle1_axis" );
	if ( seat == INVALID_JOINT || cannon == INVALID_JOINT || muzzle == INVALID_JOINT ) {
		gameLocal.Warning( "Invalid E-Web binding for '%s'", GetName( ) );
		Disattach( );
		return;
	}
	const char *keys[] = { "def_projectile", "snd_fire", "fx_emplaced_flash", "fx_emplaced_explode" };
	for ( const char *key : keys ) {
		spawnArgs.Set( key, binding->GetString( key ) );
	}
	GetPhysics( )->SetAxis( mat3_identity );
	GetPhysics( )->SetClipBox( EWebBounds( ), 1 );
	GetPhysics( )->SetContents( MASK_PLAYERSOLID );
	fl.neverDormant = true;
	fl.takedamage	= true;
	BecomeActive( TH_THINK );
}

void jkxEWeb::Attach( jkxMultiplayerPlayer &player ) {
	player.spawnArgs.SetInt( "using_eweb", gameLocal.GetSpawnId( this ) );
	GetPhysics( )->GetClipModel( )->SetOwner( &player );
}

void jkxEWeb::ClearUser( ) {
	// Either side may have been replaced before this gun receives its
	// removal. Never clear a newer gun's binding on the same player.
	if ( !ownerSpawnId ) {
		return;
	}
	idEntityPtr<idEntity> ref;
	idEntity			 *player = ref.SetSpawnId( ownerSpawnId ) ? ref.GetEntity( ) : NULL;
	if ( player && player->spawnArgs.GetInt( "using_eweb" ) == gameLocal.GetSpawnId( this ) ) {
		player->spawnArgs.Delete( "using_eweb" );
	}
	if ( GetPhysics( )->GetNumClipModels( ) ) {
		GetPhysics( )->GetClipModel( )->SetOwner( NULL );
	}
	ownerSpawnId = 0;
	ownerLife	 = 0;
}

void jkxEWeb::Disattach( ) {
	if ( removed ) {
		return;
	}
	removed = true;
	ClearUser( );
	GetPhysics( )->SetContents( 0 );
	fl.takedamage = false;
	Hide( );
	if ( gameLocal.isServer ) {
		PostEventMS( &EV_Remove, 0 );
	}
}

jkxEWeb::~jkxEWeb( ) {
	ClearUser( );
}

void jkxEWeb::Command( jkxMultiplayerPlayer &player, usercmd_t &cmd ) {
	jkxEWeb *gun = Current( player );
	if ( !gun ) {
		return;
	}
	idPhysics	*body = player.GetPhysics( );
	trace_t		 ground;
	const idVec3 origin = body->GetOrigin( );
	gameLocal.TraceBounds( &player, ground, origin, origin - idVec3( 0, 0, 4096 ), body->GetBounds( ), MASK_SOLID,
						   &player );
	if ( jkx::EmplacedExitMP( true, cmd.forwardmove, ( ground.endpos - origin ).Length( ) ) ) {
		if ( gameLocal.isServer ) {
			gun->Disattach( );
		} else {
			// Predict the user's exit only. The server still owns the gun.
			gun->ClearUser( );
		}
		return;
	}
	gun->attack		= jkx::EWebAttack( cmd.buttons, BUTTON_ATTACK );
	cmd.forwardmove = 0;
	cmd.rightmove	= 0;
	cmd.upmove		= 0;
	cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
	player.usercmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
}

bool jkxEWeb::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	origin = vec3_origin;
	axis   = idAngles( 0, baseYaw, 0 ).ToMat3( );
	return true;
}

void jkxEWeb::SetBoneAnim( int clip, int startTime ) {
	if ( animState == clip && animTime == startTime ) {
		return;
	}
	animState	   = clip;
	animTime	   = startTime;
	const int anim = GetAnimator( )->GetAnim( clip == 2 ? "assemble" : clip == 1 ? "fire" : "idle" );
	if ( anim ) {
		GetAnimator( )->PlayAnim( ANIMCHANNEL_ALL, anim, startTime, 100 );
	}
}

void jkxEWeb::SetBoneAngles( ) {
	const idMat3 swivel = idAngles( 0, yaw, 0 ).ToMat3( );
	GetAnimator( )->SetJointAxis( seat, JOINTMOD_WORLD, swivel );
	// The cannon inherits the swivel. Express elevation in that rotated
	// frame without turning the planted tripod or the collision bounds.
	GetAnimator( )->SetJointAxis( cannon, JOINTMOD_WORLD,
								  swivel.Transpose( ) * idAngles( pitch, 0, 0 ).ToMat3( ) * swivel );
	GetAnimator( )->ForceUpdate( );
	UpdateVisuals( );
}

bool jkxEWeb::PositionUser( jkxMultiplayerPlayer &player ) {
	idVec3 pivot;
	idMat3 axis;
	if ( !GetJointWorldTransform( seat, gameLocal.time, pivot, axis ) ) {
		return false;
	}
	// G2API_GetBoltMatrix rotates the first two axes for MP. NEGATIVE_X
	// on a bone bolt is therefore positive native Y.
	idVec3		 end			= pivot + axis[ 1 ] * 32;
	idPhysics	*body			= player.GetPhysics( );
	const idVec3 start			= body->GetOrigin( );
	end.z						= GetPhysics( )->GetOrigin( ).z + 4 - 24 - body->GetBounds( )[ 0 ].z;
	const idClipModel *clip		= body->GetClipModel( );
	const idMat3	  &bodyAxis = body->GetAxis( );
	trace_t			   trace;
	gameLocal.Translation( &player, trace, start, end, clip, bodyAxis, MASK_PLAYERSOLID, &player );
	if ( trace.fraction < 1 || gameLocal.Contents( &player, start, clip, bodyAxis, MASK_PLAYERSOLID, &player ) ) {
		return false;
	}
	if ( !gameLocal.Contents( &player, end, clip, bodyAxis, MASK_PLAYERSOLID, &player ) ) {
		gameLocal.Translation( &player, trace, end, end - idVec3( 0, 0, 7 ), clip, bodyAxis, MASK_PLAYERSOLID,
							   &player );
		const idVec3 delta = start - trace.endpos;
		strafe = jkx::EWebStrafe( delta.Length( ), idMath::AngleDelta( player.viewAngles.yaw, delta.ToYaw( ) ) );
		body->SetOrigin( trace.endpos );
		player.UpdateVisuals( );
	}
	return true;
}

bool jkxEWeb::Muzzle( idVec3 &point, idVec3 &direction ) {
	idMat3 axis;
	if ( !GetJointWorldTransform( muzzle, gameLocal.time, point, axis ) ) {
		return false;
	}
	point += offset * axis;
	direction = muzzleAxis[ 1 ] * axis;
	return true;
}

void jkxEWeb::Fire( jkxMultiplayerPlayer &player ) {
	idVec3 point;
	idVec3 direction;
	if ( !Muzzle( point, direction ) ) {
		return;
	}
	idDict		 args;
	args.SetInt( "instance", player.GetInstance( ) );
	idEntity	*shot = gameLocal.SpawnEntityDef( spawnArgs.GetString( "def_projectile" ), &args );
	if ( !shot || !shot->IsType( idProjectile::Type ) ) {
		if ( shot ) {
			shot->PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	const idVec3  origin = point - direction * 16;
	idProjectile *bolt	 = static_cast<idProjectile *>( shot );
	bolt->Create( &player, origin, direction, NULL, this );
	bolt->Launch( origin, direction, vec3_origin, 0, 1 );
	player.BreakSpawnProtection( );
	StartSound( "snd_fire", SND_CHANNEL_ANY, 0, true, NULL );
	gameLocal.PlayEffect( spawnArgs, "fx_emplaced_flash", point, direction.ToMat3( ), false, vec3_origin, true );
	if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_EWEB shot slot=%d time=%d origin=%s direction=%s\n", player.entityNumber, gameLocal.time,
						  origin.ToString( 2 ), direction.ToString( 2 ) );
	}
}

void jkxEWeb::RunExPhys( ) {
	const idVec3   start  = GetPhysics( )->GetOrigin( );
	const idBounds bounds = GetPhysics( )->GetBounds( );
	trace_t		   trace;
	gameLocal.TraceBounds( this, trace, start, start - idVec3( 0, 0, 0.1f ), bounds, MASK_PLAYERSOLID, this );
	const bool grounded = trace.fraction < 1;
	gravity				= jkx::GravityJK3MP( gravity, grounded );
	velocity.z -= gravity;
	if ( velocity == vec3_origin ) {
		return;
	}
	constexpr jkx::exPhysics_t gun		 = { 0.09f, 1.1f };
	const idVec3			   projected = start + velocity * 0.1f;
	velocity *= 1.0f - gun.mass;
	if ( velocity.Length( ) < 1 && grounded ) {
		velocity.Zero( );
		return;
	}
	// EWebThink passes autoKill=false, unlike the expendable faller.
	gameLocal.TraceBounds( this, trace, start, projected, bounds, MASK_PLAYERSOLID, this );
	SetOrigin( trace.endpos );
	if ( trace.fraction < 1 ) {
		jkx::ImpactJK3MP( gun, trace.c.normal, velocity, gravity );
	}
}

void jkxEWeb::Think( ) {
	if ( removed ) {
		return;
	}
	if ( gameLocal.isServer && gameLocal.time >= nextThink ) {
		nextThink					 = gameLocal.time + jkx::EX_PHYS_STEP_MSEC;
		jkxMultiplayerPlayer *player = ResolveOwner( );
		if ( !player || player->health <= 0 || player->spectating || Current( *player ) != this ) {
			Killed( this, this, 999, vec3_origin, INVALID_JOINT );
			return;
		}
		// EWebThink reads the owner's current buttons. The native weapon
		// ticks independently, including while BeginMove skips gun input.
		if ( !jkx::MountedCommandMP( !player->UsingEmplaced( ) && !player->IsInVehicle( ), player->noclip,
									 gameLocal.mpGame.ArenaCampaignLocksPlayers( ) ) ) {
			attack = false;
			if ( animState == 1 ) {
				SetBoneAnim( 0, gameLocal.time );
			}
		} else if ( readyTime < gameLocal.time ) {
			const float ideal = idMath::AngleDelta( player->viewAngles.yaw, baseYaw );
			yaw += jkx::EWebTurn( idMath::AngleDelta( ideal, yaw ) );
			pitch = idMath::AngleNormalize180( player->viewAngles.pitch ) * 0.8f;
			SetBoneAngles( );
			if ( !PositionUser( *player ) ) {
				Disattach( );
				return;
			}
			if ( jkx::EWebFireReady( gameLocal.time, readyTime, nextShot ) ) {
				// BeginMove skips Command throughout the fade. Read the original
				// usercmd here, independent of the order of the two thinkers.
				const bool falling	   = player->FallingToDeath( );
				const int  slot		   = player->entityNumber;
				const bool primaryHeld = falling && gameLocal.usercmds && slot >= 0 && slot < MAX_CLIENTS &&
										 jkx::EWebAttack( gameLocal.usercmds[ slot ].buttons, BUTTON_ATTACK );
				if ( jkx::EWebFireInput( falling, attack, primaryHeld ) ) {
					Fire( *player );
					SetBoneAnim( 1, gameLocal.time );
					nextShot = gameLocal.time + 100;
				} else if ( animState == 1 ) {
					SetBoneAnim( 0, gameLocal.time );
				}
			}
		}
		RunExPhys( );
	}
	UpdateAnimation( );
	Present( );
}

bool jkxEWeb::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( jkxMultiplayerPlayer *player = ResolveOwner( ) ) {
		player->spawnArgs.SetInt( "eweb_health", health );
	}
	return true;
}

void jkxEWeb::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !gameLocal.isServer || removed || !fl.takedamage ) {
		return;
	}
	fl.takedamage	   = false;
	health			   = 0;
	const idVec3 point = GetPhysics( )->GetOrigin( );
	// Raven stops propagating damage on the fourth nested EWebDie. The
	// dying weapon must still detach and consume its owner's holdable.
	static int depth = 0;
	++depth;
	if ( jkx::EWebBlastAllowed( depth ) ) {
		gameLocal.ExplosionDamage( *this, this, this, spawnArgs.GetString( "def_splash" ), point );
	}
	--depth;
	gameLocal.PlayEffect( spawnArgs, "fx_emplaced_explode", point, mat3_identity, false, vec3_origin, true );
	jkxMultiplayerPlayer *player = ResolveOwner( );
	Disattach( );
	if ( player ) {
		player->spawnArgs.SetInt( "eweb_health", -1 );
		player->LostEWeb( );
	}
}

void jkxEWeb::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteLong( ownerSpawnId );
	msg.WriteLong( ownerLife );
	msg.WriteLong( health );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( GetPhysics( )->GetOrigin( )[ i ] );
	}
	msg.WriteFloat( baseYaw );
	msg.WriteFloat( yaw );
	msg.WriteFloat( pitch );
	msg.WriteBits( strafe + 1, 2 );
	msg.WriteBits( animState, 2 );
	msg.WriteLong( animTime );
}

void jkxEWeb::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	const int incoming = msg.ReadLong( );
	const int life	   = msg.ReadLong( );
	if ( incoming != ownerSpawnId || life != ownerLife ) {
		ClearUser( );
		ownerSpawnId = incoming;
		ownerLife	 = life;
	}
	health = msg.ReadLong( );
	idVec3 position;
	for ( int i = 0; i < 3; ++i ) {
		position[ i ] = msg.ReadFloat( );
	}
	baseYaw			= msg.ReadFloat( );
	yaw				= msg.ReadFloat( );
	pitch			= msg.ReadFloat( );
	strafe			= msg.ReadBits( 2 ) - 1;
	const int clip	= msg.ReadBits( 2 );
	const int start = msg.ReadLong( );
	if ( !removed && !msg.IsReadOverflowed( ) ) {
		SetOrigin( position );
		SetBoneAnim( clip, start );
		SetBoneAngles( );
	}
}

bool jkxEWeb::ClientStale( ) {
	ClearUser( );
	return idAnimatedEntity::ClientStale( );
}

void jkxEWeb::ResolveUser( ) {
	jkxMultiplayerPlayer *player = ResolveOwner( );
	if ( !removed && player &&
		 jkx::MountedUserMP( health, ownerLife, player->predicted.life, player->health, player->spectating,
							 fl.networkStale || player->fl.networkStale, player->GetInstance( ) == GetInstance( ) ) ) {
		if ( Current( *player ) != this ) {
			Attach( *player );
		}
	} else {
		ClearUser( );
	}
}

void jkxEWeb::ClientPredictionThink( ) {
	if ( removed ) {
		return;
	}
	UpdateAnimation( );
	Present( );
}
