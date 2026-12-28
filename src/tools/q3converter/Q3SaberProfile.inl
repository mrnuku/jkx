// Copyright (C) 2026 JKX
// Both Academy versions of WP_SaberSetDefaults share the blade,
// hilt and sound defaults. Explicit colors from player settings take
// precedence later, when the equipment is bound.
static void SaberProfileDefaults( idDict &data ) {
	data.Set( "saberModel", "models/weapons2/saber_reborn/saber_w.glm" );
	data.Set( "saberType", "SABER_SINGLE" );
	data.Set( "numBlades", "1" );
	data.Set( "saberLength", "32" );
	data.Set( "saberRadius", "3" );
	data.Set( "saberColor", "red" );
	data.Set( "lockable", "1" );
	data.Set( "throwable", "1" );
	data.Set( "disarmable", "1" );
	data.Set( "activeBlocking", "1" );
	data.Set( "soundOn", "sound/weapons/saber/enemy_saber_on.wav" );
	data.Set( "soundLoop", "sound/weapons/saber/saberhum3.wav" );
	data.Set( "soundOff", "sound/weapons/saber/enemy_saber_off.wav" );
}

static bool SaberAudioField( const char *key ) {
	if ( !idStr::Icmpn( key, "sound", 5 ) || !idStr::Icmp( key, "spinSound" ) ) {
		return true;
	}
	static const char *const banks[] = { "swingSound", "fallSound",	  "hitSound",	 "hit2Sound",
										 "blockSound", "block2Sound", "bounceSound", "bounce2Sound" };
	for ( int i = 0; i < int( sizeof( banks ) / sizeof( banks[ 0 ] ) ); ++i ) {
		const int n = idStr::Length( banks[ i ] );
		if ( !idStr::Icmpn( key, banks[ i ], n ) && key[ n ] >= '1' && key[ n ] <= '3' && !key[ n + 1 ] ) {
			return true;
		}
	}
	return false;
}

static void SaberProfileField( idDict &data, const char *key, const char *value, int &restrictions ) {
	const bool exclusive = !idStr::Icmp( key, "saberStyle" );
	const bool grant	 = !idStr::Icmp( key, "saberStyleLearned" );
	if ( exclusive || grant || !idStr::Icmp( key, "saberStyleForbidden" ) ) {
		static const char *const names[] = { "", "fast", "medium", "strong", "desann", "tavion", "dual", "staff" };
		int						 style	 = 0;
		for ( int i = 1; i < 8; ++i ) {
			if ( !idStr::Icmp( names[ i ], value ) ) {
				style = i;
				break;
			}
		}
		// Saber_ParseSaberStyle resets both masks at this point in the
		// definition. Subsequent repeated keys accumulate independently.
		if ( exclusive ) {
			data.Set( key, value );
			data.SetInt( "stylesLearned", 1 << style );
			data.SetInt( "stylesForbidden", 0xfe & ~( 1 << style ) );
		} else {
			const char *mask = grant ? "stylesLearned" : "stylesForbidden";
			data.SetInt( mask, data.GetInt( mask ) | ( 1 << style ) );
		}
		return;
	}
	if ( !idStr::Icmpn( key, "forceRestrict", 13 ) ) {
		// Both parsers OR every named restriction into a mask. Preserve
		// each occurrence for the title-specific power table lookup.
		if ( !key[ 13 ] ) {
			++restrictions;
			data.Set( restrictions == 1 ? "forceRestrict" : va( "forceRestrict%d", restrictions ), value );
		}
		return;
	}
	static const char *const fields[] = { "saberColor", "saberLength", "saberRadius" };
	for ( int i = 0; i < 3; ++i ) {
		const int length = idStr::Length( fields[ i ] );
		if ( idStr::Icmpn( key, fields[ i ], length ) ) {
			continue;
		}
		if ( !key[ length ] ) {
			// A later unnumbered value writes all blades, including ones
			// that had already received a specific value.
			for ( int blade = 2; blade <= 8; ++blade ) {
				data.Delete( va( "%s%d", fields[ i ], blade ) );
			}
		} else if ( key[ length ] < '2' || key[ length ] > '8' || key[ length + 1 ] ) {
			return;
		}
		break;
	}
	data.Set( key, value );
}

// UI_SaberParseParm and WP_SaberParseParm return the first matching
// token. A numbered preview value wins even when the general setting
// occurs later. The gameplay parser instead applies each token in order.
static void SaberMenuField( idDict &menu, const char *key, const char *value ) {
	if ( !menu.FindKey( key ) ) {
		menu.Set( key, value );
	}
}

static float SaberMenuDimension( const idDict &menu, const char *key, int blade, const char *fallback ) {
	const float value = menu.GetFloat( va( "%s%d", key, blade ), menu.GetString( key, fallback ) );
	return value < 0.0f ? 0.0f : value;
}

static void SaberMenuBlades( const idDict &menu, int blades, idDict &data ) {
	const int second = menu.GetInt( "bladeStyle2Start" );
	for ( int i = 0; i < blades; ++i ) {
		const idStr prefix = va( "menuBlade%d_", i + 1 );
		data.SetFloat( prefix + "length", SaberMenuDimension( menu, "saberLength", i + 1, "40" ) );
		data.SetFloat( prefix + "radius", SaberMenuDimension( menu, "saberRadius", i + 1, "3" ) );
		data.SetBool( prefix + "visible", !menu.GetInt( second && i >= second ? "noBlade2" : "noBlade" ) );
	}
}

static void SaberBladeLimits( idDict &data, bool invisible ) {
	// Keep the converted noweap sentinel unusable. Both maintained
	// Academy parsers accept all eight sockets.
	for ( int blade = 1; blade <= 8; ++blade ) {
		const char *length = blade == 1 ? "saberLength" : va( "saberLength%d", blade );
		if ( !invisible && data.GetFloat( length, "32" ) < 4.0f ) {
			data.Set( length, "4" );
		}
		const char *radius = blade == 1 ? "saberRadius" : va( "saberRadius%d", blade );
		if ( data.GetFloat( radius, "3" ) < 0.25f ) {
			data.Set( radius, "0.25" );
		}
	}
}
