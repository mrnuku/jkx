// ClientUserinfoChanged and SetupGameGhoul2Model. Network userinfo
// names a retail model, never a declaration or file supplied by the client.
#include "../gamesys/Character.h"
#include "ai/Bot.h"

static idCVar modelMP( "model", "kyle", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO, "Multiplayer model" );
static idCVar teamModelMP( "team_model", "kyle", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO,
						   "Outcast multiplayer team model" );
static constexpr int tintFlagsMP = CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO | CVAR_INTEGER;
static idCVar		 redMP( "char_color_red", "255", tintFlagsMP, "Academy multiplayer red", 0, 255 );
static idCVar		 greenMP( "char_color_green", "255", tintFlagsMP, "Academy multiplayer green", 0, 255 );
static idCVar		 blueMP( "char_color_blue", "255", tintFlagsMP, "Academy multiplayer blue", 0, 255 );

static idVec3 PlayerTintJK3MP( const idDict &info, const char *teamSkin ) {
	// BG_ValidateSkinForTeam keeps all three Jedi parts and changes the tint instead.
	if ( teamSkin ) {
		return !idStr::Icmp( teamSkin, "red" ) ? idVec3( 1, 0, 0 ) : idVec3( 0, 0, 1 );
	}
	const int red	= idMath::ClampInt( 0, 255, info.GetInt( "char_color_red", "255" ) );
	const int green = idMath::ClampInt( 0, 255, info.GetInt( "char_color_green", "255" ) );
	const int blue	= idMath::ClampInt( 0, 255, info.GetInt( "char_color_blue", "255" ) );
	// ClientUserinfoChanged rejects excessively dark player colors.
	if ( red + green + blue < 100 ) {
		return idVec3( 1, 1, 1 );
	}
	return idVec3( red, green, blue ) / 255.0f;
}

static bool PlayerAppearanceJK3MP( const idDict &info, const char *teamSkin, idStr &name, idStr &voiceName,
								   const idDeclSkin *&skin, idVec3 &tint ) {
	const idDict *choices = gameLocal.FindEntityDefDict( "jk3mp_appearances", false );
	idStr		  request = info.GetString( "model" );
	if ( !choices || request.IsEmpty( ) || request.Length( ) >= 64 ) {
		return false;
	}
	request.ToLower( );
	const int	slash	   = request.Find( '/' );
	const idStr family	   = slash < 0 ? request : request.Left( slash );
	idStr		part	   = slash < 0 ? "default" : request.c_str( ) + slash + 1;
	const char *partsModel = choices->GetString( family + "/parts" );
	if ( *partsModel ) {
		if ( part == "default" ) {
			part = "model_default_model_default_model_default";
		} else if ( part.Icmpn( "head_", 5 ) || part.Find( "|torso_" ) < 0 || part.Find( "|lower_" ) < 0 ||
					strspn( part, "abcdefghijklmnopqrstuvwxyz0123456789_|" ) != size_t( part.Length( ) ) ||
					part.Find( '|', part.Find( '|' ) + 1 ) != part.Last( '|' ) ) {
			return false;
		}
		part.Replace( "|", "_" );
		skin = declManager->FindSkin( "jk3/" + family + "/" + part, false );
		if ( !skin ) {
			return false;
		}
		name = partsModel;
		tint = PlayerTintJK3MP( info, teamSkin );
	} else {
		const char *model = choices->GetString( family + "/" + part );
		if ( !*model ) {
			return false;
		}
		// The alternate skin's team meshes may belong to a roster profile.
		name = teamSkin ? "mp3bot_" + family + "_" + teamSkin + "_model" : idStr( model );
	}
	voiceName = "voice_player_bot_jk3_human_" + family;
	return true;
}

static idStr PlayerBodyMP( const char *request, const char *&skin ) {
	const bool	academy	 = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const char *fallback = academy ? "Kyle Katarn" : "Kyle";
	idStr	  model = request;
	const int slash = model.Find( '/' );
	if ( slash >= 0 && ( academy || idStr::Icmp( request + slash, "/default_mp" ) ) ) {
		const char *suffix = model.c_str( ) + slash;
		if ( !idStr::Icmp( suffix, "/red" ) ) {
			skin = "red";
		} else if ( !idStr::Icmp( suffix, "/blue" ) ) {
			skin = "blue";
		} else if ( idStr::Icmp( suffix, "/default" ) ) {
			return jkxBot::PlayerDefinition( fallback );
		}
		model.CapLength( slash );
	}
	const idDict *roster = gameLocal.FindEntityDefDict( academy ? "jk3mp_roster" : "jk2mp_roster", false );
	if ( roster ) {
		// Morgan's Outcast roster key includes the menu skin. Team colors
		// still select that character's model directory and voice profile.
		const idStr alternate = model + "/default_mp";
		for ( int i = 0; i < roster->GetInt( "count" ); ++i ) {
			const char	 *name	  = roster->GetString( va( "bot%d", i ) );
			const idDict *profile = jkxBot::FindProfile( name );
			if ( !profile ) {
				continue;
			}
			const char *candidate = profile->GetString( "bot_model" );
			if ( !model.Icmp( candidate ) || ( !academy && !alternate.Icmp( candidate ) ) ) {
				return jkxBot::PlayerDefinition( name );
			}
		}
	}
	skin = NULL;
	return jkxBot::PlayerDefinition( fallback );
}

void jkxMultiplayerPlayer::SetupGameModelMP( ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	const bool				 academy = variant == jkx::gameVariant_t::JK3MP;
	if ( !academy && variant != jkx::gameVariant_t::JK2MP ) {
		return;
	}
	const char *identity  = GetEntityDefName( );
	const bool	academyBot = !idStr::Icmpn( identity, "player_bot_jk3_", 15 );
	const bool	rosterBot  = !idStr::Icmpn( identity, "player_bot_", 11 ) && academyBot == academy;
	if ( !rosterBot && idStr::Icmp( identity, jkx::MultiplayerPlayerDefinition( variant ) ) ) {
		return;
	}
	const idDict		 *info	  = GetUserInfo( );
	const idDeclModelDef *current = GetAnimator( )->ModelDef( );
	if ( ( !info && !rosterBot ) || !current ) {
		return;
	}
	// ClientUserinfoChanged reads a separate team model only in Outcast.
	const char *teamSkin = NULL;
	// CG_RegisterClientModelname and BG_ValidateSkinForTeam override the requested skin.
	if ( gameLocal.gameType == GAME_TDM || gameLocal.gameType == GAME_CTF ) {
		if ( team == TEAM_MARINE ) {
			teamSkin = "red";
		} else if ( team == TEAM_STROGG ) {
			teamSkin = "blue";
		}
	}
	idStr			  name;
	idStr			  voiceName;
	const idDeclSkin *parts = NULL;
	idVec3			  tint( 1, 1, 1 );
	if ( rosterBot || !academy || !PlayerAppearanceJK3MP( *info, teamSkin, name, voiceName, parts, tint ) ) {
		const char	 *key		 = !academy && gameLocal.IsTeamGame( ) ? "team_model" : "model";
		const char	 *skin		 = NULL;
		const idStr	  body		 = rosterBot ? idStr( identity ) : PlayerBodyMP( info->GetString( key, "kyle" ), skin );
		const idDict *definition = gameLocal.FindEntityDefDict( body, false );
		if ( !definition ) {
			return;
		}
		name = definition->GetString( "model" );
		if ( teamSkin || skin ) {
			name.StripTrailing( "_default_mp_model" );
			name.StripTrailing( "_default_model" );
			name += "_";
			name += teamSkin ? teamSkin : skin;
			name += "_model";
		}
		voiceName = "voice_" + body;
	}
	const bool	  changeModel = idStr::Icmp( current->GetName( ), name ) != 0;
	const idDict *voice		  = gameLocal.FindEntityDefDict( voiceName, false );
	idVec3		  currentTint;
	GetColor( currentTint );
	if ( !changeModel && voice && !idStr::Icmp( voice->GetString( "snd_death" ), spawnArgs.GetString( "snd_death" ) ) &&
		 ( !parts || ( GetSkin( ) == parts && currentTint == tint ) ) ) {
		return;
	}
	const idDeclModelDef *next =
		static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, name, false ) );
	if ( !voice || !next || !next->ModelHandle( ) || current->NumJoints( ) != next->NumJoints( ) ) {
		gameLocal.Warning( "Incomplete multiplayer model %s", name.c_str( ) );
		return;
	}
	const int joint = jkx::IncompatibleJoint( *current, *next );
	if ( joint >= 0 ) {
		gameLocal.Warning( "Incompatible multiplayer model %s at joint %d", name.c_str( ), joint );
		return;
	}
	if ( changeModel ) {
		spawnArgs.Set( "model", name );
		SetModel( name );
	}
	if ( academy && !rosterBot ) {
		// Init and power-up expiry restore idPlayer's saved base skin each frame.
		spawnArgs.Set( "skin", parts ? parts->GetName( ) : "" );
		spawnArgs.SetVector( "char_color", tint * 255.0f );
		ApplyCharacterSkin( );
	}
	const idKeyValue *cue = NULL;
	while ( ( cue = voice->MatchPrefix( "snd_", cue ) ) != NULL ) {
		spawnArgs.Set( cue->GetKey( ), cue->GetValue( ) );
	}
	if ( d_predictionLog.GetBool( ) ) {
		if ( parts ) {
			GetColor( currentTint );
			gameLocal.Printf( "JKX_PLAYER_PARTS slot=%d skin=%s tint=%s\n", entityNumber, GetSkin( )->GetName( ),
							  ( currentTint * 255.0f ).ToString( 0 ) );
		}
		gameLocal.Printf( "JKX_PLAYER_BODY slot=%d model=%s voice=%s joints=%d\n", entityNumber,
						  GetAnimator( )->ModelDef( )->GetName( ), spawnArgs.GetString( "snd_death" ),
						  next->NumJoints( ) );
	}
}
