// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../bots/Bot.h"
#include "../Player.h"
#include "../Holdable.h"
#include "../../jk2mp/BotRoute.h"
#include "../../jk2mp/ai/BotCombat.h"
#include "../../jk2mp/ai/BotTactics.h"
#include "../../weapon/WeaponRocket.h"
#include "../../jk2mp/ai/BotPersonality.h"
#include "BotSaber.h"
#include "BotTeam.h"
#include "../../weapon/WeaponThermal.h"
#include "Bot.h"
#include "BotFrame.h"
#include "BotHearing.inl"
#include "../SlotImpulse.h"
#include "../ArenaSpecial.h"
#include "BotEngagement.h"
#include "../../jk2mp/ai/BotFirePolicy.h"
#include "BotAim.inl"
#include "BotTraps.inl"
#include "../../weapon/WeaponSaber.h"
#include "../../jk3mp/ai/BotChallenge.inl"

bool jkxBot::UsesRoster( ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	return variant == jkx::gameVariant_t::JK2MP || variant == jkx::gameVariant_t::JK3MP;
}

bool jkxBot::UsesArenaCommands( ) {
	const bool arenaMode = gameLocal.gameType == GAME_DM || gameLocal.gameType == GAME_TDM ||
						   gameLocal.gameType == GAME_CTF || gameLocal.gameType == GAME_DUEL;
	return jkx::BotCommandFrameMP( gameLocal.GameVariant( ), arenaMode );
}

bool jkxBot::RespawnAttack( int slot ) {
	return jkx::BotRespawnAttackMP( gameLocal.GameVariant( ), gameLocal.random.RandomInt( 10 ), gameLocal.time,
									jkxBotPersonality::ForClient( slot ).ChatTime( ) );
}

bool jkxBot::UsesRoutes( ) {
	return gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2MP || UsesArenaCommands( );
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
			if ( bots[ slot ].IsActive( ) && !idStr::Icmp( bots[ slot ].GetProfileName( ), candidate ) ) {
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

// Both ai_main.c paths remember an unseen aggressor without replacing
// an existing opponent. Only the normal sight pass can authorize fire.
void jkxBot::NoticeAttacker( jkxMultiplayerPlayer &self, idPlayer *source ) {
	jkxBot &state = ForClient( self.entityNumber );
	if ( state.targetId != -1 || !source || !jkxBotCombat::PassStandardEnemyChecks( self, source ) ||
		 !jkxBotPersonality::PassLovedOneCheck( self.entityNumber, source->entityNumber ) ) {
		return;
	}
	state.targetId		   = gameLocal.GetSpawnId( source );
	state.enemySeenTime	   = gameLocal.time + jkx::botForgetMS;
	state.enemyVisible	   = false;
	state.enemyDistance	   = 0;
	state.lastEnemySpotted = source->GetPhysics( )->GetOrigin( );
	if ( bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JKX_BOT_NOTICE slot=%d source=%d until=%d\n", self.entityNumber, source->entityNumber,
						  state.enemySeenTime );
	}
}

void jkxBot::BotDamageNotification( jkxMultiplayerPlayer &victim, idEntity *attacker, idEntity *inflictor ) {
	if ( !UsesArenaCommands( ) || victim.entityNumber < 0 || victim.entityNumber >= MAX_CLIENTS ) {
		return;
	}
	if ( attacker && attacker->IsType( idProjectile::Type ) ) {
		attacker = static_cast<idProjectile *>( attacker )->GetOwner( );
	}
	if ( !attacker || !attacker->IsType( idPlayer::Type ) ) {
		attacker = inflictor;
	}
	if ( !attacker || !attacker->IsType( idPlayer::Type ) || attacker->entityNumber < 0 ||
		 attacker->entityNumber >= MAX_CLIENTS ) {
		return;
	}
	// A human hit also withdraws the previous bot's claim on a kill.
	jkxBotPersonality::BotDamageNotification( victim.entityNumber, attacker->entityNumber );
	if ( botManager.IsBot( victim.entityNumber ) ) {
		NoticeAttacker( victim, static_cast<idPlayer *>( attacker ) );
	}
}

void jkxBot::Reset( ) {
	jkxBot fresh;
	*this = fresh;
}

void jkxBot::BeginFrame( usercmd_t &cmd ) {
	cmd.flags	   = ( cmd.flags & ~UCF_IMPULSE_SEQUENCE ) | impulseSequence;
	objectiveChecked = false;
	objectiveEscape	 = false;
	objectiveGoal	 = false;
	sentImpulse		 = false;
	forceSelection = -1;
	forceHostile   = false;
	saberMove	   = false;
	meleeApproach  = false;
	strafe		   = 0;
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

// Raven ai_main.c, BotUseInventoryItem and the supported StandardBotAI powers.
// Commands compete for one impulse edge. Held casts use their own buttons.
static void UseInventoryItem( jkxMultiplayerPlayer &self, jkxBot &state, bool visible, usercmd_t &cmd ) {
	const jkx::predictionState_t &ps = self.BotState( );
	const int impulse = jkx::BotHoldableMP( self.GetGameTitle( ) == jkx::GAME_JK3, self.health, ps.medpac, ps.medpacBig,
											visible, self.HasSeeker( ), ps.sentry && !ps.sentryDeployed,
											self.HasPortableShield( ), state.runningToEscapeThreat );
	if ( impulse && gameLocal.random.RandomInt( 10 ) < 5 ) {
		state.RequestImpulse( cmd, impulse );
	}
}

#include "BotForce.inl"

int BotRetreatDecisionMP( jkxBot &state, const jkxMultiplayerPlayer &self, const idDict &profile, idPlayer *enemy,
						  int weapon, float distance ) {
	const bool academy = self.GetGameTitle( ) == jkx::GAME_JK3;

	const bool huntMaster	= !academy && jkx::JediMasterMP( ) && !self.IsJediMasterMP( );
	const bool strongMaster = huntMaster && enemy && static_cast<jkxMultiplayerPlayer *>( enemy )->IsJediMasterMP( ) &&
							  enemy->health > 40 && ( weapon < 8 || weapon == 12 );
	const int  decision		= jkx::BotRetreatMP(
		academy, ( gameLocal.world->spawnArgs.GetInt( "bot_levelFlags" ) & 4 ) != 0,
		gameLocal.gameType == GAME_CTF && enemy && enemy->IsFlagCarrier( ), huntMaster, strongMaster,
		gameLocal.time < state.chickenWussCalculationTime, self.RageActiveMP( ),
		gameLocal.time - self.BotState( ).electrifyTime,
		jkx::BotIsAChickenWuss( self.health, weapon == 15 ? 12 : weapon, profile.GetBool( "saberspecialist" ),
								enemy && enemy->GetCurrentWeapon( ) == 2, distance ) );
	if ( decision == 1 && !huntMaster ) {
		state.chickenWussCalculationTime = gameLocal.time + 10000;
	}
	return decision;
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
	const int  distChange		= jkx::BotSeparationMP( weapon );
	const int  decision			= BotRetreatDecisionMP( state, self, profile, enemy, weapon, distance );
	const bool holding			= decision == 2;
	const bool retreat			= decision == 1;
	state.retreatToItem			= jkx::RetreatToItem( state.retreatToItem, holding, retreat, distance, distChange );
	state.runningToEscapeThreat = holding || retreat;
	if ( distance < distChange || ( !holding && retreat ) ) {
		state.seekCover = true;
	} else if ( !holding ) {
		state.seekCover = false;
	}
}

// Retail traces around the player origin 24 units above the soles. Native actors
// use the soles as their origin, so the same 56-unit hull starts at zero.
static bool SaberFloor( jkxMultiplayerPlayer &self, const idVec3 &point, int &floor ) {
	const idBounds bounds( idVec3( -15, -15, 0 ), idVec3( 15, 15, 56 ) );
	trace_t		   trace;
	gameLocal.TraceBounds( &self, trace, point, point - idVec3( 0, 0, 4096 ), bounds, MASK_SOLID, &self );
	floor = static_cast<int>( trace.endpos.z + 24 );
	return trace.fraction > 0 && trace.fraction < 1;
}

static bool MeleeCombatHandling( jkxMultiplayerPlayer &self, jkxBot &state, const idPlayer &enemy, float distance ) {
	const int now = gameLocal.time;
	if ( state.nextStrafeTime < now ) {
		state.meleeStrafeDir = !state.meleeStrafeDir;
		state.nextStrafeTime = now + 500 + gameLocal.random.RandomInt( 1301 );
	}
	state.strafe		   = state.meleeStrafeDir ? 127 : -127;
	const idVec3 origin	   = self.GetPhysics( )->GetOrigin( );
	const idVec3 target	   = enemy.GetPhysics( )->GetOrigin( );
	idVec3		 direction = target - origin;
	direction.Normalize( );
	int mine;
	int theirs;
	int middle;
	// Only override the route if both ends and the midpoint share a floor.
	return SaberFloor( self, target, theirs ) && SaberFloor( self, origin, mine ) &&
		   SaberFloor( self, origin + direction * ( distance * 0.5f ), middle ) &&
		   jkx::BotMeleeFootingMP( mine, middle, theirs );
}

static jkxSaberMoveController *BotSaberMoves( const idPlayer &actor ) {
	if ( actor.GetCurrentWeapon( ) != 2 || !actor.weapon || !actor.weapon->IsType( jkxWeaponSaber::Type ) ) {
		return NULL;
	}
	return &static_cast<jkxWeaponSaber *>( actor.weapon )->HeldMoves( );
}

static void SaberCombatHandling( jkxMultiplayerPlayer &self, jkxBot &state, const idPlayer &enemy, float distance,
								 usercmd_t &cmd ) {
	const int	 now	= gameLocal.time;
	const idVec3 origin = self.GetPhysics( )->GetOrigin( );
	const idVec3 target = enemy.GetPhysics( )->GetOrigin( );
	const bool	 level	= MeleeCombatHandling( self, state, enemy, distance );
	if ( distance >= 80 ) {
		state.strafe = 0;
	}
	if ( !level ) {
		if ( distance <= 56 ) {
			state.saberDefending = false;
			cmd.buttons |= BUTTON_ATTACK;
		}
		return;
	}
	if ( target.z > origin.z + 32 && !enemy.GetPhysics( )->HasGroundContacts( ) ) {
		state.saberJumpUntil = now + 100;
	}
	if ( state.saberDefendDecideTime < now ) {
		state.saberDefending		= !state.saberDefending;
		state.saberDefendDecideTime = now + 500 + gameLocal.random.RandomInt( 1501 );
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_DEFEND slot=%d time=%d active=%d until=%d\n", self.entityNumber, now,
							  state.saberDefending, state.saberDefendDecideTime );
		}
	}
	state.saberMove = true;
	state.saberGoal = target;
	if ( distance < 54 ) {
		state.saberGoal	  = origin;
		state.saberBFTime = 0;
	}
	const bool					  academy = self.GetGameTitle( ) == jkx::GAME_JK3;
	const jkxSaberMoveController *moves	  = academy ? BotSaberMoves( enemy ) : NULL;
	const jkx::saberMoveName_t	  move	  = moves ? moves->Current( ) : jkx::LS_NONE;
	const bool					  spin	  = move == jkx::LS_SPINATTACK || move == jkx::LS_SPINATTACK_DUAL ||
											move == jkx::LS_DUAL_SPIN_PROTECT || move == jkx::LS_STAFF_SOULCAL ||
											( move >= jkx::LS_A1_SPECIAL && move <= jkx::LS_A3_SPECIAL );
	const bool					  saber	  = enemy.GetCurrentWeapon( ) == 2;
	if ( jkx::BotSaberPauseMP( jkx::SaberSpecialContactJK3MP( move ), distance, now, state.saberBFTime,
							   state.saberBTime, state.saberStillUntil, state.saberSTime ) ) {
		state.saberStillUntil = now + 500 + gameLocal.random.RandomInt( 501 );
		state.saberSTime	  = now + 1200 + gameLocal.random.RandomInt( 601 );
		return;
	}
	const int roll = saber && distance < 80 ? 1 + gameLocal.random.RandomInt( 10 ) : 10;
	if ( jkx::BotSaberBackMP( saber, distance, roll, now, state.saberBFTime, state.saberBTime, spin ) ) {
		if ( state.saberBTime < now ) {
			state.saberBFTime = now + 900 + gameLocal.random.RandomInt( 401 );
			state.saberBTime  = now + 300 + gameLocal.random.RandomInt( 401 );
		}
		idVec3 away = origin - target;
		away.Normalize( );
		const int stop = jkx::BotSaberBackDistanceMP( academy, spin );
		for ( int i = academy ? 0 : 64; i <= stop; i += 64 ) {
			state.saberGoal = origin + away * i;
			// Don't back off a ledge. Trace from the Raven origin above the soles.
			const idVec3 start = state.saberGoal + idVec3( 0, 0, 24 );
			trace_t		 trace;
			gameLocal.TracePoint( &self, trace, start, start - idVec3( 0, 0, 64 ), MASK_SOLID, &self );
			if ( trace.fraction == 1 ) {
				state.saberGoal = target;
				break;
			}
		}
	} else if ( saber && distance >= 75 ) {
		state.saberBFTime = now + 700 + gameLocal.random.RandomInt( 601 );
		state.saberBTime  = 0;
	}
}

static void BotSaberCombatMP( jkxMultiplayerPlayer &self, jkxBot &state, const idPlayer &enemy, usercmd_t &cmd ) {
	const int now = gameLocal.time;
	if ( state.saberPowerTime < now ) {
		// Avoid using strong attacks constantly against healthy opponents.
		state.saberPower	 = gameLocal.random.RandomInt( 10 ) < 5;
		state.saberPowerTime = now + 3000 + gameLocal.random.RandomInt( 12001 );
	}
	if ( jkx::BotCycleSaberMP( self.SaberStyle( ), self.ForceRank( "saber_offense" ), enemy.health,
							   state.saberPower ) ) {
		state.RequestImpulse( cmd, jkx::saberAttackCycleImpulse );
	}
	const float distance = state.enemyDistance;
	if ( distance <= 128 ) {
		SaberCombatHandling( self, state, enemy, distance, cmd );
		return;
	}
	const bool flying = self.BotState( ).flight.rank != 0;
	if ( !jkx::BotCanThrowMP( self.SaberStyle( ), distance, flying, now, state.saberThrowTime ) ) {
		return;
	}
	const idAngles toEnemy =
		( enemy.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 ) - self.GetEyePosition( ) ).ToAngles( );
	const bool facing = idMath::Fabs( idMath::AngleDelta( toEnemy.yaw, self.viewAngles.yaw ) ) <= 15 &&
						idMath::Fabs( idMath::AngleDelta( toEnemy.pitch, self.viewAngles.pitch ) ) <= 15;
	if ( flying || ( self.ForceRank( "saber_throw" ) && facing ) ) {
		cmd.buttons &= ~BUTTON_ATTACK;
		cmd.buttons |= BUTTON_ZOOM;
	}
}

void jkxBot::SaberInputMP( jkxMultiplayerPlayer &self, usercmd_t &cmd ) {
	if ( self.GetCurrentWeapon( ) != 2 || botChallengingTime > gameLocal.time ) {
		return;
	}
	const jkxSaberMoveController *moves	 = BotSaberMoves( self );
	const bool					  locked = moves && moves->Paired( );
	idEntityPtr<idPlayer>		  target;
	idPlayer					 *enemy = targetId != -1 && target.SetSpawnId( targetId ) ? target.GetEntity( ) : NULL;
	const bool					  retrieve = self.GetGameTitle( ) == jkx::GAME_JK3 && self.BotState( ).flight.rank &&
											 !self.spawnArgs.GetBool( "saber_active", "1" );
	if ( retrieve || jkx::BotSaberAttackMP( ( cmd.buttons & BUTTON_ATTACK ) != 0, saberDefending,
											enemy ? enemy->GetCurrentWeapon( ) : -1, locked,
											locked ? gameLocal.random.RandomInt( 10 ) : 0 ) ) {
		cmd.buttons |= BUTTON_ATTACK;
		cmd.buttons &= ~BUTTON_ZOOM;
	} else {
		cmd.buttons &= ~BUTTON_ATTACK;
	}
}

static int BotChargeButtonMP( const jkxMultiplayerPlayer &self ) {
	if ( !self.weapon || !self.weapon->IsType( jkxWeapon::Type ) ||
		 static_cast<const jkxWeapon *>( self.weapon )->NetworkChargeStart( ) < 0 ) {
		return 0;
	}
	const int  slot		 = self.GetCurrentWeapon( );
	const bool alternate = self.weapon->IsType( jkxWeaponThermal::Type )
							   ? static_cast<const jkxWeaponThermal *>( self.weapon )->ChargeAlternate( )
							   : slot != 3 && slot != 4;
	return alternate ? BUTTON_ZOOM : BUTTON_ATTACK;
}

// ai_main.c checks an empty weapon before the forced and weighted choices.
// Take the first usable retail ordinal, even if a different weapon scores higher.
static int BotTryAnotherWeapon( const jkxMultiplayerPlayer &self, int weapon ) {
	const bool academy = self.GetGameTitle( ) == jkx::GAME_JK3;
	if ( weapon < 0 ||
		 self.WeaponReserve( weapon ) >= jkx::ShotCost( jkx::ArenaWeapon( weapon, academy ), false, academy ) ) {
		return -1;
	}
	for ( int i = 0; i < ( academy ? 16 : 13 ); ++i ) {
		const int slot = jkx::BotWeaponSlotMP( academy, i );
		if ( ( self.inventory.weapons & ( 1 << slot ) ) &&
			 self.WeaponReserve( slot ) >= jkx::ShotCost( jkx::ArenaWeapon( slot, academy ), false, academy ) ) {
			return slot;
		}
	}
	return -1;
}

#include "BotOrders.inl"
#include "BotSquad.inl"
#include "BotObjectiveAim.h"

// Both StandardBotAI paths aim at the brush center. A nearby opponent
// keeps the bot's attention even when the objective is in plain sight.
static bool BotShootGoalMP( jkxBot &state, jkxMultiplayerPlayer &self, const idDict &profile, float skill,
							idAngles &angles, usercmd_t &cmd ) {
	idEntity *goal = state.shootGoal.GetEntity( );
	if ( !goal || goal->GetInstance( ) != self.GetInstance( ) ||
		 !jkx::BotAimObjectiveMP( goal->health, goal->fl.takedamage, state.targetId != -1, state.enemyDistance ) ) {
		return false;
	}
	const idVec3   center	 = goal->GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idAngles direction = ( center - self.GetEyePosition( ) ).ToAngles( );
	BotChangeViewAngles( state, self, profile, skill, direction, angles, cmd );
	if ( jkx::BotObjectiveConeMP(
			 idMath::AngleDelta( idMath::AngleMod( direction.pitch ), idMath::AngleMod( self.viewAngles.pitch ) ),
			 idMath::AngleDelta( idMath::AngleMod( direction.yaw ), idMath::AngleMod( self.viewAngles.yaw ) ) ) ) {
		trace_t		 trace;
		const idVec3 origin = self.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
		gameLocal.TracePoint( &self, trace, origin, center, MASK_SOLID, &self );
		if ( trace.fraction == 1 || trace.c.entityNum == goal->entityNumber ) {
			cmd.buttons |= BUTTON_ATTACK;
		}
	}
	return true;
}

bool jkxBot::StandardBotAI( jkxMultiplayerPlayer &self, const idDict &profile, float skill, idAngles &angles,
							usercmd_t &cmd ) {
	jkxBot				 &state	   = jkxBot::ForClient( self.entityNumber );
	const int			  now	   = gameLocal.time;
	const float			  level	   = idMath::ClampFloat( 1, 5, skill );
	const int			  reaction = jkx::BotReactionMP( profile.GetInt( "reflex", "500" ), level );
	idEntityPtr<idPlayer> last;
	idPlayer   *previous	  = state.targetId != -1 && last.SetSpawnId( state.targetId ) ? last.GetEntity( ) : NULL;
	const float priorDistance = previous ? state.enemyDistance : idMath::INFINITY;
	idVec3		aim;
	CommanderBotAI( self, state );
	jkxMultiplayerPlayer *enemy = jkxBotCombat::ScanForEnemies( self, state, reaction, aim );
	BotScanForLeader( self, state );
	if ( BotAcceptDuelJK3MP( self, state, enemy, cmd ) ) {
		state.typing = false;
		return true;
	}
	const float distance = enemy ? ( aim - self.GetEyePosition( ) ).Length( ) : idMath::INFINITY;
	const int	weapon	 = self.GetCurrentWeapon( );
	const int	fallback = BotTryAnotherWeapon( self, weapon );
	const int	trap	 = fallback < 0 ? TrapWeaponMP( self, state, cmd ) : 0;
	const int	desired	 = fallback >= 0 ? fallback
						   : trap		 ? trap
										 : jkxBotCombat::BotSelectIdealWeapon( self, profile, previous, priorDistance );
	if ( bot_debug.GetInteger( ) && now >= state.nextDecisionReport ) {
		gameLocal.Printf( "JKX_BOT_COMMAND slot=%d frame=%d weapon=%d desired=%d target=%d\n", self.entityNumber,
						  gameLocal.framenum, weapon, desired, enemy ? enemy->entityNumber : -1 );
		state.nextDecisionReport = now + 1000;
	}
	UseInventoryItem( self, state, enemy != NULL, cmd );
	if ( desired >= 0 && weapon != desired && self.GetIdealWeapon( ) != desired &&
		 state.RequestImpulse( cmd, jkx::ArenaWeaponImpulse( desired ) ) ) {
		state.typing = false;
		return false;
	}
	state.typing =
		jkxBotPersonality::ForClient( self.entityNumber ).UpdateChat( self.entityNumber, state.enemyVisible );
	if ( state.typing ) {
		return false;
	}
	if ( gameLocal.mpGame.ObjectiveRoundMP( ) ) {
		state.objectiveChecked = true;
		state.objectiveEscape  = jkxBotRoute::EscapeHazard( &self, skill );
		state.objectiveGoal	   = !state.objectiveEscape && !jkxBotRoute::IsCamping( self.entityNumber ) &&
								 jkxBotRoute::ObjectiveTakesPriorityMP( &self );
	}
	if ( state.objectiveGoal ) {
		state.runningToEscapeThreat = state.siegeState != 0;
	} else {
		GetIdealDestination( state, self, profile, enemy, weapon, distance );
	}
	if ( trap && weapon != trap ) {
		return false;
	}
	if ( TrapAttackMP( self, state, cmd ) ) {
		return state.enemyVisible;
	}
	UseForce( self, state, enemy, cmd );
	if ( self.BotState( ).flight.rank ) {
		state.saberThrowTime = now + 4000 + gameLocal.random.RandomInt( 6001 );
	}

	// Both releases run saber movement and throws independently of the
	// visible target reaction gate that authorizes ordinary attack.
	if ( weapon == 2 && state.targetId != -1 ) {
		idEntityPtr<idPlayer> target;
		if ( target.SetSpawnId( state.targetId ) && target.GetEntity( ) ) {
			BotSaberCombatMP( self, state, *target.GetEntity( ), cmd );
		}
	}
	if ( state.objectiveGoal && BotShootGoalMP( state, self, profile, level, angles, cmd ) ) {
		return true;
	}
	if ( !enemy ) {
		if ( state.targetId != -1 && jkx::BotReactionReadyMP( now, state.timeToReact, state.enemySeenTime ) ) {
			// Keep a charged shot while searching the last sighting, without tracking through cover.
			cmd.buttons |= BotChargeButtonMP( self );
			const idVec3 eye = self.GetEyePosition( );
			trace_t		 trace;
			gameLocal.TracePoint( &self, trace, eye, state.lastEnemySpotted, MASK_SOLID, &self );
			if ( trace.fraction == 1 ) {
				BotChangeViewAngles( state, self, profile, level, ( state.lastEnemySpotted - eye ).ToAngles( ), angles,
									 cmd );
				return true;
			}
		}
		return false;
	}
	if ( profile.GetFloat( "accuracy", "10" ) / level <= 8 ) {
		BotAimLeading( aim, *enemy, distance, jkx::BotWeaponCanLead( weapon ) );
	}
	idAngles goal = ( aim - self.GetEyePosition( ) ).ToAngles( );
	BotAimOffsetGoalAngles( state, self, *enemy, profile, level, goal );
	BotChangeViewAngles( state, self, profile, level, goal, angles, cmd );
	const bool ready = jkx::BotReactionReadyMP( now, state.timeToReact, state.enemySeenTime );
	if ( !ready ) {
		return true;
	}
	if ( weapon == desired && jkx::BotMeleeMP( weapon ) ) {
		if ( distance <= 256 ) {
			state.meleeApproach = MeleeCombatHandling( self, state, *enemy, distance );
			cmd.buttons |= BUTTON_ATTACK;
		}
		return true;
	}
	if ( weapon == 2 ) {
		if ( distance <= 128 ) {
			cmd.buttons |= BUTTON_ATTACK;
		}
		return true;
	}
	if ( weapon == desired && weapon >= 0 && CombatBotAI( self, state, cmd, weapon, distance, *enemy ) ) {
		if ( bot_debug.GetInteger( ) && now >= state.nextFireReport ) {
			gameLocal.Printf( "JKX_BOT_FIRE slot=%d target=%d weapon=%d distance=%.1f health=%d time=%d\n",
							  self.entityNumber, enemy->entityNumber, weapon, distance, enemy->health, now );
			state.nextFireReport = now + 500;
		}
	}
	return true;
}

void jkxBot::CheckForFriendInLOF( jkxMultiplayerPlayer &self, usercmd_t &cmd ) {


	const int  held		 = BotChargeButtonMP( self );
	const bool primary	 = held == BUTTON_ATTACK;
	const bool alternate = held == BUTTON_ZOOM;
	const bool firing	 = jkx::BotFiringMP( ( cmd.buttons & BUTTON_ATTACK ) != 0, primary ) ||
						   jkx::BotFiringMP( ( cmd.buttons & BUTTON_ZOOM ) != 0, alternate );
	if ( !firing && !gameLocal.IsTeamGame( ) ) {
		return;
	}
	const idVec3   eye = self.GetEyePosition( );
	const idBounds bounds( idVec3( -3, -3, -3 ), idVec3( 3, 3, 3 ) );
	trace_t		   trace;
	gameLocal.TraceBounds( &self, trace, eye, eye + self.viewAngles.ToForward( ) * 2048, bounds, MASK_PLAYERSOLID,
						   &self );
	if ( trace.fraction >= 1 || trace.c.entityNum < 0 || trace.c.entityNum >= gameLocal.numClients ) {
		return;
	}
	idPlayer *other = gameLocal.GetClientByNum( trace.c.entityNum );
	if ( !other || !other->IsType( jkxMultiplayerPlayer::Type ) || other->health <= 0 || other->spectating ) {
		return;
	}
	const bool ally = jkxMultiplayerPlayer::OnSameTeam( self, *other );
	if ( !ally && jkxBotPersonality::PassLovedOneCheck( self.entityNumber, other->entityNumber ) ) {
		return;
	}
	if ( firing ) {
		cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM );
		if ( forceHostile ) {
			cmd.buttons &= ~BUTTON_FORCE;
			forceSelection = -1;
			forceHostile   = false;
		}
		if ( primary ) {
			cmd.buttons |= BUTTON_ATTACK;
		} else if ( alternate ) {
			cmd.buttons |= BUTTON_ZOOM;
		}
		if ( bot_debug.GetInteger( ) ) {
			gameLocal.Printf( "JKX_BOT_HOLD slot=%d friend=%d frame=%d charging=%d\n", self.entityNumber,
							  other->entityNumber, gameLocal.framenum, held != 0 );
		}
	}
	if ( forceSelection >= 0 || !BotForceEnabled( ) ) {
		return;
	}
	const int power =
		jkx::BotTeamPowerMP( other->health, static_cast<jkxMultiplayerPlayer *>( other )->BotState( ).forcePower,
							 self.BotState( ).forcePower, self.ForceRank( "force_team_heal_level" ),
							 self.ForceRank( "force_team_force_level" ) );
	if ( power >= 0 ) {
		forceSelection = power;
		cmd.buttons |= BUTTON_FORCE;
	}
}
