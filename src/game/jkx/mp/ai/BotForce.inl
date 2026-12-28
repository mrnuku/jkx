// Copyright (C) 2026 JKX
#include "BotForce.h"
#include "../../gamesys/ForceBindings.h"
#include "../MindTrick.h"

static idCVar bot_forcepowers( "bot_forcepowers", "1", CVAR_GAME | CVAR_INTEGER | CVAR_CHEAT,
							   "Allow multiplayer bots to use Force powers" );

static bool BotForceEnabled( ) {
	return jkx::BotForceEnabledMP( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, bot_forcepowers.GetInteger( ),
								   gameLocal.serverInfo.GetInt( "g_forcePowerDisable" ) );
}

static void UseForce( jkxMultiplayerPlayer &self, jkxBot &state, jkxMultiplayerPlayer *enemy, usercmd_t &cmd ) {
	if ( !BotForceEnabled( ) ) {
		return;
	}
	using fp = jkx::forceLoadout_t;
	fp powers;
	powers.side = self.spawnArgs.GetInt( "force_side" );
	for ( int i = fp::Heal; i <= fp::See; ++i ) {
		powers.level[ i ] = self.ForceRank( jkx::ForceBinding( i ).powerLevelKey );
	}
	const jkx::predictionState_t &ps = self.BotState( );
	jkx::botForceSituation_t	  s;
	s.academy  = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	s.health   = self.health;
	s.energy   = ps.forcePower;
	s.hasEnemy = state.targetId != -1;
	s.camping  = jkxBotRoute::CampTimerActive( self.entityNumber );
	if ( enemy ) {
		const int					  now	= gameLocal.time;
		const jkx::predictionState_t &other = enemy->BotState( );
		// StandardBotAI uses the actual origin for its 50 degree cone, not
		// projectile lead or the randomized angle used for weapon aiming.
		const idAngles direction = ( jkx::OutcastActorOrigin( *enemy ) - self.GetEyePosition( ) ).ToAngles( );
		s.facing		 = idMath::Fabs( idMath::AngleDelta( idMath::AngleMod( direction.yaw ),
															 idMath::AngleMod( self.viewAngles.yaw ) ) ) <= 25 &&
						   idMath::Fabs( idMath::AngleDelta( idMath::AngleMod( direction.pitch ),
															 idMath::AngleMod( self.viewAngles.pitch ) ) ) <= 25;
		s.visible		 = true;
		s.distance		 = state.enemyDistance;
		s.pushProjectile = state.doForcePush > now;
		s.gripped		 = ps.grippedUntil > now;
		s.crippled		 = self.GripCrippledJK3MP( );
		s.shocked		 = ps.electrifyTime >= now;
		s.gripping		 = ps.gripUntil != 0;
		s.enemySide		 = enemy->spawnArgs.GetInt( "force_side" );
		s.enemyEnergy	 = other.forcePower;
		s.enemySees		 = other.seeingUntil != 0;
		s.tricked		 = jkx::TrickActiveMP( other.trickUntil, now ) &&
						   ( other.trickTargets & jkx::MindTrickBit( self.entityNumber ) );
	}
	const int  power   = jkx::BotForceChoiceMP( powers, s );
	const bool hostile = jkx::BotHostilePowerMP( power );
	// A refused hostile choice doesn't fall through to a lower priority.
	if ( power < 0 || ( hostile && ( !enemy || !self.ForcePowerUsableOn( *enemy, power ) ||
									 state.botChallengingTime > gameLocal.time ) ) ) {
		return;
	}
	state.forceHostile	 = hostile;
	state.forceSelection = power;
	cmd.buttons |= BUTTON_FORCE;
}
