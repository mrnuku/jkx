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
