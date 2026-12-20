#include "../../Game_local.h"
#include "WorldTarget.h"
#include "TargetPolicy.h"
#include "../mp/Player.h"

static const idEventDef EV_WorldTargetFire( "<jkxWorldTargetFire>", "E" );

CLASS_DECLARATION( idTarget, jkxWorldTarget )
EVENT( EV_Activate, jkxWorldTarget::Event_Activate )
EVENT( EV_WorldTargetFire, jkxWorldTarget::Event_Fire )
END_CLASS

// G_ParseField and target_change_parm_use both call Q3_SetParm. A positive
// increment in the map is evaluated at spawn, before this receiver is ever used.
static void SetParm( idDict &args, const char *key, const char *value, bool spawning ) {
	char  parm[ 64 ]; // Raven MAX_PARM_STRING_LENGTH is the original MAX_QPATH.
	float increment = 0.0f;
	if ( ( value[ 0 ] == '+' || value[ 0 ] == '-' ) && value[ 1 ] ) {
		increment = float( atof( value + 1 ) * ( value[ 0 ] == '-' ? -1 : 1 ) );
	}
	if ( increment ) {
		if ( !spawning ) {
			increment += atof( args.GetString( key ) );
		}
		idStr::snPrintf( parm, sizeof( parm ), "%f", increment );
	} else {
		// In particular "+0" and "-0" are literal strings, not increments.
		idStr::Copynz( parm, value, sizeof( parm ) );
		if ( idStr::Length( value ) >= int( sizeof( parm ) ) ) {
			gameLocal.Warning( "SET_PARM: %s truncated to '%s'", key, parm );
		}
	}
	args.Set( key, parm );
}

void jkxWorldTarget::ChangeParms( idEntity &activator, bool spawning ) {
	bool present = false;
	for ( int slot = 1; slot <= 16; ++slot ) {
		char key[ 24 ];
		idStr::snPrintf( key, sizeof( key ), "source_parm%d", slot );
		const char *value = spawnArgs.GetString( key );
		if ( *value ) {
			present = true;
			SetParm( activator.spawnArgs, key, value, spawning );
		}
	}
	if ( spawning && !present ) {
		spawnArgs.SetBool( "use_disabled", true );
	}
}

void jkxWorldTarget::Spawn( ) {
	if ( gameLocal.isClient || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return;
	}
	const char *type  = spawnArgs.GetString( "source_classname" );
	const int	flags = spawnArgs.GetInt( "source_spawnflags" );
	if ( !gameLocal.isMultiplayer && !idStr::Icmp( type, "target_change_parm" ) ) {
		ChangeParms( *this, true );
	} else if ( !idStr::Icmp( type, "trigger_always" ) ) {
		// Leave time for the rest of the map's targets to spawn.
		Schedule( gameLocal.time + 300, this );
	} else if ( !idStr::Icmp( type, "func_timer" ) ) {
		const float wait   = spawnArgs.GetFloat( "wait", "1" );
		const float random = spawnArgs.GetFloat( "random", "1" );
		if ( random >= wait ) {
			gameLocal.Warning( "func_timer '%s' has random >= wait", GetName( ) );
		}
		if ( flags & 1 ) {
			Schedule( gameLocal.time + jkx::TARGET_FRAME_TIME, this );
		}
	} else if ( !idStr::Icmp( type, "target_counter" ) ) {
		spawnArgs.SetInt( "counter_remaining", jkx::CounterStart( spawnArgs.GetInt( "count" ) ) );
	} else if ( !idStr::Icmp( type, "target_relay" ) && ( flags & 128 ) ) {
		SetInactive( true );
	}
}

void jkxWorldTarget::Schedule( int deadline, idEntity *activator ) {
	// Native savegames retain both the pending event's activator and its time.
	// Keep the logical nextthink for retrigger and timer toggle decisions.
	CancelEvents( &EV_WorldTargetFire );
	spawnArgs.SetInt( "nextthink", deadline );
	if ( deadline > 0 ) {
		// A past-due timer runs on the next tick, never recursively this tick.
		PostEventMS( &EV_WorldTargetFire, Max( 1, deadline - gameLocal.time ), activator );
	}
}

bool jkxWorldTarget::UseBehavior( ) {
	if ( gameLocal.isMultiplayer ) {
		return true;
	}
	const idStr callback = spawnArgs.GetString( "function" );
	if ( callback.IsEmpty( ) ) {
		return true;
	}
	idEntityPtr<idEntity> self( this );
	const function_t	 *function = FindTargetScript( callback, *this );
	if ( function ) {
		RunTargetScript( function, this, callback, *this );
	}
	return self.GetEntity( ) != NULL;
}

void jkxWorldTarget::FireGroup( idEntity *activator, const char *key ) {
	const char *target = spawnArgs.GetString( key );
	if ( target[ 0 ] ) {
		ActivateNamedTargets( target, GetName( ), activator );
	}
}

idEntity *jkxWorldTarget::PickTarget( const char *target, bool randomUse ) const {
	// G_PickTarget chooses among the first 32 matches. target_random_use
	// instead counts all other entities and skips the draw for a lone match.
	// Neither filters out inactive or unusable recipients before selection.
	if ( !target[ 0 ] ) {
		return NULL;
	}
	idList<idEntity *> choices;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *other = gameLocal.entities[ i ];
		if ( !other || ( randomUse && other == this ) || other->GetInstance( ) != GetInstance( ) ||
			 idStr::Icmp( target, other->spawnArgs.GetString( "source_targetname" ) ) ) {
			continue;
		}
		choices.Append( other );
		if ( !randomUse && choices.Num( ) == jkx::MAX_TARGET_CHOICES ) {
			break;
		}
	}
	if ( !choices.Num( ) ) {
		if ( !randomUse ) {
			gameLocal.Warning( "G_PickTarget: target %s not found", target );
		}
		return NULL;
	}
	return choices[ randomUse && choices.Num( ) == 1 ? 0 : gameLocal.random.RandomInt( choices.Num( ) ) ];
}

void jkxWorldTarget::FireRandom( idEntity *activator, bool randomUse ) {
	idEntity *choice = PickTarget( spawnArgs.GetString( "source_target" ), randomUse );
	if ( !choice || choice == this || choice->IsUseInactive( ) ) {
		return;
	}
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> receiver( choice );
	idEntityPtr<idEntity> user( activator );
	choice->Signal( SIG_TRIGGER );
	if ( self.GetEntity( ) && receiver.GetEntity( ) && !choice->IsUseInactive( ) &&
		 choice->RespondsTo( EV_Activate ) ) {
		choice->ProcessEvent( &EV_Activate, user.GetEntity( ) );
	}
}

void jkxWorldTarget::UseRandom( idEntity *activator, int flags ) {
	if ( !UseBehavior( ) ) {
		return;
	}
	if ( flags & 1 ) {
		spawnArgs.SetBool( "use_disabled", true );
	}
	FireRandom( activator, true );
}

void jkxWorldTarget::UseCounter( idEntity *activator, int flags ) {
	const int count = spawnArgs.GetInt( "counter_remaining" );
	if ( !count ) {
		return;
	}
	spawnArgs.SetInt( "counter_remaining", count - 1 );
	if ( gameLocal.isMultiplayer && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_SIEGE_COUNTER entity=%s remaining=%d\n", GetName( ), count - 1 );
	}
	if ( count != 1 ) {
		FireGroup( activator, "counter_target2" );
		return;
	}
	if ( !UseBehavior( ) ) {
		return;
	}
	// Unlike a relay, the INACTIVE flag takes effect on completion.
	if ( flags & 128 ) {
		SetInactive( true );
	}
	idEntityPtr<idEntity> self( this );
	FireGroup( activator );
	if ( self.GetEntity( ) && !spawnArgs.GetInt( "counter_remaining" ) ) {
		int bounceCount = spawnArgs.GetInt( "bounceCount" );
		if ( bounceCount ) {
			spawnArgs.SetInt( "counter_remaining", jkx::ResetCounter( spawnArgs.GetInt( "count" ), bounceCount ) );
			spawnArgs.SetInt( "bounceCount", bounceCount );
		}
	}
}

void jkxWorldTarget::FireRelay( idEntity *activator, int flags ) {
	if ( !UseBehavior( ) ) {
		return;
	}
	if ( gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && spawnArgs.GetFloat( "wait" ) == -1 ) {
		PostEventMS( &EV_Remove, jkx::TARGET_FRAME_TIME );
	}
	if ( flags & 4 ) {
		FireRandom( activator, false );
	} else {
		FireGroup( activator );
	}
}

void jkxWorldTarget::UseRelay( idEntity *activator, int flags ) {
	if ( activator && activator->IsType( idActor::Type ) ) {
		const idActor *actor = static_cast<idActor *>( activator );
		if ( !jkx::RelayAllowsClient( flags, gameLocal.isMultiplayer && actor->team == TEAM_MARINE,
									  gameLocal.isMultiplayer && actor->team == TEAM_STROGG ) ) {
			return;
		}
	}
	if ( gameLocal.isMultiplayer ) {
		FireRelay( activator, flags );
		return;
	}
	if ( spawnArgs.GetInt( "next_use" ) > gameLocal.time ) {
		return;
	}
	const float delay = spawnArgs.GetFloat( "delay" );
	if ( delay ) {
		// Raven's deferred branch returns before the wait/one-shot decision.
		Schedule( gameLocal.time + SEC2MS( delay ), activator );
		return;
	}
	idEntityPtr<idEntity> self( this );
	FireRelay( activator, flags );
	if ( self.GetEntity( ) ) {
		const float wait = spawnArgs.GetFloat( "wait" );
		if ( wait < 0 ) {
			spawnArgs.SetBool( "use_disabled", true );
		} else {
			spawnArgs.SetInt( "next_use", gameLocal.time + SEC2MS( wait ) );
		}
	}
}

void jkxWorldTarget::FireTimer( idEntity *activator ) {
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> user( activator );
	FireGroup( activator );
	if ( self.GetEntity( ) ) {
		const float wait   = spawnArgs.GetFloat( "wait", "1" );
		const float random = jkx::TimerRandom( GetGameTitle( ), wait, spawnArgs.GetFloat( "random", "1" ) );
		Schedule( jkx::TargetDeadline( gameLocal.time, wait, random, gameLocal.random.CRandomFloat( ) ),
				  user.GetEntity( ) );
	}
}

void jkxWorldTarget::Event_Fire( idEntity *activator ) {
	idEntityPtr<jkxWorldTarget> self( this );
	firing = true;
	spawnArgs.SetInt( "nextthink", 0 );
	const idStr type = spawnArgs.GetString( "source_classname" );
	if ( !type.Icmp( "func_timer" ) ) {
		FireTimer( activator );
	} else if ( !type.Icmp( "target_relay" ) ) {
		FireRelay( activator, spawnArgs.GetInt( "source_spawnflags" ) );
	} else {
		FireGroup( activator );
		if ( self.GetEntity( ) && !type.Icmp( "trigger_always" ) ) {
			PostEventMS( &EV_Remove, 0 );
		}
	}
	if ( self.GetEntity( ) ) {
		firing = false;
	}
}

void jkxWorldTarget::Event_Activate( idEntity *activator ) {
	const jkx::gameVariant_t variant = jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer );
	if ( gameLocal.isClient || variant == jkx::gameVariant_t::NONE || firing || IsUseInactive( ) ||
		 spawnArgs.GetBool( "use_disabled" ) ) {
		return;
	}
	idEntityPtr<jkxWorldTarget> self( this );
	firing			  = true;
	const int	flags = spawnArgs.GetInt( "source_spawnflags" );
	const idStr type  = spawnArgs.GetString( "source_classname" );
	if ( !type.Icmp( "target_change_parm" ) ) {
		// This is a leaf operation on the activator, not a relay.
		if ( !gameLocal.isMultiplayer && activator ) {
			ChangeParms( *activator, false );
		}
	} else if ( !type.Icmp( "target_remove_powerups" ) ) {
		if ( gameLocal.isMultiplayer && activator && activator->IsType( jkxMultiplayerPlayer::Type ) &&
			 activator->GetInstance( ) == GetInstance( ) ) {
			static_cast<jkxMultiplayerPlayer *>( activator )->RemovePowerups( );
		}
	} else if ( !type.Icmp( "target_delay" ) ) {
		if ( !jkx::RejectDelayUse( gameLocal.isMultiplayer, flags, spawnArgs.GetInt( "nextthink" ), gameLocal.time ) &&
			 UseBehavior( ) ) {
			const float wait = jkx::DelayWait( spawnArgs.FindKey( "delay" ) != NULL, spawnArgs.GetFloat( "delay" ),
											   spawnArgs.GetFloat( "wait", "1" ) );
			Schedule( jkx::TargetDeadline( gameLocal.time, wait, spawnArgs.GetFloat( "random" ),
										   gameLocal.random.CRandomFloat( ) ),
					  activator );
		}
	} else if ( !type.Icmp( "func_timer" ) ) {
		if ( UseBehavior( ) ) {
			if ( spawnArgs.GetInt( "nextthink" ) ) {
				Schedule( 0, NULL );
			} else {
				FireTimer( activator );
			}
		}
	} else if ( !type.Icmp( "target_relay" ) ) {
		UseRelay( activator, flags );
	} else if ( !type.Icmp( "target_counter" ) && variant != jkx::gameVariant_t::JK2MP ) {
		UseCounter( activator, flags );
	} else if ( !type.Icmp( "target_random" ) && variant != jkx::gameVariant_t::JK2MP ) {
		UseRandom( activator, flags );
	} else if ( type.Icmp( "trigger_always" ) ) {
		UseAction( type, activator );
	}
	if ( self.GetEntity( ) ) {
		firing = false;
	}
}

#include "TargetActions.inl"
