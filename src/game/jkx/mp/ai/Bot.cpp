#include "../../../Game_local.h"
#include "../../../bots/Bot.h"
#include "../Player.h"
#include "../Holdable.h"
#include "../../jk2mp/BotRoute.h"
#include "../../jk2mp/ai/BotCombat.h"
#include "../../jk2mp/ai/BotTactics.h"
#include "../../weapon/WeaponRocket.h"
#include "../../jk2mp/ai/BotPersonality.h"
#include "../../jk3mp/ai/BotSaber.h"
#include "../../jk3mp/ai/BotTeam.h"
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
	if ( facing && distance < 512 && ranks.GetInt( "force_mindtrick_level" ) && energy >= 20 &&
		 !jkx::TrickActiveMP( ps.trickUntil, now ) ) {
		impulse = 58;
	} else if ( facing && ps.grippedUntil > now && ranks.GetInt( "force_push_level" ) && energy >= 20 ) {
		impulse = 54;
	} else if ( self.health < 25 && ranks.GetInt( "force_speed_level" ) && ps.speedUntil <= now && energy >= 50 ) {
		impulse = 56;
	} else if ( facing && distance < 256 && energy > 75 && ranks.GetInt( "force_pull_level" ) ) {
		impulse = 55;
	} else if ( jkx::BotMayHeal( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP, self.health,
								 ranks.GetInt( "force_heal_level" ), energy, state.targetId != -1,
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
	const bool academy		= self.GetGameTitle( ) == jkx::GAME_JK3;
	const int  distChange	= jkx::BotSeparationMP( weapon );
	const bool huntMaster	= !academy && jkx::JediMasterMP( ) && !self.IsJediMasterMP( );
	const bool strongMaster = huntMaster && static_cast<jkxMultiplayerPlayer *>( enemy )->IsJediMasterMP( ) &&
							  enemy->health > 40 && ( weapon < 8 || weapon == 12 );
	const int decision = jkx::BotRetreatMP( academy, ( gameLocal.world->spawnArgs.GetInt( "bot_levelFlags" ) & 4 ) != 0,
											gameLocal.gameType == GAME_CTF && enemy->IsFlagCarrier( ), huntMaster,
											strongMaster, gameLocal.time < state.chickenWussCalculationTime,
											self.RageActiveMP( ), gameLocal.time - self.BotState( ).electrifyTime,
											jkx::BotIsAChickenWuss( self.health, weapon == 15 ? 12 : weapon,
																	profile.GetBool( "saberspecialist" ),
																	enemy->GetCurrentWeapon( ) == 2, distance ) );
	const bool holding = decision == 2;
	const bool retreat = decision == 1;
	state.retreatToItem = jkx::RetreatToItem( state.retreatToItem, holding, retreat, distance, distChange );
	if ( retreat && !huntMaster ) {
		state.chickenWussCalculationTime = gameLocal.time + 10000;
	}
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

static bool SaberCombatHandlingJK3( jkxMultiplayerPlayer &self, jkxBot &state, const idPlayer &enemy, float distance,
									usercmd_t &cmd ) {
	const int now	= gameLocal.time;
	const int style = self.SaberStyle( );
	if ( state.saberPowerTime < now ) {
		state.saberPower	 = gameLocal.random.RandomInt( 10 ) < 5;
		state.saberPowerTime = now + 3000 + gameLocal.random.RandomInt( 12001 );
	}
	if ( jkx::BotCycleSaberJK3( style, self.spawnArgs.GetInt( "saber_offense" ), enemy.health, state.saberPower ) ) {
		state.RequestImpulse( cmd, jkx::saberAttackCycleImpulse );
	}
	if ( distance > 128 ) {
		return false;
	}
	if ( state.nextStrafeTime < now ) {
		state.meleeStrafeDir = !state.meleeStrafeDir;
		state.nextStrafeTime = now + 500 + gameLocal.random.RandomInt( 1301 );
	}
	if ( distance < 80 ) {
		state.strafe = state.meleeStrafeDir ? 127 : -127;
	}
	const idVec3 origin	   = self.GetPhysics( )->GetOrigin( );
	const idVec3 target	   = enemy.GetPhysics( )->GetOrigin( );
	idVec3		 direction = target - origin;
	direction.Normalize( );
	int mine;
	int theirs;
	int middle;
	if ( SaberFloor( self, target, theirs ) && SaberFloor( self, origin, mine ) && mine == theirs &&
		 SaberFloor( self, origin + direction * ( distance * 0.5f ), middle ) && middle == mine ) {
		if ( state.saberDefendDecideTime < now ) {
			state.saberDefending		= !state.saberDefending;
			state.saberDefendDecideTime = now + 500 + gameLocal.random.RandomInt( 1501 );
			if ( bot_debug.GetInteger( ) ) {
				gameLocal.Printf( "JKX_BOT_DEFEND slot=%d time=%d active=%d until=%d\n", self.entityNumber, now,
								  state.saberDefending, state.saberDefendDecideTime );
			}
		}
	} else if ( distance <= 56 ) {
		state.saberDefending = false;
		return true;
	}
	return false;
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

bool jkxBot::StandardBotAI( jkxMultiplayerPlayer &self, const idDict &profile, float skill, idAngles &angles,
							usercmd_t &cmd ) {
	jkxBot				 &state	   = jkxBot::ForClient( self.entityNumber );
	const int			  now	   = gameLocal.time;
	const float			  level	   = idMath::ClampFloat( 1, 5, skill );
	const int			  reaction = idMath::ClampInt( 0, 2000, profile.GetInt( "reflex", "500" ) / level );
	idEntityPtr<idPlayer> last;
	idPlayer   *previous	  = state.targetId != -1 && last.SetSpawnId( state.targetId ) ? last.GetEntity( ) : NULL;
	const float priorDistance = previous ? state.enemyDistance : idMath::INFINITY;
	idVec3		aim;
	jkxMultiplayerPlayer *enemy	   = jkxBotCombat::ScanForEnemies( self, state, reaction, aim );
	const float			  distance = enemy ? ( aim - self.GetEyePosition( ) ).Length( ) : idMath::INFINITY;
	const int			  weapon   = self.GetCurrentWeapon( );
	const int			  fallback = BotTryAnotherWeapon( self, weapon );
	const int			  trap	   = fallback < 0 ? TrapWeaponMP( self, state, cmd ) : 0;
	const int desired = fallback >= 0 ? fallback
						: trap		  ? trap
									  : jkxBotCombat::BotSelectIdealWeapon( self, profile, previous, priorDistance );
	if ( bot_debug.GetInteger( ) && now >= state.nextDecisionReport ) {
		gameLocal.Printf( "JKX_BOT_COMMAND slot=%d frame=%d weapon=%d desired=%d target=%d\n", self.entityNumber,
						  gameLocal.framenum, weapon, desired, enemy ? enemy->entityNumber : -1 );
		state.nextDecisionReport = now + 1000;
	}
	state.meleeApproach = false;
	state.strafe		= 0;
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
	GetIdealDestination( state, self, profile, enemy, weapon, distance );
	if ( trap && weapon != trap ) {
		return false;
	}
	if ( TrapAttackMP( self, state, cmd ) ) {
		return state.enemyVisible;
	}
	if ( self.BotState( ).flight.rank ) {
		state.saberThrowTime = now + 4000 + gameLocal.random.RandomInt( 6001 );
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
		UseForce( self, state, false, distance, cmd );
		return false;
	}
	if ( profile.GetFloat( "accuracy", "10" ) / level <= 8 ) {
		BotAimLeading( aim, *enemy, distance, jkx::BotWeaponCanLead( weapon ) );
	}
	idAngles goal = ( aim - self.GetEyePosition( ) ).ToAngles( );
	BotAimOffsetGoalAngles( state, self, *enemy, profile, level, goal );
	BotChangeViewAngles( state, self, profile, level, goal, angles, cmd );
	const bool	ready	= jkx::BotReactionReadyMP( now, state.timeToReact, state.enemySeenTime );
	const float error = Max( idMath::Fabs( idMath::AngleDelta( goal.yaw, angles.yaw ) ),
							 idMath::Fabs( idMath::AngleDelta( goal.pitch, angles.pitch ) ) );
	const bool	academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	const bool	closeStrike =
		ready && academy && weapon == 2 && desired == 2 && SaberCombatHandlingJK3( self, state, *enemy, distance, cmd );
	if ( !ready || UseForce( self, state, error <= 25, distance, cmd ) ) {
		return true;
	}
	if ( weapon == desired && jkx::BotMeleeMP( weapon ) ) {
		if ( distance <= 256 ) {
			state.meleeApproach = MeleeCombatHandling( self, state, *enemy, distance );
			cmd.buttons |= BUTTON_ATTACK;
		}
		return true;
	}
	if ( weapon == desired && weapon == 2 ) {
		if ( !academy && distance < 80 ) {
			MeleeCombatHandling( self, state, *enemy, distance );
		}
		const bool defend =
			academy && weapon == 2 && state.saberDefending && jkx::BotWeaponBlockableJK3( enemy->GetCurrentWeapon( ) );
		const bool flying = self.BotState( ).flight.rank != 0;
		const bool canThrow =
			academy ? jkx::BotCanThrowJK3( self.SaberStyle( ), distance, flying, now, state.saberThrowTime )
					: distance > 128 && distance < 800 && ( flying ? distance > 300 : now >= state.saberThrowTime );
		if ( !defend && ( closeStrike || distance <= 128 ) ) {
			cmd.buttons |= BUTTON_ATTACK;
		} else if ( weapon == 2 && canThrow &&
					( flying || ( error <= 15 && self.spawnArgs.GetInt( "saber_throw" ) &&
								  self.BotState( ).forcePower >= 20 ) ) ) {
			cmd.buttons |= BUTTON_ZOOM;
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
	const bool firing	 = jkx::BotFiringJK3( ( cmd.buttons & BUTTON_ATTACK ) != 0, primary ) ||
						   jkx::BotFiringJK3( ( cmd.buttons & BUTTON_ZOOM ) != 0, alternate );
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
		cmd.buttons &= ~( BUTTON_ATTACK | BUTTON_ZOOM | BUTTON_FORCE_GRIP | BUTTON_FORCE_LIGHTNING );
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
	if ( !ally || !gameLocal.IsTeamGame( ) || gameLocal.time < nextForceTime ||
		 ( cmd.buttons & ( BUTTON_FORCE_GRIP | BUTTON_FORCE_LIGHTNING ) ) ) {
		return;
	}
	const int power =
		jkx::BotTeamPowerJK3( other->health, static_cast<jkxMultiplayerPlayer *>( other )->BotState( ).forcePower,
							  self.BotState( ).forcePower, self.spawnArgs.GetInt( "force_team_heal_level" ),
							  self.spawnArgs.GetInt( "force_team_force_level" ) );
	if ( power && RequestImpulse( cmd, power ) ) {
		nextForceTime = gameLocal.time + 1000;
	}
}
