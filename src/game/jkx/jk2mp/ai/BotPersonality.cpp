// Both arena games use g_bot.c. The native converter owns bots.txt and JKB parsing.
#include "../../../Game_local.h"
#include "../../../bots/Bot.h"
#include "BotPersonality.h"
#include "BotTactics.h"
#include "../../mp/ai/Bot.h"

// Attachments and pending dialogue outlive a respawn, but never a client slot reuse.
static idCVar bot_attachments( "bot_attachments", "1", CVAR_GAME | CVAR_BOOL | CVAR_NOCHEAT,
							   "Use Outcast bot attachments in FFA" );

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

bool jkxBotPersonality::PassLovedOneCheck( int slot, int other ) {
	// Raven's PassLovedOneCheck suspends friendships in duels. A bot must fight its assigned opponent.
	if ( gameLocal.gameType == GAME_DUEL || !bot_attachments.GetBool( ) || !botManager.IsBot( other ) ) {
		return true;
	}
	const idDict *profile = jkxBot::FindProfile( ClientName( slot ) );
	return !profile || profile->GetInt( va( "attachment_%s", ClientName( other ) ) ) < 2;
}

void jkxBotPersonality::BotDoChat( int slot, const char *group, int subject, int alternate, bool always ) {
	const idDict *profile = jkxBot::FindProfile( ClientName( slot ) );
	if ( !bot_chat.GetInteger( ) || !profile || !profile->GetBool( "chatability" ) || chatTime ||
		 ( !always && gameLocal.random.RandomInt( 10 ) >= profile->GetInt( "chatfrequency", "5" ) ) ) {
		return;
	}
	const int count = profile->GetInt( va( "chat_%s", group ) );
	if ( count <= 0 ) {
		return;
	}
	const char *line = profile->GetString( va( "chat_%s_%d", group, gameLocal.random.RandomInt( count ) ) );
	currentChat.Clear( );
	for ( int i = 0; line[ i ]; i++ ) {
		if ( line[ i ] == '%' && ( line[ i + 1 ] == 's' || line[ i + 1 ] == 'a' ) ) {
			const int index = line[ ++i ] == 's' ? subject : alternate;
			if ( index >= 0 ) {
				currentChat.Append( ClientName( index ) );
			}
		} else {
			currentChat.Append( line[ i ] );
		}
	}
	chatTime = gameLocal.time + 45 * currentChat.Length( ) + 1300 + gameLocal.random.RandomInt( 201 );
}

void jkxBotPersonality::BotDeathNotify( int dead, int killer ) {
	if ( dead == killer || killer < 0 || killer >= MAX_CLIENTS || dead < 0 || dead >= MAX_CLIENTS ) {
		return;
	}
	for ( int slot = 0; slot < gameLocal.numClients; slot++ ) {
		if ( !botManager.IsBot( slot ) ) {
			continue;
		}
		jkxBotPersonality &bot = ForClient( slot );
		if ( slot == dead ) {
			bot.BotDoChat( slot, PassLovedOneCheck( slot, killer ) ? "Died" : "KilledOnPurposeByLove", killer, -1,
						   false );
		} else if ( slot == killer ) {
			const bool hated = bot.revengeEnemy == dead;
			bot.BotDoChat( slot, hated ? "KilledHatedOne" : "Killed", dead, -1, hated );
			if ( hated ) {
				bot.revengeEnemy	 = -1;
				bot.revengeHateLevel = 0;
			}
		} else if ( !PassLovedOneCheck( slot, dead ) ) {
			const idDict *profile	= jkxBot::FindProfile( ClientName( slot ) );
			const int	  threshold = Max( 1, profile->GetInt( "hatelevel", "3" ) );
			if ( !PassLovedOneCheck( slot, killer ) ) {
				bot.BotDoChat( slot, "LovedOneKilledLovedOne", dead, killer, false );
			} else if ( bot.revengeEnemy == killer ) {
				if ( bot.revengeHateLevel < threshold && ++bot.revengeHateLevel == threshold ) {
					bot.BotDoChat( slot, "Hatred", killer, dead, true );
				}
			} else if ( bot.revengeHateLevel < threshold - 1 ) {
				bot.BotDoChat( slot, "BelovedKilled", dead, killer, false );
				bot.revengeEnemy	 = killer;
				bot.revengeHateLevel = 0;
			}
		}
	}
}

void jkxBotPersonality::UpdateChat( int slot, bool visible ) {
	if ( !chatTime || ( !visible && gameLocal.time < chatTime ) ) {
		return;
	}
	if ( !visible && currentChat.Length( ) ) {
		gameLocal.mpGame.ProcessChatMessage( slot, false, ClientName( slot ), currentChat.c_str( ), NULL, false );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_CHAT slot=%d time=%d text=%s\n", slot, gameLocal.time, currentChat.c_str( ) );
		}
	}
	currentChat.Clear( );
	chatTime = 0;
}
