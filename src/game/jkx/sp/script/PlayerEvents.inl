#include "../../jk3sp/script/ForceRanks.h"
#include "ScriptAnimation.h"

void idPlayer::Event_PlayBodyAnim( const char *clip ) {
	idThread::ReturnInt( PlayScriptAnimation( clip, true, true ) );
}

void idPlayer::Event_PlayUpperAnim( const char *clip ) {
	idThread::ReturnInt( PlayScriptAnimation( clip, true, false ) );
}

void idPlayer::Event_PlayLowerAnim( const char *clip ) {
	idThread::ReturnInt( PlayScriptAnimation( clip, false, true ) );
}

void idPlayer::Event_HoldAnim( ) {
	idThread::ReturnInt( SetScriptAnimHold( true, true, -1 ) );
}

void idPlayer::Event_HoldUpperAnim( ) {
	idThread::ReturnInt( SetScriptAnimHold( true, false, -1 ) );
}

bool idPlayer::PlayScriptAnimation( const char *clip, bool torso, bool legs ) {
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
	const int channel = legs ? ANIMCHANNEL_LEGS : ANIMCHANNEL_TORSO;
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
	return SetScriptAnimHold( torso, legs, duration );
}

bool idPlayer::SetScriptAnimHold( bool torso, bool legs, int duration ) {
	if ( !IsJK2ForceWorld( ) || health <= 0 || !spawnArgs.GetBool( "player_body" ) || !animator.ModelDef( ) ||
		 jkxSaberMoveController::IsPaired( this ) ) {
		return false;
	}
	const int channels[] = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	for ( int channel : channels ) {
		if ( channel == ANIMCHANNEL_TORSO ? !torso : !legs ) {
			continue;
		}
		const char *key = channel == ANIMCHANNEL_TORSO ? "anim_hold_torso_clip" : "anim_hold_legs_clip";
		if ( duration ) {
			spawnArgs.Set( key, animator.CurrentAnim( channel )->AnimFullName( ) );
		} else {
			spawnArgs.Delete( key );
			if ( GetGameTitle( ) == jkx::GAME_JK3 ) {
				jkx::ReleaseScriptLock( animator, channel );
			}
		}
	}
	jkx::WriteAnimationHold( spawnArgs,
							 jkx::ReadAnimationHold( spawnArgs ).Set( gameLocal.time, duration, torso, legs ) );
	return true;
}

void idPlayer::UpdateScriptAnimation( ) {
	const jkx::animationHold_t hold	   = jkx::ReadAnimationHold( spawnArgs );
	jkx::animationHold_t	   pending = hold.Pending( gameLocal.time );
	const bool interrupted = health <= 0 || !animator.ModelDef( ) || jkxSaberMoveController::IsPaired( this );
	const int  channels[]  = { ANIMCHANNEL_TORSO, ANIMCHANNEL_LEGS };
	for ( int channel : channels ) {
		const bool	torso	 = channel == ANIMCHANNEL_TORSO;
		const char *key		 = torso ? "anim_hold_torso_clip" : "anim_hold_legs_clip";
		int		   &deadline = torso ? pending.upper : pending.lower;
		// Death, paired combat or another full-body owner may have replaced
		// the clip. Cancel the displaced wait without clearing its successor.
		if ( interrupted ||
			 idStr::Icmp( spawnArgs.GetString( key ), animator.CurrentAnim( channel )->AnimFullName( ) ) ) {
			deadline = 0;
		} else if ( ( torso ? hold.upper : hold.lower ) && !deadline && GetGameTitle( ) == jkx::GAME_JK3 ) {
			jkx::ReleaseScriptLock( animator, channel );
		}
		if ( !deadline ) {
			spawnArgs.Delete( key );
		}
	}
	if ( pending.Done( ) ) {
		spawnArgs.Delete( "anim_hold_until" );
		spawnArgs.Delete( "anim_hold_legs_until" );
		spawnArgs.Delete( "anim_hold_upper" );
	} else if ( pending.upper != hold.upper || pending.lower != hold.lower ) {
		jkx::WriteAnimationHold( spawnArgs, pending );
	}
}

void idPlayer::Event_SetActor( const char *field, float value ) {
	if ( !IsJK2ForceWorld( ) ) {
		Event_SetActorUnsupported( field, value );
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
		idThread::ReturnInt( valid && SetScriptAnimHold( torso, legs, int( value ) ) );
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
			fl.noknockback = value != 0.0f;
			idThread::ReturnInt( 1 );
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
	if ( idStr::Icmp( field, "SET_SABER_THROW" ) == 0 && value >= 0.0f && value <= 3.0f && value == int( value ) ) {
		spawnArgs.SetInt( "saber_throw", int( value ) );
		idThread::ReturnInt( 1 );
		return;
	}
	if ( idStr::Icmp( field, "SET_SABER_DEFENSE" ) == 0 &&
		 ( value >= 0.0f && value <= 3.0f && value == int( value ) ) ) {
		spawnArgs.SetInt( "saber_defense", int( value ) );
		idThread::ReturnInt( 1 );
		return;
	}
	if ( idStr::Icmp( field, "SET_SABER_OFFENSE" ) == 0 &&
		 ( value >= 0.0f && value <= 3.0f && value == int( value ) ) ) {
		spawnArgs.SetInt( "saber_offense", int( value ) );
		if ( value > 0.0f && ( inventory.weapons & ( 1u << IMPULSE_2 ) ) ) {
			const int baton = GetWeaponIndex( "weapon_baton" );
			if ( baton > 0 ) {
				inventory.weapons &= ~( 1 << baton );
			}
		}
		idThread::ReturnInt( 1 );
		return;
	}
	const char *rankKey = NULL;
	if ( idStr::Icmp( field, "SET_FORCE_JUMP_LEVEL" ) == 0 ) {
		rankKey = "force_jump_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_PUSH_LEVEL" ) == 0 ) {
		rankKey = "force_push_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_PULL_LEVEL" ) == 0 ) {
		rankKey = "force_pull_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_SPEED_LEVEL" ) == 0 ) {
		rankKey = "force_speed_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_HEAL_LEVEL" ) == 0 ) {
		rankKey = "force_heal_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_GRIP_LEVEL" ) == 0 ) {
		rankKey = "force_grip_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_MINDTRICK_LEVEL" ) == 0 ) {
		rankKey = "force_mindtrick_level";
	} else if ( idStr::Icmp( field, "SET_FORCE_LIGHTNING_LEVEL" ) == 0 ) {
		rankKey = "force_lightning_level";
	} else if ( jkx::AcademyForce( *this ) ) {
		rankKey = jkx::ForceRankJK3( field );
	}
	if ( rankKey != NULL && value >= 0.0f && value <= 3.0f && value == float( int( value ) ) ) {
		spawnArgs.SetInt( rankKey, int( value ) );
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
	} else if ( idStr::Icmp( field, "SET_ARMOR" ) == 0 && value >= 0.0f && value <= 65535.0f ) {
		Event_SetArmor( value );
	} else {
		Event_SetActorUnsupported( field, value );
		return;
	}
	idThread::ReturnInt( 1 );
}
