#include "../../../Game_local.h"
#include "../../mp/Player.h"
#include "../../mp/ai/Bot.h"
#include "../Holdable.h"
#include "../BotRoute.h"
#include "BotCombat.h"
#include "BotTactics.h"
#include "../../weapon/WeaponRocket.h"
#include "BotPersonality.h"
#include "Bot.h"

// Raven ai_main.c, BotUseInventoryItem and the supported StandardBotAI powers.
// Commands compete for one impulse edge. Held casts use their own buttons.
static void UseInventoryItem( jkxMultiplayerPlayer &self, jkxBot &state, bool visible, usercmd_t &cmd ) {
	const jkx::predictionState_t &ps = self.BotState( );
	if ( gameLocal.time < state.useTime ) {
		return;
	}
	if ( ( ps.medpac && self.health <= 50 && state.RequestImpulse( cmd, jkx::useBactaImpulse ) ) ||
		 ( self.HasPortableShield( ) && visible && state.runningToEscapeThreat &&
		   state.RequestImpulse( cmd, jkx::useShieldImpulse ) ) ||
		 ( self.HasSeeker( ) && visible && state.RequestImpulse( cmd, jkx::useSeekerImpulse ) ) ||
		 ( ps.sentry && visible && !ps.sentryDeployed && state.RequestImpulse( cmd, jkx::useSentryImpulse ) ) ) {
		state.useTime = gameLocal.time + 1000;
	}
}

static bool UseForce( jkxMultiplayerPlayer &self, jkxBot &state, bool facing, float distance, usercmd_t &cmd ) {
	const jkx::predictionState_t &ps	 = self.BotState( );
	const int					  now	 = gameLocal.time;
	const int					  energy = ps.forcePower;
	const idDict				 &ranks	 = self.spawnArgs;
	if ( facing && ps.gripUntil > now ) {
		cmd.buttons |= BUTTON_FORCE_GRIP;
		return true;
	}
	if ( facing && distance < 300 && ranks.GetInt( "force_lightning_level" ) && energy > 50 &&
		 ps.lightningReady <= now ) {
		cmd.buttons |= BUTTON_FORCE_LIGHTNING;
		return true;
	}
	if ( facing && distance < 256 && ranks.GetInt( "force_grip_level" ) && energy >= 30 && ps.gripReady <= now ) {
		cmd.buttons |= BUTTON_FORCE_GRIP;
		return true;
	}
	if ( now < state.nextForceTime ) {
		return false;
	}
	int impulse = 0;
	if ( facing && distance < 512 && ranks.GetInt( "force_mindtrick_level" ) && energy >= 20 && ps.trickUntil <= now ) {
		impulse = 58;
	} else if ( facing && ps.grippedUntil > now && ranks.GetInt( "force_push_level" ) && energy >= 20 ) {
		impulse = 54;
	} else if ( self.health < 25 && ranks.GetInt( "force_speed_level" ) && ps.speedUntil <= now && energy >= 50 ) {
		impulse = 56;
	} else if ( facing && distance < 256 && energy > 75 && ranks.GetInt( "force_pull_level" ) ) {
		impulse = 55;
	} else if ( jkx::BotMayHeal( self.health, ranks.GetInt( "force_heal_level" ), energy, state.targetId != -1,
								 jkxBotRoute::IsCamping( self.entityNumber ) ) ) {
		impulse = 57;
	}
	if ( impulse && state.RequestImpulse( cmd, impulse ) ) {
		state.nextForceTime = now + 1000;
		return true;
	}
	return false;
}

// BotIsAChickenWuss returns 2 during the direction hold. Keep the prior goal
// until reaching it, while still allowing close-range separation.
static void GetIdealDestination( jkxBot &state, const jkxMultiplayerPlayer &self, const idDict &profile,
								 idPlayer *enemy, int weapon, float distance ) {
	if ( !enemy ) {
		if ( state.targetId != -1 && gameLocal.time < state.chickenWussCalculationTime ) {
			return;
		}
		state.retreatToItem			= false;
		state.runningToEscapeThreat = false;
		state.seekCover				= false;
		return;
	}
	const bool melee	  = weapon == 2 || weapon == 12;
	const int  distChange = melee ? 1 : ( weapon == 4 || ( weapon >= 6 && weapon <= 11 ) ? 300 : 128 );
	const bool canRetreat = !( gameLocal.world->spawnArgs.GetInt( "bot_levelFlags" ) & 4 );
	const bool holding	  = canRetreat && gameLocal.time < state.chickenWussCalculationTime;
	const bool retreat =
		canRetreat && jkx::BotIsAChickenWuss( self.health, weapon, profile.GetBool( "saberspecialist" ),
											  enemy->GetCurrentWeapon( ) == 2, distance );
	state.retreatToItem = jkx::RetreatToItem( state.retreatToItem, holding, retreat, distance, distChange );
	if ( !holding && retreat ) {
		state.chickenWussCalculationTime = gameLocal.time + 10000;
	}
	state.runningToEscapeThreat = holding || retreat;
	if ( distance < distChange || ( !holding && retreat ) ) {
		state.seekCover = true;
	} else if ( !holding ) {
		state.seekCover = false;
	}
}

static void BotAimLeading( idVec3 &aim, const idPlayer &enemy, float distance, float leadAmount ) {
	idVec3		velocity = enemy.GetPhysics( )->GetLinearVelocity( );
	const float speed =
		Min( 400.0f, idMath::Fabs( velocity.x ) + idMath::Fabs( velocity.y ) + idMath::Fabs( velocity.z ) );
	if ( speed > 0 ) {
		velocity.Normalize( );
		aim += velocity * int( distance * 0.9f * leadAmount * speed * 0.0012f );
	}
}

static void CombatBotAI( jkxMultiplayerPlayer &self, jkxBot &state, usercmd_t &cmd, int weapon, float distance ) {
	const rvWeapon *active = self.weapon;
	if ( !active ) {
		return;
	}
	const int start = active->IsType( jkxWeapon::Type )
						  ? static_cast<const jkxWeapon *>( active )->NetworkChargeStart( )
						  : active->ChargeStart( );
	const int held	= start < 0 ? -1 : gameLocal.time - start;
	const int lockMsec =
		active->IsType( jkxWeaponRocket::Type ) ? static_cast<const jkxWeaponRocket *>( active )->LockTime( ) : 0;
	const int			 ammo = self.WeaponReserve( weapon == 0 ? 1 : weapon );
	const jkx::botFire_t choice =
		jkx::ShouldSecondaryFire( weapon, distance, ammo, held, state.altChargeTime, lockMsec );
	if ( held < 0 && ( weapon == 0 || weapon == 4 ) ) {
		state.altChargeTime = 500 + gameLocal.random.RandomInt( 501 );
	}
	if ( choice == jkx::botFire_t::secondary ) {
		cmd.buttons |= BUTTON_ZOOM;
	} else if ( choice == jkx::botFire_t::primary && ( weapon != 4 || held < state.altChargeTime ) ) {
		cmd.buttons |= BUTTON_ATTACK;
	}
}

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
	jkxBotPersonality::ForClient( self.entityNumber ).UpdateChat( self.entityNumber, enemy != NULL );
	GetIdealDestination( state, self, profile, enemy, weapon, distance );
	UseInventoryItem( self, state, enemy != NULL, cmd );
	if ( self.BotState( ).flight.rank ) {
		state.saberThrowTime = now + 4000 + gameLocal.random.RandomInt( 6001 );
	}
	if ( !enemy || distance >= 80 ) {
		state.strafe = 0;
	}
	if ( !enemy ) {
		UseForce( self, state, false, distance, cmd );
		return false;
	}
	if ( profile.GetFloat( "accuracy", "10" ) / level <= 8 ) {
		BotAimLeading( aim, *enemy, distance, jkx::BotWeaponCanLead( weapon ) );
	}
	if ( now >= state.aimOffsetTime ) {
		const float spread =
			profile.GetBool( "perfectaim" )
				? 0
				: profile.GetFloat( "accuracy", "10" ) / level /
					  jkxBotPersonality::ForClient( self.entityNumber ).AimDivisor( enemy->entityNumber );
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
	const bool	ready = now >= state.timeToReact;
	const float error = Max( idMath::Fabs( idMath::AngleDelta( goal.yaw, angles.yaw ) ),
							 idMath::Fabs( idMath::AngleDelta( goal.pitch, angles.pitch ) ) );
	if ( !ready || UseForce( self, state, error <= 25, distance, cmd ) ) {
		return true;
	}
	if ( weapon == desired && ( weapon == 2 || weapon == 12 ) ) {
		if ( distance < 80 && state.nextStrafeTime <= now ) {
			state.strafe		 = gameLocal.random.RandomInt( 2 ) ? 127 : -127;
			state.nextStrafeTime = now + 300 + gameLocal.random.RandomInt( 500 );
		}
		if ( linedUp && distance <= ( weapon == 2 ? 128 : 64 ) ) {
			cmd.buttons |= BUTTON_ATTACK;
		} else if ( weapon == 2 && distance > 128 && distance < 800 &&
					( self.BotState( ).flight.rank
						  ? distance > 300
						  : ( error <= 15 && now >= state.saberThrowTime && self.spawnArgs.GetInt( "saber_throw" ) &&
							  self.BotState( ).forcePower >= 20 ) ) ) {
			cmd.buttons |= BUTTON_ZOOM;
		}
		return true;
	}
	if ( linedUp && now >= state.timeToReact && weapon == desired && weapon >= 0 && weapon != 2 && weapon != 12 &&
		 ( weapon != 8 || distance > 256 ) ) {
		CombatBotAI( self, state, cmd, weapon, distance );
		if ( bot_debug.GetInteger( ) && now >= state.nextFireReport ) {
			gameLocal.Printf( "JKX_BOT_FIRE slot=%d target=%d weapon=%d distance=%.1f health=%d time=%d\n",
							  self.entityNumber, enemy->entityNumber, weapon, distance, enemy->health, now );
			state.nextFireReport = now + 500;
		}
	}
	return true;
}
