// Copyright (C) 2026 JKX
#include "../sp/script/ForceOrders.h"
#include "../jk3sp/force/HeldPowerRequest.h"
#include "../sp/script/ScriptAnimation.h"
#include "../sp/script/ActorPolicy.h"
#include "../jk3mp/script/ScriptPlayback.h"
#include "Movement.h"
#include "../ai/Locomotion.h"
#include "../weapon/WeaponSaber.h"
#include "../mp/Player.h"

bool idPlayer::PlayScriptAnimation( const char *clip, bool torso, bool legs ) {
	if ( gameLocal.isMultiplayer ) {
		if ( !IsType( jkxMultiplayerPlayer::Type ) || spectating || jkxSaberMoveController::IsPaired( this ) ) {
			return false;
		}
		jkxMultiplayerPlayer &player = *static_cast<jkxMultiplayerPlayer *>( this );
		bool				  poseChanged;
		if ( !jkx::PlayScriptJK3MP( player, clip, torso, legs, player.RageActiveMP( ),
									player.ForceSpeedActive( gameLocal.time ), &poseChanged ) ) {
			return false;
		}
		if ( poseChanged ) {
			player.SendScriptAnimationJK3MP( );
		}
		return true;
	}
	if ( !IsJK2ForceWorld( ) || health <= 0 || !spawnArgs.GetBool( "player_body" ) || !animator.ModelDef( ) ||
		 jkxSaberMoveController::IsPaired( this ) ) {
		return false;
	}
	const int animation = animator.GetAnim( clip );
	if ( !animation || !animator.GetAnim( animation ) || animator.AnimLength( animation ) <= 0 ) {
		gameLocal.Warning( "JKX_ANIMATION_UNAVAILABLE on '%s' (clip '%s')", GetName( ), clip );
		return false;
	}
	// Raven Q3_SetAnimUpper/Lower request RESTART, HOLD and OVERRIDE even on
	// the player. A protected Academy channel does not veto the other part.
	const jkx::animationHold_t hold = jkx::ReadAnimationHold( spawnArgs ).Pending( gameLocal.time );
	if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
		torso = torso && jkx::ScriptMayReplaceJK3( true, *animator.CurrentAnim( ANIMCHANNEL_TORSO ), hold.upper, clip );
		legs  = legs && jkx::ScriptMayReplaceJK3( true, *animator.CurrentAnim( ANIMCHANNEL_LEGS ), hold.lower, clip );
	}
	if ( ( !torso && !legs ) || ( torso && !animator.ModelDef( )->NumJointsOnChannel( ANIMCHANNEL_TORSO ) ) ||
		 ( legs && !animator.ModelDef( )->NumJointsOnChannel( ANIMCHANNEL_LEGS ) ) ) {
		return false;
	}
	// PM_SetAnimFinal tests the outgoing legs. Entering a scripted long leap
	// can use Speed. Only requests made from that pose lose compensation.
	const float timeScaleMod = jkx::GetTimeScaleMod( *this );
	const int	channel		 = legs ? ANIMCHANNEL_LEGS : ANIMCHANNEL_TORSO;
	animator.PlayAnim( channel, animation, gameLocal.time, 0 );
	idAnimBlend *pose = animator.CurrentAnim( channel );
	if ( pose->AnimNum( ) != animation ) {
		return false;
	}
	jkx::SetBodyPlaybackRate( animator, channel, animation, timeScaleMod );
	// The initial timer spans one pass. An explicit -1 may then keep the
	// authored loop running or keep a one-shot at its final pose.
	const int duration = pose->GetEndTime( ) - gameLocal.time;
	if ( pose->Anim( )->UsesAuthoredLoop( ) ) {
		pose->SetCycleCount( -1 );
	}
	if ( torso && legs ) {
		animator.SyncAnimChannels( ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS, gameLocal.time, 0 );
		animator.CurrentAnim( ANIMCHANNEL_TORSO )->AllowFrameCommands( false );
	}
	const bool accepted = SetScriptAnimHold( torso, legs, duration );
	return jkx::AssignAnimationTaskSP( spawnArgs, accepted, torso, legs, false );
}

bool idPlayer::SetScriptActorValue( const char *field, float value ) {
	if ( jkx::SetScriptVelocity( *this, field, value ) ) {
		return true;
	}
	if ( !( value >= -2147483648.0f && value < 2147483648.0f ) ) {
		return false;
	}
	const int amount = int( value );
	const bool unlock	 = !idStr::Icmp( field, "SET_LOCKYAW_OFF" );
	const bool automatic = !idStr::Icmp( field, "SET_LOCKYAW_AUTO" );
	if ( !gameLocal.isMultiplayer && ( unlock || automatic || !idStr::Icmp( field, "SET_LOCKYAW" ) ) ) {
		if ( ( ( unlock || automatic ) && value != 0.0f ) || value < -360000.0f || value > 360000.0f ) {
			return false;
		}
		const jkx::legYawLockSP_t lock = jkx::ScriptLegYawSP( unlock, automatic, value, viewAngles.yaw );
		if ( lock.locked ) {
			spawnArgs.SetFloat( "lock_yaw", idMath::AngleNormalize180( lock.yaw ) );
		} else {
			spawnArgs.Delete( "lock_yaw" );
		}
	} else if ( !idStr::Icmp( field, "SET_FORWARDMOVE" ) || !idStr::Icmp( field, "SET_RIGHTMOVE" ) ) {
		if ( !gameLocal.isMultiplayer ) {
			const char *key = !idStr::Icmp( field, "SET_FORWARDMOVE" ) ? "forced_forwardmove" : "forced_rightmove";
			spawnArgs.SetInt( key, jkx::ScriptCommandByte( amount ) );
		}
	} else if ( !idStr::Icmp( field, "SET_ARMOR" ) ) {
		inventory.armor = jkx::ScriptVital( amount, inventory.maxHealth, true, true );
	} else if ( !idStr::Icmp( field, "SET_HEALTH" ) ) {
		health = jkx::ScriptVital( amount, inventory.maxHealth, true, false );
		if ( health == 0 && gameLocal.isMultiplayer ) {
			// Academy MP invokes player_die directly, bypassing normal damage
			// protection. A spectator is left alive with a single point.
			health = 1;
			if ( !spectating ) {
				godmode = false;
				health	= -999;
				Killed( this, this, 100000, vec3_origin, INVALID_JOINT );
			}
		} else if ( health == 0 ) {
			// Campaign SET_HEALTH simulates death without the ordinary
			// damage callbacks. Hologram training keeps its scripts running.
			physicsObj.SetMovementType( PM_DEAD );
			minRespawnTime = gameLocal.time + 2000;
			idStr mapName;
			gameLocal.mapFileNameStripped.ExtractFileName( mapName );
			if ( idStr::Icmpn( mapName, "_holo", 5 ) ) {
				gameLocal.world->spawnArgs.SetBool( "stop_icarus", true );
			}
		}
	} else if ( !idStr::Icmp( field, "SET_GRAVITY" ) ) {
		// In the arena only NPCs retain the override on the next command.
		if ( !gameLocal.isMultiplayer ) {
			spawnArgs.SetInt( "target_gravity", amount );
		}
		GetPhysics( )->SetGravity( idVec3( 0, 0, -float( amount ) ) );
	} else if ( !idStr::Icmp( field, "SET_FRICTION" ) ) {
		if ( !gameLocal.isMultiplayer ) {
			spawnArgs.SetInt( "target_friction", amount );
		}
	} else {
		return false;
	}
	return true;
}

void idPlayer::Event_SetActor( const char *field, float value ) {
	if ( gameLocal.isMultiplayer && jkx::ScriptHoldTaskJK3MP( *this, field ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !IsJK2ForceWorld( ) ) {
		Event_SetActorUnsupported( field, value );
		return;
	}
	if ( !gameLocal.isMultiplayer && ( !idStr::Icmp( field, "SET_WEAPON" ) || !idStr::Icmp( field, "SET_ITEM" ) ) ) {
		const bool valid = value >= -1 && value <= 100 + int( jkx::weapon_t::WP_BOT_LASER ) && value == int( value );
		idThread::ReturnInt( valid && ( !idStr::Icmp( field, "SET_WEAPON" ) ? SetScriptWeaponSP( int( value ) )
																			: SetScriptItemSP( int( value ) ) ) );
		return;
	}
	if ( SetScriptFace( field, value ) ) {
		idThread::ReturnInt( 1 );
		return;
	}
	if ( !idStr::Icmp( field, "SET_ANIM_HOLDTIME_LOWER" ) || !idStr::Icmp( field, "SET_ANIM_HOLDTIME_UPPER" ) ||
		 !idStr::Icmp( field, "SET_ANIM_HOLDTIME_BOTH" ) ) {
		const bool torso = idStr::Icmp( field, "SET_ANIM_HOLDTIME_LOWER" ) != 0;
		const bool legs	 = idStr::Icmp( field, "SET_ANIM_HOLDTIME_UPPER" ) != 0;
		const bool valid = ( value >= 0.0f && value <= 600000.0f ) || value == -1.0f;
		const bool accepted = valid && SetScriptAnimHold( torso, legs, int( value ) );
		idThread::ReturnInt(
			jkx::AssignAnimationTaskSP( spawnArgs, accepted, torso, legs, accepted && int( value ) != 0 ) );
		return;
	}
	if ( value == 0.0f || value == 1.0f ) {
		if ( idStr::Icmp( field, "SET_SABERACTIVE" ) == 0 ) {
			if ( ( !weapon || !weapon->IsType( jkxWeaponSaber::Type ) ) && health > 0 &&
				 jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) == jkx::gameVariant_t::JK3SP ) {
				// Raven's Academy Q3_SetSaberActive switches immediately, even at
				// startup. A queued switch would leave the next command on the old weapon.
				const int slot = GetWeaponIndex( "weapon_saber" );
				if ( slot >= 0 && slot < MAX_WEAPONS && ( inventory.weapons & ( 1u << slot ) ) &&
					 !idStr::Icmp( spawnArgs.GetString( va( "def_weapon%d", slot ) ), "weapon_saber" ) ) {
					idealWeapon = slot;
					SetWeapon( slot );
					weaponCatchup = false;
					weapon->SetReadyState( );
				}
			}
			idThread::ReturnInt( !gameLocal.isMultiplayer && weapon && weapon->IsType( jkxWeaponSaber::Type ) &&
								 static_cast<jkxWeaponSaber *>( weapon )->SetSaberActive( value != 0.0f ) );
			return;
		}
		if ( idStr::Icmp( field, "SET_NO_KNOCKBACK" ) == 0 ) {
			Event_SetScriptActorValue( field, value );
			return;
		}
		if ( idStr::Icmp( field, "SET_UNDYING" ) == 0 ) {
			spawnArgs.SetBool( "script_undying", value != 0.0f );
			idThread::ReturnInt( 1 );
			return;
		}
		if ( idStr::Icmp( field, "SET_INVINCIBLE" ) == 0 ) {
			spawnArgs.SetBool( "script_invincible", value != 0.0f );
			idThread::ReturnInt( 1 );
			return;
		}
		if ( idStr::Icmp( field, "SET_PLAYER_LOCKED" ) == 0 ) {
			spawnArgs.SetBool( "script_player_locked", value != 0.0f );
			physicsObj.SetLinearVelocity( vec3_zero );
			if ( value != 0.0f ) {
				StopFiring( );
			}
			idThread::ReturnInt( 1 );
			return;
		}
	}
	if ( jkx::AcademyForce( *this ) ) {
		if ( !idStr::Icmp( field, "SET_SABER2" ) && value == 0 ) {
			jkxWeaponSaber::RemoveScriptOffhandJK3( *this );
			idThread::ReturnInt( 1 );
			return;
		}
		if ( !idStr::Icmp( field, "SET_FORCE_PUSH_FAKE" ) ) {
			// Q3_Interface ignores the supplied boolean for a fake cast.
			ForceThrow( this, false, true );
			idThread::ReturnInt( 1 );
			return;
		}
		if ( jkx::SetThrowRequestJK3( spawnArgs, field, value ) || jkx::SetHeldPowerRequestJK3( spawnArgs, field, value ) ) {
			idThread::ReturnInt( 1 );
			return;
		}
	}
	const char *rankKey = jkx::ForceRankSP( field, value, jkx::AcademyForce( *this ), false );
	if ( rankKey ) {
		// Academy disables the datapad update in Q3_SetForcePowerLevel.
		// Outcast selects the first new rank when opening the Force page.
		if ( GetGameTitle( ) == jkx::GAME_JK2 && value > 0 && value > spawnArgs.GetInt( rankKey ) &&
			 jkxClassicHud::ClassicHudActive( ) ) {
			if ( !spawnArgs.FindKey( "datapad_power_update" ) ) {
				spawnArgs.Set( "datapad_power_update", rankKey );
			}
			spawnArgs.SetBool( "pending_objective_notice", true );
			UpdateObjectiveNotice( *this );
		}
		jkx::WriteForceRankSP( spawnArgs, field, rankKey, int( value ) );
		if ( !idStr::Cmp( rankKey, "saber_offense" ) && value > 0.0f && ( inventory.weapons & ( 1u << IMPULSE_2 ) ) ) {
			const int baton = GetWeaponIndex( "weapon_baton" );
			if ( baton > 0 ) {
				inventory.weapons &= ~( 1 << baton );
			}
		}
		if ( value == 0.0f ) {
			for ( int i = 0; i < int( jkx::campaignPower_t::Count ); ++i ) {
				if ( !idStr::Icmp( rankKey, jkx::campaignPowers[ i ].level ) ) {
					jkx::ForcePowerStopJK3( *this, jkx::campaignPower_t( i ) );
				}
			}
			if ( idStr::Cmp( rankKey, "force_speed_level" ) == 0 ) {
				spawnArgs.SetInt( "force_speed_until", 0 );
			} else if ( idStr::Cmp( rankKey, "force_heal_level" ) == 0 ) {
				spawnArgs.SetInt( "force_heal_remaining", 0 );
			} else if ( idStr::Cmp( rankKey, "force_grip_level" ) == 0 ) {
				StopJK2ForceGrip( );
			} else if ( idStr::Cmp( rankKey, "force_mindtrick_level" ) == 0 ) {
				ClearJK2MindTrick( );
			} else if ( idStr::Cmp( rankKey, "force_lightning_level" ) == 0 ) {
				spawnArgs.SetInt( "force_lightning_until", 0 );
			}
		}
	} else if ( SetScriptActorValue( field, value ) ) {
		idThread::ReturnInt( 1 );
		return;
	} else {
		Event_SetActorUnsupported( field, value );
		return;
	}
	idThread::ReturnInt( 1 );
}
