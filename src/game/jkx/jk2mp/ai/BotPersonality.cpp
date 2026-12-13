// Outcast MP g_bot.c. The native converter owns bots.txt and JKB parsing.
#include "../../../Game_local.h"
#include "../../../bots/Bot.h"
#include "BotPersonality.h"

const idDict *jkxBotPersonality::Find( const char *name ) {
	if ( !name || !name[ 0 ] ) {
		return NULL;
	}
	return gameLocal.FindEntityDefDict( va( "jk2mp_bot_%s", name ), false );
}

const char *jkxBotPersonality::Select( const char *name, const rvBot *bots ) {
	const idDict *roster = gameLocal.FindEntityDefDict( "jk2mp_roster", false );
	if ( !roster ) {
		return NULL;
	}
	const char *selected  = NULL;
	int			available = 0;
	for ( int i = 0; i < roster->GetInt( "count" ); i++ ) {
		const char *candidate = roster->GetString( va( "bot%d", i ) );
		if ( name && name[ 0 ] && idStr::Icmp( name, candidate ) ) {
			continue;
		}
		bool taken = false;
		for ( int slot = 0; slot < MAX_CLIENTS; slot++ ) {
			if ( bots[ slot ].IsActive( ) && !idStr::Icmp( bots[ slot ].GetName( ), candidate ) ) {
				taken = true;
				break;
			}
		}
		if ( !taken && Find( candidate ) ) {
			available++;
			if ( gameLocal.random.RandomInt( available ) == 0 ) {
				selected = candidate;
			}
		}
	}
	return selected;
}

void jkxBotPersonality::ApplyForceRanks( idPlayer &player ) {
	if ( !gameLocal.isServer || !botManager.IsBot( player.entityNumber ) ) {
		return;
	}
	const idDict *profile = Find( gameLocal.userInfo[ player.entityNumber ].GetString( "ui_name" ) );
	if ( !profile ) {
		return;
	}
	const char *info = profile->GetString( "forceinfo" );
	if ( strlen( info ) != 22 || info[ 1 ] != '-' || info[ 3 ] != '-' || strspn( info + 4, "0123" ) != 18 ) {
		gameLocal.Warning( "Invalid forceinfo in %s", profile->GetString( "bot_name" ) );
		return;
	}
	// Raven q_shared.h forcePowers_t order. Retain unsupported powers only in the declaration.
	static const char *const keys[] = { "force_heal_level",
										"force_jump_level",
										"force_speed_level",
										"force_push_level",
										"force_pull_level",
										"force_mindtrick_level",
										"force_grip_level",
										"force_lightning_level",
										NULL,
										NULL,
										NULL,
										NULL,
										NULL,
										NULL,
										NULL,
										"saber_offense",
										"saber_defense",
										"saber_throw" };
	for ( int i = 0; i < 18; i++ ) {
		if ( keys[ i ] ) {
			player.spawnArgs.SetInt( keys[ i ], info[ i + 4 ] - '0' );
		}
	}
}

// Attachments and pending dialogue outlive a respawn, but never a client slot reuse.
static idCVar bot_attachments( "bot_attachments", "1", CVAR_GAME | CVAR_BOOL, "Use Outcast bot attachments in FFA" );

jkxBotPersonality &jkxBotPersonality::ForClient( int slot ) {
	static jkxBotPersonality profiles[ MAX_CLIENTS ];
	assert( slot >= 0 && slot < MAX_CLIENTS );
	return profiles[ slot ];
}

void jkxBotPersonality::Reset( int slot ) {
	ForClient( slot ) = jkxBotPersonality( );
	for ( int i = 0; i < MAX_CLIENTS; i++ ) {
		jkxBotPersonality &other = ForClient( i );
		if ( other.revengeEnemy == slot ) {
			other.revengeEnemy	   = -1;
			other.revengeHateLevel = 0;
		}
	}
}

static const char *ClientName( int slot ) {
	return gameLocal.userInfo[ slot ].GetString( "ui_name" );
}

bool jkxBotPersonality::PassLovedOneCheck( int slot, int other ) {
	if ( !bot_attachments.GetBool( ) || !botManager.IsBot( other ) ) {
		return true;
	}
	const idDict *profile = Find( ClientName( slot ) );
	return !profile || profile->GetInt( va( "attachment_%s", ClientName( other ) ) ) < 2;
}

void jkxBotPersonality::BotDoChat( int slot, const char *group, int subject, int alternate, bool always ) {
	const idDict *profile = Find( ClientName( slot ) );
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
			const idDict *profile	= Find( ClientName( slot ) );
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
