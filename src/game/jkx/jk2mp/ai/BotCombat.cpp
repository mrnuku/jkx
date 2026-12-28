// Copyright (C) 2026 JKX
// Raven JK2MP and JK3MP ai_main.c, ScanForEnemies and BotSelectIdealWeapon.
#include "../../../Game_local.h"
#include "../../weapon/SaberBlade.h"
#include "../../weapon/WeaponRocket.h"
#include "../../weapon/WeaponThermal.h"
#include "../../mp/Player.h"
#include "../../mp/Charge.h"
#include "../../mp/ai/Bot.h"
#include "../../mp/ai/BotHearing.h"
#include "../../mp/DuelContact.h"
#include "../../mp/ForcePowers.h"
#include "BotCombat.h"
#include "BotFirePolicy.h"
#include "BotPersonality.h"

static constexpr bool BotInConeMP( float yaw, float pitch, float halfAngle = 45 ) {
	return yaw >= -halfAngle && yaw <= halfAngle && pitch >= -halfAngle && pitch <= halfAngle;
}

static_assert( BotInConeMP( -45, 45 ) && !BotInConeMP( 45.01f, 0 ) && !BotInConeMP( 0, -46 ) );

static bool OrgVisibleMP( idPlayer &self, const idVec3 &eye, const idVec3 &point ) {
	trace_t trace;
	gameLocal.TracePoint( &self, trace, eye, point, MASK_SOLID, &self );
	return trace.fraction == 1;
}

bool BotMindTrickedMP( const jkxMultiplayerPlayer &self, const jkxMultiplayerPlayer &enemy ) {
	return jkx::TrickActiveMP( enemy.BotState( ).trickUntil, gameLocal.time ) &&
		   ( enemy.BotState( ).trickTargets & jkx::MindTrickBit( self.entityNumber ) );
}

bool jkxBotCombat::PassStandardEnemyChecks( const jkxMultiplayerPlayer &self, const idPlayer *enemy ) {
	if ( !enemy || enemy == &self || enemy->health <= 0 || !enemy->fl.takedamage || enemy->fl.notarget ||
		 enemy->spectating || enemy->GetInstance( ) != self.GetInstance( ) ||
		 !enemy->IsType( jkxMultiplayerPlayer::Type ) || enemy->entityNumber < 0 ||
		 enemy->entityNumber >= gameLocal.numClients || !enemy->GetPhysics( )->GetContents( ) ) {
		return false;
	}
	idPlayer *live = gameLocal.GetClientByNum( enemy->entityNumber );
	if ( live != enemy || !gameLocal.mpGame.CanPlay( live ) || jkxMultiplayerPlayer::OnSameTeam( self, *enemy ) ||
		 jkx::DuelIsolatedMP( self, *enemy ) ) {
		return false;
	}
	const jkxBot &state			   = jkxBot::ForClient( self.entityNumber );
	constexpr int ignoreInFallback = 2;
	if ( state.doingFallback && gameLocal.world &&
		 ( gameLocal.world->spawnArgs.GetInt( "bot_levelFlags" ) & ignoreInFallback ) ) {
		return false;
	}
	const jkxMultiplayerPlayer &candidate = *static_cast<const jkxMultiplayerPlayer *>( enemy );
	// Damage can reveal a new attacker. The tighter Mind Trick range
	// applies only after we have already picked that player as our enemy.
	if ( state.targetId == gameLocal.GetSpawnId( enemy ) && BotMindTrickedMP( self, candidate ) &&
		 !jkx::BotRetainsTrickedMP(
			 self.GetGameTitle( ) == jkx::GAME_JK3,
			 ( jkx::OutcastActorOrigin( self ) - jkx::OutcastActorOrigin( candidate ) ).Length( ),
			 gameLocal.time - candidate.DangerTimeMP( ) ) ) {
		return false;
	}
	// The Academy release disables Master play. Its restored selector
	// follows OpenJK and Outcast's non-Master combat restrictions.
	return !jkx::JediMasterMP( ) ||
		   jkx::BotMasterOpponentMP(
			   self.IsJediMasterMP( ) || candidate.IsJediMasterMP( ), gameLocal.serverInfo.GetBool( "si_teamDamage" ),
			   ( jkx::OutcastActorOrigin( self ) - jkx::OutcastActorOrigin( candidate ) ).Length( ) );
}

jkxMultiplayerPlayer *jkxBotCombat::ScanForEnemies( jkxMultiplayerPlayer &self, jkxBot &state, int reaction,
													idVec3 &aim ) {
	const int			  now = gameLocal.time;
	const int			  old = state.targetId;
	const idVec3		  eye = self.GetEyePosition( );
	idEntityPtr<idPlayer> target;
	idPlayer			 *current = old != -1 && target.SetSpawnId( old ) ? target.GetEntity( ) : NULL;
	// StandardBotAI sets reflex time before checking whether an existing
	// enemy expired. Switching enemies during a fight does not restart it.
	if ( !current ) {
		state.timeToReact = now + reaction;
	}
	if ( !current || state.enemySeenTime < now || !PassStandardEnemyChecks( self, current ) ) {
		current		   = NULL;
		state.targetId = -1;
	}
	jkxMultiplayerPlayer *best	= static_cast<jkxMultiplayerPlayer *>( current );
	const float			  prior = best ? state.enemyDistance : 0.0f;
	// Once the Master is our target, no closer rival can distract us.
	if ( !best || !best->IsJediMasterMP( ) ) {
		const bool hunting =
			jkx::JediMasterMP( ) && !self.IsJediMasterMP( ) && jkx::FindMasterMP( self.GetInstance( ) );
		float			  closest = hunting && gameLocal.serverInfo.GetBool( "si_teamDamage" ) ? 128.0f : 999999.0f;
		const pvsHandle_t pvs	  = gameLocal.pvs.SetupCurrentPVS( eye );
		for ( int i = 0; i < gameLocal.numClients; i++ ) {
			idPlayer *other = gameLocal.GetClientByNum( i );
			if ( !PassStandardEnemyChecks( self, other ) ||
				 !jkxBotPersonality::PassLovedOneCheck( self.entityNumber, i ) ) {
				continue;
			}
			jkxMultiplayerPlayer *candidate = static_cast<jkxMultiplayerPlayer *>( other );
			const idVec3		  origin	= jkx::OutcastActorOrigin( *other );
			const idVec3		  delta		= origin - eye;
			const float			  distance	= candidate->IsJediMasterMP( ) ? 1.0f : delta.Length( );
			const bool			  hidden	= BotMindTrickedMP( self, *candidate );
			if ( !jkx::BotAcquiresMP( distance, closest, prior, hidden, now - candidate->DangerTimeMP( ) ) ||
				 !gameLocal.pvs.InCurrentPVS( pvs, origin ) ) {
				continue;
			}
			const idAngles direction = delta.ToAngles( );
			const bool	   facing	 = BotInConeMP(
				idMath::AngleDelta( idMath::AngleMod( direction.yaw ), idMath::AngleMod( self.viewAngles.yaw ) ),
				idMath::AngleDelta( idMath::AngleMod( direction.pitch ), idMath::AngleMod( self.viewAngles.pitch ) ) );
			if ( ( ( facing && !hidden ) || jkx::BotCanHearMP( *candidate, distance, hidden ) ) &&
				 OrgVisibleMP( self, eye, origin ) ) {
				best				= candidate;
				closest				= distance;
				state.enemySeenTime = now + jkx::botForgetMS;
			}
		}
		gameLocal.pvs.FreeCurrentPVS( pvs );
	}
	state.targetId = best ? gameLocal.GetSpawnId( best ) : -1;
	if ( old != state.targetId && bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JKX_BOT_TARGET slot=%d target=%d react=%d time=%d\n", self.entityNumber,
						  best ? best->entityNumber : -1, Max( 0, state.timeToReact - now ), now );
	}
	state.enemyVisible = false;
	if ( !best ) {
		state.enemySeenTime = 0;
		state.enemyDistance = 0;
		return NULL;
	}
	// Compare challengers against the previous frame's eye distance, but
	// renew memory and permit direct fire only after this frame's eye trace.
	aim					= best->GetEyePosition( );
	state.enemyDistance = ( aim - eye ).Length( );
	state.enemyVisible	= OrgVisibleMP( self, eye, aim );
	if ( !state.enemyVisible ) {
		return NULL;
	}
	state.lastEnemySpotted = aim;
	state.enemySeenTime	   = now + jkx::botForgetMS;
	return best;
}

int jkxBotCombat::BotSelectIdealWeapon( jkxMultiplayerPlayer &self, const idDict &profile, idPlayer *enemy,
										float distance ) {
	const bool				 academy   = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	static const char *const weights[] = { "WP_BRYAR_PISTOL",	 "WP_BLASTER",	 "WP_SABER",	  "WP_DISRUPTOR",
										   "WP_BOWCASTER",		 "WP_REPEATER",	 "WP_DEMP2",	  "WP_FLECHETTE",
										   "WP_ROCKET_LAUNCHER", "WP_THERMAL",	 "WP_TRIP_MINE",  "WP_DET_PACK",
										   "WP_STUN_BATON",		 "WP_BRYAR_OLD", "WP_CONCUSSION", "WP_STUN_BATON" };
	int						 best	   = -1;
	int						 weight	   = -1;
	int						 available = 0;
	for ( int i = 0; i < ( academy ? 16 : 13 ); ++i ) {
		const int slot = jkx::BotWeaponSlotMP( academy, i );
		if ( !( self.inventory.weapons & ( 1 << slot ) ) ||
			 !jkx::BotWeaponSelectableMP( slot, academy, self.WeaponReserve( slot ), enemy != NULL, distance ) ) {
			continue;
		}
		available |= 1 << slot;
		// In both arena games BotAISetupClient overrides the personality
		// after loading it for a tournament opponent.
		const int preference = slot == 2 && gameLocal.gameType == GAME_DUEL ? 13 : profile.GetInt( weights[ slot ] );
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

bool CombatBotAI( jkxMultiplayerPlayer &self, jkxBot &state, usercmd_t &cmd, int weapon, float distance,
				  const jkxMultiplayerPlayer &enemy ) {
	const rvWeapon *active = self.weapon;
	if ( !active ) {
		return false;
	}
	const int start = active->IsType( jkxWeapon::Type )
						  ? static_cast<const jkxWeapon *>( active )->NetworkChargeStart( )
						  : active->ChargeStart( );
	const int now	= gameLocal.time;
	const int held	= start < 0 ? -1 : now - start;
	// Use the enemy origin for the firing cone. Lead and aim error affect
	// the view, while eye distance controls the width of the cone.
	const idAngles direction = ( jkx::OutcastActorOrigin( enemy ) - self.GetEyePosition( ) ).ToAngles( );
	if ( !BotInConeMP(
			 idMath::AngleDelta( idMath::AngleMod( direction.yaw ), idMath::AngleMod( self.viewAngles.yaw ) ),
			 idMath::AngleDelta( idMath::AngleMod( direction.pitch ), idMath::AngleMod( self.viewAngles.pitch ) ),
			 jkx::BotCombatHalfAngleMP( weapon, distance, held >= 0 ) ) ) {
		return false;
	}
	jkx::botFire_t choice;
	if ( weapon == 9 ) {
		const bool alternate = active->IsType( jkxWeaponThermal::Type ) &&
							   static_cast<const jkxWeaponThermal *>( active )->ChargeAlternate( );
		choice				 = jkx::BotThermalFireMP( distance, held, alternate );
	} else {
		const int lock = active->IsType( jkxWeaponRocket::Type )
							 ? static_cast<const jkxWeaponRocket *>( active )->BotLockTimeMP( now )
							 : 0;
		choice = jkx::ShouldSecondaryFire( weapon, distance, self.WeaponReserve( weapon ), held, state.altChargeTime,
										   lock, gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP );
		if ( held < 0 ) {
			state.altChargeTime = 500 + gameLocal.random.RandomInt( 501 );
		}
		choice = jkx::BotPrimaryChargeMP( choice, weapon, held, state.altChargeTime );
	}
	// Releasing both buttons lets the player's normal weapon path fire.
	if ( choice == jkx::botFire_t::secondary ) {
		cmd.buttons |= BUTTON_ZOOM;
	} else if ( choice == jkx::botFire_t::primary ) {
		cmd.buttons |= BUTTON_ATTACK;
	}
	return true;
}
