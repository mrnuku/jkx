static bool ScriptHasFullName( const idEntity &owner ) {
	return ScriptReceiver( owner ) &&
		   ( gameLocal.isMultiplayer || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2SP );
}

void idEntity::Event_SetScriptFullName( const char *value ) {
	if ( !ScriptHasFullName( *this ) ) {
		return;
	}
	if ( !idStr::Icmp( value, "NULL" ) ) {
		spawnArgs.Delete( "fullName" );
	} else {
		spawnArgs.Set( "fullName", value );
	}
}

static bool ReadActorFloat( idEntity &owner, const char *name, float &value ) {
	const idDict &args	 = owner.spawnArgs;
	const bool	  npc	 = owner.IsType( jkxNPC::Type );
	const bool	  player = owner.IsType( idPlayer::Type );
	if ( !idStr::Icmp( name, "SET_HEALTH" ) ) {
		value = float( owner.health );
	} else if ( !idStr::Icmp( name, "SET_ARMOR" ) && ( player || npc ) ) {
		value = player ? float( static_cast<idPlayer &>( owner ).inventory.armor ) : args.GetFloat( "npc_shield" );
	} else if ( !idStr::Icmp( name, "SET_GRAVITY" ) ) {
		// Academy's server getter always reports world gravity, even after a per-client SET.
		value = !gameLocal.isMultiplayer && ( npc || player ) && args.FindKey( "target_gravity" )
					? args.GetFloat( "target_gravity" )
					: -gameLocal.GetGravity( )[ 2 ];
	} else if ( !idStr::Icmp( name, "SET_WIDTH" ) && owner.GetPhysics( ) ) {
		// All three releases return mins[0], not diameter or positive half-width.
		value = owner.GetPhysics( )->GetBounds( )[ 0 ][ 0 ];
	} else if ( gameLocal.isMultiplayer ) {
		return false;
	} else if ( !idStr::Icmp( name, "SET_FRICTION" ) && ( npc || player ) ) {
		value = args.GetFloat( "target_friction", "6" );
	} else if ( !npc ) {
		return false;
	} else if ( !idStr::Icmp( name, "SET_DPITCH" ) || !idStr::Icmp( name, "SET_DYAW" ) ) {
		// Both SP Q3_GetFloat switches read desiredPitch even for DYAW.
		value = -args.GetFloat( "view_pitch" );
	} else if ( !idStr::Icmp( name, "SET_FACE_MOVE_DIR" ) ) {
		value = args.GetBool( "face_move_direction" ) ? 4096.0f : 0.0f;
	} else {
		static const char *const fields[][ 3 ] = { { "SET_VISRANGE", "vis_range", "visRange" },
												   { "SET_EARSHOT", "earshot", "earRange" },
												   { "SET_WALKSPEED", "script_walk_speed", "walk_speed" },
												   { "SET_RUNSPEED", "script_run_speed", "run_speed" },
												   { "SET_YAWSPEED", "yawSpeed", "turn_rate" },
												   { "SET_SHOOTDIST", "shootDistance", NULL },
												   { "SET_AIM", "aim", NULL },
												   { "SET_AGGRESSION", "aggression", NULL },
												   { "SET_VIGILANCE", "vigilance", NULL },
												   { "SET_HFOV", "hfov", "fov" },
												   { "SET_VFOV", "vfov", NULL } };
		for ( const char *const( &field )[ 3 ] : fields ) {
			if ( !idStr::Icmp( name, field[ 0 ] ) ) {
				value = args.GetFloat( field[ 1 ], field[ 2 ] ? args.GetString( field[ 2 ], "0" ) : "0" );
				return true;
			}
		}
		return false;
	}
	return true;
}
