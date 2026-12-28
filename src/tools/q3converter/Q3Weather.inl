// Copyright (C) 2026 JKX
// Keep source order: Raven allocates weather configstrings while spawning.
// Academy also parses zones on the client after the server frees the entity.
static const char *WeatherClass( const entityView_t &entities, int i, const mapSettings_t &settings ) {
	const entityString_t *type = entities.Find( i, "classname" );
	if ( !type ) {
		return NULL;
	}
	if ( entities.Equal( *type, "fx_rain" ) ) {
		return "fx_rain";
	}
	if ( entities.Equal( *type, "fx_snow" ) ) {
		return "fx_snow";
	}
	if ( !settings.multiplayerArena && entities.Equal( *type, "fx_cloudlayer" ) ) {
		return "fx_cloudlayer";
	}
	if ( !settings.academyScene ) {
		return NULL;
	}
	// The MP wind spawner is an OpenJK extension to the Academy release.
	if ( entities.Equal( *type, "fx_wind" ) ) {
		return "fx_wind";
	}
	if ( entities.Equal( *type, "misc_weather_zone" ) ) {
		return "misc_weather_zone";
	}
	if ( settings.multiplayerArena ) {
		return entities.Equal( *type, "fx_spacedust" ) ? "fx_spacedust" : NULL;
	}
	const char *const local[] = { "fx_puff", "fx_wind_zone" };
	for ( const char *name : local ) {
		if ( entities.Equal( *type, name ) ) {
			return name;
		}
	}
	return NULL;
}

static bool WeatherFields( mapWriter_t &out, const entityView_t &entities, int i, const char *type ) {
	if ( !idStr::Icmp( type, "fx_puff" ) ) {
		// SP_CreatePuffSystem forwards the first twenty spawn fields in order.
		// Numbering also retains repeated wind and blowing directives.
		const entityRecord_t &record = *entities.Entity( i );
		for ( int j = 0; j < record.pairCount && j < 20; ++j ) {
			const entityPair_t &pair = *entities.Pair( i, j );
			if ( entities.Equal( pair.key, "origin" ) || entities.Equal( pair.key, "classname" ) ||
				 entities.Equal( pair.key, "count" ) || entities.Equal( pair.key, "targetname" ) ||
				 entities.Equal( pair.key, "sabersparks" ) || entities.Equal( pair.key, "whichsystem" ) ) {
				continue;
			}
			char key[ 128 ];
			char value[ 1024 ];
			if ( !entities.CopyString( pair.key, key, sizeof( key ) ) ||
				 !entities.CopyString( pair.value, value, sizeof( value ) ) ) {
				return false;
			}
			const char *const parts[] = { key, value };
			for ( const char *part : parts ) {
				for ( const char *at = part; *at; ++at ) {
					if ( *at == '"' || static_cast<unsigned char>( *at ) < 32 ) {
						return false;
					}
				}
			}
			out.Text( "\"weather_" );
			out.Integer( i );
			out.Text( "_puff" );
			out.Integer( j );
			out.Text( "\" \"" );
			out.Text( key );
			out.Text( " " );
			out.Text( value );
			out.Text( "\"\n" );
		}
	}
	const char *const keys[] = { "origin", "flashcolor", "flashdelay", "chanceflicker", "chancesound", "chanceeffect",
								 "radius", "random",	 "wait",	   "whichsystem",	"sabersparks" };
	for ( const char *key : keys ) {
		char name[ 64 ];
		idStr::snPrintf( name, sizeof( name ), "weather_%d_%s", i, key );
		if ( !WriteTargetString( out, entities, i, key, name ) ) {
			return false;
		}
	}
	return true;
}

static bool WriteWeatherZone( mapWriter_t &out, const bspView_t &bsp, const entityView_t &entities, int i,
							  bool multiplayer ) {
	const entityString_t *brush = entities.Find( i, "model" );
	char				  name[ 32 ];
	int					  index;
	bspModel_t			  zone;
	if ( !brush || !entities.CopyString( *brush, name, sizeof( name ) ) || name[ 0 ] != '*' ||
		 !ModelIndex( name + 1, bsp.RecordCount( LUMP_MODELS ), index ) || !index || !bsp.ReadModel( index, zone ) ||
		 zone.brushCount <= 0 ) {
		return false;
	}
	// SP uses CM_LoadSubmodels with a unit of padding. Raven's arena
	// CG_CreateBrushEntData uses renderer bounds directly. Neither adds origin.
	const float padding = multiplayer ? 0.0f : 1.0f;
	out.Text( "\"weather_" );
	out.Integer( i );
	out.Text( "_bounds\" \"" );
	for ( int axis = 0; axis < 3; ++axis ) {
		out.Scalar( zone.minimum[ axis ] - padding );
		out.Text( " " );
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		out.Scalar( zone.maximum[ axis ] + padding );
		out.Text( axis == 2 ? "\"\n" : " " );
	}
	return true;
}

static bool WriteWeather( mapWriter_t &out, const bspView_t &bsp, const mapSettings_t &settings ) {
	if ( !settings.academyScene &&
		 ( settings.multiplayerArena || !( settings.jk2Campaign || settings.jk2TavionDuel ) ) ) {
		return true;
	}
	const entityView_t &entities = *settings.entities;
	const bool			campaign = settings.academyScene && !settings.multiplayerArena;
	if ( campaign && !WriteTargetString( out, entities, 0, "breath", "breath" ) ) {
		return false;
	}
	bool				active	 = false;
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const char *type = WeatherClass( entities, i, settings );
		if ( !type ) {
			continue;
		}
		active				 = true;
		const bool localWind = !idStr::Icmp( type, "fx_wind_zone" );
		const bool wind		 = localWind || !idStr::Icmp( type, "fx_wind" );
		const bool puff		 = !idStr::Icmp( type, "fx_puff" );
		float	   count	 = 0;
		if ( puff || ( !settings.academyScene && !idStr::Icmp( type, "fx_snow" ) ) ) {
			count = 1000;
		} else if ( !settings.academyScene && !idStr::Icmp( type, "fx_rain" ) ) {
			count = 500;
		}
		float speed		  = wind ? 500.0f : 0.0f;
		float angles[ 3 ] = { };
		int	  flags;
		bool  found;
		if ( !ShooterFlags( entities, i, flags ) || !SourceAngles( entities, i, angles ) ||
			 !entities.Scalar( i, "speed", speed, found ) || !entities.Scalar( i, "count", count, found ) ||
			 count < -2147483648.0f || count >= 2147483648.0f || count != int( count ) ) {
			return false;
		}
		out.Text( "\"weather_" );
		out.Integer( i );
		out.Text( "\" \"" );
		out.Text( type );
		out.Text( " " );
		out.Integer( flags );
		out.Text( " " );
		out.Integer( int( count ) );
		for ( float angle : angles ) {
			out.Text( " " );
			out.Scalar( angle );
		}
		out.Text( " " );
		out.Scalar( speed );
		out.Text( "\"\n" );
		// Preserve omitted values separately from explicit zeroes.
		const int fields = ( entities.Find( i, "spawnflags" ) ? 1 : 0 ) | ( entities.Find( i, "count" ) ? 2 : 0 ) |
						   ( entities.Find( i, "angles" ) ? 4 : 0 ) | ( entities.Find( i, "angle" ) ? 8 : 0 ) |
						   ( entities.Find( i, "speed" ) ? 16 : 0 );
		out.Text( "\"weather_" );
		out.Integer( i );
		out.Text( "_fields\" \"" );
		out.Integer( fields );
		out.Text( "\"\n" );
		if ( !WeatherFields( out, entities, i, type ) ||
			 ( ( localWind || !idStr::Icmp( type, "misc_weather_zone" ) ) &&
			   !WriteWeatherZone( out, bsp, entities, i, settings.multiplayerArena ) ) ) {
			return false;
		}
	}
	// Breath and slime effects also run on campaign maps without weather.
	if ( active || campaign ) {
		const char *const names[ WEATHER_BINDINGS ] = {
			"mtr_rain",			  "mtr_snow",			"mtr_dust",			 "mtr_fog",
			"mtr_haze",			  "mtr_haze2",			"fx_huge_lightning", "fx_lightning_impact",
			"snd_thunder1",		  "snd_thunder2",		"snd_thunder3",		 "snd_thunder4",
			"snd_thunder_close1", "snd_thunder_close2", "fx_saber_fizz",	 "fx_acid_fizz",
			"fx_breath",		  "fx_waterbreath" };
		for ( int i = 0; i < WEATHER_BINDINGS; ++i ) {
			if ( ( !active && i < WEATHER_ACID_FIZZ ) ||
				 ( i >= WEATHER_HAZE && settings.multiplayerArena && i != WEATHER_ACID_FIZZ ) ||
				 ( i >= WEATHER_LIGHTNING && !settings.academyScene && i != WEATHER_SABER_FIZZ ) ) {
				continue;
			}
			const char *media = settings.weatherMedia[ i ];
			if ( media && *media ) {
				if ( !SafePath( media ) ) {
					return false;
				}
				out.Text( "\"" );
				out.Text( names[ i ] );
				out.Text( "\" \"" );
				out.Text( media );
				out.Text( "\"\n" );
			}
		}
	}
	return true;
}
