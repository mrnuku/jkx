// Copyright (C) 2026 JKX
constexpr int WPFLAG_IMPERIALOBJ = jkx::BotAttackFlagMP( 1 );
constexpr int WPFLAG_REBELOBJ	 = jkx::BotAttackFlagMP( 2 );

bool BotObjectiveUsableMP( const idEntity &entity ) {
	return entity.RespondsTo( EV_Activate );
}

void AssociateObjectivesMP( idPlayer &self ) {
	if ( !trail.Num( ) || gameLocal.isClient || !gameLocal.mpGame.ObjectiveRoundMP( ) ) {
		return;
	}

	// The converter groups entities by owner. Restore BSP order so G_Find
	// picks the first authored source when several objects target one name.
	idList<idEntity *> objects;
	for ( int i = 0; i < ENTITYNUM_MAX_NORMAL; ++i ) {
		idEntity *object = gameLocal.entities[ i ];
		if ( !object || object->GetInstance( ) != self.GetInstance( ) ) {
			continue;
		}
		const idDict &args	 = object->spawnArgs;
		const int	  source = args.GetInt( "q3_source_entity", "-1" );
		if ( source < 0 || ( !*args.GetString( "source_target" ) && !*args.GetString( "source_targetname" ) ) ) {
			continue;
		}
		int pos = objects.Num( );
		while ( pos && objects[ pos - 1 ]->spawnArgs.GetInt( "q3_source_entity" ) > source ) {
			--pos;
		}
		objects.Insert( object, pos );
	}

	idDict firstTarget;
	for ( int i = 0; i < objects.Num( ); ++i ) {
		const char *target = objects[ i ]->spawnArgs.GetString( "source_target" );
		if ( *target && !firstTarget.FindKey( target ) ) {
			firstTarget.SetInt( target, i );
		}
	}
	idList<int> links;
	for ( int i = 0; i < objects.Num( ); ++i ) {
		const char *name = objects[ i ]->spawnArgs.GetString( "source_targetname" );
		links.Append( *name ? firstTarget.GetInt( name, "-1" ) : -1 );
	}

	for ( int i = 0; i < objects.Num( ); ++i ) {
		const idDict &args = objects[ i ]->spawnArgs;
		if ( idStr::Icmp( args.GetString( "classname" ), "siege_target" ) || !args.GetInt( "objective" ) ||
			 args.GetBool( "decomplete" ) ) {
			continue;
		}
		int terminal;
		if ( !jkx::BotObjectiveTerminalMP( links, i, terminal ) ) {
			break;
		}
		if ( terminal == i ) {
			continue;
		}
		idEntity *goal	= objects[ terminal ];
		const int point = NearestVisible( goal, goal->GetPhysics( )->GetAbsBounds( ).GetCenter( ), 800, false );
		if ( point >= 0 ) {
			trail[ point ].flags |= jkx::BotAttackFlagMP( args.GetInt( "side" ) );
			trail[ point ].objective = goal;
		}
	}
}
