// Copyright (C) 2026 JKX
// Included inside namespace jkx in Controls.inl. Raven's s_volume is
// effects gain. Quake 4's identically named control is the master.
static idCVar *SetupSoundCVar( int row ) {
	switch ( row ) {
		case 6:
			return cvarSystem->Find( "s_effectsVolume" );
		case 7:
			return cvarSystem->Find( "s_musicVolume" );
		case 8:
			return gameLocal.GameVariant( ) == gameVariant_t::JK2MP ? nullptr : cvarSystem->Find( "s_dialogueVolume" );
		case 10:
			// OpenAL is the native mixer. Only switch the optional reverb
			// path, never change the selected device or enable muted sound.
			return soundSystem && cvarSystem->GetCVarBool( "s_useOpenAL" ) && !cvarSystem->GetCVarBool( "s_noSound" )
					   ? cvarSystem->Find( "s_useEAXReverb" )
					   : nullptr;
		default:
			// The software mixer's s_khz choices have no native equivalent.
			return nullptr;
	}
}

bool ReadSetupSound( int row, float &value ) {
	const idCVar *option = SetupSoundCVar( row );
	if ( !option ) {
		return false;
	}
	value = idMath::ClampFloat( 0.0f, 1.0f, option->GetFloat( ) );
	return true;
}

bool SetSetupSound( int row, float value ) {
	idCVar *option = SetupSoundCVar( row );
	if ( !option || !std::isfinite( value ) ) {
		return false;
	}
	if ( row != 10 ) {
		option->SetFloat( idMath::ClampFloat( 0.0f, 1.0f, value ) );
		return true;
	}
	const bool enable = value >= 0.5f;
	if ( enable != option->GetBool( ) ) {
		option->SetBool( enable );
		cmdSystem->BufferCommandText( CMD_EXEC_NOW, "s_restart" );
		if ( enable && soundSystem->IsEAXAvailable( ) != 1 ) {
			option->SetBool( false );
			return false;
		}
	}
	return true;
}
