// Copyright (C) 2026 JKX
#include "Q3Map.h"
#include "Q3Lights.h"
#include "../../idlib/Lexer.h"

namespace q3converter {
namespace {
struct retainedSpan_t {
	int begin;
	int end;
	int light;
};

static bool RefreshPoll( const mapSettings_t &settings, mapReport_t &report ) {
	if ( settings.geometry.limits.cancelled != NULL &&
		 settings.geometry.limits.cancelled( settings.geometry.limits.context ) ) {
		report.error		  = MAP_GEOMETRY_ERROR;
		report.geometry.error = GEOMETRY_CANCELLED;
		return false;
	}
	return true;
}

static bool ReadRefreshToken( idLexer &lexer, idToken &token, const mapSettings_t &settings, mapReport_t &report ) {
	if ( report.references == settings.geometry.limits.maximumReferences ) {
		report.error = MAP_GEOMETRY_ERROR;
		return false;
	}
	if ( ( report.references & 255 ) == 0 && !RefreshPoll( settings, report ) ) {
		return false;
	}
	++report.references;
	return lexer.ReadToken( &token ) && !lexer.HadError( );
}

static bool Punctuation( const idToken &token, const char *value ) {
	return token.type == TT_PUNCTUATION && token == value;
}

static int ReadLightId( const char *sourceId ) {
	if ( sourceId == NULL || *sourceId < '0' || *sourceId > '9' || ( *sourceId == '0' && sourceId[ 1 ] != '\0' ) ) {
		return -1;
	}
	int id = 0;
	for ( const char *p = sourceId; *p != '\0'; ++p ) {
		if ( *p < '0' || *p > '9' || id > ( 2147483647 - ( *p - '0' ) ) / 10 ) {
			return -1;
		}
		id = id * 10 + ( *p - '0' );
	}
	return id;
}

static bool ValidMoverOrigin( const idStr &origin ) {
	if ( origin.IsEmpty( ) ) {
		return false;
	}
	idLexer lexer( origin.c_str( ), origin.Length( ), "surface refresh mover origin", LEXFL_NOFATALERRORS );
	for ( int axis = 0; axis < 3; ++axis ) {
		bool		error	  = false;
		const float component = lexer.ParseFloat( &error );
		if ( error || !bspView_t::FloatIsFinite( component ) ) {
			return false;
		}
	}
	idToken trailing;
	return !lexer.ReadToken( &trailing ) && !lexer.HadError( );
}

static int FindLight( const mapSettings_t &settings, bool surfaces, int count, int id ) {
	int first = 0;
	int end	  = count;
	while ( first < end ) {
		const int middle	= first + ( end - first ) / 2;
		const int candidate = surfaces ? settings.surfaceLights[ middle ].sourceSurface
									   : settings.retainedLights->Light( middle )->sourceEntity;
		if ( candidate == id ) {
			return middle;
		}
		if ( candidate < id ) {
			first = middle + 1;
		} else {
			end = middle;
		}
	}
	return -1;
}

static bool ReadLightSpans( const char *text, int size, bool completeMap, bool surfaces,
							bool ( *validateRampMaterial )( const char * ), int count, const mapSettings_t &settings,
							mapReport_t &report, idList<retainedSpan_t> &spans, idList<int> &lookup,
							const char *requiredBakeMaterial = NULL ) {
	// A token beyond the source distinguishes clean EOF from a swallowed block comment.
	static const char eof[] = "\nq3RefreshInputEnd";
	idList<char>	  input;
	input.SetNum( size + sizeof( eof ) );
	memcpy( input.Ptr( ), text, size );
	memcpy( input.Ptr( ) + size, eof, sizeof( eof ) );
	idLexer lexer( input.Ptr( ), input.Num( ) - 1, "retained-light refresh",
				   LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_ALLOWPATHNAMES );
	idToken token;
	if ( completeMap &&
		 ( !ReadRefreshToken( lexer, token, settings, report ) || token.type != TT_NAME || token != "Version" ||
		   !ReadRefreshToken( lexer, token, settings, report ) || token.type != TT_NUMBER || token != "3" ) ) {
		return false;
	}
	lookup.SetNum( count );
	for ( int i = 0; i < lookup.Num( ); ++i ) {
		lookup[ i ] = -1;
	}
	const char *prefix		 = surfaces ? "q3_surface_light_" : "q3_light_";
	const int	prefixLength = surfaces ? 17 : 9;
	int entityCount = 0;
	int			rampLights	 = 0;
	bool		hasRampOwner = false;
	int						 lightCount		  = 0;
	const mapScriptRunner_t *mover		  = surfaces && settings.scriptRunnerCount == 1 ? settings.scriptRunners : NULL;
	const idStr				 moverName	  = mover != NULL ? va( "q3_mover_%d", mover->sourceEntity ) : "q3_mover_296";
	const idStr				 moverSource  = mover != NULL ? va( "%d", mover->sourceEntity ) : "296";
	const idStr				 moverModelSuffix = mover != NULL ? va( "_b%d.lwo", mover->usableModel ) : "_b125.lwo";
	const idStr				 moverAlias		  = mover != NULL ? mover->scriptTargetName : "exit_ramp";
	const idStr				 moverOrigin =
		mover != NULL ? va( "%.9g %.9g %.9g", mover->origin[ 0 ], mover->origin[ 1 ], mover->origin[ 2 ] ) : "";
	while ( ReadRefreshToken( lexer, token, settings, report ) ) {
		const int begin = lexer.GetLastWhiteSpaceEnd( );
		if ( begin >= size ) {
			return begin == size + 1 && token == "q3RefreshInputEnd" &&
				   ( lightCount == count || ( surfaces && completeMap ) ) && ( !completeMap || entityCount > 0 ) &&
				   ( !completeMap ||
					 ( mover != NULL ? hasRampOwner : ( rampLights == 0 || ( rampLights == 3 && hasRampOwner ) ) ) );
		}
		if ( !Punctuation( token, "{" ) ) {
			return false;
		}
		idStr classname;
		idStr name;
		idStr sourceId;
		idStr texture;
		idStr bind;
		idStr model;
		idStr origin;
		idStr scriptAlias;
		bool  surfaceTag	= false;
		bool  hasSurfaceTag = false;
		bool  hasNoPrelight = false;
		bool  hasBind		= false;
		bool  hasTexture	= false;
		bool  noPrelight	= false;
		bool  scriptedMover = false;
		bool  hasClass		= false;
		bool  hasName		= false;
		bool  hasSourceId	= false;
		bool  hasPrimitives = false;
		bool  grouped		= false;
		bool  bakeOnly		= false;
		bool  hasBakeOnlyKey = false;
		bool  directTag		 = false;
		int	  depth			= 1;
		while ( depth > 0 ) {
			if ( !ReadRefreshToken( lexer, token, settings, report ) || lexer.GetLastWhiteSpaceEnd( ) >= size ) {
				return false;
			}
			if ( Punctuation( token, "{" ) ) {
				hasPrimitives = true;
				if ( ++depth > 32 ) {
					return false;
				}
			} else if ( Punctuation( token, "}" ) ) {
				--depth;
			} else if ( depth == 1 ) {
				idToken value;
				if ( token.type != TT_STRING || !ReadRefreshToken( lexer, value, settings, report ) ||
					 value.type != TT_STRING ) {
					return false;
				}
				if ( token.Icmp( "classname" ) == 0 ) {
					if ( hasClass ) {
						return false;
					}
					classname = value;
					hasClass  = true;
				} else if ( token.Icmp( "name" ) == 0 ) {
					if ( hasName ) {
						return false;
					}
					name	= value;
					hasName = true;
				} else if ( token.Icmp( "q3_source_entity" ) == 0 ) {
					if ( hasSourceId ) {
						return false;
					}
					sourceId	= value;
					hasSourceId = true;
				} else if ( token.Icmp( "bake_only" ) == 0 ) {
					if ( requiredBakeMaterial != NULL && ( hasBakeOnlyKey || value != "1" ) ) {
						return false;
					}
					hasBakeOnlyKey = true;
					bakeOnly = true;
				} else if ( token.Icmp( "live_direct" ) == 0 ) {
					directTag = true;
				} else if ( token.Icmp( "light_group" ) == 0 || token.Icmp( "parent_light" ) == 0 ||
							token.Icmp( "q3_parent_overlap" ) == 0 ) {
					grouped = true;
				} else if ( surfaces && token.Icmp( "surface_light" ) == 0 ) {
					if ( hasSurfaceTag ) {
						return false;
					}
					hasSurfaceTag = true;
					surfaceTag	  = value == "1";
				} else if ( surfaces && token.Icmp( "bind" ) == 0 ) {
					if ( hasBind ) {
						return false;
					}
					hasBind = true;
					bind	= value;
				} else if ( surfaces && token.Icmp( "noPrelight" ) == 0 ) {
					if ( hasNoPrelight ) {
						return false;
					}
					hasNoPrelight = true;
					noPrelight	  = value == "1";
				} else if ( surfaces && token.Icmp( "model" ) == 0 ) {
					model = value;
				} else if ( surfaces && token.Icmp( "origin" ) == 0 ) {
					origin = value;
				} else if ( surfaces && token.Icmp( "source_script_targetname" ) == 0 ) {
					scriptAlias = value;
				} else if ( surfaces && token.Icmp( "scripted_mover" ) == 0 ) {
					scriptedMover = value == "1";
				} else if ( token.Icmp( "texture" ) == 0 ) {
					if ( surfaces || requiredBakeMaterial != NULL ) {
						if ( hasTexture ) {
							return false;
						}
						hasTexture = true;
						texture	   = value;
					}
					const char *textureName = value.c_str( );
					const char *separator	= strrchr( textureName, '/' );
					const char *leaf		= separator != NULL ? separator + 1 : textureName;
					bakeOnly |= idStr::Icmp( leaf, "bake_point" ) == 0;
					directTag |= idStr::Icmp( leaf, "live_direct" ) == 0;
					grouped |= idStr::Icmp( leaf, "sublight_fit" ) == 0;
				}
			}
		}
		++entityCount;
		if ( requiredBakeMaterial != NULL && ( directTag || name.Icmpn( "direct_", 11 ) == 0 ) ) {
			return false;
		}
		if ( completeMap && entityCount == 1 && classname.Icmp( "worldspawn" ) != 0 ) {
			return false;
		}
		const bool reserved = name.Icmpn( prefix, prefixLength ) == 0;
		if ( surfaces && completeMap && validateRampMaterial && name.Icmp( moverName ) == 0 ) {
			if ( hasRampOwner || name != moverName || classname != "func_mover" || !scriptedMover ||
				 sourceId != moverSource || ( mover != NULL ? origin != moverOrigin : !ValidMoverOrigin( origin ) ) ||
				 scriptAlias != moverAlias ||
				 ( !( hasPrimitives && model == moverName ) &&
				   ( model.Cmpn( "models/jk2/", 11 ) != 0 || model.Length( ) <= moverModelSuffix.Length( ) ||
					 model.Right( moverModelSuffix.Length( ) ) != moverModelSuffix ) ) ) {
				return false;
			}
			hasRampOwner = true;
		}
		if ( !reserved ) {
			if ( !completeMap || ( surfaces && hasSurfaceTag ) ||
				 ( !surfaces && classname.Icmp( "light" ) == 0 && hasSourceId ) ) {
				return false;
			}
			if ( surfaces && name.Cmpn( "q3_surface_flare_", 17 ) == 0 ) {
				if ( classname != "func_static" || !hasPrimitives || ReadLightId( name.c_str( ) + 17 ) < 0 ||
					 spans.Num( ) >= 2 * count ) {
					return false;
				}
				const retainedSpan_t flare = { begin, lexer.GetFileOffset( ), -1 };
				spans.Append( flare );
			}
			continue;
		}
		if ( classname.Icmp( "light" ) != 0 || hasPrimitives || name.Cmpn( prefix, prefixLength ) != 0 ) {
			return false;
		}
		const int id = ReadLightId( surfaces ? name.c_str( ) + prefixLength : sourceId.c_str( ) );
		if ( id < 0 ) {
			return false;
		}
		if ( surfaces && completeMap && mover == NULL && ( hasBind || hasNoPrelight ) ) {
			const char *leaf	 = strrchr( texture.c_str( ), '/' );
			const idStr expected = va( "/surface_light_%d", id );
			const int	rampBit	 = id == 13414 ? 1 : ( id == 13420 ? 2 : 0 );
			if ( !surfaceTag || hasSourceId ||
				 ( texture.Cmpn( "lights/jk2/", 11 ) != 0 && texture.Cmpn( "lights/jk3/", 11 ) != 0 &&
				   texture.Cmpn( "lights/jkx/", 11 ) != 0 ) ||
				 leaf == NULL || strcmp( leaf, expected.c_str( ) ) != 0 || !validateRampMaterial || rampBit == 0 ||
				 ( rampLights & rampBit ) != 0 || bind != moverName || !noPrelight ||
				 !validateRampMaterial( texture.c_str( ) ) ) {
				return false;
			}
			rampLights |= rampBit;
			continue;
		}
		const int light = FindLight( settings, surfaces, count, id );
		if ( light < 0 || lookup[ light ] != -1 ) {
			return false;
		}
		if ( surfaces ) {
			const char *leaf	 = strrchr( texture.c_str( ), '/' );
			const idStr expected = va( "/surface_light_%d", id );
			if ( !surfaceTag || hasSourceId ||
				 ( texture.Cmpn( "lights/jk2/", 11 ) != 0 && texture.Cmpn( "lights/jk3/", 11 ) != 0 &&
				   texture.Cmpn( "lights/jkx/", 11 ) != 0 ) ||
				 leaf == NULL || strcmp( leaf, expected.c_str( ) ) != 0 ||
				 ( !completeMap && texture != idStr( settings.surfaceLightPrefix ) + expected ) ) {
				return false;
			}
			const int owner = settings.surfaceLights[ light ].boundMoverEntity;
			if ( owner >= 0 ) {
				if ( mover == NULL || owner != mover->sourceEntity || !hasBind || bind != moverName || !hasNoPrelight ||
					 !noPrelight ||
					 ( completeMap && ( !validateRampMaterial || !validateRampMaterial( texture.c_str( ) ) ) ) ) {
					return false;
				}
			} else if ( hasBind || hasNoPrelight ) {
				return false;
			}
		} else {
			if ( !hasSourceId || strcmp( name.c_str( ) + prefixLength, sourceId.c_str( ) ) != 0 ) {
				return false;
			}
			if ( requiredBakeMaterial != NULL && ( !hasBakeOnlyKey || texture != requiredBakeMaterial || grouped ) ) {
				return false;
			}
			if ( ( bakeOnly && !settings.bakeOnlyPoints ) || ( grouped && !settings.groupPoints ) ) {
				report.error = MAP_LIGHT_ROLE_CONFLICT;
				return false;
			}
		}
		lookup[ light ]			  = spans.Num( );
		const retainedSpan_t span = { begin, lexer.GetFileOffset( ), light };
		spans.Append( span );
		++lightCount;
	}
	return false;
}

static bool WriteRefreshBytes( idFile &output, const char *data, int size, mapReport_t &report ) {
	if ( size == 0 ) {
		return true;
	}
	const int written = output.Write( data, size );
	if ( written > 0 && written <= size ) {
		report.bytesWritten += written;
	}
	if ( written != size ) {
		report.error = MAP_WRITE_ERROR;
		return false;
	}
	return true;
}

static bool SpliceLightSpans( const char *original, int originalSize, const char *replacement, int replacementSize,
							  idFile &output, const mapSettings_t &settings, bool surfaces,
							  bool ( *validateRampMaterial )( const char * ), int count, mapReport_t &report ) {
	report								   = mapReport_t( );
	const int maxInputSize				   = 64 * 1024 * 1024;
	if ( original == NULL || replacement == NULL || originalSize <= 0 || originalSize > maxInputSize ||
		 replacementSize < 0 || replacementSize > maxInputSize || memchr( original, 0, originalSize ) != NULL ||
		 memchr( replacement, 0, replacementSize ) != NULL ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	const uint64_t inputBytes = uint64_t( originalSize ) + replacementSize;
	const uint64_t peakBytes  = inputBytes + Max( originalSize, replacementSize ) +
								uint64_t( count + 32 ) * ( 3 * sizeof( retainedSpan_t ) + 2 * sizeof( int ) ) + 256;
	if ( peakBytes > settings.geometry.limits.memoryLimit ) {
		report.error = MAP_GEOMETRY_ERROR;
		return false;
	}
	report.peakMemoryBytes = peakBytes;
	idList<retainedSpan_t> originalSpans;
	idList<retainedSpan_t> replacementSpans;
	idList<int>			   lookup;
	idList<int>			   sourceLookup;
	originalSpans.Resize( surfaces ? 2 * count : count );
	replacementSpans.Resize( count );
	if ( !ReadLightSpans( original, originalSize, true, surfaces, validateRampMaterial, count, settings, report,
						  originalSpans, sourceLookup ) ||
		 !ReadLightSpans( replacement, replacementSize, false, surfaces, NULL, count, settings, report,
						  replacementSpans, lookup ) ) {
		if ( report.error == MAP_OK ) {
			report.error = MAP_BAD_INPUT;
		}
		return false;
	}
	uint64_t resultSize = originalSize;
	for ( int i = 0; i < originalSpans.Num( ); ++i ) {
		const retainedSpan_t &old = originalSpans[ i ];
		resultSize -= old.end - old.begin;
		if ( old.light >= 0 ) {
			const retainedSpan_t &updated = replacementSpans[ lookup[ old.light ] ];
			resultSize += updated.end - updated.begin;
		}
	}
	for ( int i = 0; i < count && surfaces; ++i ) {
		if ( sourceLookup[ i ] >= 0 ) {
			continue;
		}
		if ( !settings.surfaceLights[ i ].supplementalGlow ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		const retainedSpan_t &added = replacementSpans[ lookup[ i ] ];
		resultSize += added.end - added.begin + 2;
	}
	if ( resultSize > settings.outputLimit ) {
		report.error = MAP_OUTPUT_LIMIT;
		return false;
	}
	int cursor = 0;
	for ( int i = 0; i < originalSpans.Num( ); ++i ) {
		const retainedSpan_t &old = originalSpans[ i ];
		if ( !RefreshPoll( settings, report ) ||
			 !WriteRefreshBytes( output, original + cursor, old.begin - cursor, report ) ) {
			return false;
		}
		cursor = old.end;
		if ( old.light < 0 ) {
			continue;
		}
		const retainedSpan_t &updated = replacementSpans[ lookup[ old.light ] ];
		if ( !WriteRefreshBytes( output, replacement + updated.begin, updated.end - updated.begin, report ) ) {
			return false;
		}
		if ( surfaces ) {
			++report.surfaceLightsRefreshed;
		} else {
			++report.retainedLights;
		}
	}
	if ( !RefreshPoll( settings, report ) ||
		 !WriteRefreshBytes( output, original + cursor, originalSize - cursor, report ) ) {
		return false;
	}
	for ( int i = 0; i < count && surfaces; ++i ) {
		if ( sourceLookup[ i ] >= 0 ) {
			continue;
		}
		const retainedSpan_t &added = replacementSpans[ lookup[ i ] ];
		if ( !RefreshPoll( settings, report ) || !WriteRefreshBytes( output, "\n", 1, report ) ||
			 !WriteRefreshBytes( output, replacement + added.begin, added.end - added.begin, report ) ||
			 !WriteRefreshBytes( output, "\n", 1, report ) ) {
			return false;
		}
		++report.surfaceLightsRefreshed;
	}
	return !surfaces || WriteSurfaceMapFlares( output, settings, report );
}
} // namespace

bool ValidateBespinBakeMap( const char *source, int size, const mapSettings_t &settings, mapReport_t &report ) {
	if ( source == NULL || size <= 0 || size > 64 * 1024 * 1024 || memchr( source, 0, size ) != NULL ||
		 settings.retainedLights == NULL || settings.retainedLights->Count( ) != 370 ||
		 settings.surfaceLightPrefix == NULL || !settings.bakeOnlyPoints ||
		 uint64_t( size ) * 2 + 65536 > settings.geometry.limits.memoryLimit ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	const idStr			   material = idStr( settings.surfaceLightPrefix ) + "/bake_point";
	idList<retainedSpan_t> spans;
	idList<int>			   lookup;
	return ReadLightSpans( source, size, true, false, NULL, settings.retainedLights->Count( ), settings, report, spans,
						   lookup, material.c_str( ) );
}

bool SpliceRetainedMapLights( const char *original, int originalSize, const char *replacement, int replacementSize,
							  idFile &output, const mapSettings_t &settings, mapReport_t &report ) {
	if ( settings.retainedLights == NULL || !settings.retainedLights->IsValid( ) ) {
		report		 = mapReport_t( );
		report.error = MAP_BAD_INPUT;
		return false;
	}
	return SpliceLightSpans( original, originalSize, replacement, replacementSize, output, settings, false, NULL,
							 settings.retainedLights->Count( ), report );
}

bool SpliceSurfaceMapLights( const char *original, int originalSize, const char *replacement, int replacementSize,
							 idFile &output, const mapSettings_t						 &settings,
							 bool ( *validateRampMaterial )( const char * ), mapReport_t &report ) {
	report = mapReport_t( );
	if ( settings.surfaceLights == NULL || settings.surfaceLightCount <= 0 || settings.surfaceLightCount > 8192 ||
		 settings.surfaceLightPrefix == NULL || settings.scriptRunnerCount < 0 || settings.scriptRunnerCount > 1 ||
		 ( settings.scriptRunnerCount == 1 &&
		   ( settings.scriptRunners == NULL || !settings.scriptRunners[ 0 ].scriptedMover ||
			 settings.scriptRunners[ 0 ].sourceEntity < 0 || settings.scriptRunners[ 0 ].usableModel <= 0 ||
			 validateRampMaterial == NULL ) ) ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	int previous = -1;
	for ( int i = 0; i < settings.surfaceLightCount; ++i ) {
		const mapSurfaceLight_t &light = settings.surfaceLights[ i ];
		if ( light.sourceSurface <= previous ||
			 ( light.boundMoverEntity >= 0 &&
			   ( settings.scriptRunnerCount == 0 ||
				 light.boundMoverEntity != settings.scriptRunners[ 0 ].sourceEntity ) ) ) {
			report.error = MAP_BAD_INPUT;
			return false;
		}
		previous = light.sourceSurface;
	}
	return SpliceLightSpans( original, originalSize, replacement, replacementSize, output, settings, true,
							 validateRampMaterial, settings.surfaceLightCount, report );
}
} // namespace q3converter
