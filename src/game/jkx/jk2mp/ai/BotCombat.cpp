// Raven JK2MP ai_main.c, ScanForEnemies and BotSelectIdealWeapon.
#include "../../../Game_local.h"
#include "../../../bots/BotCombat.h"
#include "../../mp/Player.h"
#include "../../mp/Charge.h"
#include "../../mp/ai/Bot.h"
#include "../../mp/ForcePowers.h"
#include "BotCombat.h"
#include "BotPersonality.h"

jkxMultiplayerPlayer *jkxBotCombat::ScanForEnemies( jkxMultiplayerPlayer &self, jkxBot &state, int reaction,
													idVec3 &aim ) {
	const int			  now	   = gameLocal.time;
	const idVec3		  eye	   = self.GetEyePosition( );
	jkxMultiplayerPlayer *best	   = NULL;
	float				  closest  = idMath::INFINITY;
	float				  previous = 0;
	bool				  retained = false;
	const pvsHandle_t	  pvs	   = gameLocal.pvs.SetupCurrentPVS( eye );
	for ( int i = 0; i < gameLocal.numClients; i++ ) {
		idPlayer *other = gameLocal.GetClientByNum( i );
		if ( !other || other == &self || other->health <= 0 || other->spectating || other->fl.notarget ||
			 other->GetInstance( ) != self.GetInstance( ) || !other->IsType( jkxMultiplayerPlayer::Type ) ||
			 jkxMultiplayerPlayer::OnSameTeam( self, *other ) ||
			 !jkxBotPersonality::PassLovedOneCheck( self.entityNumber, i ) || !gameLocal.mpGame.CanPlay( other ) ) {
			continue;
		}
		jkxMultiplayerPlayer *candidate = static_cast<jkxMultiplayerPlayer *>( other );
		const bool			  current	= state.targetId == gameLocal.GetSpawnId( other ) && state.enemySeenTime > now;
		const idVec3		  origin	= other->GetPhysics( )->GetOrigin( );
		const idVec3		  delta		= origin - eye;
		const float			  distance	= delta.Length( );
		const bool			  hidden = jkx::TrickActiveMP( candidate->BotState( ).trickUntil, now ) &&
									   ( candidate->BotState( ).trickTargets & jkx::MindTrickBit( self.entityNumber ) );
		const rvBotManager::botNoise_t &noise = botManager.GetNoise( i );
		const float						range = noise.range >= 700 ? 512.0f : 256.0f;
		const bool heard = noise.time > 0 && now - noise.time < 500 && distance < ( hidden ? range / 4 : range );
		if ( current && !hidden ) {
			retained = true;
			previous = distance;
		}
		const idAngles direction = delta.ToAngles( );
		const bool	   facing	 = idMath::Fabs( idMath::AngleDelta( direction.yaw, self.viewAngles.yaw ) ) <= 45 &&
								   idMath::Fabs( idMath::AngleDelta( direction.pitch, self.viewAngles.pitch ) ) <= 45;
		if ( !( ( !hidden && ( current || facing ) ) || heard ) || !gameLocal.pvs.InCurrentPVS( pvs, origin ) ) {
			continue;
		}
		idVec3 point;
		if ( !BotCombatFindVisibleAimPoint( &self, other, point ) ) {
			continue;
		}
		// Raven's ScanForEnemies keeps the current opponent unless a challenger is more than
		// 128 units closer. Otherwise two nearby targets can trade priority every frame.
		if ( current ? closest >= distance - 128 : distance < closest && ( !previous || distance < previous - 128 ) ) {
			best	= candidate;
			closest = distance;
			aim		= point;
		}
	}
	gameLocal.pvs.FreeCurrentPVS( pvs );
	if ( best && retained && gameLocal.GetSpawnId( best ) != state.targetId && closest >= previous - 128 ) {
		best = NULL;
	}
	if ( !best && retained ) {
		return NULL;
	}
	const int next = best ? gameLocal.GetSpawnId( best ) : -1;
	if ( state.targetId != next ) {
		state.timeToReact = now + reaction;
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_TARGET slot=%d target=%d react=%d time=%d\n", self.entityNumber,
							  best ? best->entityNumber : -1, reaction, now );
		}
		state.targetId = next;
	}
	if ( best ) {
		state.lastEnemySpotted = best->GetPhysics( )->GetOrigin( );
		state.enemySeenTime	   = now + 10000;
	} else {
		state.enemySeenTime = 0;
	}
	return best;
}

int jkxBotCombat::BotSelectIdealWeapon( jkxMultiplayerPlayer &self, const idDict &profile, idPlayer *enemy,
										float distance ) {
	const bool				 academy   = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	static const char *const weights[] = { "WP_BRYAR_PISTOL",	 "WP_BLASTER",	"WP_SABER",		"WP_DISRUPTOR",
										   "WP_BOWCASTER",		 "WP_REPEATER", "WP_DEMP2",		"WP_FLECHETTE",
										   "WP_ROCKET_LAUNCHER", "WP_THERMAL",	"WP_TRIP_MINE", "WP_DET_PACK",
										   "WP_STUN_BATON" };
	const int				 costs[]   = {
		jkx::ShotCost( jkx::ArenaWeapon( 0, academy ), false, academy ), 2, 0, 5, 5, 1, 8, 10, 1, 1, 1, 1, 0 };
	static const int		 order[]   = { 12, 2, 0, 1, 3, 4, 5, 6, 7, 8, 9, 10, 11 };
	int						 best	   = -1;
	int						 weight	   = -1;
	int						 available = 0;
	for ( int slot : order ) {
		if ( !( self.inventory.weapons & ( 1 << slot ) ) || ( slot == 9 && ( !enemy || distance >= 700 ) ) ||
			 ( costs[ slot ] && self.WeaponReserve( slot == 0 ? 1 : slot ) < costs[ slot ] ) ) {
			continue;
		}
		available |= 1 << slot;
		const int preference =
			slot == 2 && gameLocal.gameType == GAME_DUEL && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP
				? 13
				: profile.GetInt( weights[ slot ] );
		if ( preference > weight ) {
			best   = slot;
			weight = preference;
		}
	}
	if ( enemy && distance < 300 && ( best == 0 || best == 1 || best == 4 ) && ( available & ( 1 << 2 ) ) ) {
		return 2;
	}
	if ( enemy && distance > 300 && best == 2 && enemy->GetCurrentWeapon( ) != 2 ) {
		static const int ranged[] = { 3, 8, 4, 1, 5, 6 };
		for ( int slot : ranged ) {
			if ( available & ( 1 << slot ) ) {
				return slot;
			}
		}
	}
	return best;
}
