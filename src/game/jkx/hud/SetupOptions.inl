// Included inside namespace jkx by Setup.inl. A page may omit a control
// entirely even when the game DLL also serves a title that implements it.
static idCVar *SetupOptionCVar( int row ) {
	const bool arena   = gameLocal.isMultiplayer;
	const bool academy = gameLocal.gameTitle == GAME_JK3;
	if ( !arena && row >= 44 ) {
		const char *name = CampaignOptionName( row, academy, cvarSystem->GetCVarBool( "ui_iscensored" ) );
		return name ? cvarSystem->Find( name ) : nullptr;
	}
	switch ( row ) {
		case 36:
			return cvarSystem->Find( "r_gamma" );
		case 37:
			return cvarSystem->Find( "g_classicDynamicLights" );
		case 38:
			return arena ? nullptr : cvarSystem->Find( "cg_shadows" );
		case 39:
			return cvarSystem->Find( "g_decals" );
		case 40:
			return cvarSystem->Find( "image_anisotropy" );
		case 42:
		case 43:
			// Raven selects authored glow stages and flare surfaces. A
			// scene-wide bloom threshold cannot represent either switch.
			return nullptr;
		case 44:
			return cvarSystem->Find( "cg_drawCrosshair" );
		case 45:
			return cvarSystem->Find( "cg_drawCrosshairNames" );
		case 61:
		case 50:
			return cvarSystem->Find( "ui_disableWeaponSway" );
		case 55:
			return academy ? cvarSystem->Find( "cg_footsteps" ) : nullptr;
		case 56:
			return arena ? cvarSystem->Find( "cg_forceModel" ) : nullptr;
		case 57:
			return arena ? cvarSystem->Find( "cg_deferPlayers" ) : nullptr;
		case 58:
			return arena ? cvarSystem->Find( "cg_teamChatsOnly" ) : nullptr;
		case 59:
			// cg_simpleItems belongs to campaign pickups. The multiplayer
			// item renderer's icon style is g_simpleItems 1.
			return arena ? cvarSystem->Find( "g_simpleItems" ) : nullptr;
		case 60:
			return arena ? cvarSystem->Find( "cg_drawTeamOverlay" ) : nullptr;
		default:
			return nullptr;
	}
}

bool ReadSetupOption( int row, float &value ) {
	const idCVar *option = SetupOptionCVar( row );
	if ( !option ) {
		return false;
	}
	const int current = option->GetInteger( );
	if ( !gameLocal.isMultiplayer && row >= 44 ) {
		value = CampaignOptionValue( row, current );
		return true;
	}
	switch ( row ) {
		case 36:
			value = idMath::ClampFloat( 0.0f, 1.0f, ( option->GetFloat( ) - 0.5f ) / 2.5f );
			break;
		case 40: {
			// Native filtering starts at 1x. Both Academy slider minima
			// (0 in SP, 0.5 in MP) mean anisotropy is off.
			const float low = gameLocal.isMultiplayer ? 0.5f : 0.0f;
			value = current <= 1 ? 0.0f : gameLocal.gameTitle == GAME_JK2 ? 1.0f : ( current - low ) / ( 16.0f - low );
			break;
		}
		case 38:
		case 55:
			value = current;
			break;
		case 59:
			value = current == 1 ? 1.0f : 0.0f;
			break;
		default:
			value = current != 0 ? 1.0f : 0.0f;
			break;
	}
	return true;
}

bool SetSetupOption( int row, float value ) {
	idCVar *option = SetupOptionCVar( row );
	if ( !option || !std::isfinite( value ) ) {
		return false;
	}
	const float fraction = idMath::ClampFloat( 0.0f, 1.0f, value );
	if ( row == 36 ) {
		option->SetFloat( 0.5f + 2.5f * fraction );
		return true;
	}
	if ( row == 40 ) {
		// Outcast's GL_TextureMode sets 2x when enabled. Academy
		// provides a slider, rounded to the native sampler's precision.
		if ( gameLocal.gameTitle == GAME_JK2 ) {
			option->SetInteger( fraction >= 0.5f ? 2 : 1 );
		} else {
			// A step above 1x must reach the first enabled level even
			// when the slider starts at zero rather than one.
			const float low	  = gameLocal.isMultiplayer ? 0.5f : 0.0f;
			const float level = low + fraction * ( 16.0f - low );
			option->SetInteger( level <= 1.0f ? 1 : Max( 2, int( level + 0.5f ) ) );
		}
		return true;
	}
	if ( value < 0 || value > 6 || value != int( value ) ||
		 ( row == 38 ? value > 2 : !CampaignOptionAllowed( row, int( value ) ) ) ) {
		return false;
	}
	option->SetInteger( int( value ) );
	return true;
}
