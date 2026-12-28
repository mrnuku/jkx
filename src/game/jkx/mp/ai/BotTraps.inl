// Copyright (C) 2026 JKX
#include "BotTraps.h"
#include "../../weapon/DeployedCharge.h"
#include "../../weapon/SaberBlade.h"

static void BotCheckDetPacks( jkxMultiplayerPlayer &self, jkxBot &state ) {
	// Allow a short guess after planting. Even a guessed target must have
	// a clear line to the pack, independent of the bot's own sight line.
	idEntityPtr<idPlayer> target;
	if ( state.targetId == -1 || !target.SetSpawnId( state.targetId ) || !target.GetEntity( ) ||
		 !jkx::BotGuessPackMP( state.enemyVisible, gameLocal.time, state.plantContinue ) ) {
		return;
	}
	idPlayer &enemy = *target.GetEntity( );
	// G_Find chooses the first owned pack by entity number, not the closest.
	for ( int i = MAX_CLIENTS; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *ent = gameLocal.entities[ i ];
		if ( !ent || ent->GetInstance( ) != self.GetInstance( ) || !ent->IsType( jkxDeployedCharge::Type ) ) {
			continue;
		}
		const jkxDeployedCharge *charge = static_cast<const jkxDeployedCharge *>( ent );
		if ( charge->GetOwner( ) != &self ) {
			continue;
		}
		const idVec3 *base = charge->DetPackBaseMP( );
		if ( !base ) {
			continue;
		}
		const idVec3 origin = jkx::OutcastActorOrigin( enemy );
		if ( jkx::BotPackRangeMP( ( origin - *base ).Length( ),
								  ( jkx::OutcastActorOrigin( self ) - *base ).Length( ) ) ) {
			trace_t trace;
			gameLocal.TracePoint( &enemy, trace, origin, *base, MASK_SOLID, &enemy );
			if ( trace.fraction == 1.0f ) {
				state.plantKillEmAll = gameLocal.time + 500;
			}
		}
		return;
	}
}

static bool BotSurfaceNear( jkxMultiplayerPlayer &self ) {
	const idVec3 origin = jkx::OutcastActorOrigin( self );
	trace_t		 trace;
	gameLocal.TracePoint( &self, trace, origin, origin + self.viewAngles.ToForward( ) * 64.0f, MASK_SOLID, &self );
	return trace.fraction != 1.0f;
}

static bool BotCanPlantMP( const jkxBot &state, const usercmd_t &cmd ) {
	return state.targetId != -1 && state.targetId == state.lastVisibleEnemyId && !state.enemyVisible &&
		   state.plantTime < gameLocal.time && !( cmd.buttons & ( BUTTON_ATTACK | BUTTON_ZOOM ) );
}

static int TrapWeaponMP( jkxMultiplayerPlayer &self, jkxBot &state, const usercmd_t &cmd ) {
	const int now = gameLocal.time;
	if ( state.plantContinue > now ) {
		jkxBotRoute::ClearDestinationDelay( self.entityNumber );
	}
	if ( state.targetId == -1 ) {
		state.lastVisibleEnemyId = -1;
	} else if ( state.enemyVisible ) {
		state.hereWhenSpotted	 = jkx::OutcastActorOrigin( self );
		state.lastVisibleEnemyId = state.targetId;
		state.forceWeaponSelect	 = 0;
	}
	const int weapons = self.inventory.weapons;
	if ( self.HasDetPackPlanted( ) ) {
		if ( !state.forceWeaponSelect && state.plantKillEmAll > now ) {
			state.forceWeaponSelect = 11;
		}
	} else if ( BotCanPlantMP( state, cmd ) ) {
		const float moved = ( jkx::OutcastActorOrigin( self ) - state.hereWhenSpotted ).Length( );
		if ( jkx::BotPlantNearMP( now, state.plantDecided, state.enemyDistance, moved ) &&
			 !( state.plantDecided > now && state.forceWeaponSelect == self.GetCurrentWeapon( ) ) ) {
			const int slot = jkx::BotHasTrapMP( weapons, 10, self.WeaponReserve( 10 ) ) ? 10 : 11;
			if ( state.forceWeaponSelect != slot && jkx::BotHasTrapMP( weapons, slot, self.WeaponReserve( slot ) ) &&
				 BotSurfaceNear( self ) ) {
				state.forceWeaponSelect = slot;
			}
		}
	} else if ( state.plantContinue < now ) {
		state.forceWeaponSelect = 0;
	}
	const int slot = state.forceWeaponSelect;
	return slot && jkx::BotHasTrapMP( weapons, slot, self.WeaponReserve( slot ) ) ? slot : 0;
}

static bool TrapAttackMP( jkxMultiplayerPlayer &self, jkxBot &state, usercmd_t &cmd ) {
	const int now	 = gameLocal.time;
	const int weapon = self.GetCurrentWeapon( );
	if ( self.HasDetPackPlanted( ) ) {
		// Check the previously armed window before extending it. Request the
		// player's alternate shot instead of directly exploding the packs.
		const bool blow = weapon == 11 && state.plantKillEmAll > now;
		BotCheckDetPacks( self, state );
		if ( blow ) {
			cmd.buttons |= BUTTON_ZOOM;
			return true;
		}
	}
	if ( state.plantContinue > now ) {
		if ( weapon != 11 || !self.HasDetPackPlanted( ) ) {
			cmd.buttons |= BUTTON_ATTACK;
		}
		return true;
	}
	if ( self.HasDetPackPlanted( ) || !BotCanPlantMP( state, cmd ) || !state.forceWeaponSelect ||
		 weapon != state.forceWeaponSelect ) {
		return false;
	}
	if ( state.plantDecided > now ) {
		cmd.buttons |= BUTTON_ATTACK;
		state.plantDecided	= 0;
		state.plantTime		= now + 15000;
		state.plantContinue = now + 500;
		return true;
	}
	if ( jkx::BotPlantNearMP( now, state.plantDecided, state.enemyDistance,
							  ( jkx::OutcastActorOrigin( self ) - state.hereWhenSpotted ).Length( ) ) &&
		 jkx::BotHasTrapMP( self.inventory.weapons, weapon, self.WeaponReserve( weapon ) ) && BotSurfaceNear( self ) ) {
		state.plantDecided = now + 1000;
		return true;
	}
	return false;
}
