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
			if ( !ent->IsType( idTrigger_Multi::Type ) || !args.GetBool( "brush_trigger" ) ||
				 idStr::Icmp( args.GetString( key ), name ) ) {
				continue;
			}
			if ( requireActive ) {
				// G_TriggerActive excludes PLAYERONLY. The converter emits the two other touch modes explicitly.
				if ( args.GetBool( "inactive" ) || ( !args.GetBool( "actor_touch" ) && !args.GetBool( "npc_touch" ) ) ||
					 ( !academy && !idStr::Icmp( args.GetString( "source_class" ), "trigger_once" ) ) ) {
					continue;
				}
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
		   !door.spawnArgs.GetBool( "player_use_brush" ) && !door.spawnArgs.GetBool( "force_activate" );
}
}
