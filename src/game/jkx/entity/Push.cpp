// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "Push.h"
#include "PushPolicy.h"
#include "../mp/Player.h"
#include "MapShooterPolicy.h"
#include "TargetPolicy.inl"
#include "../weapon/SaberBlade.h"
#include "../weapon/ThermalProjectile.h"

static const idEventDef EV_PushAim( "<jkxPushAim>" );
static const idEventDef EV_PushCheckClear( "<jkxPushCheckClear>" );

CLASS_DECLARATION( idEntity, jkxPush )
EVENT( EV_PushAim, jkxPush::AimAtTarget )
EVENT( EV_PushCheckClear, jkxPush::CheckClear )
EVENT( EV_Touch, jkxPush::Event_Touch )
EVENT( EV_Activate, jkxPush::Event_Activate )
END_CLASS

bool jkxPush::Brush( ) const {
	return !idStr::Icmp( spawnArgs.GetString( "source_class" ), "trigger_push" );
}

void jkxPush::Spawn( ) {
	const bool brush = Brush( );
	GetPhysics( )->SetContents( 0 );
	Hide( );
	if ( gameLocal.isClient ) {
		return;
	}
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || ( !gameLocal.isMultiplayer && TargetExcludedOnSkill( spawnArgs ) ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int flags = spawnArgs.GetInt( "spawnflags" );
	if ( brush ) {
		if ( flags & 128 ) {
			SetInactive( true );
		}
		if ( !( flags & 2 ) ||
			 jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK2MP ) {
			GetPhysics( )->SetContents( CONTENTS_TRIGGER );
		}
	} else {
		const idAngles angles	= spawnArgs.GetAngles( "source_angles" );
		const int	   vertical = jkx::ShooterVertical( angles.pitch, angles.yaw, angles.roll );
		origin2					= vertical ? idVec3( 0, 0, vertical ) : angles.ToForward( );
		origin2 *= jkx::PushSpeed( false, flags, spawnArgs.GetFloat( "speed" ) );
		if ( !spawnArgs.GetString( "source_target" )[ 0 ] ) {
			return;
		}
	}
	PostEventMS( &EV_PushAim, jkx::TARGET_FRAME_TIME );
}

void jkxPush::Save( idSaveGame *savefile ) const {
	savefile->WriteVec3( origin2 );
}

void jkxPush::Restore( idRestoreGame *savefile ) {
	savefile->ReadVec3( origin2 );
}

void jkxPush::WriteToSnapshot( idBitMsgDelta &msg ) const {
	// Resolve G_PickTarget once on the server, including for late joiners.
	msg.WriteBits( !IsUseInactive( ) && ( GetPhysics( )->GetContents( ) & CONTENTS_TRIGGER ), 1 );
	for ( int i = 0; i < 3; ++i ) {
		msg.WriteFloat( origin2[ i ] );
	}
}

void jkxPush::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	GetPhysics( )->SetContents( msg.ReadBits( 1 ) ? CONTENTS_TRIGGER : 0 );
	for ( int i = 0; i < 3; ++i ) {
		origin2[ i ] = msg.ReadFloat( );
	}
}

static idVec3 PushOrigin( const idEntity &entity ) {
	return entity.IsType( idActor::Type ) ? jkx::OutcastActorOrigin( static_cast<const idActor &>( entity ) )
										  : entity.GetPhysics( )->GetOrigin( );
}

void jkxPush::AimAtTarget( ) {
	idEntity *target = jkx::PickTarget( *this, spawnArgs.GetString( "source_target" ) );
	if ( !target ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const bool brush = Brush( );
	const int  flags = spawnArgs.GetInt( "spawnflags" );
	if ( brush && !gameLocal.isMultiplayer && ( flags & 2 ) ) {
		PostEventMS( &EV_PushCheckClear, jkx::TARGET_FRAME_TIME );
	}
	const idVec3 origin = brush ? GetPhysics( )->GetAbsBounds( ).GetCenter( ) : GetPhysics( )->GetOrigin( );
	origin2				= PushOrigin( *target );
	switch ( jkx::PushAim( GetGameTitle( ), gameLocal.isMultiplayer, brush, flags ) ) {
		case jkx::pushAim_t::Relative:
			return;
		case jkx::pushAim_t::Direction:
		case jkx::pushAim_t::Constant:
			origin2 -= origin;
			origin2.Normalize( );
			if ( !brush ) {
				origin2 *= jkx::PushSpeed( false, flags, spawnArgs.GetFloat( "speed" ) );
			}
			return;
		case jkx::pushAim_t::Arc:
			break;
	}
	// The named point is the apex of the flight. Launch from the center
	// of the trigger, regardless of the side the actor actually touched.
	origin2 -= origin;
	const float height	= origin2.z;
	const float gravity = -gameLocal.GetGravity( ).z;
	if ( height <= 0.0f || gravity <= 0.0f ) {
		gameLocal.Warning( "AimAtTarget: %s has no reachable apex", GetName( ) );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const float time	 = idMath::Sqrt( height / ( 0.5f * gravity ) );
	origin2.z			 = 0.0f;
	const float distance = origin2.Normalize( );
	origin2 *= distance / time;
	origin2.z = time * gravity;
}

void jkxPush::CheckClear( ) {
	// G_Find checks the first live name match, independently of the
	// random target selected for launch. CHECKCLEAR can re-arm a one-shot.
	PostEventMS( &EV_PushCheckClear, 500 );
	const char *name = spawnArgs.GetString( "source_target" );
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( !other || other->GetInstance( ) != GetInstance( ) ||
			 idStr::Icmp( other->spawnArgs.GetString( "source_targetname" ), name ) ) {
			continue;
		}
		trace_t trace;
		gameLocal.TracePoint( this, trace, GetPhysics( )->GetAbsBounds( ).GetCenter( ), PushOrigin( *other ),
							  CONTENTS_SOLID, this );
		GetPhysics( )->SetContents( trace.fraction >= 1.0f ? CONTENTS_TRIGGER : 0 );
		return;
	}
	GetPhysics( )->SetContents( 0 );
}

void jkxPush::CampaignLaunch( idActor &actor, bool resetJumpStart ) {
	// PMF_TRIGGER_PUSHED survives through impact. A target_push only resets
	// jumpZStart with NO_DAMAGE, whereas trigger_push always resets it.
	idDict &args = actor.spawnArgs;
	args.SetBool( "trigger_pushed", true );
	args.Delete( "jump_start_height" );
	args.Delete( "jump_extend" );
	if ( resetJumpStart ) {
		const idPhysics &physics = *actor.GetPhysics( );
		args.SetFloat( "fall_departure", physics.GetOrigin( ) * -physics.GetGravityNormal( ) );
		args.SetBool( "fall_tracking", true );
	}
}

bool jkxPush::MassiveMissile( const idEntity &missile ) {
	// Native rigid-body mass also exists on ordinary bolts. The Raven
	// missile flag is specific to these explosive projectiles.
	const char *splash = missile.spawnArgs.GetString( "def_splash_damage" );
	return !idStr::Icmp( splash, "rocket_damage" ) || !idStr::Icmp( splash, "repeater_alt_damage" ) ||
		   !idStr::Icmp( splash, "flechette_grenade_damage" ) || !idStr::Icmp( splash, "thermal_damage" ) ||
		   !idStr::Icmpn( splash, "legacy_shot_rocket_", 19 ) ||
		   ( missile.GetGameTitle( ) == jkx::GAME_JK3 && !idStr::Icmp( splash, "concussion_splash" ) );
}

bool jkxPush::MoverTouchPushTriggers( idEntity &mover, const idVec3 &oldOrigin ) {
	const idPhysics &physics = *mover.GetPhysics( );
	if ( !physics.GetLinearVelocity( ).LengthSqr( ) ) {
		return false;
	}
	const idClipModel *body = physics.GetClipModel( );
	if ( !body ) {
		return false;
	}
	bool			pushed	 = false;
	const idVec3	origin	 = physics.GetOrigin( );
	idVec3			dir		 = origin - oldOrigin;
	const float		dist	 = dir.Normalize( );
	const idBounds &bounds	 = physics.GetBounds( );
	const float		stepSize = Max( 1.0f, ( bounds[ 0 ] - bounds[ 1 ] ).Length( ) );
	const idVec3	range( 40, 40, 52 );
	// Both G_MoverTouchPushTriggers implementations start at the **new**
	// origin and sample forward by one travel distance, not back to oldOrg.
	for ( float step = 0.0f; step <= dist; step += stepSize ) {
		const idVec3 spot = origin + dir * step;
		idClipModel *touch[ MAX_GENTITIES ];
		const int	 count = gameLocal.ClipModelsTouchingBounds( &mover, idBounds( spot - range, spot + range ),
																 CONTENTS_TRIGGER, touch, MAX_GENTITIES );
		for ( int i = 0; i < count; ++i ) {
			idClipModel *clip = touch[ i ];
			idEntity	*hit  = clip->GetEntity( );
			if ( hit && hit->IsType( jkxPush::Type ) &&
				 gameLocal.ContentsModel( &mover, spot, body, body->GetAxis( ), -1, clip->GetCollisionModel( ),
										  clip->GetOrigin( ), clip->GetAxis( ) ) ) {
				// Visit every pad. Even an identical delta restarts an object's
				// trajectory at the point where it passed the trigger.
				pushed |= static_cast<jkxPush *>( hit )->ApplyTouch( &mover );
			}
		}
	}
	return pushed;
}

static bool PushClient( idEntity *other, jkx::pushReceiver_t receiver ) {
	const bool linearArena = receiver == jkx::pushReceiver_t::Linear;
	if ( !other || !other->IsType( idActor::Type ) || ( other->health <= 0 && !linearArena ) ) {
		return false;
	}
	if ( other->IsType( idPlayer::Type ) ) {
		idPlayer &player = *static_cast<idPlayer *>( other );
		if ( player.noclip || player.spectating || player.IsInVehicle( ) ) {
			return false;
		}
		const int movement = static_cast<idPhysics_Player *>( player.GetPlayerPhysics( ) )->GetMovementType( );
		// Native PM_SPECTATOR with a body is the collision-aware Grip float.
		const bool floating = gameLocal.isMultiplayer && movement == PM_SPECTATOR &&
							  ( player.GetPlayerPhysics( )->GetContents( ) & CONTENTS_BODY );
		if ( gameLocal.isMultiplayer && player.GetGameTitle( ) == jkx::GAME_JK3 ) {
			// JetpackMoveJK3MP runs inside PM_NORMAL, after dead and freeze.
			const bool jetpack = movement == PM_NORMAL && player.IsType( jkxMultiplayerPlayer::Type ) &&
								 static_cast<jkxMultiplayerPlayer &>( player ).Jetpack( ).active;
			if ( !jkx::PushFlightJK3MP( receiver, jetpack, floating ) ) {
				return false;
			}
		}
		if ( linearArena ) {
			return movement == PM_NORMAL || movement == PM_DEAD || movement == PM_FREEZE;
		}
		return movement == PM_NORMAL || floating;
	}
	return true;
}

void jkxPush::Event_Touch( idEntity *other, trace_t *trace ) {
	ApplyTouch( other );
}

bool jkxPush::ApplyTouch( idEntity *other ) {
	if ( !other || !Brush( ) || !( GetPhysics( )->GetContents( ) & CONTENTS_TRIGGER ) ||
		 ( !gameLocal.isClient && IsUseInactive( ) ) ) {
		return false;
	}
	const int  flags   = spawnArgs.GetInt( "spawnflags" );
	idPhysics &physics = *other->GetPhysics( );
	if ( gameLocal.isMultiplayer && jkx::PushJumpPadMP( GetGameTitle( ), flags, gameLocal.isClient ) ) {
		if ( PushClient( other, jkx::pushReceiver_t::JumpPad ) ) {
			physics.SetLinearVelocity( origin2 );
			return true;
		}
		return false;
	}

	float wait = spawnArgs.GetFloat( "wait" );
	if ( !gameLocal.isMultiplayer && wait > 0 ) {
		wait *= 1000.0f;
	}
	if ( !jkx::PushReady( flags, gameLocal.time, spawnArgs.GetInt( "push_last" ), wait ) ) {
		return false;
	}
	const bool player = other->IsType( idPlayer::Type );
	if ( !gameLocal.isMultiplayer ) {
		if ( player && spawnArgs.GetInt( "push_player" ) == gameLocal.time ) {
			return false;
		}
		if ( !jkx::PushActorSP( flags, player, other->IsType( idAI::Type ), physics.HasGroundContacts( ) ) ) {
			return false;
		}
	}
	if ( !other->IsType( idActor::Type ) ) {
		// Moving objects get the raw trajectory delta. They neither consume
		// a one-shot nor start a wait, and stopped movers are not launched.
		if ( !physics.IsType( idPhysics_Parametric::Type ) && physics.GetLinearVelocity( ).LengthSqr( ) ) {
			physics.SetLinearVelocity( origin2 );
			if ( !gameLocal.isMultiplayer && other->IsType( jkxThermalProjectile::Type ) ) {
				static_cast<jkxThermalProjectile *>( other )->StartFlightSP( gameLocal.time );
			}
			return true;
		}
		return false;
	}
	if ( !PushClient( other, gameLocal.isMultiplayer ? jkx::pushReceiver_t::Linear : jkx::pushReceiver_t::JumpPad ) ) {
		return false;
	}
	const float speed	 = jkx::PushSpeed( true, flags, spawnArgs.GetFloat( "speed" ) );
	idVec3		velocity = origin2;
	if ( flags & 16 ) {
		velocity -= PushOrigin( *other );
		if ( speed ) {
			velocity.Normalize( );
			velocity *= speed;
		}
	} else if ( flags & 4 ) {
		velocity *= speed;
	}
	physics.SetLinearVelocity( velocity );
	if ( !gameLocal.isMultiplayer ) {
		CampaignLaunch( *static_cast<idActor *>( other ), true );
		if ( player ) {
			spawnArgs.SetInt( "push_player", gameLocal.time );
		}
	}
	if ( wait == -1.0f ) {
		GetPhysics( )->SetContents( 0 );
	} else if ( wait > 0.0f ) {
		spawnArgs.SetInt( "push_last", gameLocal.time );
	}
	return true;
}

void jkxPush::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isClient || Brush( ) || IsUseInactive( ) || !PushClient( activator, jkx::pushReceiver_t::Target ) ) {
		return;
	}
	const int flags = spawnArgs.GetInt( "spawnflags" );
	if ( !gameLocal.isMultiplayer || GetGameTitle( ) == jkx::GAME_JK3 ) {
		const char *name = spawnArgs.GetString( "function" );
		if ( name[ 0 ] ) {
			const function_t *function = FindTargetScript( name, *this );
			if ( function ) {
				idEntityPtr<jkxPush>  self( this );
				idEntityPtr<idEntity> user( activator );
				RunTargetScript( function, this, name, *this );
				if ( !self.GetEntity( ) || !user.GetEntity( ) ) {
					return;
				}
			}
		}
	}
	activator->GetPhysics( )->SetLinearVelocity( origin2 );
	if ( !gameLocal.isMultiplayer ) {
		CampaignLaunch( *static_cast<idActor *>( activator ), ( flags & 4 ) != 0 );
	} else if ( activator->spawnArgs.GetInt( "fly_sound_debounce_time" ) < gameLocal.time ) {
		activator->spawnArgs.SetInt( "fly_sound_debounce_time", gameLocal.time + 1500 );
		const char *sound = spawnArgs.GetString( "snd_push" );
		if ( ( flags & 1 ) && sound[ 0 ] ) {
			activator->StartSoundShader( declManager->FindSound( sound ), SND_CHANNEL_ANY, 0, true, NULL );
		}
	}
}
