// Copyright (C) 2026 JKX
#pragma once

#include "../entity/DoorPolicy.h"

namespace jkx {
inline idDoor &DoorMaster( idDoor &leaf ) {
	idMover_Binary *master = leaf.GetMoveMaster( );
	return master && master->IsType( idDoor::Type ) ? *static_cast<idDoor *>( master ) : leaf;
}

inline const char *DoorTriggerTarget2( const idDict &args ) {
	return DoorSecondaryTarget( args.GetBool( "brush_trigger" ), args.GetString( "source_target2", NULL ),
								args.GetString( "exit_target" ) );
}

// Maglocks bind to the first receiver even while it is disabled. A player needs an active trigger.
inline idEntity *DoorTrigger( idDoor &door, bool requireActive, bool academy ) {
	const char *name = door.spawnArgs.GetString( "source_targetname" );
	if ( !name[ 0 ] ) {
		return NULL;
	}
	for ( int pass = 0; pass < 2; ++pass ) {
		const bool secondary = pass != 0;
		for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
			const idDict &args = ent->spawnArgs;
			if ( ent->GetInstance( ) != door.GetInstance( ) ||
				 idStr::Icmp( secondary ? DoorTriggerTarget2( args ) : args.GetString( "source_target" ), name ) ) {
				continue;
			}
			if ( requireActive ) {
				// G_TriggerActive excludes PLAYERONLY.
				const char *type = args.GetString( "source_classname", args.GetString( "source_class" ) );
				if ( !ent->IsType( idTrigger_Multi::Type ) || !args.GetBool( "brush_trigger" ) ||
					 args.GetBool( "inactive" ) || ( !args.GetBool( "actor_touch" ) && !args.GetBool( "npc_touch" ) ) ||
					 !DoorTriggerClassSP( academy, secondary, !type[ 0 ] || !idStr::Icmp( type, "trigger_multiple" ),
										  !idStr::Icmp( type, "trigger_once" ) ) ) {
					continue;
				}
			} else if ( !( ent->GetPhysics( )->GetContents( ) & CONTENTS_TRIGGER ) ) {
				continue;
			}
			return ent;
		}
	}
	return NULL;
}

inline bool EntIsUnlockedDoor( idDoor &leaf, bool academy ) {
	idDoor &door = DoorMaster( leaf );
	if ( door.spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		return DoorTrigger( door, true, academy ) != NULL;
	}
	return !door.IsLocked( ) && !door.IsNoTouch( ) && !door.health && !door.spawnArgs.GetBool( "inactive" ) &&
		   !door.spawnArgs.GetInt( "triggerLockCount" ) && !door.spawnArgs.GetBool( "player_use_brush" ) &&
		   !door.spawnArgs.GetBool( "force_activate" );
}
}
