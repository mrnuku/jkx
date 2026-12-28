// Copyright (C) 2026 JKX
// Shared by the map writer and asset exporter. The MP name misc_turret
// identifies a two-part Hoth gun, not the SP Ghoul2 ceiling cannon.
enum mapTurret_t {
	TURRET_NONE,
	TURRET_CEILING,
	TURRET_NS,
	TURRET_TURBO,
	TURRET_HOTH,
	TURRET_COUNT
};

static const char *CampaignWreck( bool academy ) {
	return academy ? "turret_damage" : "base_ceiling_turret_damage";
}

static bool MapTurret( const entityView_t &entities, int i, bool academy, bool mp, mapTurret_t &kind, int &flags ) {
	kind					   = TURRET_NONE;
	flags					   = 0;
	const entityString_t *type = entities.Find( i, "classname" );
	if ( !type || ( mp && !academy ) ) {
		return true;
	}
	if ( entities.Equal( *type, "misc_turret" ) ) {
		kind = mp ? TURRET_HOTH : TURRET_CEILING;
	} else if ( !mp && entities.Equal( *type, "misc_ns_turret" ) ) {
		kind = TURRET_NS;
	} else if ( mp && entities.Equal( *type, "misc_turretG2" ) ) {
		kind = TURRET_CEILING;
	} else {
		return true;
	}
	bool  found;
	float value = 0.0f;
	if ( !entities.Scalar( i, "spawnflags", value, found ) || value < 0 || value >= 2147483648.0f ||
		 float( int( value ) ) != value ) {
		return false;
	}
	flags = int( value );
	if ( academy && kind == TURRET_CEILING && ( flags & ( mp ? 8 : 4 ) ) ) {
		kind = TURRET_TURBO;
	}
	return true;
}

static const char *TurretSuffix( mapTurret_t kind ) {
	switch ( kind ) {
		case TURRET_CEILING:
			return "_turret_g2";
		case TURRET_NS:
			return "_turret_ns";
		case TURRET_TURBO:
			return "_turret_turbo";
		case TURRET_HOTH:
			return "_turret_hoth";
		default:
			return "";
	}
}
