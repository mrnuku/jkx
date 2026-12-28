// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "Outside.h"
#include "OutsidePolicy.h"

static bool ReadWeatherValues( idLexer &lexer, float *values, int count ) {
	for ( int i = 0; i < count; ++i ) {
		bool error;
		values[ i ] = lexer.ParseFloat( &error );
		if ( error || FLOAT_IS_NAN( values[ i ] ) ) {
			return false;
		}
	}
	return !lexer.HadError( );
}

void jkxOutside::Init( const idDict &args ) {
	ready					= true;
	const idKeyValue *entry = NULL;
	while ( ( entry = args.MatchPrefix( "weatherBrush_", entry ) ) != NULL ) {
		const idStr &key = entry->GetKey( );
		if ( key.Length( ) < 3 || key.Right( 2 ) != "_0" ) {
			continue;
		}
		const idStr stem   = key.Left( key.Length( ) - 1 );
		marker_t	marker = { planes.Num( ), 0, false };
		for ( int part = 0;; ++part ) {
			const char *text = args.GetString( va( "%s%d", stem.c_str( ), part ) );
			if ( !*text ) {
				break;
			}
			idLexer lexer( text, idStr::Length( text ), key, LEXFL_NOFATALERRORS );
			idToken token;
			if ( !lexer.ReadToken( &token ) || ( token != "inside" && token != "outside" ) ) {
				gameLocal.Error( "Invalid weather marker %s", key.c_str( ) );
				return;
			}
			marker.outside = token == "outside";
			while ( lexer.ReadToken( &token ) ) {
				lexer.UnreadToken( &token );
				float values[ 4 ];
				if ( !ReadWeatherValues( lexer, values, 4 ) ) {
					gameLocal.Error( "Invalid weather plane %s", key.c_str( ) );
					return;
				}
				planes.Append( idPlane( values[ 0 ], values[ 1 ], values[ 2 ], -values[ 3 ] ) );
			}
		}
		marker.count = planes.Num( ) - marker.first;
		if ( marker.count < 4 || ( markers.Num( ) && markedOutside != marker.outside ) ) {
			gameLocal.Error( "Incomplete or contradictory weather markers at %s", key.c_str( ) );
			return;
		}
		markedOutside = marker.outside;
		markers.Append( marker );
	}
	entry = NULL;
	while ( ( entry = args.MatchPrefix( "weather_", entry ) ) != NULL ) {
		if ( entry->GetValue( ).Icmpn( "misc_weather_zone ", 18 ) ) {
			continue;
		}
		const char *text = args.GetString( va( "%s_bounds", entry->GetKey( ).c_str( ) ) );
		if ( !*text ) {
			continue;
		}
		idLexer lexer( text, idStr::Length( text ), "weather zone", LEXFL_NOFATALERRORS );
		float	values[ 6 ];
		if ( ReadWeatherValues( lexer, values, 6 ) ) {
			idBounds zone;
			for ( int i = 0; i < 6; ++i ) {
				zone[ i / 3 ][ i % 3 ] = jkx::WeatherGrid( int( values[ i ] ) );
			}
			zones.Append( zone );
		}
	}
}

bool jkxOutside::Query( const idVec3 &point, bool initialized ) const {
	bool marked = false;
	for ( int i = 0; i < markers.Num( ); ++i ) {
		const marker_t &marker = markers[ i ];
		int				j	   = 0;
		while ( j < marker.count && planes[ marker.first + j ].Distance( point ) <= 0 ) {
			++j;
		}
		if ( j == marker.count ) {
			marked = true;
			break;
		}
	}
	const bool blocked =
		!initialized && marked && ( gameLocal.clip[ 0 ]->PointContents( point ) & ( CONTENTS_SOLID | CONTENTS_WATER ) );
	return jkx::WeatherOutside( initialized, markedOutside, marked, blocked );
}

bool jkxOutside::PointOutside( const idVec3 &point, bool weatherInitialized ) {
	if ( !ready ) {
		Init( gameLocal.world->spawnArgs );
	}
	if ( !weatherInitialized ) {
		return Query( point, false );
	}
	if ( !markers.Num( ) ) {
		return true;
	}
	if ( zones.Num( ) ) {
		int i = 0;
		while ( i < zones.Num( ) && !zones[ i ].ContainsPoint( point ) ) {
			++i;
		}
		if ( i == zones.Num( ) ) {
			return !markedOutside;
		}
	}
	// COutside samples the center, including cells on the negative side of
	// the grid. Cache only visited cells instead of scanning the entire map.
	idVec3		 center;
	unsigned int hash = 0;
	for ( int axis = 0; axis < 3; ++axis ) {
		const int cell = int( idMath::Floor( point[ axis ] / 32.0f ) );
		center[ axis ] = cell * 32.0f + 16.0f;
		hash		   = hash * 16777619u ^ unsigned( cell );
	}
	if ( !cells.Num( ) ) {
		const cell_t empty = { vec3_origin, false };
		cells.AssureSize( 16384, empty );
	}
	cell_t &slot = cells[ hash & ( cells.Num( ) - 1 ) ];
	if ( slot.center != center ) {
		slot.center	 = center;
		slot.outside = Query( center, true );
	}
	return slot.outside;
}

bool jkx::PointOutside( const idVec3 &point, bool weatherInitialized ) {
	return gameLocal.world && gameLocal.world->outside.PointOutside( point, weatherInitialized );
}
