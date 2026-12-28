// Copyright (C) 2026 JKX
// The player outlives the weapon being put away. Keep the two PM_Weapon
// phases here so changing the requested slot never restarts the drop.
bool idPlayer::WeaponDropping( ) const {
	return weaponSwitch.phase == jkx::weaponSwitchPhase_t::Drop;
}

bool idPlayer::WeaponRaising( ) const {
	return weaponSwitch.phase == jkx::weaponSwitchPhase_t::Raise;
}

void idPlayer::StoreWeaponSwitch( ) {
	if ( gameLocal.isMultiplayer ) {
		return;
	}
	// The campaign saves the player dictionary, but only the saber saves
	// its own weapon thread. Both kinds must resume the same clock.
	if ( WeaponDropping( ) || WeaponRaising( ) ) {
		spawnArgs.SetInt( "weapon_change_until", weaponSwitch.deadline );
		spawnArgs.SetBool( "weapon_change_raise", WeaponRaising( ) );
	} else {
		spawnArgs.Delete( "weapon_change_until" );
		spawnArgs.Delete( "weapon_change_raise" );
	}
}

void idPlayer::ResetWeaponSwitch( ) {
	weaponSwitch	 = { };
	weaponReadyFrame = -1;
	StoreWeaponSwitch( );
}

void idPlayer::RestoreWeaponSwitch( ) {
	weaponSwitch	 = { };
	weaponReadyFrame = -1;
	if ( gameLocal.isMultiplayer || currentWeapon < 0 || currentWeapon >= MAX_WEAPONS || idealWeapon < 0 ||
		 idealWeapon >= MAX_WEAPONS || !spawnArgs.FindKey( "weapon_change_until" ) ) {
		return;
	}
	weaponSwitch.deadline = spawnArgs.GetInt( "weapon_change_until" );
	weaponSwitch.phase =
		spawnArgs.GetBool( "weapon_change_raise" ) ? jkx::weaponSwitchPhase_t::Raise : jkx::weaponSwitchPhase_t::Drop;
}

bool idPlayer::UpdateWeaponSwitch( ) {
	if ( GetGameTitle( ) == jkx::TITLE_UNSET || currentWeapon < 0 ||
		 ( gameLocal.isMultiplayer && !IsType( jkxMultiplayerPlayer::Type ) ) ) {
		return false;
	}
	if ( gameLocal.isMultiplayer && currentWeapon == 2 && ( inventory.weapons & ( 1 << 2 ) ) &&
		 static_cast<jkxMultiplayerPlayer *>( this )->MustKeepSaberJK2MP( ) ) {
		idealWeapon = currentWeapon;
	}
	if ( !WeaponDropping( ) && !WeaponRaising( ) && currentWeapon == idealWeapon ) {
		return false;
	}
	// Weapon threads advance once per new frame. Replayed commands may
	// retarget the request but must not advance or restart presentation.
	if ( gameLocal.isClient && !gameLocal.isNewFrame ) {
		return true;
	}
	const bool saber = weapon->IsType( jkxWeaponSaber::Type );
	const bool carry = gameLocal.isMultiplayer || ( GetGameTitle( ) == jkx::GAME_JK2 && !saber );
	const int  now	 = gameLocal.time;
	const bool owned = idealWeapon >= 0 && idealWeapon < MAX_WEAPONS && ( inventory.weapons & ( 1 << idealWeapon ) );
	if ( WeaponDropping( ) ) {
		if ( weaponSwitch.FinishDrop( now, carry ) ) {
			// A pickup, disarm or second selection can change the command
			// before PM_FinishWeaponChange samples it. Never grant a lost slot.
			if ( !owned ) {
				idealWeapon = -1;
				SetWeapon( -1 );
				return true;
			}
			StoreWeaponSwitch( );
			SetWeapon( idealWeapon );
			// PM_FinishWeaponChange samples the final slot, not the original
			// request. Academy also resets the view on gun-to-gun changes.
			if ( !gameLocal.isMultiplayer && gameLocal.GetLocalPlayer( ) == this && !IsInVehicle( ) &&
				 !spawnArgs.GetBool( "script_player_locked" ) && !gameLocal.GetCamera( ) ) {
				const bool			academy	 = GetGameTitle( ) == jkx::GAME_JK3;
				const jkx::weapon_t equipped = jkxWeaponFire::Equipped( *this );
				if ( equipped == jkx::weapon_t::WP_SABER ) {
					if ( academy || cg_saberAutoThird.GetBool( ) ) {
						pm_thirdPerson.SetBool( true );
					}
				} else if ( equipped != jkx::weapon_t::WP_NONE && ( academy || saber ) && cg_gunAutoFirst.GetBool( ) ) {
					pm_thirdPerson.SetBool( false );
				}
			}
			weapon->Raise( );
		}
		return true;
	}
	if ( currentWeapon != idealWeapon && owned ) {
		if ( saber ) {
			const jkxSaberMoveController &moves = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( );
			if ( moves.Paired( ) || moves.Committed( ) || now < moves.LockWeaponUntil( ) ) {
				return true;
			}
		}
		if ( weaponSwitch.Begin( now, weapon->GetNextAttackTime( ), saber, carry ) ) {
			// PM_BeginWeaponChange advances the ring on drop, before the
			// destination can change again during the switch.
			if ( gameLocal.isMultiplayer ) {
				jkx::BotSoundEventMP( entityNumber, jkx::botSoundMP_t::Other );
			}
			if ( zoomed ) {
				Event_ZoomOut( );
			}
			if ( !gameLocal.isMultiplayer ) {
				spawnArgs.Delete( "disruptor_zoom" );
			}
			StoreWeaponSwitch( );
			weapon->PutAway( );
		}
		return true;
	}
	if ( WeaponRaising( ) ) {
		if ( weaponSwitch.Ready( now ) ) {
			// PM_Weapon returns after changing to idle. The next command
			// can attack, even if a held button spans the entire change.
			weaponReadyFrame = gameLocal.framenum;
			StoreWeaponSwitch( );
		}
		return true;
	}
	// Do not strand the player on an invalid pending request. A later
	// grant or snapshot supplies a fresh selection through the normal path.
	if ( currentWeapon != idealWeapon && !owned && ( inventory.weapons & ( 1 << currentWeapon ) ) ) {
		idealWeapon = currentWeapon;
		UpdateHudWeapon( );
	}
	return currentWeapon != idealWeapon;
}
