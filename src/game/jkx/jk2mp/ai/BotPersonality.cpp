// Copyright (C) 2026 JKX
// Both arena games use g_bot.c. The native converter owns bots.txt and JKB parsing.
#include "../../../Game_local.h"
#include "../../../bots/Bot.h"
#include "BotPersonality.h"
#include "BotTactics.h"
#include "BotPersonalityPolicy.h"
#include "../../mp/ai/Bot.h"

// Attachments and pending dialogue outlive a respawn, but never a client slot reuse.
static idCVar bot_attachments( "bot_attachments", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
							   "Use bot emotional attachments in arena games" );

jkxBotPersonality &jkxBotPersonality::ForClient( int slot ) {
	static jkxBotPersonality profiles[ MAX_CLIENTS ];
	assert( slot >= 0 && slot < MAX_CLIENTS );
	return profiles[ slot ];
}

void jkxBotPersonality::FillIdentity( idDict &info, const char *profileName, float skill ) {
	const idDict *profile = jkxBot::FindProfile( profileName );
	if ( !profile ) {
		return;
	}
	const bool	academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const char *model	= profile->GetString( "bot_model", academy ? "kyle/default" : "visor/default" );
	info.Set( "bot_profile", profileName );
	info.Set( "model", model );
	if ( !academy ) {
		info.Set( "team_model", model );
	}
	info.Set( "sex", profile->GetString( "gender", "male" ) );
	info.Set( "color1", profile->GetString( "color1", "4" ) );
	info.Set( "color2", profile->GetString( "color2", academy ? "4" : "5" ) );
	info.Set( "personality", profile->GetString( "personality", "botfiles/default.jkb" ) );
	info.Set( "skill", va( "%5.2f", skill ) );
	// G_AddBot publishes this only for easy opponents. Both g_client.c
	// versions ignore it for health. Q4's ui_handicap scales damage instead.
	const int handicap = Handicap( skill );
	if ( handicap ) {
		info.SetInt( "handicap", handicap );
	} else {
		info.Delete( "handicap" );
	}
}

void jkxBotPersonality::Reset( int slot ) {
	ForClient( slot ) = jkxBotPersonality( );
	for ( int i = 0; i < MAX_CLIENTS; i++ ) {
		jkxBotPersonality &other = ForClient( i );
		jkx::ForgetRevenge( slot, other.revengeEnemy, other.revengeHateLevel );
	}
}

static const char *ClientName( int slot ) {
	return gameLocal.userInfo[ slot ].GetString( "ui_name" );
}

// Personality belongs to the roster entry. Attachment targets and chat
// substitutions still compare the other client's actual netname.
static const char *ClientProfile( int slot ) {
	return botManager.IsBot( slot ) ? gameLocal.userInfo[ slot ].GetString( "bot_profile" ) : NULL;
}

static bool SameTeam( int slot, int other ) {
	const idPlayer *first  = gameLocal.GetClientByNum( slot );
	const idPlayer *second = gameLocal.GetClientByNum( other );
	return gameLocal.PlayersShareSide( ) && first && second && first->team == second->team;
}

static int Attachment( int slot, int other ) {
	// Even a human using the exact roster name isn't a loved bot.
	if ( gameLocal.gameType == GAME_DUEL || !bot_attachments.GetBool( ) || !botManager.IsBot( other ) ) {
		return -1;
	}
	const idDict	 *profile = jkxBot::FindProfile( ClientProfile( slot ) );
	const char		 *key	  = va( "attachment_%s", ClientName( other ) );
	const idKeyValue *entry	  = profile ? profile->FindKey( key ) : NULL;
	return entry && !idStr::Cmp( entry->GetKey( ), key ) ? profile->GetInt( key ) : -1;
}

bool jkxBotPersonality::PassLovedOneCheck( int slot, int other ) {
	return !jkx::BotProtects( Attachment( slot, other ), SameTeam( slot, other ) );
}

void jkxBotPersonality::Greet( int slot, const char *profileName ) {
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( i != slot && gameLocal.mpGame.IsInGame( i ) ) {
			ForClient( slot ).BotDoChat( slot, "GeneralGreetings", -1, -1, false, profileName );
			return;
		}
	}
}

// Academy follows OpenJK's restored chat calls. Raven's Academy release
// still updated grudges but commented out the dialogue in ai_main.c.
bool jkxBotPersonality::BotDoChat( int slot, const char *group, int subject, int alternate, bool always,
								   const char *profileName ) {
	const idDict *profile  = jkxBot::FindProfile( profileName ? profileName : ClientProfile( slot ) );
	const char	 *language = cvarSystem->GetCVarString( "sys_lang" );
	if ( bot_chat.GetInteger( ) <= 0 || !profile || !profile->GetBool( "chatability" ) || chatTime ||
		 ( *language && idStr::Icmp( language, "english" ) ) ||
		 ( gameLocal.random.RandomInt( 10 ) >= profile->GetInt( "chatfrequency", "5" ) && !always ) ) {
		return false;
	}
	const int count = profile->GetInt( va( "chat_%s", group ) );
	if ( count <= 0 ) {
		return false;
	}
	const int	index = jkx::BotChatLine( count, gameLocal.random.RandomInt( count + 2 ) );
	const char *line  = profile->GetString( va( "chat_%s_%d", group, index ) );
	// Expand names once, never against a later occupant of the slot.
	idStr text;
	for ( int i = 0; line[ i ]; i++ ) {
		if ( line[ i ] == '%' && ( line[ i + 1 ] == 's' || line[ i + 1 ] == 'a' ) ) {
			const int client = line[ ++i ] == 's' ? subject : alternate;
			if ( client >= 0 ) {
				text.Append( ClientName( client ) );
			}
		} else {
			if ( line[ i ] == '%' && line[ i + 1 ] == '%' ) {
				i++;
			}
			text.Append( line[ i ] );
		}
		if ( text.Length( ) >= 128 ) {
			return false;
		}
	}
	if ( text.IsEmpty( ) ) {
		return false;
	}
	currentChat = text;
	greeting	= !idStr::Cmp( group, "GeneralGreetings" );
	chatTime	= gameLocal.time + 45 * currentChat.Length( ) + 1300 + gameLocal.random.RandomInt( 201 );
	return true;
}

static int ClientSpawn( int slot ) {
	const idPlayer *player = slot >= 0 && slot < MAX_CLIENTS ? gameLocal.GetClientByNum( slot ) : NULL;
	return player ? gameLocal.GetSpawnId( player ) : -1;
}

void jkxBotPersonality::BotDamageNotification( int victim, int source ) {
	const int victimId = ClientSpawn( victim );
	const int sourceId = ClientSpawn( source );
	if ( victimId == -1 || sourceId == -1 ) {
		return;
	}
	// A later hit, even by a human, invalidates the previous bot's claim.
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		if ( ForClient( i ).lastAttacked == victimId ) {
			ForClient( i ).lastAttacked = -1;
		}
	}
	ForClient( victim ).lastHurt = sourceId;
	if ( botManager.IsBot( source ) ) {
		ForClient( source ).lastAttacked = victimId;
	}
}

void jkxBotPersonality::BotDeathNotify( int dead, int killer ) {
	const int victim = ClientSpawn( dead );
	if ( victim == -1 ) {
		return;
	}
	jkxBotPersonality &fallen = ForClient( dead );
	const int		   source = fallen.lastHurt;
	fallen.lastHurt			  = -1;
	if ( source == -1 ) {
		return;
	}
	// World deaths can still have a last attacker. Do not transfer credit
	// to a recycled client, or ignore a newer explicit suicide.
	const int attacker = source & ( MAX_GENTITIES - 1 );
	if ( attacker == dead || killer == dead || ClientSpawn( attacker ) != source ) {
		return;
	}
	if ( botManager.IsBot( dead ) ) {
		for ( int slot = 0; slot < gameLocal.numClients; slot++ ) {
			if ( slot == dead || slot == attacker || !botManager.IsBot( slot ) ||
				 !jkx::BotMourns( Attachment( slot, dead ), gameLocal.PlayersShareSide( ),
								  SameTeam( slot, attacker ) ) ) {
				continue;
			}
			jkxBotPersonality &bot		 = ForClient( slot );
			const idDict	  *profile	 = jkxBot::FindProfile( ClientProfile( slot ) );
			const int		   threshold = profile->GetInt( "hatelevel", "3" );
			if ( !PassLovedOneCheck( slot, attacker ) ) {
				bot.BotDoChat( slot, "LovedOneKilledLovedOne", attacker, dead, false );
			} else if ( bot.revengeEnemy == attacker ) {
				if ( bot.revengeHateLevel < threshold && ++bot.revengeHateLevel == threshold ) {
					bot.BotDoChat( slot, "Hatred", attacker, -1, true );
				}
			} else if ( bot.revengeHateLevel < threshold - 1 ) {
				bot.BotDoChat( slot, "BelovedKilled", dead, attacker, false );
				bot.revengeEnemy	 = attacker;
				bot.revengeHateLevel = 0;
			}
		}
		if ( PassLovedOneCheck( dead, attacker ) ) {
			fallen.BotDoChat( dead, "Died", attacker, -1, false );
		} else if ( PassLovedOneCheck( attacker, dead ) ) {
			fallen.BotDoChat( dead, "KilledOnPurposeByLove", attacker, -1, false );
		}
	}
	jkxBotPersonality &bot = ForClient( attacker );
	if ( botManager.IsBot( attacker ) &&
		 jkx::BotClaimsKill( victim, jkxBot::ForClient( attacker ).targetId, bot.lastAttacked ) ) {
		if ( bot.revengeEnemy == dead ) {
			bot.BotDoChat( attacker, "KilledHatedOne", dead, -1, true );
			jkx::ForgetRevenge( dead, bot.revengeEnemy, bot.revengeHateLevel );
		} else if ( PassLovedOneCheck( attacker, dead ) ) {
			bot.BotDoChat( attacker, "Killed", dead, -1, false );
		}
	}
	if ( bot.lastAttacked == victim ) {
		bot.lastAttacked = -1;
	}
}

void jkxBotPersonality::ShiftMatchTime( int deltaMsec ) {
	if ( chatTime > 0 && deltaMsec > 0 ) {
		chatTime += Min( deltaMsec, idMath::INT_MAX - chatTime );
	}
}

bool jkxBotPersonality::UpdateChat( int slot, bool visible ) {
	if ( !chatTime ) {
		return false;
	}
	if ( jkx::BotTyping( gameLocal.time, chatTime, visible ) ) {
		return true;
	}
	if ( !visible && bot_chat.GetInteger( ) > 0 ) {
		gameLocal.mpGame.ProcessChatMessage( slot, false, ClientName( slot ), currentChat.c_str( ), NULL, false );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_CHAT slot=%d time=%d text=%s\n", slot, gameLocal.time, currentChat.c_str( ) );
		}
		if ( greeting ) {
			// Limit the chorus to four successful replies, not four attempts.
			int replies = 0;
			for ( int i = 0; i < gameLocal.numClients && replies < 4; i++ ) {
				if ( i != slot && botManager.IsBot( i ) &&
					 ForClient( i ).BotDoChat( i, "ResponseGreetings", slot, -1, false ) ) {
					replies++;
				}
			}
		}
	}
	currentChat.Clear( );
	chatTime = 0;
	greeting = false;
	return false;
}
