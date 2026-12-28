// Copyright (C) 2026 JKX
// Included by Player.cpp after both titles' loadout helpers.
void jkxMultiplayerPlayer::ApplySpecialForceMP( ) {
	const bool holocron	 = jkx::HolocronMP( );
	const bool academy	 = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool saberOnly = jkx::HasSetSaberOnly( ArenaWeaponMask( ), academy );
	for ( int i = 0; i < jkx::forceLoadout_t::Count; ++i ) {
		const int rank =
			holocron ? jkx::HolocronRankMP( i, holocronBits, saberOnly ) : jkx::MasterRankMP( i, isJediMaster );
		if ( spawnArgs.GetInt( forceKeysMP[ i ], "-1" ) != rank ) {
			spawnArgs.SetInt( forceKeysMP[ i ], rank );
		}
	}
}

void jkxMultiplayerPlayer::SelectHolocronMP( int power ) {
	if ( IsLocalClient( ) && !gameLocal.isRepeater && gameLocal.GetDemoState( ) != DEMO_PLAYING &&
		 jkx::SelectHolocronMP( power, false ) && ( holocronBits & ( 1 << power ) ) ) {
		cvarSystem->SetCVarString( "selectedForcePower", jkx::ForceBinding( power ).name );
	}
}

void jkxMultiplayerPlayer::SetHolocronsMP( int mask, int acquired ) {
	if ( !gameLocal.isServer || !jkx::HolocronMP( ) ) {
		return;
	}
	using fp		 = jkx::forceLoadout_t;
	const int added	 = mask & ~holocronBits;
	holocronBits	 = mask & ( ( 1 << fp::Count ) - 1 );
	acquiredHolocron = -1;
	// HolocronTouch leaves an active selection alone, even if the oldest
	// holocron is about to be ejected to make room for this one.
	if ( jkx::SelectHolocronMP( acquired, false ) && ( added & ( 1 << acquired ) ) ) {
		const idDict *info		= GetUserInfo( );
		const char	 *selection = IsLocalClient( ) ? cvarSystem->GetCVarString( "selectedForcePower" )
								  : info		   ? info->GetString( "selectedForcePower", "push" )
												   : "";
		const int	  power		= jkx::SelectedForceMP( selection );
		const bool active = ( power == fp::Speed && ForceSpeedActive( gameLocal.time ) ) ||
							( power == fp::See && predicted.seeingUntil ) ||
							( power == fp::Telepathy && jkx::TrickActiveMP( predicted.trickUntil, gameLocal.time ) ) ||
							( power == fp::Grip && predicted.gripUntil ) ||
							( power == fp::Lightning && predicted.lightningUntil ) ||
							( power == fp::Drain && predicted.drainUntil ) ||
							( power >= fp::Rage && predicted.enhancement.Active( ) == power );
		if ( jkx::SelectHolocronMP( acquired, active ) ) {
			acquiredHolocron = acquired;
			if ( !IsLocalClient( ) && info ) {
				GetUserInfo( )->Set( "selectedForcePower", jkx::ForceBinding( acquired ).name );
			}
			SelectHolocronMP( acquired );
		}
	}
	ApplySpecialForceMP( );
	StopIneligibleForceMP( );
	if ( !ForceRank( "force_sight_level" ) ) {
		predicted.seeingUntil = 0;
	}
	const int enhancement = predicted.enhancement.Active( );
	if ( enhancement && !ForceRank( forceKeysMP[ enhancement ] ) ) {
		predicted.enhancement.Stop( gameLocal.time );
	}
}

bool jkxMultiplayerPlayer::TakeMasterSaberMP( ) {
	if ( !gameLocal.isServer || !jkx::JediMasterMP( ) || isJediMaster || health <= 0 || spectating || wantSpectate ||
		 ( inventory.weapons & ( 1 << 2 ) ) || OperatingGun( ) || IsInVehicle( ) || !WeaponIsEnabled( ) ) {
		return false;
	}
	const int weapons = inventory.weapons;
	inventory.weapons = 1 << 2;
	isJediMaster	  = true;
	SelectWeapon( 2, false );
	if ( GetIdealWeapon( ) != 2 ) {
		isJediMaster	  = false;
		inventory.weapons = weapons;
		return false;
	}
	ApplySpecialForceMP( );
	health				 = Max( health, 200 );
	predicted.forcePower = Max( predicted.forcePower, 100 );
	if ( g_spawnInvulnerability.GetInteger( ) > 0 ) {
		invulnerableTimer =
			gameLocal.time + Min( g_spawnInvulnerability.GetInteger( ), idMath::INT_MAX - Max( gameLocal.time, 0 ) );
	}
	predicted.scope = { };
	spawnArgs.SetBool( "saber_active", true );
	ResetWeaponSwitch( );
	SetWeapon( 2 );
	if ( gameLocal.isListenServer ) {
		MasterCueMP( true );
	}
	return true;
}

void jkxMultiplayerPlayer::MasterCueMP( bool taking ) {
	if ( entityNumber != gameLocal.localClientNum || !jkx::JediMasterMP( ) ) {
		return;
	}
	// Raven's Academy release disabled the wasJediMaster assignment on
	// death. OpenJK restores that cue for the supported Jedi Master mode.
	const bool	academy = GetGameTitle( ) == jkx::GAME_JK3;
	const char *cue		= taking ? ( academy ? "music/jk3/goodsmall" : "music/jk2/goodsmall" )
								 : ( academy ? "music/jk3/badsmall" : "music/jk2/badsmall" );
	soundSystem->PlayShaderDirectly( SOUNDWORLD_GAME, cue );
	masterMusic.Start( gameLocal.time );
}

void jkxMultiplayerPlayer::UpdateMasterMusicMP( ) {
	if ( masterMusic.Update( gameLocal.time ) ) {
		const float db = idMath::ScaleToDb( masterMusic.level * 0.1f );
		soundSystem->FadeSoundClasses( SOUNDWORLD_GAME, SOUND_CLASS_MUSICAL, db, 0.0f );
	}
}

void jkxMultiplayerPlayer::ReleaseMasterSaberMP( bool death ) {
	if ( !gameLocal.isServer || !isJediMaster ) {
		return;
	}
	if ( death && gameLocal.isListenServer ) {
		MasterCueMP( false );
	}
	isJediMaster = false;
	ApplySpecialForceMP( );
	StopIneligibleForceMP( );
	predicted.seeingUntil = 0;
	predicted.enhancement.Stop( gameLocal.time );
}
