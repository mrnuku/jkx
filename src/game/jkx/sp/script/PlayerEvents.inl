#include "ForceOrders.h"
#include "Equipment.h"
#include "ScriptAnimation.h"
#include "../ItemData.h"
#include "../ItemFeedback.h"
#include "../../script/Movement.h"
#include "../../ai/Locomotion.h"

void idPlayer::Event_LookTarget( const char *target ) {
	if ( !IsJK2ForceWorld( ) || !target[ 0 ] ) {
		idThread::ReturnInt( 0 );
		return;
	}
	if ( !idStr::Icmp( target, "none" ) || !idStr::Icmp( target, "NULL" ) ) {
		spawnArgs.Delete( "scriptLookSpawnId" );
		spawnArgs.Delete( "lookTargetClearTime" );
		idThread::ReturnInt( 1 );
		return;
	}
	// Academy tries each name space in turn. An earlier script alias must
	// never steal a match from an authored targetname later in the map.
	const char *const keys[] = { "source_targetname", "source_script_targetname", "spawn_actor_alias" };
	const int		  count	 = GetGameTitle( ) == jkx::GAME_JK3 ? 3 : 1;
	for ( int key = 0; key < count; ++key ) {
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			idEntity *entity = gameLocal.entities[ i ];
			if ( entity && !idStr::Icmp( entity->spawnArgs.GetString( keys[ key ] ), target ) ) {
				spawnArgs.SetInt( "scriptLookSpawnId", gameLocal.GetSpawnId( entity ) );
				spawnArgs.Delete( "lookTargetClearTime" );
				idThread::ReturnInt( 1 );
				return;
			}
		}
	}
	idThread::ReturnInt( 0 );
}

void idPlayer::Event_ViewTarget( const char * ) {
	// Q3_SetViewTarget delegates to desired yaw and pitch. Both setters
	// require NPC state and leave a player's actual view unchanged.
	idThread::ReturnInt( 0 );
}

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
	if ( gameLocal.isMultiplayer ) {
		if ( !IsType( jkxMultiplayerPlayer::Type ) || spectating || jkxSaberMoveController::IsPaired( this ) ) {
			return false;
		}
		jkxMultiplayerPlayer &player = *static_cast<jkxMultiplayerPlayer *>( this );
		if ( !jkx::PlayScriptJK3MP( player, clip, torso, legs, player.RageActiveMP( ),
									player.ForceSpeedActive( gameLocal.time ) ) ) {
			return false;
		}
		player.SendScriptAnimationJK3MP( );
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

#include "ActorPolicy.h"

bool idPlayer::SetScriptActorValue( const char *field, float value ) {
	if ( jkx::SetScriptVelocity( *this, field, value ) ) {
		return true;
	}
	if ( !( value >= -2147483648.0f && value < 2147483648.0f ) ) {
		return false;
	}
	const int amount = int( value );
	if ( !idStr::Icmp( field, "SET_FORWARDMOVE" ) || !idStr::Icmp( field, "SET_RIGHTMOVE" ) ) {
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

bool idPlayer::SetScriptItemSP( int order ) {
	const char *counter = jkx::ScriptItemCounterSP( order );
	if ( !counter ) {
		return false;
	}
	int count = order == 2 || order == 4 ? spawnArgs.GetInt( counter ) : jkx::CountHoldableSP( *this, counter );
	// Q3_SetItem assigns optics to exactly one even if ordinary pickups
	// previously stacked. Outcast's initial binoculars are implicit.
	if ( jkx::ScriptItemLimitSP( order ) == 1 ) {
		for ( int i = inventory.items.Num( ) - 1; i >= 0 && count > 1; --i ) {
			const char *held = jkx::PlayerHoldableSP( *inventory.items[ i ] );
			if ( held && !idStr::Cmp( counter, held ) ) {
				RemoveInventoryItem( inventory.items[ i ] );
				--count;
			}
		}
	}
	if ( count >= jkx::ScriptItemLimitSP( order ) ) {
		return true;
	}
	// Use the same inv_* entries as campaign pickups for the datapad,
	// savegame and item-use commands. Deployables use their actor counters.
	static const char *const sources[] = { "item_binoculars", "item_bacta", "item_seeker", "item_la_goggles",
										   "item_sentry_gun" };
	idDict					 item;
	item.Set( "source_classname", sources[ order ] );
	if ( order == 0 ) {
		item.SetBool( "inv_binoculars", true );
	} else if ( order == 1 ) {
		item.SetBool( "inv_bacta", true );
		item.Set( "inv_name", "#str_981113" );
	} else if ( order == 3 ) {
		item.Set( "inv_name", "#str_981128" );
	}
	return GiveInventoryItem( &item, false );
}

bool idPlayer::SetScriptWeaponSP( int order ) {
	rvVehicle *ride	 = GetVehicleController( ).GetVehicle( );
	const bool rider = GetGameTitle( ) == jkx::GAME_JK3 && ride && ride->IsType( jkxMount::Type ) &&
					   ride->spawnArgs.FindKey( "riderWeapon" );
	if ( order == -1 || order == 0 ) {
		if ( order == -1 ) {
			jkx::TossClientItems( *this, NULL, jkx::HL_NONE, "" );
		}
		// Q3_SetWeapon selects WP_NONE without WP_DropWeapon's inventory
		// subtraction. A later selection can still use the player's reserve.
		if ( rider ) {
			ride->spawnArgs.SetInt( "riderWeapon", 0 );
			ride->spawnArgs.Delete( "riderRequested" );
			ride->spawnArgs.Delete( "riderSwitching" );
			ResetWeaponSwitch( );
		}
		UnequipSP( );
		return true;
	}
	const jkx::weapon_t kind = jkx::ScriptWeaponSP( order );
	const char		   *name = jkx::GiveWeaponName( int( kind ) );
	const int			slot = name ? SlotForWeapon( name ) : -1;
	const idDict	   *definition = name ? gameLocal.FindEntityDefDict( name, false ) : NULL;
	if ( slot < 0 || !definition ) {
		return false;
	}
	const jkx::npcAmmo_t ammo = jkx::NPCAmmo( kind );
	if ( ammo.key ) {
		const int maximum = jkxWeaponFire::AmmoMaximumSP( *this, ammo.key, ammo.maximum );
		if ( !idStr::Icmp( ammo.key, "ammo_blaster" ) || !idStr::Icmp( ammo.key, "ammo_rocketlauncher" ) ) {
			const int index = inventory.AmmoIndexForAmmoClass( ammo.key );
			if ( index <= 0 || index >= MAX_AMMO ) {
				return false;
			}
			inventory.ammo[ index ] = maximum;
		} else {
			spawnArgs.SetInt( ammo.key, maximum );
		}
		spawnArgs.Delete( va( "balance_%s", ammo.key ) );
	} else if ( kind == jkx::weapon_t::WP_SABER || kind == jkx::weapon_t::WP_STUN_BATON ) {
		// AMMO_FORCE is separate from the player's current Force power.
		spawnArgs.SetInt( "ammo_force", jkxWeaponFire::AmmoMaximumSP( *this, "ammo_force", 100 ) );
	}
	inventory.weapons |= 1 << slot;
	inventory.ammoIndices[ slot ] = inventory.AmmoIndexForWeaponClass( name );
	if ( rider ) {
		// G_SetWeapon grants inventory first. CG_ChangeWeapon supplies a
		// selection to the next command, leaving drop/raise to PM_Weapon.
		if ( jkx::RiderRequestJK3SP( kind, spawnArgs.GetBool( "lock_player_weapons" ) ) ) {
			ride->spawnArgs.SetInt( "riderRequested", jkx::WeaponNumberJK3( kind ) );
			idealWeapon		 = slot;
			weaponSwitchTime = SetWeaponSelectTime( *this );
		}
	} else {
		idealWeapon = slot;
		SetWeapon( slot );
		weaponCatchup = false;
		weapon->SetReadyState( );
		definition = &weapon->spawnArgs;
	}
	UpdateHudWeapon( );
	const idDict *pickup = jkx::FindItemForWeaponSP( gameLocal.GameVariant( ), kind );
	if ( pickup ) {
		jkx::ItemFeedbackSP( *this, *pickup );
	}
	if ( hud ) {
		hud->SetStateString( "itemtext", common->GetLocalizedString( definition->GetString( "inv_name" ) ) );
		hud->SetStateString( "itemicon", jkxClassicHud::WeaponHudIcon( *definition ) );
		hud->SetStateInt( "pickup_until", gameLocal.time + 3000 );
		hud->HandleNamedEvent( "itemPickup" );
	}
	jkx::ScriptWeaponChangeSP( *this );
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
		if ( !idStr::Icmp( field, "SET_FORCE_PUSH_FAKE" ) ) {
			// Q3_Interface ignores the supplied boolean for a fake cast.
			ForceThrow( this, false, true );
			idThread::ReturnInt( 1 );
			return;
		}
		if ( jkx::SetThrowRequestJK3( spawnArgs, field, value ) ) {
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
