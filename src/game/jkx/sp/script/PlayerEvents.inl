// Copyright (C) 2026 JKX
#include "Equipment.h"
#include "ScriptAnimation.h"
#include "../ItemData.h"
#include "../ItemFeedback.h"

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
	const bool accepted = SetScriptAnimHold( true, true, -1 );
	idThread::ReturnInt( jkx::AssignAnimationTaskSP( spawnArgs, accepted, true, true, true ) );
}

void idPlayer::Event_HoldUpperAnim( ) {
	const bool accepted = SetScriptAnimHold( true, false, -1 );
	idThread::ReturnInt( jkx::AssignAnimationTaskSP( spawnArgs, accepted, true, false, true ) );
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

bool jkx::GrantSeatWeaponSP( idActor &actor, int order ) {
	const char *tag = ScriptSeatTagSP( order );
	if ( !tag || gameLocal.isMultiplayer ) {
		return false;
	}
	idPlayer *player = actor.IsType( idPlayer::Type ) ? static_cast<idPlayer *>( &actor ) : NULL;
	// Q3_SetWeapon / G_SetWeapon refill the receiver before CG_ChangeWeapon
	// checks the player's lock. NPC reserves are assigned 999 directly.
	actor.spawnArgs.SetInt( "ammo_emplaced",
							player ? jkxWeaponFire::AmmoMaximumSP( actor, "ammo_emplaced", 999 ) : 999 );
	// This is an assignment, not Add_Ammo. A previous negative pickup
	// must not reappear after the last of the granted rounds is fired.
	actor.spawnArgs.Delete( "balance_ammo_emplaced" );
	const bool locked = player && actor.spawnArgs.GetBool( "lock_player_weapons" );
	rvVehicle *ride	  = actor.GetVehicleController( ).GetVehicle( );
	const bool driver = ride && ride->IsType( jkxMount::Type ) && ride->spawnArgs.GetBool( "legacy_walker" ) &&
						ride->GetNumPositions( ) && ride->GetPosition( 0 )->GetDriver( ) == &actor;
	if ( ScriptWalkerRequestSP( order, driver, locked ) ) {
		// UpdateDriverATST samples the requested bank at drop completion.
		// Never reset its active barrel, shot deadline or switch phase here.
		ride->spawnArgs.SetBool( "sideGuns", order == int( scriptSeatWeapon_t::Side ) );
	}
	if ( player ) {
		if ( locked ) {
			LockedWeaponSpeechSP( *player, false );
		}
		const idDict *pickup = ItemRecordSP( GameVariant( actor.GetGameTitle( ), false ), "IT_WEAPON", tag );
		if ( pickup ) {
			ItemFeedbackSP( *player, *pickup );
		}
	}
	ScriptWeaponChangeSP( actor );
	return true;
}

bool idPlayer::SetScriptWeaponSP( int order ) {
	if ( jkx::ScriptSeatTagSP( order ) ) {
		return jkx::GrantSeatWeaponSP( *this, order );
	}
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
	const bool					 seat = ride && ( ride->IsType( jkxEmplaced::Type ) || ride->IsType( jkxMount::Type ) );
	const jkx::scriptSelection_t selection =
		jkx::ScriptSelectionSP( spawnArgs.GetBool( "lock_player_weapons" ), seat, rider, weapon != NULL );
	switch ( selection ) {
		case jkx::scriptSelection_t::Locked:
			jkx::LockedWeaponSpeechSP( *this, false );
			break;
		case jkx::scriptSelection_t::Seat:
			break;
		case jkx::scriptSelection_t::Rider:
			if ( !jkx::RiderRequestJK3SP( kind, false ) ) {
				break;
			}
			ride->spawnArgs.SetInt( "riderRequested", jkx::WeaponNumberJK3( kind ) );
			[[fallthrough]];
		case jkx::scriptSelection_t::Switch:
		case jkx::scriptSelection_t::Equip:
			// CG_ChangeWeapon supplies the next selection. A held weapon
			// still owns its attack, drop and raise deadlines in PM_Weapon.
			idealWeapon		 = slot;
			weaponSwitchTime = SetWeaponSelectTime( *this );
			if ( selection == jkx::scriptSelection_t::Equip ) {
				// There is no native weapon to advance the switch from WP_NONE.
				SetWeapon( slot );
				weaponCatchup = false;
				weapon->SetReadyState( );
				definition = &weapon->spawnArgs;
			}
			break;
	}
	UpdateHudWeapon( );
	const idDict *pickup = jkx::FindItemForWeaponSP( jkx::GameVariant( GetGameTitle( ), false ), kind );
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
