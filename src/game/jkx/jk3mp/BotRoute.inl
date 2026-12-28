// Copyright (C) 2026 JKX
// A pair of WAITFORFUNC points over opposite stops explicitly requests
// riding this mover. The ordinary door damage key applies on blockage.
bool jkxBotRoute::IsRouteLift( const idEntity &mover ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !mover.IsType( idMover_Binary::Type ) ||
		 mover.spawnArgs.GetBool( "crusher" ) ) {
		return false;
	}
	const idBounds &body = mover.GetPhysics( )->GetAbsBounds( );
	idBounds		swept;
	if ( !static_cast<const idMover_Binary &>( mover ).GetTranslationBounds( body, swept ) ) {
		return false;
	}
	const float top	   = swept[ 1 ].z;
	const float bottom = swept[ 0 ].z + ( body[ 1 ].z - body[ 0 ].z );
	if ( top - bottom < 64 ) {
		return false;
	}
	bool lower = false;
	bool upper = false;
	for ( int i = 0; i < trail.Num( ); ++i ) {
		const waypoint_t &point = trail[ i ];
		if ( !( point.flags & jkx::WPFLAG_WAITFORFUNC ) ||
			 !body.ContainsPoint( idVec3( point.origin.x, point.origin.y, body[ 1 ].z ) ) ) {
			continue;
		}
		lower = lower || jkx::WaypointOverStop( point.origin.z, bottom );
		upper = upper || jkx::WaypointOverStop( point.origin.z, top );
		if ( lower && upper ) {
			if ( bot_debug.GetInteger( ) ) {
				gameLocal.Printf( "JKX_BOT_LIFT mover=%s bottom=%.2f top=%.2f\n", mover.GetName( ), bottom, top );
			}
			return true;
		}
	}
	return false;
}
