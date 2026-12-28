// Copyright (C) 2026 JKX
static bool ShooterFlags( const entityView_t &entities, int i, int &flags ) {
	bool  found;
	float value = 0;
	if ( !entities.Scalar( i, "spawnflags", value, found ) || value < 0 || value >= 2147483648.0f ) {
		return false;
	}
	flags = int( value );
	return float( flags ) == value;
}

// WP_EmplacedFire handles both triggers on a TIE and chair. The rapid
// concussion shooter uses a Repeater grenade instead on alternate fire.
static bool EmplacedShooter( const entityView_t &entities, int i, int flags ) {
	const entityString_t *weapon = entities.Find( i, "weapon" );
	return weapon && ( entities.Equal( *weapon, "WP_EMPLACED_GUN" ) || entities.Equal( *weapon, "WP_TIE_FIGHTER" ) ||
					   ( !( flags & 1 ) && entities.Equal( *weapon, "WP_RAPID_FIRE_CONC" ) ) );
}
