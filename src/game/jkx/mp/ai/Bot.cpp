#include "../../../Game_local.h"
#include "../../../bots/Bot.h"
#include "Bot.h"

bool jkxBot::UsesRoster( ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	return variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP;
}

static idStr ProfileKey( const char *name ) {
	idStr key = name;
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		key.Replace( " ", "_" );
	}
	return key;
}

idStr jkxBot::PlayerDefinition( const char *name ) {
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	return idStr( academy ? "player_bot_jk3_" : "player_bot_" ) + ProfileKey( name );
}

const idDict *jkxBot::FindProfile( const char *name ) {
	if ( !name || !name[ 0 ] ) {
		return NULL;
	}
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	return gameLocal.FindEntityDefDict( va( academy ? "jk3mp_bot_%s" : "jk2mp_bot_%s", ProfileKey( name ).c_str( ) ),
										false );
}

const char *jkxBot::SelectProfile( const char *name, const rvBot *bots ) {
	const bool	  academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const idDict *roster  = gameLocal.FindEntityDefDict( academy ? "jk3mp_roster" : "jk2mp_roster", false );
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
		if ( !taken && FindProfile( candidate ) &&
			 ( !academy || gameLocal.FindEntityDef( PlayerDefinition( candidate ), false ) ) ) {
			available++;
			if ( gameLocal.random.RandomInt( available ) == 0 ) {
				selected = candidate;
			}
		}
	}
	return selected;
}

// G_AddBot sends both hilts and colors. WP_InitForcePowers substitutes the
// personality request before the ordinary player budget and team checks.
void jkxBot::FillUserInfoJK3( const char *name, idDict &info ) {
	const idDict *profile = FindProfile( name );
	if ( !profile ) {
		return;
	}
	info.Set( "saber1", profile->GetString( "saber1", "Kyle" ) );
	info.Set( "saber2", profile->GetString( "saber2", "none" ) );
	info.Set( "color1", profile->GetString( "color1", "4" ) );
	info.Set( "color2", profile->GetString( "color2", "4" ) );
	info.Set( "forcepowers", profile->GetString( "forceinfo" ) );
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
