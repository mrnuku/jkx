#include "ArenaVoice.h"

namespace jkx {
// Outcast's ui/menudef.h identifiers, including the five contextual taunts.
static const char *const outcastVoice[] = { "getflag",
											"offense",
											"defend",
											"defendflag",
											"patrol",
											"camp",
											"followme",
											"returnflag",
											"followflagcarrier",
											"yes",
											"no",
											"ongetflag",
											"onoffense",
											"ondefense",
											"onpatrol",
											"oncamp",
											"onfollow",
											"onfollowcarrier",
											"onreturnflag",
											"inposition",
											"ihaveflag",
											"baseattack",
											"enemyhasflag",
											"startleader",
											"stopleader",
											"trash",
											"whoisleader",
											"wantondefense",
											"wantonoffense",
											"kill_insult",
											"taunt",
											"death_insult",
											"kill_gauntlet",
											"praise" };

// Academy indexes bg_customSiegeSoundNames in all team games. Never accept
// arbitrary actor sound names, even if a modified client bypasses the command.
static const char *const academyVoice[] = {
	"att_attack",	"att_primary",	 "att_second",	  "def_guns",	 "def_position", "def_primary",
	"def_second",	"reply_coming",	 "reply_go",	  "reply_no",	 "reply_stay",	 "reply_yes",
	"req_assist",	"req_demo",		 "req_hvy",		  "req_medic",	 "req_sup",		 "req_tech",
	"spot_air",		"spot_defenses", "spot_emplaced", "spot_sniper", "spot_troops",	 "tac_cover",
	"tac_fallback", "tac_follow",	 "tac_hold",	  "tac_split",	 "tac_together" };

static_assert( MAX_CLIENTS <= 64 && sizeof( academyVoice ) / sizeof( *academyVoice ) == 29 &&
			   sizeof( outcastVoice ) / sizeof( *outcastVoice ) == 34 );

static int ParseVoiceMP( const idCmdArgs &args ) {
	const char *cmd		= args.Argv( 0 );
	const bool	academy = !idStr::Icmp( cmd, "voice_cmd" );
	if ( !idStr::Icmp( cmd, "vtaunt" ) ) {
		return VoiceIndexMP( VOICE_TAUNT, 0 );
	}
	const bool	 only	 = !idStr::Icmpn( cmd, "vo", 2 ) && !academy;
	const char	*request = cmd + ( only ? 2 : 1 );
	voiceRoute_t route	 = VOICE_COMMAND;
	int			 target	 = 0;
	if ( !academy ) {
		if ( !idStr::Icmp( request, "tell" ) ) {
			route			   = VOICE_TELL;
			const char *number = args.Argv( 1 );
			if ( !*number ) {
				return -1;
			}
			while ( *number ) {
				if ( *number < '0' || *number > '9' ) {
					return -1;
				}
				target = target * 10 + *number++ - '0';
				if ( target >= MAX_CLIENTS ) {
					return -1;
				}
			}
		} else if ( !idStr::Icmp( cmd, "vtell_attacker" ) ) {
			route = VOICE_ATTACKER;
		} else if ( !idStr::Icmp( request, "say_team" ) ) {
			route = VOICE_TEAM;
		} else if ( !idStr::Icmp( request, "say" ) ) {
			route = VOICE_SAY;
		} else {
			return -1;
		}
	}
	const char *token = args.Argv( route == VOICE_TELL ? 2 : 1 );
	for ( int i = 0; i < ( academy ? 29 : 34 ); ++i ) {
		if ( !idStr::Icmp( token, academy ? academyVoice[ i ] : outcastVoice[ i ] ) ) {
			return VoiceIndexMP( route, i, target, only );
		}
	}
	return -1;
}

static idPlayer *VoicePlayerMP( int slot ) {
	idEntity *entity = slot >= 0 && slot < MAX_CLIENTS ? gameLocal.entities[ slot ] : NULL;
	return entity && entity->IsType( idPlayer::Type ) ? static_cast<idPlayer *>( entity ) : NULL;
}

static bool VoiceTeammateMP( const idPlayer &sender, const idPlayer &other ) {
	if ( sender.wantSpectate || other.wantSpectate ) {
		return sender.wantSpectate && other.wantSpectate;
	}
	return sender.team == other.team;
}

static int VoiceTauntJK2MP( idPlayer &sender ) {
	idPlayer *killer = sender.lastKiller.GetEntity( );
	if ( killer && !sender.spawnArgs.GetBool( "voiceRetorted" ) &&
		 killer->spawnArgs.GetInt( "voiceVictim", "-1" ) == gameLocal.GetSpawnId( &sender ) ) {
		// Raven consumed the corpse's enemy. Keep the native kill camera intact.
		sender.spawnArgs.SetBool( "voiceRetorted", true );
		return VoiceIndexMP( VOICE_TELL, 31, killer->entityNumber );
	}
	idEntityPtr<idPlayer> victim;
	const int			  spawnId = sender.spawnArgs.GetInt( "voiceVictim", "-1" );
	if ( spawnId != -1 && victim.SetSpawnId( spawnId ) && victim.GetEntity( ) && victim.GetEntity( ) != &sender ) {
		sender.spawnArgs.SetInt( "voiceVictim", -1 );
		return VoiceIndexMP( VOICE_TELL, sender.spawnArgs.GetBool( "voiceBaton" ) ? 32 : 29,
							 victim.GetEntity( )->entityNumber );
	}
	if ( gameLocal.IsTeamGame( ) ) {
		for ( int i = 0; i < MAX_CLIENTS; ++i ) {
			idPlayer *other = VoicePlayerMP( i );
			if ( other && other != &sender && other->GetInstance( ) == sender.GetInstance( ) &&
				 VoiceTeammateMP( sender, *other ) && other->spawnArgs.GetInt( "voiceRewardUntil" ) > gameLocal.time ) {
				return VoiceIndexMP( VOICE_TELL, 33, i );
			}
		}
	}
	return VoiceIndexMP( VOICE_SAY, 30 );
}

static void RouteVoiceMP( idPlayer &sender, int index ) {
	if ( !ValidVoiceMP( gameLocal.GameVariant( ), index, MAX_CLIENTS ) ) {
		return;
	}
	const bool taunt = VoiceRouteMP( index ) == VOICE_TAUNT;
	if ( taunt ) {
		index = VoiceTauntJK2MP( sender );
	} else if ( VoiceRouteMP( index ) == VOICE_ATTACKER ) {
		const int slot = ArenaAttackerMP( sender );
		if ( slot < 0 || slot >= MAX_CLIENTS || !gameLocal.mpGame.IsInGame( slot ) ) {
			return;
		}
		index = VoiceIndexMP( VOICE_TELL, index & 63, slot );
	}
	const voiceRoute_t route  = VoiceRouteMP( index );
	const int		   target = VoiceTargetMP( index );
	if ( route == VOICE_TELL && !VoicePlayerMP( target ) ) {
		return;
	}
	const bool duel = gameLocal.gameType == GAME_DUEL || gameLocal.gameType == GAME_TOURNEY;
	idBitMsg   message;
	byte	   data[ 16 ];
	message.Init( data, sizeof( data ) );
	message.WriteByte( GAME_RELIABLE_MESSAGE_VCHAT );
	message.WriteByte( sender.entityNumber );
	message.WriteLong( index );
	for ( int i = 0; i < MAX_CLIENTS; ++i ) {
		idPlayer *to = VoicePlayerMP( i );
		if ( !to || to->GetInstance( ) != sender.GetInstance( ) || to->IsPlayerMuted( &sender ) ||
			 ( taunt && route == VOICE_TELL && botManager.IsBot( i ) ) ||
			 !VoiceRecipientMP( route, gameLocal.IsTeamGame( ), VoiceTeammateMP( sender, *to ), duel,
								sender.spectating || sender.wantSpectate, i == target, to == &sender,
								botManager.IsBot( sender.entityNumber ) ) ) {
			continue;
		}
		gameLocal.DPrintf( "ARENA_VOICE sender=%d to=%d route=%d only=%d token=%s\n", sender.entityNumber, i,
						   int( route ), ( index >> 9 ) & 1,
						   route == VOICE_COMMAND ? academyVoice[ index & 63 ] : outcastVoice[ index & 63 ] );
		if ( i == gameLocal.localClientNum ) {
			gameLocal.mpGame.ReceiveArenaVoice( sender.entityNumber, index );
		} else {
			networkSystem->ServerSendReliableMessageNoDemo( i, message );
		}
	}
}
}

void idMultiplayerGame::ReceiveArenaVoice( int sender, int command ) {
	// Outcast's CG_Init leaves CG_LoadVoiceChats disabled. The routed vchat
	// has no matching client voice bank and therefore no audio or caption.
	if ( !jkx::ValidVoiceMP( gameLocal.GameVariant( ), command, MAX_CLIENTS ) ||
		 jkx::VoiceRouteMP( command ) != jkx::VOICE_COMMAND ) {
		return;
	}
	idPlayer *speaker  = jkx::VoicePlayerMP( sender );
	idPlayer *listener = gameLocal.GetLocalPlayer( );
	if ( !speaker || !listener || listener->IsPlayerMuted( sender ) ) {
		return;
	}
	idStr sample = speaker->spawnArgs.GetString( "snd_death" );
	if ( sample.Last( '/' ) <= 0 ) {
		return;
	}
	sample.StripFilename( );
	sample.AppendPath( jkx::academyVoice[ command & 63 ] );
	const idSoundShader *shader = declManager->FindSound( sample, false );
	if ( !shader ) {
		return;
	}
	// EV_VOICECMD_SOUND plays the world voice even for opponents. Only other
	// teammates hear the extra headset channel.
	if ( speaker != listener && jkx::VoiceTeammateMP( *speaker, *listener ) ) {
		listener->StartSoundShader( shader, SND_CHANNEL_RADIO, SSF_GLOBAL, false, NULL );
	}
	speaker->StartSoundShader( shader, SND_CHANNEL_VOICE, 0, false, NULL );
	speaker->spawnArgs.SetInt( "vChatTime", gameLocal.time + 1000 );
}
