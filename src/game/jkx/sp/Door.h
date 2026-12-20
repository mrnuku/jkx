#pragma once

namespace jkx {
inline idDoor &DoorMaster( idDoor &leaf ) {
	idMover_Binary *master = leaf.GetMoveMaster( );
	return master && master->IsType( idDoor::Type ) ? *static_cast<idDoor *>( master ) : leaf;
}

// Maglocks bind to the first receiver even while it is disabled. A player needs an active trigger.
inline idEntity *DoorTrigger( idDoor &door, bool requireActive, bool academy ) {
	const char *name = door.spawnArgs.GetString( "source_targetname" );
	if ( !name[ 0 ] ) {
		return NULL;
	}
	const char *const keys[] = { "source_target", "source_target2" };
	for ( const char *key : keys ) {
		for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
			const idDict &args = ent->spawnArgs;
			if ( ent->GetInstance( ) != door.GetInstance( ) || idStr::Icmp( args.GetString( key ), name ) ) {
				continue;
			}
			if ( requireActive ) {
				// G_TriggerActive excludes PLAYERONLY. Academy admits trigger_once
				// only for the primary target, never through target2.
				const char *type = args.GetString( "source_classname", args.GetString( "source_class" ) );
				if ( !ent->IsType( idTrigger_Multi::Type ) || !args.GetBool( "brush_trigger" ) ||
					 args.GetBool( "inactive" ) || ( !args.GetBool( "actor_touch" ) && !args.GetBool( "npc_touch" ) ) ||
					 ( type[ 0 ] && idStr::Icmp( type, "trigger_multiple" ) &&
					   !( academy && key == keys[ 0 ] && !idStr::Icmp( type, "trigger_once" ) ) ) ) {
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
