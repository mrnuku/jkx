#include "../../../Game_local.h"
#include "Bot.h"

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
