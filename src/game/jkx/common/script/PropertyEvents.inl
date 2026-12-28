// Copyright (C) 2026 JKX
#include "../../sp/script/Allegiance.h"
#include "../../ai/NPC.h"
#include "../../sp/script/ForceOrders.h"
#include "../../sp/Inventory.h"
#include "../../sp/camera/Interface.h"
#include "../../sp/Spawn.h"
#include "../../entity/Placement.h"
#include "../../entity/TargetActions.h"
#include "../../entity/Train.h"
#include "../../entity/Usable.h"
#include "../../entity/IonCannon.h"
#include "../../sp/entity/BreakableBrush.h"
#include "../../jk3mp/ai/ActorState.h"
#include "../../mp/Player.h"

static bool CanSetUseProperty( const idEntity &receiver ) {
	return gameLocal.world && jkx::TargetScriptAuthority( gameLocal.GameVariant( ), gameLocal.isClient ) &&
		   ( !gameLocal.isMultiplayer || receiver.GetGameTitle( ) == jkx::GAME_JK3 );
}

void idEntity::Event_GetCount( ) {
	if ( !CanSetUseProperty( *this ) ) {
		idThread::ReturnFloat( 0.0f );
		return;
	}
	idThread::ReturnFloat( float( ScriptCount( spawnArgs ) ) );
}

void idEntity::Event_DamageEntity( float amount ) {
	if ( !gameLocal.world || gameLocal.isMultiplayer || gameLocal.CampaignTitle( ) != jkx::GAME_JK3 ||
		 !( amount >= -2147483648.0f && amount < 2147483648.0f ) ) {
		return;
	}
	// Academy SET_DAMAGEENTITY uses the receiver as both attacker and
	// inflictor. Keep its ordinary protection, pain and death callbacks.
	Damage( this, this, vec3_origin, "damage_script", float( int( amount ) ), INVALID_JOINT );
}

void idEntity::Event_SetActorUnsupported( const char *field, float value ) {
	if ( gameLocal.world && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		// Q3_Set warns for non-client ranks or NPC-only restrictions
		// on another receiver, but this synchronous SET still completes.
		const bool academy = gameLocal.CampaignTitle( ) == jkx::GAME_JK3;
		if ( academy && !idStr::Icmp( field, "SET_NO_PVS_CULL" ) ) {
			// Academy broadcasts the entity outside the player's PVS. In native
			// SP the entity is local, but its simulation can still go dormant.
			if ( value == 1.0f ) {
				if ( !spawnArgs.FindKey( "broadcast_previous_never_dormant" ) ) {
					spawnArgs.SetBool( "broadcast_previous_never_dormant", fl.neverDormant );
				}
				fl.neverDormant = true;
			} else if ( value == 0.0f && spawnArgs.FindKey( "broadcast_previous_never_dormant" ) ) {
				fl.neverDormant = spawnArgs.GetBool( "broadcast_previous_never_dormant" );
				spawnArgs.Delete( "broadcast_previous_never_dormant" );
			}
			idThread::ReturnInt( value == 0.0f || value == 1.0f );
			return;
		}
		if ( academy && !idStr::Icmp( field, "SET_RENDER_CULL_RADIUS" ) ) {
			if ( !( value >= 0.0f && value <= 65536.0f ) ) {
				idThread::ReturnInt( 0 );
				return;
			}
			spawnArgs.SetFloat( "render_cull_radius", value );
			UpdateVisuals( );
			idThread::ReturnInt( 1 );
			return;
		}
		const bool powerRequest = academy && ( !idStr::Icmp( field, "SET_FORCE_PUSH" ) ||
											   !idStr::Icmp( field, "SET_FORCE_PULL" ) ||
											   !idStr::Icmp( field, "SET_FORCE_GRIP" ) ||
											   !idStr::Icmp( field, "SET_FORCE_LIGHTNING" ) );
		if ( jkx::ForceRankSP( field, value, academy, false ) ||
			 ( ( value == 0 || value == 1 ) &&
			   ( !idStr::Icmp( field, "SET_MORELIGHT" ) || jkx::ScriptPowerFlagSP( field ) || powerRequest ) ) ) {
			gameLocal.Warning( "JKX_ACTOR_SET_REQUIRES_AI %s: '%s'", GetName( ), field );
			idThread::ReturnInt( 1 );
			return;
		}
		// Q3_SetEnemyTeam and Q3_SetLockedEnemy reject non-client and
		// non-NPC receivers respectively, but ICARUS still completes SET.
		const bool playerTeam = !idStr::Icmp( field, "SET_PLAYER_TEAM" );
		if ( ( playerTeam || !idStr::Icmp( field, "SET_ENEMY_TEAM" ) ) && value >= 0 && value <= 3 &&
			 value == int( value ) ) {
			if ( IsType( idActor::Type ) ) {
				jkx::SetScriptTeamSP( *static_cast<idActor *>( this ), playerTeam, int( value ) );
			}
			idThread::ReturnInt( 1 );
			return;
		}
		if ( !idStr::Icmp( field, "SET_LOCKED_ENEMY" ) && ( value == 0 || value == 1 ) ) {
			idThread::ReturnInt( 1 );
			return;
		}
	}
	// Q3_SetPlayerUsable applies to arbitrary receivers, including useable brushes.
	if ( !idStr::Icmp( field, "SET_PLAYER_USABLE" ) && ( value == 0 || value == 1 ) && CanSetUseProperty( *this ) ) {
		fl.usable = value != 0;
		idThread::ReturnInt( 1 );
		return;
	}
	gameLocal.Warning( "JKX_ACTOR_SET_REQUIRES_AI %s: '%s'", GetName( ), field );
	idThread::ReturnInt( 0 );
}

void idEntity::Event_LoopSound( const char *sample ) {
	if ( !ScriptReceiver( *this ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	const bool arena   = gameLocal.isMultiplayer;
	const int  channel = arena || ImportedBrush( *this ) ? scriptLoopChannel : SND_CHANNEL_AMBIENT;
	if ( !*sample || !idStr::Icmp( sample, "NULL" ) || !idStr::Icmp( sample, "NONE" ) ) {
		StopSound( channel, arena );
		spawnArgs.Delete( "scriptLoopSound" );
		idThread::ReturnInt( 1 );
		return;
	}
	const idSoundShader *shader = declManager->FindSound( sample, !arena );
	if ( !shader || ( arena && ( shader->IsImplicit( ) || !shader->GetParms( ) ||
								 !( shader->GetParms( )->soundShaderFlags & SSF_LOOPING ) ) ) ) {
		// Q3_SetLoopSound preserves the previous loop on lookup failure.
		gameLocal.Warning( "JKX_LOOP_SOUND_INVALID '%s' on '%s'", sample, GetName( ) );
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !arena || idStr::Icmp( sample, spawnArgs.GetString( "scriptLoopSound" ) ) ) {
		StartSoundShader( shader, channel, SSF_LOOPING, arena, NULL );
		if ( arena ) {
			// A dedicated server broadcasts before declining local playback.
			spawnArgs.Set( "scriptLoopSound", sample );
		}
	}
	idThread::ReturnInt( 1 );
}

#include "../../sp/Inventory.h"

void idEntity::Event_SecurityKey( const char *message ) {
	if ( gameLocal.CampaignTitle( ) != jkx::GAME_JK3 || !IsType( idActor::Type ) ) {
		gameLocal.Warning( "JKX SET_SECURITY_KEY requires a campaign actor on '%s'", GetName( ) );
		return;
	}
	if ( !message || !*message || !idStr::Icmp( message, "none" ) || !idStr::Icmp( message, "null" ) ) {
		// Academy Q3_GiveSecurityKey removes the actor's message, not every key.
		jkx::SecurityKeyTake( *static_cast<idActor *>( this ), spawnArgs.GetString( "message" ) );
		return;
	}
	// Q3_GiveSecurityKey sends cp to player zero before INV_SecurityKeyGive,
	// even when the recipient is an NPC or all of its slots are occupied.
	jkx::CenterPrintSP( "@SP_INGAME_YOU_TOOK_SECURITY_KEY" );
	jkx::SecurityKeyGive( *static_cast<idActor *>( this ), message );
}

void idEntity::Event_Objective( const char *id, int action ) {
	idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( player != NULL && player->SetObjective( id, action ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	gameLocal.Warning( "JKX_OBJECTIVE_INVALID on '%s' (objective '%s', action %d)", GetName( ), id, action );
	idThread::ReturnInt( 0 );
}

#include "../../sp/script/Invincibility.h"
#include "../../sp/Snapshot.h"
#include "../../sp/script/FramePolicy.h"

void idEntity::Event_FacingDone( ) {
	// Only NPCs have an asynchronous desired turn.
	idThread::ReturnInt( 1 );
}

static bool CampaignActivationNumber( const char *field ) {
	return !gameLocal.isMultiplayer &&
		   ( !idStr::Icmp( field, "SET_WAIT" ) || !idStr::Icmp( field, "SET_COUNT" ) ||
			 !idStr::Icmp( field, "SET_DELAYSCRIPTTIME" ) || !idStr::Icmp( field, "SET_MISSIONSTATUSTIME" ) );
}

void idEntity::Event_SetScriptActorValue( const char *field, float value ) {
	if ( !ScriptReceiver( *this ) || !( value >= -2147483648.0f && value < 2147483648.0f ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( CampaignActivationNumber( field ) ) {
		// CTaskManager::Get prints RANDOM with %f before Q3_Set chooses
		// atof, atoi or the signed increment rule for SET_COUNT.
		char text[ 64 ];
		idStr::snPrintf( text, sizeof( text ), "%f", double( value ) );
		Event_SetScriptField( field, text );
		return;
	}
	if ( gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_ENDFRAME" ) ) {
		int		  upper	 = spawnArgs.GetInt( "anim_task_upper" );
		int		  lower	 = spawnArgs.GetInt( "anim_task_lower" );
		const int serial = jkx::AssignFrameTaskJK3MP( spawnArgs.GetInt( "anim_task_serial" ), upper, lower );
		spawnArgs.SetInt( "anim_task_upper", upper );
		spawnArgs.SetInt( "anim_task_lower", lower );
		spawnArgs.SetInt( "anim_task_serial", serial );
		spawnArgs.SetInt( "anim_task_frame", serial );
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !idStr::Icmp( field, "SET_NOTARGET" ) ) {
		fl.notarget = value != 0.0f;
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !idStr::Icmp( field, "SET_NO_KNOCKBACK" ) ) {
		fl.noknockback = value != 0.0f;
		if ( !gameLocal.isMultiplayer && spawnArgs.FindKey( "jumpPreviousNoKnockback" ) ) {
			spawnArgs.SetBool( "jumpPreviousNoKnockback", fl.noknockback );
		}
		idThread::ReturnInt( 1 );
		return;
	}
	if ( gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_SABERACTIVE" ) ) {
		if ( IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( this )->ScriptSaberJK3MP( value != 0.0f );
		} else if ( IsType( jkxNPC::Type ) ) {
			static_cast<jkxNPC *>( this )->SaberActiveJK3MP( false, value != 0.0f );
		}
		// The order completes even if the command refused a toggle.
		idThread::ReturnInt( 1 );
		return;
	}
	if ( gameLocal.isMultiplayer && !idStr::Icmp( field, "SET_SCALE" ) ) {
		int percent;
		if ( !jkx::ScriptScaleJK3MP( value, percent ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		SetScriptScaleJK3MP( percent );
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !gameLocal.isMultiplayer ) {
		const bool enabled = value != 0.0f;
		const bool player  = IsType( idPlayer::Type );
		const bool npc	   = IsType( jkxNPC::Type );
		const bool client  = player || npc;
		bool	   handled = true;
		if ( !idStr::Icmp( field, "SET_INVINCIBLE" ) || !idStr::Icmp( field, "SET_FORCE_INVINCIBLE" ) ) {
			const bool force = !idStr::Icmp( field, "SET_FORCE_INVINCIBLE" );
			if ( force && client ) {
				jkx::SetForceInvincibleSP( spawnArgs, enabled );
			}
			if ( IsType( jkxBreakableBrush::Type ) && !force ) {
				// Raven changes only the brush spawn flag, not FL_GODMODE.
				const int flags = spawnArgs.GetInt( "q3_spawnflags" );
				spawnArgs.SetInt( "q3_spawnflags", enabled ? flags | 1 : flags & ~1 );
			} else if ( !force || client ) {
				spawnArgs.SetBool( player ? "script_invincible" : "actor_invincible", enabled );
			}
		} else if ( !idStr::Icmp( field, "SET_DMG_BY_HEAVY_WEAP_ONLY" ) ) {
			spawnArgs.SetBool( "heavy_weapon_only", enabled );
		} else if ( !idStr::Icmp( field, "SET_SHIELDED" ) ) {
			if ( IsType( jkxIonCannon::Type ) ) {
				const int flags = spawnArgs.GetInt( "spawnflags" );
				spawnArgs.SetInt( "spawnflags", enabled ? flags | 4 : flags & ~4 );
			} else {
				spawnArgs.SetBool( "sentry_shielded", enabled );
			}
		} else if ( !idStr::Icmp( field, "SET_NO_IMPACT_DAMAGE" ) ) {
			spawnArgs.SetBool( "no_impact_damage", enabled );
		} else if ( !idStr::Icmp( field, "SET_SHIELDS" ) ) {
			if ( npc ) {
				spawnArgs.SetBool( "npc_shields", enabled );
			}
		} else if ( !idStr::Icmp( field, "SET_DISMEMBERABLE" ) ) {
			if ( client ) {
				spawnArgs.SetBool( "dismembered", !enabled );
			}
		} else if ( !idStr::Icmp( field, "SET_VAMPIRE" ) ) {
			if ( client ) {
				spawnArgs.SetBool( "script_vampire", enabled );
				UpdateVisuals( );
			}
		} else {
			handled = false;
		}
		if ( handled ) {
			idThread::ReturnInt( 1 );
			return;
		}
	}
	if ( IsType( idPlayer::Type ) ) {
		idThread::ReturnInt( static_cast<idPlayer *>( this )->SetScriptActorValue( field, value ) );
		return;
	}
	if ( IsType( jkxNPC::Type ) ) {
		idThread::ReturnInt( static_cast<jkxNPC *>( this )->SetScriptActorValue( field, value ) );
		return;
	}
	if ( !idStr::Icmp( field, "SET_HEALTH" ) ) {
		health = Max( 0, int( value ) );
		if ( !gameLocal.isMultiplayer && health > spawnArgs.GetInt( "max_health", spawnArgs.GetString( "health" ) ) ) {
			spawnArgs.SetInt( "max_health", health );
		}
	} else if ( idStr::Icmp( field, "SET_GRAVITY" ) && idStr::Icmp( field, "SET_FRICTION" ) &&
				idStr::Icmp( field, "SET_ARMOR" ) && idStr::Icmp( field, "SET_FORWARDMOVE" ) &&
				idStr::Icmp( field, "SET_RIGHTMOVE" ) && idStr::Icmp( field, "SET_XVELOCITY" ) &&
				idStr::Icmp( field, "SET_YVELOCITY" ) && idStr::Icmp( field, "SET_ZVELOCITY" ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	// A non-client receiver ignores client-only fields but completes SET.
	idThread::ReturnInt( 1 );
}

static bool ScriptVectorInRange( const idVec3 &vector, float limit ) {
	for ( int i = 0; i < 3; ++i ) {
		if ( !( vector[ i ] >= -limit && vector[ i ] <= limit ) ) {
			return false;
		}
	}
	return true;
}

void idEntity::Event_SetScriptAngles( const idVec3 &angles ) {
	if ( !ScriptReceiver( *this ) || !ScriptVectorInRange( angles, 3600.0f ) ) {
		return;
	}
	const idAngles view( angles.x, angles.y, angles.z );
	if ( IsType( idPlayer::Type ) ) {
		static_cast<idPlayer *>( this )->SetViewAngles( view );
	} else if ( IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC *>( this )->SetScriptAngles( view );
	} else if ( IsType( jkxArenaModel::Type ) ) {
		static_cast<jkxArenaModel *>( this )->SetModelAngles( view );
	} else {
		SetAngles( view );
	}
}

static void RelocateScriptOwner( idEntity &owner, const idVec3 &position ) {
	jkx::ResetActorHistorySP( owner );
	if ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET && owner.IsType( idPlayer::Type ) ) {
		static_cast<idPlayer &>( owner ).ResetCampaignPoseSP( );
	}
	if ( owner.IsType( idActor::Type ) ) {
		jkxSaberMoveController::Discontinuity( static_cast<idActor &>( owner ) );
		if ( gameLocal.isMultiplayer && owner.IsType( idPlayer::Type ) ) {
			gameLocal.InvalidateMPLagCompensationHistory( owner.entityNumber );
		}
	}
	owner.SetOrigin( owner.GetLocalCoordinates( position ) );
	if ( owner.IsType( jkxNPC::Type ) ) {
		static_cast<jkxNPC &>( owner ).ClearPathAfterRelocation( );
	}
}

void idEntity::Event_SetScriptOrigin( const idVec3 &origin ) {
	if ( !ScriptReceiver( *this ) || !GetPhysics( ) || !ScriptVectorInRange( origin, 131072.0f ) ) {
		return;
	}
	// SET_ORIGIN uses G_SetOrigin, not the velocity-clearing Q3_SetOrigin.
	// Retail humanoid origins are at the waist. Props retain their authored pivot.
	idVec3 position = origin;
	if ( IsType( idActor::Type ) ) {
		position.z -= 24.0f;
	} else if ( IsType( jkxCinematicSpawner::Type ) ) {
		idVec3 previous;
		if ( spawnArgs.GetVector( "source_origin", NULL, previous ) ) {
			position += GetPhysics( )->GetOrigin( ) - previous;
		}
		spawnArgs.SetVector( "source_origin", origin );
	}
	RelocateScriptOwner( *this, position );
	if ( gameLocal.CampaignTitle( ) == jkx::GAME_JK3 && IsType( idPlayer::Type ) ) {
		const float height = position * -GetPhysics( )->GetGravityNormal( );
		spawnArgs.SetFloat( "fall_departure", height );
		if ( spawnArgs.FindKey( "jump_start_height" ) ) {
			spawnArgs.SetFloat( "jump_start_height", height );
		}
	}
}

void idEntity::Event_CopyScriptOrigin( const char *target ) {
	if ( !ScriptReceiver( *this ) || !*target || !GetPhysics( ) ) {
		return;
	}
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( !other || other->GetInstance( ) != GetInstance( ) || !other->GetPhysics( ) ||
			 idStr::Icmp( target, jkx::ScriptTargetName( *other ) ) ) {
			continue;
		}
		idVec3 position = ScriptCurrentOrigin( *other );
		// Q3_SetCopyOrigin uses Q3_SetOrigin. Lift client feet a unit and
		// hold input for 160ms without a kill box or surface snap.
		if ( IsType( idActor::Type ) ) {
			position.z -= 23.0f;
			GetPhysics( )->SetLinearVelocity( vec3_zero );
			if ( IsType( idPlayer::Type ) ) {
				static_cast<idPhysics_Player *>( static_cast<idPlayer *>( this )->GetPlayerPhysics( ) )
					->SetKnockBack( 160, true );
			} else {
				spawnArgs.SetInt( "dodgeMoveUntil", gameLocal.time + 160 );
			}
			Event_SetScriptAngles( ScriptCurrentAngles( *other ) );
		}
		RelocateScriptOwner( *this, position );
		return;
	}
}

static bool AdvanceRootFrameSP( idEntity &owner ) {
	idDict &args = owner.spawnArgs;
	idEntity   *part = jkx::BoundTrainModel( owner );
	idAnimator *body = part ? part->GetAnimator( ) : NULL;
	const int	anim = body ? body->GetAnim( "train_root" ) : 0;
	if ( anim ) {
		const int end = args.GetInt( "anim_end" );
		if ( args.GetInt( "anim_script_frame" ) != end ) {
			// Raven G_Animate assigns s.frame immediately. The root keeps
			// moving until a later sample completes the pending task.
			args.SetInt( "anim_script_frame", end );
			body->PlayAnim( ANIMCHANNEL_ALL, anim, gameLocal.time - args.GetInt( "anim_start" ) * 50, 0 );
			return true;
		}
		// GetFrameNumber reports one-based playback frames. Raven checks
		// sampled frame + 1 because the exclusive end is never displayed.
		const int sample = body->CurrentAnim( ANIMCHANNEL_ALL )->GetFrameNumber( gameLocal.time ) - 1;
		if ( !jkx::RootFrameCompleteSP( sample, end ) ) {
			return true;
		}
		const int		   last	  = Max( 0, end - 1 );
		const frameBlend_t freeze = { 0, last, last, 1.0f, 0.0f };
		body->SetFrame( ANIMCHANNEL_ALL, anim, freeze );
		return false;
	}
	gameLocal.Warning( "Train '%s' lost its animated model", owner.GetName( ) );
	return false;
}

void idEntity::Event_AdvanceModelFrame( ) {
	if ( !gameLocal.isMultiplayer && spawnArgs.GetInt( "root_frames" ) > 0 ) {
		if ( BrushFrameReceiver( *this ) ? renderEntity.shaderParms[ 8 ] != 0
										 : spawnArgs.GetBool( "script_shader_anim" ) ) {
			spawnArgs.SetBool( "anim_suspended", true );
		} else if ( AdvanceRootFrameSP( *this ) ) {
			PostEventMS( &EV_AdvanceModelFrame, 50 );
		} else {
			spawnArgs.SetBool( "anim_pending", false );
		}
		return;
	}
	const bool brush = BrushFrameReceiver( *this );
	if ( !brush && spawnArgs.GetBool( "autoanimate" ) ) {
		const int frames = spawnArgs.GetInt( "model_frames" );
		if ( frames > 1 && !spawnArgs.GetBool( "broken" ) ) {
			const int sample = jkx::FastModelFrameSP( gameLocal.time, frames );
			SetShaderParm( SHADERPARM_MD3_FRAME, sample );
			PostEventMS( &EV_AdvanceModelFrame, jkx::FastModelDelaySP( gameLocal.time ) );
		}
		return;
	}
	// G_Animate runs on nonclients, including brushes. MD3 uses parm 8
	// for the frame itself, while a brush uses it for EF_SHADER_ANIM.
	const int  channel = brush ? 9 : SHADERPARM_MD3_FRAME;
	const int  frame   = int( renderEntity.shaderParms[ channel ] );
	const bool shader  = brush ? renderEntity.shaderParms[ 8 ] != 0 : spawnArgs.GetBool( "script_shader_anim" );
	const jkx::modelFrameTickSP_t tick =
		jkx::ModelFrameTickSP( frame, spawnArgs.GetInt( "anim_start" ), spawnArgs.GetInt( "anim_end" ),
							   spawnArgs.GetBool( "loopAnim" ), shader );
	if ( tick.suspended ) {
		spawnArgs.SetBool( "anim_suspended", true );
		return;
	}
	if ( tick.complete && spawnArgs.GetBool( "anim_pending" ) ) {
		spawnArgs.SetBool( "anim_pending", false );
	}
	if ( frame == tick.frame ) {
		return;
	}
	SetShaderParm( channel, tick.frame );
	// G_Animate tests loopAnim on the tick *after* reaching the end.
	// Leave that interval available to script changes even on a one-shot.
	PostEventMS( &EV_AdvanceModelFrame, 50 );
}

static bool ShaderClockReceiver( const idEntity &entity ) {
	// Outcast reads EF_DISABLE_SHADER_ANIM only in CG_Mover. Academy
	// also checks it in CG_General. Beams reserve parm11 for their width.
	const idDict &args	= entity.spawnArgs;
	const char	 *model = args.GetString( "model" );
	if ( entity.IsType( idBeam::Type ) || entity.IsType( idActor::Type ) || !idStr::Icmp( model, "_beam" ) ||
		 !idStr::Icmp( model, "_conebeam" ) ) {
		return false;
	}
	const char *type = args.GetString( "source_classname", args.GetString( "source_class" ) );
	return entity.GetGameTitle( ) == jkx::GAME_JK3 || entity.IsType( idMover::Type ) ||
		   entity.IsType( idMover_Binary::Type ) || entity.IsType( idMover_Periodic::Type ) ||
		   entity.IsType( jkxUsable::Type ) || !idStr::Icmpn( type, "func_", 5 ) ||
		   ( entity.IsType( idStaticEntity::Type ) && args.GetBool( "shader_frames" ) );
}

void idEntity::Event_SetBrushFrame( int setMode, float value ) {
	const int  endFrame = spawnArgs.GetInt( "anim_end" );
	const bool root		= spawnArgs.GetInt( "root_frames" ) > 0;
	const int  frames	= spawnArgs.GetInt( root ? "root_frames" : "model_frames" );
	const bool model	= frames > 0;
	// Q3_SetStartFrame rejects client models, but the synchronous SET
	// still completes. Only SET_ENDFRAME owns an animation task here.
	if ( setMode == 3 && gameLocal.world && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET &&
		 IsType( idActor::Type ) ) {
		gameLocal.Warning( "JKX_STARTFRAME_REQUIRES_MODEL on '%s'", GetName( ) );
		idThread::ReturnInt( 1 );
		return;
	}
	if ( setMode == 1 || setMode == 4 || setMode == 5 ) {
		if ( !gameLocal.world || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ||
			 GetGameTitle( ) == jkx::TITLE_UNSET || ( value != 0 && value != 1 ) ) {
			idThread::ReturnInt( 0 );
			return;
		}
		if ( setMode == 1 ) {
			// Only brush materials reserve parm 8 for frame control. Retain
			// the script flag separately on MD3 and non-rendering receivers.
			const bool brush = BrushFrameReceiver( *this );
			if ( brush ) {
				SetShaderParm( 8, value );
			} else {
				spawnArgs.SetBool( "script_shader_anim", value != 0 );
			}
			// A USE can also change the manual brush frame between SETs.
			if ( value == 0 && ( model || brush ) &&
				 ( spawnArgs.GetBool( "anim_suspended" ) ||
				   ( brush && int( renderEntity.shaderParms[ 9 ] ) != endFrame ) ) ) {
				spawnArgs.Delete( "anim_suspended" );
				if ( !spawnArgs.GetBool( "broken" ) && !EventIsPosted( &EV_AdvanceModelFrame ) ) {
					PostEventMS( &EV_AdvanceModelFrame, 50 );
				}
			}
		} else if ( setMode == 4 ) {
			spawnArgs.SetBool( "script_disable_shader_anim", value != 0 );
			if ( ShaderClockReceiver( *this ) ) {
				SetShaderParm( jkx::SHADERPARM_DISABLE_SHADER_ANIM, value );
				// CG_Mover carries the same shaderTime through the model2 draw.
				if ( idEntity *modelPart = jkx::BoundTrainModel( *this ) ) {
					modelPart->SetShaderParm( jkx::SHADERPARM_DISABLE_SHADER_ANIM, value );
				}
			}
		} else if ( !IsType( idActor::Type ) ) {
			// Q3_SetLoopAnim changes only the flag. A stopped MD3 must
			// not restart, nor may this reset an existing frame deadline.
			spawnArgs.SetBool( "loopAnim", value != 0 );
		}
		idThread::ReturnInt( 1 );
		return;
	}
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 IsType( idActor::Type ) || IsType( idBeam::Type ) || ( !model && !spawnArgs.GetBool( "shader_frames" ) ) ||
		 !( value >= 0 && value <= 65535 ) || endFrame < 0 || endFrame > 65535 || setMode < 0 || setMode > 3 ||
		 ( model && !jkx::ModelFrameValidSP( setMode, value, frames, root ) ) ) {
		gameLocal.Warning( "JKX_BRUSH_FRAME_INVALID on '%s' (mode %d, value %g)", GetName( ), setMode, value );
		idThread::ReturnInt( 0 );
		return;
	}
	// EF_ANIM_ALLFAST bypasses G_Animate. SET still edits s.frame, but
	// CG_General displays the global clock rather than that field.
	const bool automatic = model && !root && spawnArgs.GetBool( "autoanimate" );
	const bool separate	 = automatic || root;
	const int channel = model ? SHADERPARM_MD3_FRAME : 9;
	if ( setMode == 2 ) {
		spawnArgs.SetInt( "anim_end", int( value ) );
	} else if ( setMode == 3 ) {
		spawnArgs.SetInt( "anim_start", int( value ) );
		if ( separate ) {
			spawnArgs.SetInt( "anim_script_frame", int( value ) );
		} else {
			SetShaderParm( channel, int( value ) );
		}
	} else {
		const int current =
			separate ? spawnArgs.GetInt( "anim_script_frame" ) : int( renderEntity.shaderParms[ channel ] );
		const int next = jkx::SetAnimFrame( current, spawnArgs.GetInt( "anim_start" ), endFrame, int( value ) );
		if ( separate ) {
			spawnArgs.SetInt( "anim_script_frame", next );
		} else {
			SetShaderParm( channel, next );
		}
	}
	if ( model || BrushFrameReceiver( *this ) ) {
		// Editing the range must not restart the frame clock or cancel a
		// pending completion when SET_ANIMFRAME seeks directly to the end.
		const bool advancing =
			!automatic && ( EventIsPosted( &EV_AdvanceModelFrame ) || spawnArgs.GetBool( "anim_suspended" ) );
		const int frame =
			separate ? spawnArgs.GetInt( "anim_script_frame" ) : int( renderEntity.shaderParms[ channel ] );
		const int end = spawnArgs.GetInt( "anim_end" );
		if ( setMode == 2 ) {
			// A replacement owns the new task. Keep the token exactly
			// representable in script floats across a save and restore.
			spawnArgs.SetInt( "anim_serial", ( spawnArgs.GetInt( "anim_serial" ) & 0x7fffff ) + 1 );
			spawnArgs.SetBool( "anim_pending", jkx::ModelFramePendingSP( frame, end, advancing ) );
		}
		if ( !automatic && !advancing && frame != end ) {
			PostEventMS( &EV_AdvanceModelFrame, 50 );
		}
	}
	idThread::ReturnInt( 1 );
}

void idEntity::Event_CrystalProperty( int property, float value ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ||
		 !( ( property == 0 && value >= -2147483648.0f && value < 2147483648.0f ) ||
			( property == 1 && spawnArgs.GetBool( "cinematic_crystal" ) && ( value == 0.0f || value == 1.0f ) ) ) ) {
		gameLocal.Warning( "JKX_CRYSTAL_PROPERTY_INVALID on '%s' (property %d, value %g)", GetName( ), property,
						   value );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( property == 0 ) {
		// Raven writes to integer entityState::scale; its MD3 renderer reads modelScale instead.
		spawnArgs.SetInt( "legacy_crystal_scale", int( value ) );
	} else {
		// The older crystal-specific callback also represents SET_INVISIBLE.
		Event_SetScriptInvisible( value );
		return;
	}
	idThread::ReturnInt( 1 );
}

// Both campaigns and Academy MP clear contents on hide. Revealing
// leaves solidity to SET_SOLID. Avoid idAI::Hide cancelling a movement task.
void idEntity::Event_SetScriptInvisible( float invisible ) {
	if ( !CanSetUseProperty( *this ) || !GetPhysics( ) || ( invisible != 0 && invisible != 1 ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	const int contents = GetPhysics( )->GetContents( );
	if ( IsType( idPlayer::Type ) ) {
		// Include the weapon's independently rendered world model.
		if ( gameLocal.isMultiplayer ) {
			spawnArgs.SetBool( "script_hidden", invisible != 0 );
		}
		if ( invisible ) {
			Hide( );
			spawnArgs.SetInt( "script_contents", 0 );
		} else {
			Show( );
		}
	} else if ( IsType( idActor::Type ) ) {
		idActor *actor = static_cast<idActor *>( this );
		if ( invisible ) {
			actor->idActor::Hide( );
		} else {
			actor->idActor::Show( );
		}
	} else if ( invisible ) {
		idEntity::Hide( );
	} else {
		idEntity::Show( );
	}
	jkx::SyncTrainVisibility( *this );
	GetPhysics( )->SetContents( invisible ? 0 : contents );
	idThread::ReturnInt( 1 );
}

// The campaigns and Academy MP use the same test for scripted placement.
// Multiplayer teleporter brushes use TeleportPlayer and do not wait here.
bool jkx::SpotWouldTelefrag2( idEntity &mover, const idVec3 &dest, int contents ) {
	if ( !contents ) {
		return false;
	}
	idPhysics	  *physics = mover.GetPhysics( );
	const idBounds bounds  = physics->GetAbsBounds( ).Translate( dest - physics->GetOrigin( ) );
	idEntity	  *touching[ MAX_GENTITIES ];
	const int	   count = gameLocal.EntitiesTouchingBounds( &mover, bounds, contents, touching, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *hit = touching[ i ];
		if ( jkx::BlocksPlacement( hit == &mover, contents, hit->GetPhysics( )->GetContents( ) ) ) {
			return true;
		}
	}
	return false;
}

static bool CanPlaceScriptOwner( idEntity &owner ) {
	return gameLocal.world && owner.GetPhysics( ) &&
		   jkx::ScriptPlacement( jkx::GameVariant( owner.GetGameTitle( ), gameLocal.isMultiplayer ),
								 gameLocal.isClient );
}

static bool ScriptVectorComponent( idEntity &owner, const char *source, float &value ) {
	if ( !idStr::Icmpn( source, "GET:", 4 ) ) {
		return ScriptComparisonValue( owner, source + 4, value );
	}
	if ( !idStr::Icmpn( source, "RANDOM:", 7 ) ) {
		float minimum, maximum;
		if ( sscanf( source + 7, "%f %f", &minimum, &maximum ) != 2 ) {
			return false;
		}
		value = minimum + gameLocal.random.RandomFloat( ) * ( maximum - minimum );
		return true;
	}
	char *end;
	value = strtof( source, &end );
	return end != source && !*end;
}

// A computed SET has to resolve its destination before sampling any of
// the value expressions. Use the same sample for a direct write or a worker.
static bool ComputedVectorOperand( idEntity &owner, char mode, const char *source, idVec3 &dest ) {
	if ( mode == 'L' ) {
		return ScriptVectorOperand( source, dest, false );
	}
	if ( mode == 'S' ) {
		idStr text;
		return ReadRegisterOperand( owner, source, SCRIPT_STRING, text ) && ScriptVectorOperand( text, dest, false );
	}
	if ( mode == 'O' || mode == 'A' ) {
		idEntity *marker = idThread::FindTag( source, &owner );
		if ( !marker || !marker->GetPhysics( ) ) {
			return false;
		}
		if ( mode == 'O' ) {
			dest = marker->GetPhysics( )->GetOrigin( );
		} else {
			const idAngles angles = marker->GetPhysics( )->GetAxis( ).ToAngles( );
			dest.Set( angles.pitch, angles.yaw, angles.roll );
		}
	} else if ( mode == 'X' ) {
		char text[ 128 ];
		if ( strlen( source ) >= sizeof( text ) ) {
			return false;
		}
		idStr::Copynz( text, source, sizeof( text ) );
		char *component = text;
		for ( int i = 0; i < 3; ++i ) {
			char *next = strchr( component, '|' );
			if ( ( next != NULL ) != ( i < 2 ) ) {
				return false;
			}
			if ( next ) {
				*next++ = '\0';
			}
			if ( !ScriptVectorComponent( owner, component, dest[ i ] ) ) {
				return false;
			}
			component = next;
		}
	} else {
		return false;
	}
	for ( int i = 0; i < 3; ++i ) {
		dest[ i ] = ScriptSetNumber( dest[ i ] );
	}
	return true;
}

void idEntity::Event_GetScriptVector( const char *x, const char *y, const char *z ) {
	// CTaskManager::Get consumes components left to right. A failed GET
	// stops later random draws. Blocked teleports keep this first sample.
	idVec3 dest;
	bool   valid = ScriptReceiver( *this );
	if ( valid && !*y && !*z ) {
		valid = ReadSpatialOperand( *this, x, dest, false );
	} else if ( valid && *y && !y[ 1 ] && !*z ) {
		valid = ComputedVectorOperand( *this, y[ 0 ], x, dest );
	} else if ( valid ) {
		const char *axes[ 3 ] = { x, y, z };
		for ( int i = 0; i < 3; ++i ) {
			if ( !ScriptVectorComponent( *this, axes[ i ], dest[ i ] ) ) {
				valid = false;
				break;
			}
			dest[ i ] = ScriptSetNumber( dest[ i ] );
		}
	}
	if ( !valid ) {
		// Script events return one vector. Reserve an out-of-world value for
		// failed GET so it cannot be confused with the valid world origin.
		dest.Set( 131073.0f, 0.0f, 0.0f );
	}
	idThread::ReturnVector( dest );
}

void idEntity::Event_TryTeleport( const idVec3 &origin ) {
	idPhysics *physics = GetPhysics( );
	if ( !CanPlaceScriptOwner( *this ) ) {
		idThread::ReturnInt( -1 );
		return;
	}
	// A missing or invalid GET skips SET without claiming a movement task.
	if ( !ScriptVectorInRange( origin, 131072.0f ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	// Q3_SetTeleportDest uses G_SetOrigin directly. SET_ORIGIN's Academy
	// fall-height reset and spawner pivot updates do not belong here.
	idVec3 dest = origin;
	if ( IsType( idActor::Type ) ) {
		dest.z -= 24.0f;
	}
	if ( jkx::SpotWouldTelefrag2( *this, dest, physics->GetContents( ) ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	RelocateScriptOwner( *this, dest );
	idThread::ReturnInt( 1 );
}

// Q3_SetSolid tests the requested body contents, not the old nonsolid mask.
// The script thread owns retries so cancellation cannot leave a delayed task.
static int TrySolid( idEntity &owner, bool retry ) {
	idPhysics *physics = owner.GetPhysics( );
	if ( !CanPlaceScriptOwner( owner ) ) {
		return -1;
	}
	if ( jkx::SpotWouldTelefrag2( owner, physics->GetOrigin( ), CONTENTS_BODY ) ) {
		return 0;
	}
	physics->SetContents( CONTENTS_BODY );
	if ( owner.IsType( idPlayer::Type ) ) {
		owner.spawnArgs.SetInt( "script_contents", CONTENTS_BODY );
	}
	const int mask = physics->GetClipMask( );
	// Academy MP writes the mask only on immediate success. SolidifyOwner
	// and the nonsolid branch never run the campaign NPC exception.
	const int updated = jkx::SolidClipMask( mask, CONTENTS_BODY, !gameLocal.isMultiplayer && owner.IsType( idAI::Type ),
											owner.spawnArgs.GetInt( "spawnflags" ), retry );
	if ( updated != mask ) {
		physics->SetClipMask( updated );
	}
	return 1;
}

void idEntity::Event_TrySolid( ) {
	idThread::ReturnInt( TrySolid( *this, false ) );
}

void idEntity::Event_RetrySolid( ) {
	idThread::ReturnInt( TrySolid( *this, true ) );
}

void idEntity::Event_MakeNonSolid( ) {
	if ( !CanPlaceScriptOwner( *this ) ) {
		idThread::ReturnInt( 0 );
		return;
	}
	// Q3_SetSolid retains projectile contact on a visible non-blocking model.
	const int contents = IsHidden( ) ? 0 : CONTENTS_CORPSE;
	GetPhysics( )->SetContents( contents );
	if ( IsType( idPlayer::Type ) ) {
		spawnArgs.SetInt( "script_contents", contents );
	}
	const int mask	  = GetPhysics( )->GetClipMask( );
	const int updated = jkx::NonSolidClipMask( mask, CONTENTS_BODY, !gameLocal.isMultiplayer && IsType( idAI::Type ),
											   spawnArgs.GetInt( "spawnflags" ) );
	if ( updated != mask ) {
		GetPhysics( )->SetClipMask( updated );
	}
	idThread::ReturnInt( 1 );
}

void idEntity::Event_SetBrushVisible( float value ) {
	if ( !CanSetUseProperty( *this ) || ( value != 0 && value != 1 ) ) {
		gameLocal.Warning( "JKX_BRUSH_VISIBILITY_INVALID on '%s' (value %g)", GetName( ), value );
		idThread::ReturnInt( 0 );
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		jkx::SetUsableVisibleJK3MP( *this, value != 0 );
		idThread::ReturnInt( 1 );
		return;
	}
	// A converted digit starts as a hidden idStaticEntity with no clip.
	// Retain the native paired visibility and clip for those aim controls.
	if ( GetGameTitle( ) == jkx::GAME_JK2 && spawnArgs.GetBool( "aim_use" ) && spawnArgs.GetBool( "shader_frames" ) &&
		 spawnArgs.GetBool( "hide" ) ) {
		if ( value == 1 ) {
			Show( );
		} else {
			Hide( );
		}
	} else if ( value == 1 ) {
		// Raven's Q3_SetFuncUsableVisible swaps overlapping animated surfaces
		// without toggling collision, firing targets or resetting shader frames.
		idEntity::Show( );
	} else {
		idEntity::Hide( );
	}
	idThread::ReturnInt( 1 );
}

void idEntity::Event_NavGoalUnsupported( const char *goalName ) {
	gameLocal.Warning( "JKX_NAVGOAL_REQUIRES_AI %s: '%s'", GetName( ), goalName );
	idThread::ReturnInt( -1 );
}
