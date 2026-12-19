// ClientUserinfoChanged and SetupGameGhoul2Model. Network userinfo
// names a retail model, never a declaration or file supplied by the client.
#include "../gamesys/Character.h"
#include "ai/Bot.h"

static idCVar modelMP( "model", "kyle", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO, "Multiplayer model" );
static idCVar teamModelMP( "team_model", "kyle", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO,
						   "Outcast multiplayer team model" );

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
	const char *key	 = !academy && gameLocal.IsTeamGame( ) ? "team_model" : "model";
	const char *skin = NULL;
	const idStr body = rosterBot ? idStr( identity ) : PlayerBodyMP( info->GetString( key, "kyle" ), skin );
	// CG_RegisterClientModelname and BG_ValidateSkinForTeam override the requested skin.
	if ( gameLocal.gameType == GAME_TDM || gameLocal.gameType == GAME_CTF ) {
		if ( team == TEAM_MARINE ) {
			skin = "red";
		} else if ( team == TEAM_STROGG ) {
			skin = "blue";
		}
	}
	const idDict *definition = gameLocal.FindEntityDefDict( body, false );
	if ( !definition ) {
		return;
	}
	idStr name = definition->GetString( "model" );
	if ( skin ) {
		name.StripTrailing( "_default_mp_model" );
		name.StripTrailing( "_default_model" );
		name += "_";
		name += skin;
		name += "_model";
	}
	if ( !idStr::Icmp( current->GetName( ), name ) ) {
		return;
	}
	const idDict		 *voice = gameLocal.FindEntityDefDict( va( "voice_%s", body.c_str( ) ), false );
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
	spawnArgs.Set( "model", name );
	SetModel( name );
	const idKeyValue *cue = NULL;
	while ( ( cue = voice->MatchPrefix( "snd_", cue ) ) != NULL ) {
		spawnArgs.Set( cue->GetKey( ), cue->GetValue( ) );
	}
	if ( d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_PLAYER_BODY slot=%d model=%s voice=%s joints=%d\n", entityNumber,
						  GetAnimator( )->ModelDef( )->GetName( ), spawnArgs.GetString( "snd_death" ),
						  next->NumJoints( ) );
	}
}
