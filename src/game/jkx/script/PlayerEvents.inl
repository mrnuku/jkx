void idPlayer::Event_SetActor( const char *field, float value ) {
	if ( !IsJK2ForceWorld( ) ) {
		Event_SetActorUnsupported( field, value );
		return;
	}
	if ( value == 0.0f || value == 1.0f ) {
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
	} else if ( value == 0.0f && GetGameTitle( ) == jkx::GAME_JK3 ) {
		// Academy initialization may clear these ranks. Positive ranks need executable powers.
		if ( idStr::Icmp( field, "SET_FORCE_ABSORB_LEVEL" ) == 0 ) {
			rankKey = "force_absorb_level";
		} else if ( idStr::Icmp( field, "SET_FORCE_DRAIN_LEVEL" ) == 0 ) {
			rankKey = "force_drain_level";
		} else if ( idStr::Icmp( field, "SET_FORCE_PROTECT_LEVEL" ) == 0 ) {
			rankKey = "force_protect_level";
		} else if ( idStr::Icmp( field, "SET_FORCE_RAGE_LEVEL" ) == 0 ) {
			rankKey = "force_rage_level";
		} else if ( idStr::Icmp( field, "SET_FORCE_SIGHT_LEVEL" ) == 0 ) {
			rankKey = "force_sight_level";
		}
	}
	if ( rankKey != NULL && value >= 0.0f && value <= 3.0f && value == float( int( value ) ) ) {
		spawnArgs.SetInt( rankKey, int( value ) );
		if ( value == 0.0f ) {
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
