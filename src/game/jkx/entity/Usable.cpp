// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "Usable.h"
#include "UsablePolicy.h"

const idEventDef EV_UsableThink( "<jkxUsableThink>", "E" );

CLASS_DECLARATION( idStaticEntity, jkxUsable )
EVENT( EV_Activate, jkxUsable::Event_Activate )
EVENT( EV_UsableThink, jkxUsable::Event_UsableThink )
END_CLASS

namespace jkx {

static bool IsUsableBrush( const idEntity &brush ) {
	return !idStr::Icmp( brush.spawnArgs.GetString( "source_classname" ), "func_usable" );
}

static bool IsWall( const idEntity &brush, gameVariant_t variant ) {
	return WallRegistered( variant ) && !idStr::Icmp( brush.spawnArgs.GetString( "source_classname" ), "func_wall" );
}

void SetUsableVisibleJK3MP( idEntity &brush, bool visible ) {
	if ( !gameLocal.isServer || visible != brush.IsHidden( ) ||
		 GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer ) != gameVariant_t::JK3MP ) {
		return;
	}
	// Q3_SetFuncUsableVisible swaps overlapping animated surfaces without
	// running func_usable_use. Showing a START_OFF brush must not create
	// collision on the client when it receives the ordinary visible bit.
	if ( visible ) {
		brush.idEntity::Show( );
		if ( brush.IsType( jkxUsable::Type ) && brush.GetPhysics( )->GetContents( ) == 0 ) {
			static_cast<jkxUsable &>( brush ).SetClipOverride( true );
		}
	} else {
		brush.idEntity::Hide( );
	}
}

bool IsRemovableUsable( const idEntity &brush ) {
	return IsUsableBrush( brush ) &&
		   RemovableUsable( GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer ),
							brush.spawnArgs.GetInt( "source_spawnflags" ), brush.spawnArgs.GetInt( "anim_end" ),
							brush.spawnArgs.GetString( "source_targetname" )[ 0 ] != '\0' );
}

static void SetBrushUse( idEntity &brush, bool enabled ) {
	brush.fl.usable = enabled;
	brush.spawnArgs.SetBool( "player_use_brush", enabled );
}

void SpawnUsable( idEntity &brush ) {
	const gameVariant_t variant = GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer );
	const bool			usable	= IsUsableBrush( brush );
	const bool			wall	= IsWall( brush, variant );
	if ( variant == gameVariant_t::NONE ||
		 ( !wall && !usable &&
		   ( variant == gameVariant_t::JK2MP ||
			 idStr::Icmp( brush.spawnArgs.GetString( "source_classname" ), "func_static" ) ) ) ) {
		return;
	}
	const int flags = brush.spawnArgs.GetInt( "source_spawnflags" );
	if ( flags & 128 ) {
		brush.SetInactive( true );
	}
	SetBrushUse( brush, UsableByPlayer( variant, usable, flags, false ) );
	if ( wall ) {
		if ( variant == gameVariant_t::JK3SP ) {
			brush.spawnArgs.SetInt( "wall_contents", brush.GetPhysics( )->GetContents( ) );
			brush.spawnArgs.SetInt( "count", ( flags & 1 ) ? 0 : 1 );
		}
		if ( flags & 1 ) {
			brush.Hide( );
		}
		return;
	}
	if ( usable ) {
		brush.health		= brush.spawnArgs.GetInt( "health" );
		brush.fl.takedamage = brush.health > 0;
		if ( variant == gameVariant_t::JK3MP ) {
			brush.spawnArgs.SetInt( "count", ( flags & 1 ) ? 0 : 1 );
		}
		if ( flags & 1 ) {
			brush.Hide( );
		}
	}
	if ( usable ? UsableShader( variant, brush.spawnArgs.GetInt( "anim_end" ) ) : ( flags & 4 ) != 0 ) {
		brush.SetShaderParm( 8, 1 );
		brush.SetShaderParm( 9, 0 );
	}
}

static void FireBrushTarget( idEntity &brush, const char *key, idEntity *activator ) {
	const char *target = brush.spawnArgs.GetString( key );
	// func_static fires unconditionally. func_usable checks for a
	// target before entering the remap and activation path.
	if ( target[ 0 ] || ( gameLocal.isMultiplayer && !IsUsableBrush( brush ) ) ) {
		brush.ActivateNamedTargets( target, brush.GetName( ), activator );
	}
}

static void SetStaticPortalJK2MP( idEntity &brush, bool open ) {
	const qhandle_t portal = gameRenderWorld->FindPortal( brush.GetPhysics( )->GetAbsBounds( ) );
	if ( portal ) {
		gameLocal.SetPortalState( portal, open ? PS_BLOCK_NONE : PS_BLOCK_ALL );
	}
}

static void StartStaticJK2MP( idEntity &brush, idEntity *activator ) {
	const staticMove_t state = static_cast<staticMove_t>( brush.spawnArgs.GetInt( "static_move" ) );
	if ( state == staticMove_t::pos2 ) {
		// No player-use flag on JK2MP func_static. Linked uses at pos2
		// do not extend the return deadline.
		return;
	}
	if ( state == staticMove_t::pos1 ) {
		SetStaticPortalJK2MP( brush, true );
	}
	const int duration		= StaticMoveTimeJK2MP( state, gameLocal.time, brush.spawnArgs.GetInt( "static_start" ) );
	const staticMove_t next = state == staticMove_t::opening ? staticMove_t::closing : staticMove_t::opening;
	brush.spawnArgs.SetInt( "static_move", static_cast<int>( next ) );
	brush.spawnArgs.SetInt( "static_start", gameLocal.time + duration - 1 );
	brush.CancelEvents( &EV_UsableThink );
	brush.PostEventMS( &EV_UsableThink, Max( duration, 1 ), activator );
}

static void ReachedStaticJK2MP( idEntity &brush, idEntity *activator ) {
	const staticMove_t state = static_cast<staticMove_t>( brush.spawnArgs.GetInt( "static_move" ) );
	if ( state == staticMove_t::opening ) {
		// SP_func_static does not perform the seconds conversion used by doors.
		const int wait = int( brush.spawnArgs.GetFloat( "wait" ) );
		brush.spawnArgs.SetInt( "static_move", static_cast<int>( staticMove_t::pos2 ) );
		brush.PostEventMS( &EV_UsableThink, Max( 0, wait ), activator );
		FireBrushTarget( brush, "source_target", activator ? activator : &brush );
	} else if ( state == staticMove_t::pos2 ) {
		brush.spawnArgs.SetInt( "static_move", static_cast<int>( staticMove_t::closing ) );
		brush.spawnArgs.SetInt( "static_start", gameLocal.time );
		brush.PostEventMS( &EV_UsableThink, 1, activator );
	} else {
		brush.spawnArgs.SetInt( "static_move", static_cast<int>( staticMove_t::pos1 ) );
		SetStaticPortalJK2MP( brush, false );
	}
}

static bool BodyInside( idEntity &brush ) {
	const idClipModel *model = brush.GetPhysics( )->GetClipModel( );
	if ( !model || model->IsRenderModel( ) ) {
		return false;
	}
	idCollisionModel *collision = model->GetCollisionModel( );
	if ( !collision ) {
		return false;
	}
	idClipModel *bodies[ MAX_GENTITIES ];
	const int count = gameLocal.ClipModelsTouchingBounds( &brush, brush.GetPhysics( )->GetAbsBounds( ), CONTENTS_BODY,
														  bodies, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		const idClipModel *body = bodies[ i ];
		if ( body->GetEntity( ) == &brush || !body->IsTraceModel( ) ) {
			continue;
		}
		// Native contents tests require a trace model on the moving side.
		// Test the body against the brush at its current scripted transform.
		if ( gameLocal.ContentsModel( &brush, body->GetOrigin( ), body, body->GetAxis( ), -1, collision,
									  model->GetOrigin( ), model->GetAxis( ) ) ) {
			return true;
		}
	}
	return false;
}

static void AdjustUsablePortal( idEntity &brush, bool open ) {
	// STARTOFF brushes do not own an area portal. Academy opens the
	// portal before removing contents so the opaque brush still exists.
	const bool wall = IsWall( brush, GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer ) );
	if ( !BrushControlsPortal( gameLocal.isMultiplayer, wall, brush.spawnArgs.GetInt( "source_spawnflags" ) ) ) {
		return;
	}
	const qhandle_t portal = gameRenderWorld->FindPortal( brush.GetPhysics( )->GetAbsBounds( ) );
	if ( portal ) {
		gameLocal.SetPortalState( portal, open ? PS_BLOCK_NONE : PS_BLOCK_ALL );
	}
}

static void UseWall( idEntity &brush, gameVariant_t variant ) {
	const bool		   solid  = ( brush.GetPhysics( )->GetContents( ) & CONTENTS_SOLID ) != 0;
	const wallChange_t change = WallChange( variant, solid, brush.spawnArgs.GetInt( "count" ) );
	if ( change == wallChange_t::Hide ) {
		if ( variant == gameVariant_t::JK3SP ) {
			AdjustUsablePortal( brush, true );
			brush.Hide( );
			brush.spawnArgs.SetInt( "count", 0 );
		} else {
			brush.Hide( );
			AdjustUsablePortal( brush, true );
		}
		return;
	}
	// use_wall reappears immediately, even over an occupant. It has no
	// BLOCKCHECK retry, killbox, or ordinary target dispatch.
	if ( change == wallChange_t::Restore ) {
		brush.spawnArgs.SetInt( "count", 1 );
	}
	brush.Show( );
	AdjustUsablePortal( brush, false );
}

static void WaitReturnSolid( idEntity &brush, idEntity *activator ) {
	const int flags = brush.spawnArgs.GetInt( "source_spawnflags" );
	if ( ( flags & 16 ) && BodyInside( brush ) ) {
		brush.spawnArgs.SetBool( "waiting_solid", true );
		brush.PostEventMS( &EV_UsableThink, 100, activator );
		return;
	}
	brush.spawnArgs.SetBool( "waiting_solid", false );
	brush.Show( );
	if ( GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK3MP ) {
		// InitMover rebuilds svFlags from scratch on a successful return.
		SetBrushUse( brush, UsableByPlayer( gameVariant_t::JK3MP, true, flags, false ) );
	}
	// InitMover reapplies the authored inactive bit on solid return.
	if ( flags & 128 ) {
		brush.SetInactive( true );
	}
	idEntityPtr<idEntity> self( &brush );
	if ( !gameLocal.isMultiplayer ) {
		FireBrushTarget( brush, "source_target2", activator );
	} else if ( brush.GetGameTitle( ) == GAME_JK3 ) {
		// MP never assigns self->activator on this branch.
		FireBrushTarget( brush, "source_target2", NULL );
	}
	if ( self.GetEntity( ) ) {
		AdjustUsablePortal( brush, false );
	}
}

void UsableThink( idEntity &brush, idEntity *activator ) {
	if ( !IsUsableBrush( brush ) &&
		 GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK2MP ) {
		ReachedStaticJK2MP( brush, activator );
	} else if ( brush.spawnArgs.GetBool( "waiting_solid" ) ) {
		WaitReturnSolid( brush, activator );
	} else {
		brush.spawnArgs.SetBool( "use_disabled", false );
		SetBrushUse( brush, UsableByPlayer( GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer ), true,
											brush.spawnArgs.GetInt( "source_spawnflags" ), true ) );
	}
}

static void UseGo( idEntity &brush, idEntity *activator, gameVariant_t variant, bool usable ) {
	const bool wall = IsWall( brush, variant );
	if ( variant != gameVariant_t::JK2MP ) {
		const char *callback =
			brush.spawnArgs.GetString( "function", brush.spawnArgs.GetString( "mover_use_function" ) );
		if ( callback[ 0 ] ) {
			const function_t *function = FindTargetScript( callback, brush );
			if ( function ) {
				RunTargetScript( function, &brush, callback, brush );
			}
		}
	}
	if ( wall ) {
		UseWall( brush, variant );
		return;
	}
	const int flags	   = brush.spawnArgs.GetInt( "source_spawnflags" );
	const int endFrame = brush.spawnArgs.GetInt( "anim_end" );
	if ( !usable ) {
		if ( variant == gameVariant_t::JK2MP ) {
			StartStaticJK2MP( brush, activator );
			return;
		}
		if ( ToggleStaticShader( variant, flags ) ) {
			brush.SetShaderParm( 9, brush.GetRenderEntity( )->shaderParms[ 9 ] ? 0 : 1 );
		}
		FireBrushTarget( brush, "source_target", activator );
		return;
	}
	if ( UsableShader( variant, endFrame ) ) {
		const int frame = int( brush.GetRenderEntity( )->shaderParms[ 9 ] );
		brush.SetShaderParm( 9, NextUsableFrame( frame, endFrame ) );
		FireBrushTarget( brush, "source_target", activator );
	} else if ( flags & 8 ) {
		// ALWAYS_ON keeps the brush solid. It disables both direct and
		// linked uses before dispatch. A zero wait never rearms it.
		SetBrushUse( brush, false );
		brush.spawnArgs.SetBool( "use_disabled", true );
		idEntityPtr<idEntity> self( &brush );
		FireBrushTarget( brush, "source_target", activator );
		if ( self.GetEntity( ) ) {
			const int wait = SEC2MS( brush.spawnArgs.GetFloat( "wait" ) );
			if ( wait && gameLocal.time + wait > 0 ) {
				brush.PostEventMS( &EV_UsableThink, Max( wait, 1 ), static_cast<idEntity *>( NULL ) );
			}
		}
	} else if ( UsableReturnsSolid( variant, brush.spawnArgs.GetInt( "count" ), brush.IsHidden( ),
									brush.spawnArgs.GetBool( "waiting_solid" ) ) ) {
		if ( variant == gameVariant_t::JK3MP ) {
			brush.spawnArgs.SetInt( "count", 1 );
		}
		// Academy's pain target can fire while BLOCKCHECK is still waiting
		// for room. Retain the initiator from use, not the last damage source.
		if ( !gameLocal.isMultiplayer ) {
			brush.spawnArgs.SetInt( "usable_activator", activator ? gameLocal.GetSpawnId( activator ) : 0 );
		}
		WaitReturnSolid( brush, activator );
	} else {
		brush.CancelEvents( &EV_UsableThink );
		brush.spawnArgs.SetBool( "waiting_solid", false );
		AdjustUsablePortal( brush, true );
		brush.Hide( );
		if ( variant == gameVariant_t::JK3MP ) {
			brush.spawnArgs.SetInt( "count", 0 );
		}
		FireBrushTarget( brush, "source_target", activator );
	}
}

bool UseBrush( idEntity &brush, idEntity *activator ) {
	const gameVariant_t variant = GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer );
	const bool			usable	= IsUsableBrush( brush );
	if ( variant == gameVariant_t::NONE ||
		 ( !usable && !IsWall( brush, variant ) &&
		   idStr::Icmp( brush.spawnArgs.GetString( "source_classname" ), "func_static" ) ) ) {
		return false;
	}
	if ( gameLocal.isClient || brush.IsUseInactive( ) || brush.spawnArgs.GetBool( "use_disabled" ) ||
		 brush.spawnArgs.GetBool( "brush_firing" ) ) {
		return true;
	}
	idEntityPtr<idEntity> self( &brush );
	brush.spawnArgs.SetBool( "brush_firing", true );
	UseGo( brush, activator, variant, usable );
	if ( self.GetEntity( ) ) {
		brush.spawnArgs.Delete( "brush_firing" );
	}
	return true;
}

bool DamageUsable( idEntity &brush, idEntity *other, idEntity *attacker, bool killed ) {
	if ( !IsUsableBrush( brush ) || brush.GetGameTitle( ) == TITLE_UNSET ) {
		return false;
	}
	if ( gameLocal.isClient ) {
		return true;
	}
	const gameVariant_t	 variant = GameVariant( brush.GetGameTitle( ), gameLocal.isMultiplayer );
	const usableDamage_t response =
		UsableDamage( variant, brush.spawnArgs.GetString( "paintarget" )[ 0 ] != 0, killed );
	if ( response == usableDamage_t::USE ) {
		return UseBrush( brush, attacker );
	}
	if ( killed ) {
		brush.fl.takedamage = false;
	} else if ( response == usableDamage_t::PAIN_TARGET ) {
		idEntityPtr<idEntity> previous;
		previous.SetSpawnId( brush.spawnArgs.GetInt( "usable_activator" ) );
		FireBrushTarget( brush, "paintarget", previous.GetEntity( ) );
		return true;
	}
	if ( !gameLocal.isMultiplayer && other == attacker && ( brush.spawnArgs.GetInt( "source_spawnflags" ) & 32 ) &&
		 ( !attacker || !attacker->IsType( idAI::Type ) ) ) {
		return true;
	}
	return UseBrush( brush, attacker );
}

} // namespace jkx

jkxUsable::~jkxUsable( ) {
	SetBlocked( false );
}

void jkxUsable::SetBlocked( bool blocked ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	const bool				 wall	 = variant == jkx::gameVariant_t::JK3SP && jkx::IsWall( *this, variant );
	if ( blocked && obstacle < 0 && !gameLocal.isClient && ( wall || jkx::IsRemovableUsable( *this ) ) ) {
		// Hold affected native AAS links only while the brush blocks
		// travel. Never store routing handles across a map reload.
		obstacle = gameLocal.AddAASObstacle( GetPhysics( )->GetAbsBounds( ) );
	} else if ( !blocked && obstacle >= 0 ) {
		gameLocal.RemoveAASObstacle( obstacle );
		obstacle = -1;
	}
}

void jkxUsable::Spawn( ) {
	jkx::SpawnUsable( *this );
	SetBlocked( !IsHidden( ) && GetPhysics( )->GetContents( ) != 0 );
}

void jkxUsable::Think( ) {
	const bool roff = gameLocal.isServer && ( thinkFlags & TH_THINK ) && spawnArgs.GetBool( "roff_named_mp" );
	idStaticEntity::Think( );
	if ( roff ) {
		// A fixed AAS obstacle cannot follow a moving brush. Restore it
		// at the settled bounds on completion or interruption.
		SetBlocked( !spawnArgs.GetBool( "roff_active" ) && !IsHidden( ) && GetPhysics( )->GetContents( ) != 0 );
	}
}

void jkxUsable::Save( idSaveGame *savefile ) const {
	// Native spawn arguments and scheduled events hold the interaction state.
}

void jkxUsable::Restore( idRestoreGame *savefile ) {
	SetBlocked( !IsHidden( ) && GetPhysics( )->GetContents( ) != 0 );
}

void jkxUsable::Hide( ) {
	idStaticEntity::Hide( );
	if ( gameLocal.isServer && clipOverride ) {
		SetClipOverride( false );
	}
	SetBlocked( false );
}

void jkxUsable::Show( ) {
	idStaticEntity::Show( );
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( jkx::IsWall( *this, variant ) ) {
		GetPhysics( )->SetContents( variant == jkx::gameVariant_t::JK3SP ? spawnArgs.GetInt( "wall_contents" )
																		 : CONTENTS_SOLID );
	}
	if ( clipOverride ) {
		if ( gameLocal.isServer ) {
			SetClipOverride( false );
		} else if ( gameLocal.isClient ) {
			// A reliable override can precede the snapshot that reveals us.
			GetPhysics( )->SetContents( 0 );
		}
	}
	SetBlocked( GetPhysics( )->GetContents( ) != 0 );
}

void jkxUsable::SetClipOverride( bool absent ) {
	if ( clipOverride == absent ) {
		return;
	}
	clipOverride = absent;
	byte	 buffer[ 1 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( absent ? 1 : 0 );
	ServerSendInstanceEvent( EVENT_CLIP_OVERRIDE, &msg, false, -1 );
}

bool jkxUsable::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_CLIP_OVERRIDE ) {
		return idStaticEntity::ClientReceiveEvent( event, time, msg );
	}
	if ( !gameLocal.isClient ||
		 jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3MP ||
		 msg.GetRemainingReadBits( ) != 8 ) {
		return false;
	}
	const int absent = msg.ReadByte( );
	if ( absent != 0 && absent != 1 ) {
		return false;
	}
	clipOverride = absent != 0;
	if ( clipOverride ) {
		GetPhysics( )->SetContents( 0 );
	} else if ( !IsHidden( ) ) {
		// A physical return while already visible changes no snapshot
		// bits. Reapply the normal class-specific mask in that case.
		Show( );
	}
	return true;
}

void jkxUsable::WriteInitialState( const idMessageSender &sender, int clientNum ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	const idEntity *client = clientNum >= 0 && clientNum < MAX_CLIENTS ? gameLocal.entities[ clientNum ] : NULL;
	if ( !client && sender.GetChannelType( ) != CHANNEL_DEST_RELIABLE_REPEATER ) {
		return;
	}
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( jkxUsable::Type ) || !static_cast<jkxUsable *>( ent )->clipOverride ||
			 ( client && client->GetInstance( ) != ent->GetInstance( ) ) ) {
			continue;
		}
		byte	 buffer[ 32 ];
		idBitMsg msg;
		msg.Init( buffer, sizeof( buffer ) );
		msg.BeginWriting( );
		msg.WriteByte( GAME_RELIABLE_MESSAGE_EVENT );
		msg.WriteBits( gameLocal.GetSpawnId( ent ), 32 );
		msg.WriteByte( EVENT_CLIP_OVERRIDE );
		msg.WriteLong( gameLocal.time );
		msg.WriteBits( 1, idMath::BitsForInteger( MAX_EVENT_PARAM_SIZE ) );
		msg.WriteByteAlign( );
		msg.WriteByte( 1 );
		sender.Send( msg );
	}
}

void jkxUsable::Event_Activate( idEntity *activator ) {
	jkx::UseBrush( *this, activator );
}

void jkxUsable::Event_UsableThink( idEntity *activator ) {
	jkx::UsableThink( *this, activator );
}

void jkxUsable::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						float damageScale, int location ) {
	if ( gameLocal.isMultiplayer && jkx::IsUsableBrush( *this ) ) {
		// InitMover leaves func_usable at POS1. A shot may operate it again
		// after the wait expires, even when its authored health is just one.
		if ( fl.takedamage && !gameLocal.isClient && !gameLocal.mpGame.IsGameplayFrozen( ) ) {
			jkx::DamageUsable( *this, inflictor, attacker, false );
		}
		return;
	}
	idStaticEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxUsable::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	return jkx::DamageUsable( *this, attacker, attacker, false );
}

void jkxUsable::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	jkx::DamageUsable( *this, inflictor, attacker, true );
}

void jkxUsable::WriteToSnapshot( idBitMsgDelta &msg ) const {
	idStaticEntity::WriteToSnapshot( msg );
	msg.WriteBits( fl.usable, 1 );
	msg.WriteBits( IsUseInactive( ), 1 );
	msg.WriteLong( int( renderEntity.shaderParms[ 9 ] ) );
}

void jkxUsable::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idStaticEntity::ReadFromSnapshot( msg );
	jkx::SetBrushUse( *this, msg.ReadBits( 1 ) != 0 );
	spawnArgs.SetBool( "inactive", msg.ReadBits( 1 ) != 0 );
	const int frame = msg.ReadLong( );
	if ( frame != renderEntity.shaderParms[ 9 ] ) {
		SetShaderParm( 9, frame );
	}
}
