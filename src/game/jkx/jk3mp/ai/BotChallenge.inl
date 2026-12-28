// Copyright (C) 2026 JKX
#include "../../mp/ai/BotPriority.h"

// Academy StandardBotAI makes this opt-in. Otherwise a human can keep a
// bot defenseless just by standing in front of it with the saber off.
static idCVar bot_honorableduelacceptance( "bot_honorableduelacceptance", "0", CVAR_GAME | CVAR_BOOL | CVAR_CHEAT,
										   "Allow Academy bots to acknowledge a private duel challenge" );

static bool BotAcceptDuelJK3MP( jkxMultiplayerPlayer &self, jkxBot &state, jkxMultiplayerPlayer *enemy,
								usercmd_t &cmd ) {
	const int now = gameLocal.time;
	if ( enemy && bot_honorableduelacceptance.GetBool( ) && self.GetCurrentWeapon( ) == 2 &&
		 enemy->GetCurrentWeapon( ) == 2 ) {
		const idAngles facing =
			( enemy->GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 ) - self.GetEyePosition( ) ).ToAngles( );
		if ( jkx::BotChallengeMP( self.GetGameTitle( ) == jkx::GAME_JK3,
								  gameLocal.serverInfo.GetBool( "g_privateDuel", "1" ),
								  !enemy->spawnArgs.GetBool( "saber_active", "1" ), state.enemyDistance,
								  idMath::AngleDelta( facing.pitch, self.viewAngles.pitch ),
								  idMath::AngleDelta( facing.yaw, self.viewAngles.yaw ) ) ) {
			if ( self.spawnArgs.GetBool( "saber_active", "1" ) ) {
				state.RequestImpulse( cmd, 2 );
			} else if ( enemy->spawnArgs.GetInt( "privateDuelChallenge" ) == self.entityNumber + 1 &&
						enemy->spawnArgs.GetInt( "privateDuelUntil" ) > now &&
						!self.spawnArgs.GetInt( "privateDuelOpponent" ) &&
						enemy->spawnArgs.GetInt( "privateDuelSpawn" ) == gameLocal.GetSpawnId( &self ) &&
						enemy->spawnArgs.GetInt( "privateDuelLife" ) == self.BotState( ).life ) {
				self.PrivateDuelCommand( );
			}
			state.botChallengingTime = now + 100;
		}
	}
	return state.botChallengingTime > now;
}
