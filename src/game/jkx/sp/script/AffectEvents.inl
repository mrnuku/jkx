#include "LocationPolicy.h"
#include "../../script/Association.h"

static bool HasScriptBehavior( const idDict &args ) {
	const char *const keys[] = {
		"function",		 "spawn_function",	"mover_use_function", "actor_use_function", "actor_pain_function",
		"pain_function", "death_function",	"anger_function",	  "mindtrick_function", "ffire_function",
		"awakescript",	 "lostenemyscript", "fleescript" };
	for ( const char *key : keys ) {
		if ( *args.GetString( key ) ) {
			return true;
		}
	}
	return false;
}

static const char *ActorScriptAlias( const idEntity &entity ) {
	const idDict &args	 = entity.spawnArgs;
	const char	 *alias	 = args.GetString( "source_script_targetname" );
	const char	 *target = args.GetString( "source_targetname" );
	return jkx::ScriptAlias( gameLocal.CampaignTitle( ), entity.entityNumber == gameLocal.localClientNum, alias, target,
							 !*alias && *target && HasScriptBehavior( args ) );
}

void jkx::ReleaseScriptAlias( const idEntity &entity ) {
	const char *alias = ActorScriptAlias( entity );
	if ( !*alias ) {
		return;
	}
	// ICARUS_FreeEnt erases the name even if another entity registered it
	// later. Never revive an older receiver or erase its ordinary use target.
	for ( idEntity *other = gameLocal.spawnedEntities.Next( ); other; other = other->spawnNode.Next( ) ) {
		if ( other != &entity && !idStr::Icmp( alias, ActorScriptAlias( *other ) ) ) {
			other->spawnArgs.SetBool( "scriptAliasRetired", true );
		}
	}
}

static idEntity *FindAffectReceiver( const char *target ) {
	if ( !*target ) {
		return NULL;
	}
	// AssociateEntity overwrites earlier registrations. Q4 saves spawn order
	// independently of slot numbers, which may have been reused.
	for ( idEntity *entity = gameLocal.spawnedEntities.Prev( ); entity; entity = entity->spawnNode.Prev( ) ) {
		if ( !idStr::Icmp( target, ActorScriptAlias( *entity ) ) &&
			 !entity->spawnArgs.GetBool( "scriptAliasRetired" ) ) {
			return entity;
		}
	}
	return NULL;
}

// Raven CIcarus::Signal latches a name once. The first successful WaitSignal consumes it.
// The world dictionary follows map lifetime and is already serialized. Its keys ignore case.
void idEntity::Event_ScriptSignal( const char *name, float publish ) {
	if ( !ScriptReceiver( *this ) || !name[ 0 ] ) {
		idThread::ReturnInt( 0 );
		return;
	}
	// All receivers in one arena share the interpreter's latch. Parallel
	// matches on the same map must not consume one another's signals.
	idStr		key = gameLocal.isMultiplayer ? va( "instance_%d_icarus_signal_", GetInstance( ) ) : "icarus_signal_";
	const char *digits = "0123456789abcdef";
	for ( const char *at = name; *at; ++at ) {
		const unsigned char byte = static_cast<unsigned char>( *at );
		key.Append( digits[ byte >> 4 ] );
		key.Append( digits[ byte & 15 ] );
	}
	idDict &signals = gameLocal.world->spawnArgs;
	if ( publish != 0.0f ) {
		signals.SetBool( key, true );
	} else if ( signals.GetBool( key ) ) {
		signals.Delete( key );
	} else {
		idThread::ReturnInt( 0 );
		return;
	}
	idThread::ReturnInt( 1 );
}

void idEntity::Event_InsertLoopClear( const char *target, const char *source ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		idThread::ReturnInt( 0 );
		return;
	}
	idEntity *receiver = FindAffectReceiver( target );
	if ( receiver == NULL ) {
		gameLocal.Warning( "JKX_SOURCE_AFFECT_EMPTY %s: '%s' on '%s'", source, target, GetName( ) );
		idThread::ReturnInt( 0 );
		return;
	}
	// An INSERT containing only this immediate side effect leaves any
	// native callback already running on the receiver intact.
	receiver->StopSound( SND_CHANNEL_AMBIENT, false );
	idThread::ReturnInt( 1 );
}

void idEntity::Event_MatchAnimBoth( const char *clip ) {
	// Raven Q3_GetAnimBoth requires two valid names but returns the legs
	// when the channels disagree. A failed GET must also fail a != test.
	idAnimator *body =
		gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET && IsType( idActor::Type ) ? GetAnimator( ) : NULL;
	if ( !body || !body->ModelDef( ) ) {
		idThread::ReturnInt( -1 );
		return;
	}
	const char *lower = body->CurrentAnim( ANIMCHANNEL_LEGS )->AnimFullName( );
	const char *upper = body->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	if ( !lower[ 0 ] || !upper[ 0 ] ) {
		idThread::ReturnInt( -1 );
		return;
	}
	idThread::ReturnInt( idStr::Icmp( lower, clip ) == 0 ? 1 : 0 );
}

static bool LocationContact( const idDict &args, const idBounds &bounds ) {
	idVec3	  minimum;
	idVec3	  maximum;
	const int count = args.GetInt( "location_brushes" );
	if ( !count ) {
		return args.GetVector( "location_min", NULL, minimum ) && args.GetVector( "location_max", NULL, maximum ) &&
			   bounds.IntersectsBounds( idBounds( minimum, maximum ) );
	}
	for ( int i = 0; i < count && i < args.GetNumKeyVals( ); ++i ) {
		if ( !args.GetVector( va( "location_%d_min", i ), NULL, minimum ) ||
			 !args.GetVector( va( "location_%d_max", i ), NULL, maximum ) ||
			 !bounds.IntersectsBounds( idBounds( minimum, maximum ) ) ) {
			continue;
		}
		// CM_TestBoxInBrush already accounted for six axial sides above.
		// Reject this brush only if the entire actor lies beyond another face.
		const int planes = args.GetInt( va( "location_%d_planes", i ), "-1" );
		int		  side	 = 0;
		for ( ; side < planes; ++side ) {
			idVec4 plane;
			if ( !args.GetVec4( va( "location_%d_plane_%d", i, side ), NULL, plane ) ) {
				break;
			}
			idVec3 corner;
			for ( int axis = 0; axis < 3; ++axis ) {
				corner[ axis ] = bounds[ plane[ axis ] < 0 ? 1 : 0 ][ axis ];
			}
			if ( corner * plane.ToVec3( ) > plane.w ) {
				break;
			}
		}
		if ( side == planes ) {
			return true;
		}
	}
	return false;
}

static const char *GetLocationForEnt( const idEntity &entity ) {
	if ( gameLocal.world != NULL && !gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET ) {
		const idBounds bounds = entity.GetPhysics( )->GetAbsBounds( );
		for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
			const idEntity *marker = gameLocal.entities[ i ];
			if ( marker == NULL ) {
				continue;
			}
			const char *location = marker->spawnArgs.GetString( "location" );
			if ( location[ 0 ] && LocationContact( marker->spawnArgs, bounds ) ) {
				return location;
			}
		}
	}
	return "";
}

void idEntity::Event_GetLocation( ) {
	idThread::ReturnString( GetLocationForEnt( *this ) );
}

void idEntity::Event_MatchLocation( const char *name ) {
	// Raven's sequencer fails the GET before evaluating either comparison
	// when no location touches this actor. Preserve that third result.
	const char *location = GetLocationForEnt( *this );
	idThread::ReturnInt( jkx::MatchLocation( location, name ) );
}

static void Affect( idEntity &owner, const char *target, const char *callback, const char *source, bool insert ) {
	if ( gameLocal.world == NULL || gameLocal.isMultiplayer || gameLocal.gameTitle == jkx::TITLE_UNSET ) {
		gameLocal.Error( "JKX authored AFFECT requires JK2 single-player" );
		return;
	}
	const function_t *function = gameLocal.program.FindFunction( callback );
	if ( function == NULL || function->eventdef != NULL || function->type->ReturnType( ) != &type_void ||
		 function->type->NumParameters( ) != 1 || function->type->GetParmType( 0 ) != &type_entity ) {
		gameLocal.Warning( "JKX_SOURCE_AFFECT_CALLBACK %s: '%s'", source, callback );
		return;
	}
	idEntity *receiver = FindAffectReceiver( target );
	if ( receiver == NULL ) {
		gameLocal.Warning( "JKX_SOURCE_AFFECT_EMPTY %s: '%s' on '%s'", source, target, owner.GetName( ) );
		return;
	}
	char threadName[ 48 ];
	idStr::snPrintf( threadName, sizeof( threadName ), "jkx-affect:%d:", gameLocal.GetSpawnId( receiver ) );
	const idThread *caller = idThread::CurrentThread( );
	const int		scope  = caller != NULL ? caller->GetCinematicScope( ) : 0;
	if ( !insert ) {
		if ( caller != NULL && ( receiver->IsType( idAI::Type ) || receiver == gameLocal.GetLocalPlayer( ) ) ) {
			idThread::FlushActorCallbacks( gameLocal.GetSpawnId( receiver ) );
		}
		idThread::CancelAffectThread( gameLocal.GetSpawnId( receiver ), scope );
		if ( receiver->IsType( idMover::GetClassType( ) ) ) {
			static_cast<idMover *>( receiver )->CancelRoff( scope );
		}
	}
	idThread *thread = new idThread;
	thread->SetCinematicScope( scope );
	thread->SetActorOwner( gameLocal.GetSpawnId( receiver ), insert );
	thread->MarkIcarusTask( );
	thread->ClearStack( );
	thread->PushEntity( receiver );
	thread->CallFunction( function, false );
	thread->SetThreadName( threadName );
	thread->DelayedStart( 0 );
}

void idEntity::Event_Affect( const char *target, const char *callback, const char *source ) {
	Affect( *this, target, callback, source, false );
}

void idEntity::Event_InsertAffect( const char *target, const char *callback, const char *source ) {
	Affect( *this, target, callback, source, true );
}

void idEntity::Event_FlushActor( ) {
	if ( gameLocal.isMultiplayer ) {
		// Academy BSET_USE also gives world entities a sequencer. FLUSH
		// keeps its current callback and drops the interrupted return chain.
		if ( !idThread::CurrentThread( ) || !ScriptReceiver( *this ) ) {
			return;
		}
	} else if ( idThread::CurrentThread( ) == NULL || gameLocal.world == NULL ||
				( !IsType( idAI::Type ) && this != gameLocal.GetLocalPlayer( ) ) ||
				gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		gameLocal.Error( "JKX actor FLUSH requires a campaign actor" );
		return;
	}
	idThread::FlushActorCallbacks( gameLocal.GetSpawnId( this ) );
}

void idEntity::ActivateNamedTargets( const char *target, const char *source, idEntity *activator ) {
	// G_UseTargets (Outcast) and G_UseTargets2 (Academy) publish the
	// substitution before looking up the group, including remap-only uses.
	if ( gameLocal.isMultiplayer ) {
		jkx::RemapTargetShader( *this );
		if ( !target || !*target ) {
			return;
		}
	}
	const idStr			  name( target );
	const idStr			  location( source );
	idEntityPtr<idEntity> owner( this );
	idEntityPtr<idEntity> activatorRef( activator );
	// Academy SP resolves the literal "self" before the targetname scan.
	// Both multiplayer implementations skip the sender on a group match.
	const bool useSelf = !gameLocal.isMultiplayer && GetGameTitle( ) == jkx::GAME_JK3 && !name.Icmp( "self" );
	const int first = useSelf ? entityNumber : 0;
	const int end = useSelf ? first + 1 : ENTITYNUM_MAX_NORMAL;
	int matched = 0;
	for ( int i = first; i < end && !name.IsEmpty( ); ++i ) {
		idEntity *entity = gameLocal.entities[ i ];
		if ( entity == NULL || entity->GetInstance( ) != GetInstance( ) ||
			 ( !useSelf && name.Icmp( entity->spawnArgs.GetString( "source_targetname" ) ) != 0 ) ) {
			continue;
		}
		++matched;
		if ( ( gameLocal.isMultiplayer && entity == this ) || entity->IsUseInactive( ) ) {
			continue;
		}
		// Raven G_UseTargets2 stops if a callback removes the source. A Q4 signal can
		// also remove the receiver before its activation event, so resolve it again.
		idEntityPtr<idEntity> receiver( entity );
		entity->Signal( SIG_TRIGGER );
		if ( owner.GetEntity( ) == NULL ) {
			return;
		}
		entity = receiver.GetEntity( );
		if ( entity != NULL && !entity->IsUseInactive( ) ) {
			entity->ProcessEvent( &EV_Activate, activatorRef.GetEntity( ) );
		}
		if ( owner.GetEntity( ) == NULL ) {
			return;
		}
	}
	if ( matched == 0 ) {
		gameLocal.Warning( "JKX_SOURCE_USE_EMPTY %s: '%s' on '%s'", location.c_str( ), name.c_str( ), GetName( ) );
	}
}
