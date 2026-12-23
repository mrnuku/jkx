#include "../../Game_local.h"
#include "Siege.h"
#include "SiegeAction.h"
#include "SiegeTarget.h"

CLASS_DECLARATION( idTarget, jkxSiegeTarget )
EVENT( EV_Activate, jkxSiegeTarget::Event_Activate )
END_CLASS

void jkxSiegeTarget::Spawn( ) {
	visibleOnRadar = !spawnArgs.GetBool( "startOffRadar" );
	remaining	   = spawnArgs.GetInt( "count", "-1" );
}

void jkxSiegeTarget::Event_Activate( idEntity *activator ) {
	if ( gameLocal.isClient || IsUseInactive( ) || firing ) {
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
			visibleOnRadar = true;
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
