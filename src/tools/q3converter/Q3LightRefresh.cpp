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

static int FindRetainedLight( const retainedLightSet_t &lights, const char *sourceId ) {
	if ( sourceId == NULL || *sourceId < '1' || *sourceId > '9' ) {
		return -1;
	}
	int id = 0;
	for ( const char *p = sourceId; *p != '\0'; ++p ) {
		if ( *p < '0' || *p > '9' || id > ( 2147483647 - ( *p - '0' ) ) / 10 ) {
			return -1;
		}
		id = id * 10 + ( *p - '0' );
	}
	int first = 0;
	int end	  = lights.Count( );
	while ( first < end ) {
		const int middle	= first + ( end - first ) / 2;
		const int candidate = lights.Light( middle )->sourceEntity;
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

static bool ReadRetainedSpans( const char *text, int size, bool completeMap, const retainedLightSet_t &lights,
							   const mapSettings_t &settings, mapReport_t &report, idList<retainedSpan_t> &spans,
							   idList<int> &lookup ) {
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
	lookup.SetNum( lights.Count( ) );
	for ( int i = 0; i < lookup.Num( ); ++i ) {
		lookup[ i ] = -1;
	}
	int entityCount = 0;
	while ( ReadRefreshToken( lexer, token, settings, report ) ) {
		const int begin = lexer.GetLastWhiteSpaceEnd( );
		if ( begin >= size ) {
			return begin == size + 1 && token == "q3RefreshInputEnd" && spans.Num( ) == lights.Count( ) &&
				   ( !completeMap || entityCount > 0 );
		}
		if ( !Punctuation( token, "{" ) ) {
			return false;
		}
		idStr classname;
		idStr name;
		idStr sourceId;
		bool  hasClass		= false;
		bool  hasName		= false;
		bool  hasSourceId	= false;
		bool  hasPrimitives = false;
		bool  grouped		= false;
		bool  bakeOnly		= false;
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
				} else if ( token.Icmp( "jkx_bake_only" ) == 0 ) {
					bakeOnly = true;
				} else if ( token.Icmp( "jkx_light_group" ) == 0 || token.Icmp( "jkx_parent_light" ) == 0 ||
							token.Icmp( "q3_parent_overlap" ) == 0 ) {
					grouped = true;
				} else if ( token.Icmp( "texture" ) == 0 ) {
					const char *texture	  = value.c_str( );
					const char *separator = strrchr( texture, '/' );
					const char *leaf	  = separator != NULL ? separator + 1 : texture;
					bakeOnly |= idStr::Icmp( leaf, "jkx_bake_point" ) == 0;
					grouped |= idStr::Icmp( leaf, "jkx_sublight_fit" ) == 0;
				}
			}
		}
		++entityCount;
		if ( completeMap && entityCount == 1 && classname.Icmp( "worldspawn" ) != 0 ) {
			return false;
		}
		const bool reserved = name.Icmpn( "q3_light_", 9 ) == 0;
		if ( !reserved ) {
			if ( !completeMap || ( classname.Icmp( "light" ) == 0 && hasSourceId ) ) {
				return false;
			}
			continue;
		}
		if ( classname.Icmp( "light" ) != 0 || hasPrimitives || !hasSourceId || name.Cmpn( "q3_light_", 9 ) != 0 ||
			 strcmp( name.c_str( ) + 9, sourceId.c_str( ) ) != 0 ) {
			return false;
		}
		if ( ( bakeOnly && !settings.bakeOnlyPoints ) || ( grouped && !settings.groupPoints ) ) {
			report.error = MAP_LIGHT_ROLE_CONFLICT;
			return false;
		}
		const int light = FindRetainedLight( lights, sourceId.c_str( ) );
		if ( light < 0 || lookup[ light ] != -1 ) {
			return false;
		}
		lookup[ light ]			  = spans.Num( );
		const retainedSpan_t span = { begin, lexer.GetFileOffset( ), light };
		spans.Append( span );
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
} // namespace

bool SpliceRetainedMapLights( const char *original, int originalSize, const char *replacement, int replacementSize,
							  idFile &output, const mapSettings_t &settings, mapReport_t &report ) {
	report								   = mapReport_t( );
	const int				  maxInputSize = 64 * 1024 * 1024;
	const retainedLightSet_t *lights	   = settings.retainedLights;
	if ( original == NULL || replacement == NULL || originalSize <= 0 || originalSize > maxInputSize ||
		 replacementSize < 0 || replacementSize > maxInputSize || lights == NULL || !lights->IsValid( ) ||
		 memchr( original, 0, originalSize ) != NULL || memchr( replacement, 0, replacementSize ) != NULL ) {
		report.error = MAP_BAD_INPUT;
		return false;
	}
	const uint64_t inputBytes = uint64_t( originalSize ) + replacementSize;
	const uint64_t peakBytes  = inputBytes + Max( originalSize, replacementSize ) +
								uint64_t( lights->Count( ) + 32 ) * 2 * ( sizeof( retainedSpan_t ) + sizeof( int ) ) +
								256;
	if ( peakBytes > settings.geometry.limits.memoryLimit ) {
		report.error = MAP_GEOMETRY_ERROR;
		return false;
	}
	report.peakMemoryBytes = peakBytes;
	idList<retainedSpan_t> originalSpans;
	idList<retainedSpan_t> replacementSpans;
	idList<int>			   lookup;
	idList<int>			   sourceLookup;
	originalSpans.Resize( lights->Count( ) );
	replacementSpans.Resize( lights->Count( ) );
	if ( !ReadRetainedSpans( original, originalSize, true, *lights, settings, report, originalSpans, sourceLookup ) ||
		 !ReadRetainedSpans( replacement, replacementSize, false, *lights, settings, report, replacementSpans,
							 lookup ) ) {
		if ( report.error == MAP_OK ) {
			report.error = MAP_BAD_INPUT;
		}
		return false;
	}
	uint64_t resultSize = originalSize;
	for ( int i = 0; i < originalSpans.Num( ); ++i ) {
		const retainedSpan_t &old	  = originalSpans[ i ];
		const retainedSpan_t &updated = replacementSpans[ lookup[ old.light ] ];
		resultSize -= old.end - old.begin;
		resultSize += updated.end - updated.begin;
	}
	if ( resultSize > settings.outputLimit ) {
		report.error = MAP_OUTPUT_LIMIT;
		return false;
	}
	int cursor = 0;
	for ( int i = 0; i < originalSpans.Num( ); ++i ) {
		const retainedSpan_t &old	  = originalSpans[ i ];
		const retainedSpan_t &updated = replacementSpans[ lookup[ old.light ] ];
		if ( !RefreshPoll( settings, report ) ||
			 !WriteRefreshBytes( output, original + cursor, old.begin - cursor, report ) ||
			 !WriteRefreshBytes( output, replacement + updated.begin, updated.end - updated.begin, report ) ) {
			return false;
		}
		cursor = old.end;
		++report.retainedLights;
	}
	return RefreshPoll( settings, report ) &&
		   WriteRefreshBytes( output, original + cursor, originalSize - cursor, report );
}
} // namespace q3converter
