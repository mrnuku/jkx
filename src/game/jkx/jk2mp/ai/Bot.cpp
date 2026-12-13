#include "../../../Game_local.h"
#include "../../mp/Player.h"
#include "../../mp/ai/Bot.h"
#include "BotCombat.h"
#include "Bot.h"

bool jkxOutcastBot::StandardBotAI( jkxMultiplayerPlayer &self, const idDict &profile, float skill, idAngles &angles,
								   usercmd_t &cmd ) {
	jkxBot				 &state	   = jkxBot::ForClient( self.entityNumber );
	const int			  now	   = gameLocal.time;
	const float			  level	   = idMath::ClampFloat( 1, 5, skill );
	const int			  reaction = idMath::ClampInt( 0, 2000, profile.GetInt( "reflex", "500" ) / level );
	idVec3				  aim;
	jkxMultiplayerPlayer *enemy	   = jkxBotCombat::ScanForEnemies( self, state, reaction, aim );
	const float			  distance = enemy ? ( aim - self.GetEyePosition( ) ).Length( ) : idMath::INFINITY;
	const int			  weapon   = self.GetCurrentWeapon( );
	const int			  desired  = jkxBotCombat::BotSelectIdealWeapon( self, profile, enemy, distance );
	if ( desired >= 0 && weapon != desired && now >= state.nextWeaponTime && state.RequestImpulse( cmd, desired ) ) {
		state.nextWeaponTime = now + 500;
	}
	if ( !enemy ) {
		return false;
	}
	if ( now >= state.aimOffsetTime ) {
		const float spread = profile.GetBool( "perfectaim" ) ? 0 : profile.GetFloat( "accuracy", "10" ) / level;
		state.aimOffset.Set( gameLocal.random.CRandomFloat( ) * spread, gameLocal.random.CRandomFloat( ) * spread, 0 );
		state.aimOffsetTime = now + 500;
	}
	const idAngles goal	   = ( aim - self.GetEyePosition( ) ).ToAngles( ) + state.aimOffset;
	const float	   maxTurn = profile.GetFloat( "maxturn", "360" ) * gameLocal.msec * 0.001f;
	const float	   rate	   = idMath::ClampFloat( 0, 1, profile.GetFloat( "turnspeed_combat", "0.05" ) * level );
	bool		   linedUp = true;
	for ( int i = 0; i < 2; i++ ) {
		const float delta = idMath::AngleDelta( goal[ i ], angles[ i ] );
		angles[ i ] += idMath::ClampFloat( -maxTurn, maxTurn, delta * rate );
		cmd.angles[ i ] = ANGLE2SHORT( angles[ i ] - self.GetDeltaViewAngles( )[ i ] );
		if ( idMath::Fabs( delta ) > ( weapon == 2 ? 35 : 8 ) ) {
			linedUp = false;
		}
	}
	if ( linedUp && now >= state.timeToReact && weapon == desired && weapon >= 0 && weapon != 2 && weapon != 12 &&
		 ( weapon != 8 || distance > 256 ) ) {
		cmd.buttons |= BUTTON_ATTACK;
		if ( bot_debug.GetInteger( ) && now >= state.nextFireReport ) {
			gameLocal.Printf( "JKX_BOT_FIRE slot=%d target=%d weapon=%d distance=%.1f health=%d time=%d\n",
							  self.entityNumber, enemy->entityNumber, weapon, distance, enemy->health, now );
			state.nextFireReport = now + 500;
		}
	}
	return true;
}
