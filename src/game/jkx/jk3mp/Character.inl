// Academy ClientUserinfoChanged and SetupGameGhoul2Model. Network userinfo
// names a retail model, never a declaration or file supplied by the client.
#include "../mp/ai/Bot.h"

static idCVar modelJK3MP( "model", "kyle", CVAR_GAME | CVAR_ARCHIVE | CVAR_USERINFO, "Academy multiplayer model" );

static idStr PlayerBodyJK3MP( const char *request, const char *&skin ) {
	idStr	  model = request;
	const int slash = model.Find( '/' );
	if ( slash >= 0 ) {
		const char *suffix = model.c_str( ) + slash;
		if ( !idStr::Icmp( suffix, "/red" ) ) {
			skin = "red";
		} else if ( !idStr::Icmp( suffix, "/blue" ) ) {
			skin = "blue";
		} else if ( idStr::Icmp( suffix, "/default" ) ) {
			return jkxBot::PlayerDefinition( "Kyle Katarn" );
		}
		model.CapLength( slash );
	}
	const idDict *roster = gameLocal.FindEntityDefDict( "jk3mp_roster", false );
	if ( roster ) {
		for ( int i = 0; i < roster->GetInt( "count" ); ++i ) {
			const char	 *name	  = roster->GetString( va( "bot%d", i ) );
			const idDict *profile = jkxBot::FindProfile( name );
			if ( profile && !model.Icmp( profile->GetString( "bot_model" ) ) ) {
				return jkxBot::PlayerDefinition( name );
			}
		}
	}
	skin = NULL;
	return jkxBot::PlayerDefinition( "Kyle Katarn" );
}

void jkxMultiplayerPlayer::SetupGameModelJK3MP( ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ) {
		return;
	}
	const char *identity  = GetEntityDefName( );
	const bool	rosterBot = !idStr::Icmpn( identity, "player_bot_jk3_", 15 );
	if ( !rosterBot && idStr::Icmp( identity, "player_academy_mp" ) ) {
		return;
	}
	const idDict		 *info	  = GetUserInfo( );
	const idDeclModelDef *current = GetAnimator( )->ModelDef( );
	if ( ( !info && !rosterBot ) || !current ) {
		return;
	}
	const char *skin = NULL;
	const idStr body = rosterBot ? idStr( identity ) : PlayerBodyJK3MP( info->GetString( "model", "kyle" ), skin );
	// BG_ValidateSkinForTeam overrides a requested default or opposite skin.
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
		gameLocal.Warning( "Incomplete Academy model %s", name.c_str( ) );
		return;
	}
	for ( int joint = 0; joint < current->NumJoints( ); ++joint ) {
		if ( current->JointParents( )[ joint ] != next->JointParents( )[ joint ] ||
			 idStr::Icmp( current->GetJointName( joint ), next->GetJointName( joint ) ) ) {
			gameLocal.Warning( "Incompatible Academy model %s at joint %d", name.c_str( ), joint );
			return;
		}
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
