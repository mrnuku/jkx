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
	if ( part == "menu" ) {
		return false;
	}
	const char *partsModel = choices->GetString( family + "/parts" );
	if ( *partsModel ) {
		if ( !part.Icmpn( "head_", 5 ) && part.Find( "|torso_" ) >= 0 && part.Find( "|lower_" ) >= 0 &&
			 strspn( part, "abcdefghijklmnopqrstuvwxyz0123456789_|" ) == size_t( part.Length( ) ) &&
			 part.Find( '|', part.Find( '|' ) + 1 ) == part.Last( '|' ) ) {
			part.Replace( "|", "_" );
			skin = declManager->FindSkin( "jk3/" + family + "/" + part, false );
		}
		// CG_RegisterClientModelname retries the same model's default skin.
		// All six retail Jedi siege skins are byte-identical to their defaults.
		if ( !skin ) {
			skin = declManager->FindSkin( "jk3/" + family + "/model_default_model_default_model_default", false );
		}
		if ( !skin ) {
			return false;
		}
		name = partsModel;
		tint = PlayerTintJK3MP( info, teamSkin );
	} else {
		const char *model = choices->GetString( family + "/" + part );
		if ( !*model ) {
			model = choices->GetString( family + "/default" );
		}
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
		} else if ( ( !academy && idStr::Icmp( suffix, "/default" ) ) || !idStr::Icmp( suffix, "/menu" ) ) {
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

static const idDeclModelDef *PlayerRigMP( const idDeclModelDef &current, const char *name, bool academy ) {
	const idDeclModelDef *next =
		static_cast<const idDeclModelDef *>( declManager->FindType( DECL_MODELDEF, name, false ) );
	if ( !next || !next->ModelHandle( ) || current.NumJoints( ) != next->NumJoints( ) ||
		 jkx::IncompatibleJoint( current, *next ) >= 0 ) {
		return NULL;
	}
	// CG_RegisterClientModelname needs both hands and the lumbar footstep
	// reference. Outcast's exported rig has a left hand but no second hilt tag.
	const char *bones[] = { "model_root",
							"upper_lumbar",
							"cranium",
							"Motion",
							"lower_lumbar",
							"rhang_tag_bone",
							academy ? "lhang_tag_bone" : "lhand" };
	for ( const char *bone : bones ) {
		if ( !next->FindJoint( bone ) ) {
			gameLocal.Warning( "Multiplayer model %s lacks %s", name, bone );
			return NULL;
		}
	}
	// Check the converted player's actual clips. GetAnim(name) can consume
	// a random draw when several aliases share a name.
	const char *clips[] = { "BOTH_STAND1", "BOTH_STAND2",	"BOTH_RUN1",
							"BOTH_WALK1",  "BOTH_A1_T__B_", academy ? "death" : "BOTH_DEATH1" };
	for ( const char *clip : clips ) {
		if ( !next->GetAnim( next->GetSpecificAnim( clip ) ) ) {
			gameLocal.Warning( "Multiplayer model %s lacks %s", name, clip );
			return NULL;
		}
	}
	return next;
}

void jkxMultiplayerPlayer::SetupGameModelMP( bool forceReload ) {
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
	const idDict *voice		  = gameLocal.FindEntityDefDict( voiceName, false );
	idVec3		  currentTint;
	GetColor( currentTint );
	if ( !idStr::Icmp( current->GetName( ), name ) && voice &&
		 !idStr::Icmp( voice->GetString( "snd_death" ), spawnArgs.GetString( "snd_death" ) ) &&
		 ( !parts || ( GetSkin( ) == parts && currentTint == tint ) ) ) {
		return;
	}
	const idDeclModelDef *next = PlayerRigMP( *current, name, academy );
	if ( !voice || !next ) {
		// Retry once, preserving team identity. Never tear down a working
		// animator if the fallback assets themselves are unavailable.
		gameLocal.Warning( "Unsupported multiplayer model %s, retrying Kyle", name.c_str( ) );
		name  = idStr( academy ? "mp3bot_kyle_" : "mpbot_kyle_" ) + ( teamSkin ? teamSkin : "default" ) + "_model";
		voice = gameLocal.FindEntityDefDict( academy ? "voice_player_bot_jk3_Kyle_Katarn" : "voice_player_bot_Kyle",
											 false );
		next  = PlayerRigMP( *current, name, academy );
		if ( !voice || !next ) {
			return;
		}
		parts = NULL;
		tint.Set( 1, 1, 1 );
	}
	if ( idStr::Icmp( current->GetName( ), name ) ) {
		// CG_NewClientInfo carries the active pose through a live appearance
		// change. Spawn, spectator transitions and stale snapshots own a reset.
		const bool				preserve = !forceReload && !spectating && health > 0 && weapon;
		idAnimator::modelPose_t pose;
		if ( preserve ) {
			GetAnimator( )->CaptureModelPose( pose );
		}
		spawnArgs.Set( "model", name );
		SetModel( name );
		if ( preserve ) {
			// PlayerRigMP verified joint indices. Keep the existing weapon
			// binding and its effects, including an independently flying saber.
			const int restored = GetAnimator( )->RestoreModelPose( pose );
			if ( d_predictionLog.GetBool( ) ) {
				const idAnimatedEntity *world = GetWeaponWorldModel( );
				const jointHandle_t		hand  = GetAnimator( )->GetJointHandle( spawnArgs.GetString( "weapon_joint" ) );
				const bool				bound =
					world && hand != INVALID_JOINT && world->GetBindMaster( ) == this && world->GetBindJoint( ) == hand;
				const idAnimBlend *legs = GetAnimator( )->CurrentAnim( ANIMCHANNEL_LEGS );
				gameLocal.Printf( "JKX_PLAYER_SWAP slot=%d model=%s restored=%d bound=%d legs=%s before=%d after=%d\n",
								  entityNumber, name.c_str( ), restored, int( bound ), legs->AnimFullName( ),
								  pose[ ANIMCHANNEL_LEGS ][ 0 ].GetStartTime( ), legs->GetStartTime( ) );
			}
		}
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
