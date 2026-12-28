// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "Siege.h"
#include "SiegeAction.h"
#include "SiegeTarget.h"
#include "hud/Radar.h"

CLASS_DECLARATION( idTarget, jkxSiegeTarget )
EVENT( EV_Activate, jkxSiegeTarget::Event_Activate )
END_CLASS

// Siege objectives already replicate completion by side. Send discovery
// separately so a late join sees revealed but still incomplete objectives.
static const int radarFlags = CVAR_GAME | CVAR_INTEGER | CVAR_NETWORKSYNC | CVAR_ROM;
static idCVar	 g_siegeRadar1( "g_siegeRadar1", "0", radarFlags, "First side visible Siege goals" );
static idCVar	 g_siegeRadar2( "g_siegeRadar2", "0", radarFlags, "Second side visible Siege goals" );
static idCVar	 g_siegeRadarIcons( "g_siegeRadarIcons", "0", radarFlags, "Visible Siege radar markers" );

void jkxSiegeTarget::SetRadar( bool visible ) {
	visibleOnRadar	 = visible;
	const int marker = spawnArgs.GetInt( "radar_marker" );
	const int side	 = spawnArgs.GetInt( "side" );
	const int index	 = marker ? marker : spawnArgs.GetInt( "objective" );
	if ( index < 1 || index > ( marker ? 31 : 16 ) || ( !marker && side != 1 && side != 2 ) ||
		 spawnArgs.GetBool( "decomplete" ) || gameLocal.isClient || !jkx::SiegeJK3MP( ) ) {
		return;
	}
	idCVar	 &mask = marker ? g_siegeRadarIcons : side == 1 ? g_siegeRadar1 : g_siegeRadar2;
	const int bit  = 1 << ( index - 1 );
	mask.SetInteger( visible ? mask.GetInteger( ) | bit : mask.GetInteger( ) & ~bit );
}

bool jkxSiegeTarget::OnRadar( ) const {
	const int marker = spawnArgs.GetInt( "radar_marker" );
	if ( marker ) {
		return marker > 0 && marker <= 31 && ( g_siegeRadarIcons.GetInteger( ) & ( 1 << ( marker - 1 ) ) );
	}
	const int side		= spawnArgs.GetInt( "side" );
	const int objective = spawnArgs.GetInt( "objective" );
	if ( ( side != 1 && side != 2 ) || objective < 1 || objective > 16 || spawnArgs.GetBool( "decomplete" ) ) {
		return false;
	}
	const int mask		= ( side == 1 ? g_siegeRadar1 : g_siegeRadar2 ).GetInteger( );
	const int completed = cvarSystem->GetCVarInteger( side == 1 ? "g_siegeObjectives1" : "g_siegeObjectives2" );
	return jkx::ShowObjectiveJK3MP( objective, completed, mask & ( 1 << ( objective - 1 ) ) );
}

void jkxSiegeTarget::Spawn( ) {
	SetRadar( !spawnArgs.GetBool( "startOffRadar" ) );
	remaining = spawnArgs.GetInt( "count", "-1" );
}

void jkxSiegeTarget::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isClient || IsUseInactive( ) || firing ) {
		return;
	}
	if ( spawnArgs.GetInt( "radar_marker" ) ) {
		if ( jkx::SiegeJK3MP( ) ) {
			SetRadar( !visibleOnRadar );
		}
		return;
	}
	// g_target.c registers these state setters in every Academy mode.
	if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && spawnArgs.FindKey( "set_active" ) ) {
		// target_activate_use and target_deactivate_use start BSET_USE on
		// the setter itself before changing the entire named group.
		const idStr callback = spawnArgs.GetString( "function" );
		if ( GetGameTitle( ) == jkx::GAME_JK3 && !callback.IsEmpty( ) ) {
			const function_t *function = FindTargetScript( callback, *this );
			if ( function ) {
				idEntityPtr<jkxSiegeTarget> self( this );
				firing = true;
				RunTargetScript( function, this, callback, *this );
				if ( !self.GetEntity( ) ) {
					return;
				}
				firing = false;
			}
		}
		SetActiveState( spawnArgs.GetString( "source_target" ), spawnArgs.GetBool( "set_active" ) );
		return;
	}
	const int objective = spawnArgs.GetInt( "objective" );
	const int side		= spawnArgs.GetInt( "side" );
	switch ( jkx::SiegeActionJK3MP( gameLocal.GameVariant( ), gameLocal.mpGame.ObjectiveRoundMP( ),
									spawnArgs.GetBool( "decomplete" ), spawnArgs.GetBool( "end_round" ), side,
									objective ) ) {
		case jkx::siegeAction_t::SKIP_TARGET:
			return;
		case jkx::siegeAction_t::UNDO:
			gameLocal.mpGame.UndoObjectiveMP( side, objective );
			return;
		case jkx::siegeAction_t::END:
			gameLocal.mpGame.SiegeEndTargetJK3MP( );
			return;
		case jkx::siegeAction_t::TRIGGER:
			break;
	}
	// The round owns completion. After decompTriggerUse the same trigger
	// can score again without a second reveal or changes to its counters.
	if ( remaining == 0 || ( objective && !gameLocal.mpGame.CanCompleteObjectiveMP( side, objective ) ) ) {
		return;
	}
	idEntityPtr<jkxSiegeTarget> self( this );
	firing = true;
	UseTargets( activator );
	if ( self.GetEntity( ) ) {
		firing = false;
	}
}

void jkxSiegeTarget::UseTargets( idEntity *activator ) {
	const int					objective = spawnArgs.GetInt( "objective" );
	const int					side	  = spawnArgs.GetInt( "side" );
	const bool					log		  = cvarSystem->GetCVarBool( "d_predictionLog" );
	idEntityPtr<jkxSiegeTarget> self( this );
	idEntityPtr<idEntity>		user( activator );
	if ( objective ) {
		if ( !visibleOnRadar ) {
			SetRadar( true );
			if ( log ) {
				gameLocal.Printf( "JKX_SIEGE_REVEAL side=%d objective=%d\n", side, objective );
			}
			return;
		}
		const idDict *map = MultiplayerResolveMapDecl( gameLocal.serverInfo.GetString( "si_map" ) );
		if ( !map || !map->FindKey( va( "siege%d_obj%d_final", side, objective ) ) ) {
			gameLocal.Warning( "Missing Siege definition for %s", GetName( ) );
			return;
		}
		const idStr group = map->GetString( va( "siege%d_obj%d_target", side, objective ) );
		// UseSiegeTarget and UseSagaTarget both require an activator, but
		// an uncredited objective can still advance the round.
		if ( activator && !group.IsEmpty( ) ) {
			ActivateNamedTargets( group, GetName( ), activator );
			if ( !self.GetEntity( ) ) {
				return;
			}
		}
	} else if ( remaining > 0 ) {
		--remaining;
		if ( log ) {
			gameLocal.Printf( "JKX_SIEGE_COUNTER entity=%s remaining=%d\n", GetName( ), remaining );
		}
	} else if ( spawnArgs.GetFloat( "wait" ) == -1 ) {
		PostEventMS( &EV_Remove, 0 );
	}
	const idStr target = spawnArgs.GetString( remaining > 0 ? "counter_target2" : "source_target" );
	if ( ( !objective || user.GetEntity( ) ) && ( !target.IsEmpty( ) || ( !objective && remaining <= 0 ) ) ) {
		ActivateNamedTargets( target, GetName( ), user.GetEntity( ) );
	}
	if ( objective ) {
		gameLocal.mpGame.CompleteObjectiveMP( side, objective, user.GetEntity( ) );
	}
	if ( objective && self.GetEntity( ) && log ) {
		gameLocal.Printf( "JKX_SIEGE_OBJECTIVE side=%d objective=%d\n", side, objective );
	}
}
