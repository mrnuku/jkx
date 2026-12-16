#include "../../../Game_local.h"
#include "../../../bots/Bot.h"
#include "Bot.h"

const idDict *jkxBot::FindProfile( const char *name ) {
	if ( !name || !name[ 0 ] ) {
		return NULL;
	}
	return gameLocal.FindEntityDefDict( va( "jk2mp_bot_%s", name ), false );
}

const char *jkxBot::SelectProfile( const char *name, const rvBot *bots ) {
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
		if ( !taken && FindProfile( candidate ) ) {
			available++;
			if ( gameLocal.random.RandomInt( available ) == 0 ) {
				selected = candidate;
			}
		}
	}
	return selected;
}

jkxBot &jkxBot::ForClient( int slot ) {
	static jkxBot clients[ MAX_CLIENTS ];
	assert( slot >= 0 && slot < MAX_CLIENTS );
	return clients[ slot ];
}

void jkxBot::Reset( ) {
	*this = jkxBot( );
}

void jkxBot::BeginFrame( usercmd_t &cmd ) {
	cmd.flags	= ( cmd.flags & ~UCF_IMPULSE_SEQUENCE ) | impulseSequence;
	sentImpulse = false;
}

bool jkxBot::RequestImpulse( usercmd_t &cmd, int impulse ) {
	if ( sentImpulse ) {
		return false;
	}
	sentImpulse = true;
	impulseSequence ^= UCF_IMPULSE_SEQUENCE;
	cmd.flags ^= UCF_IMPULSE_SEQUENCE;
	cmd.impulse = impulse;
	if ( bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JKX_BOT_INPUT frame=%d impulse=%d sequence=%d\n", gameLocal.framenum, impulse,
						  impulseSequence );
	}
	return true;
}
