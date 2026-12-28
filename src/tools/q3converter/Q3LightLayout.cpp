// Copyright (C) 2026 JKX
#include "Q3LightLayout.h"
#include "../../idlib/Lexer.h"

namespace q3converter {
namespace {
const int  MAX_LAYOUT_BYTES = 2 * 1024 * 1024;
const int  MAX_LIGHTS		= 370;
const char END_MARKER[]		= "\nq3BespinLayoutEnd";

static bool Digit( char value ) {
	return value >= '0' && value <= '9';
}

static bool JsonNumber( const char *text ) {
	const char *p = text;
	if ( *p == '-' ) {
		++p;
	}
	if ( !Digit( *p ) ) {
		return false;
	}
	if ( *p++ != '0' ) {
		while ( Digit( *p ) ) {
			++p;
		}
	}
	if ( *p == '.' ) {
		if ( !Digit( *++p ) ) {
			return false;
		}
		while ( Digit( *p ) ) {
			++p;
		}
	}
	if ( *p == 'e' || *p == 'E' ) {
		++p;
		if ( *p == '-' || *p == '+' ) {
			++p;
		}
		if ( !Digit( *p ) ) {
			return false;
		}
		while ( Digit( *p ) ) {
			++p;
		}
	}
	return *p == '\0';
}

static bool Sha256Text( const char *text ) {
	if ( text == NULL || strlen( text ) != 64 ) {
		return false;
	}
	for ( int i = 0; i < 64; ++i ) {
		if ( !Digit( text[ i ] ) && ( text[ i ] < 'a' || text[ i ] > 'f' ) ) {
			return false;
		}
	}
	return true;
}

class layoutParser_t {
public:
	layoutParser_t( const char *text, int size, const retainedLightSet_t &retained, const bspSettings_t &limits,
					bespinLightLayout_t &layout, bespinLayoutDiagnostic_t &diagnostic )
		: text( text ), sourceSize( size ), retained( retained ), limits( limits ), layout( layout ),
		  diagnostic( diagnostic ), lexer( text, size + sizeof( END_MARKER ) - 1, "Bespin lighting layout",
										   LEXFL_NOFATALERRORS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS ) {
	}

	bool Parse( const char *expectedSha256, bespinLightRecipe_t *recipe );

private:
	bool Fail( bespinLayoutError_t error );
	bool Next( );
	bool Punctuation( const char *value ) const;
	bool Consume( const char *value );
	bool Name( const char *value ) const;
	bool String( const char *expected );
	bool Number( double &value );
	bool Boolean( bool &value );
	bool Vector( float values[ 3 ] );
	bool Sources( bespinLayoutLight_t &light );
	bool Light( );
	bool Lights( );
	bool Analysis( );
	bool Recipe( bespinLightRecipe_t &recipe );
	const char				 *text;
	int						  sourceSize;
	const retainedLightSet_t &retained;
	const bspSettings_t		 &limits;
	bespinLightLayout_t		 &layout;
	bespinLayoutDiagnostic_t &diagnostic;
	idLexer					  lexer;
	idToken					  token;
	uint64_t				  work				 = 0;
	bool					  seen[ MAX_LIGHTS ] = { };
	bool					  hasDirect			 = false;
};

bool layoutParser_t::Fail( bespinLayoutError_t error ) {
	if ( diagnostic.error == BESPIN_LAYOUT_OK ) {
		diagnostic.error = error;
		diagnostic.line	 = lexer.GetLineNum( );
	}
	return false;
}

bool layoutParser_t::Next( ) {
	if ( work >= limits.maximumReferences || work >= 40000 ) {
		return Fail( BESPIN_LAYOUT_LIMIT );
	}
	if ( ( work++ & 127 ) == 0 && limits.cancelled != NULL && limits.cancelled( limits.context ) ) {
		return Fail( BESPIN_LAYOUT_CANCELLED );
	}
	if ( !lexer.ReadToken( &token ) || lexer.HadError( ) ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	for ( int i = lexer.GetLastWhiteSpaceStart( ); i < lexer.GetLastWhiteSpaceEnd( ); ++i ) {
		if ( text[ i ] != ' ' && text[ i ] != '\t' && text[ i ] != '\r' && text[ i ] != '\n' ) {
			return Fail( BESPIN_LAYOUT_SYNTAX );
		}
	}
	if ( token.type == TT_STRING ) {
		if ( token.Length( ) > 4096 ) {
			return Fail( BESPIN_LAYOUT_LIMIT );
		}
		for ( int i = 0; i < token.Length( ); ++i ) {
			if ( static_cast<unsigned char>( token[ i ] ) < 32 || token[ i ] == '\\' ) {
				return Fail( BESPIN_LAYOUT_SYNTAX );
			}
		}
	}
	return true;
}

bool layoutParser_t::Punctuation( const char *value ) const {
	return token.type == TT_PUNCTUATION && token == value;
}

bool layoutParser_t::Consume( const char *value ) {
	return Punctuation( value ) ? Next( ) : Fail( BESPIN_LAYOUT_SYNTAX );
}

bool layoutParser_t::Name( const char *value ) const {
	return token.type == TT_STRING && token == value;
}

bool layoutParser_t::String( const char *expected ) {
	return Name( expected ) ? Next( ) : Fail( BESPIN_LAYOUT_IDENTITY );
}

bool layoutParser_t::Number( double &value ) {
	const int begin = lexer.GetLastWhiteSpaceEnd( );
	if ( token.type != TT_NUMBER && !Punctuation( "-" ) ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	int endOffset = begin;
	while ( endOffset < sourceSize ) {
		const char c = text[ endOffset ];
		if ( !Digit( c ) && c != '-' && c != '+' && c != '.' && c != 'e' && c != 'E' ) {
			break;
		}
		++endOffset;
	}
	char	  buffer[ 64 ];
	const int length = endOffset - begin;
	if ( length < 1 || length >= int( sizeof( buffer ) ) ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	memcpy( buffer, text + begin, length );
	buffer[ length ] = '\0';
	if ( !JsonNumber( buffer ) ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	char *end;
	value = strtod( buffer, &end );
	if ( *end != '\0' || !( value >= -1000000 && value <= 1000000 ) ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	// Legacy idLexer may split a valid uppercase exponent or an exponent after zero.
	while ( lexer.GetFileOffset( ) < endOffset ) {
		const int previousEnd = lexer.GetFileOffset( );
		if ( !Next( ) || lexer.GetLastWhiteSpaceEnd( ) != previousEnd ) {
			return Fail( BESPIN_LAYOUT_SYNTAX );
		}
	}
	if ( lexer.GetFileOffset( ) != endOffset ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	return Next( );
}

bool layoutParser_t::Boolean( bool &value ) {
	if ( token.type != TT_NAME || ( token != "true" && token != "false" ) ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	value = token == "true";
	return Next( );
}

bool layoutParser_t::Vector( float values[ 3 ] ) {
	if ( !Consume( "[" ) ) {
		return false;
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		double value;
		if ( ( axis > 0 && !Consume( "," ) ) || !Number( value ) ) {
			return false;
		}
		values[ axis ] = float( value );
	}
	return Consume( "]" );
}

bool layoutParser_t::Sources( bespinLayoutLight_t &light ) {
	if ( !Consume( "[" ) ) {
		return false;
	}
	light.firstSource = layout.sources.Num( );
	do {
		double value;
		if ( !Number( value ) ) {
			return false;
		}
		const int id = int( value );
		if ( value != id || id < 0 ) {
			return Fail( BESPIN_LAYOUT_SOURCE );
		}
		int index = 0;
		while ( index < retained.Count( ) && retained.Light( index )->sourceEntity != id ) {
			++index;
		}
		if ( index == retained.Count( ) || seen[ index ] || retained.Light( index )->targetEntity >= 0 ) {
			return Fail( BESPIN_LAYOUT_SOURCE );
		}
		seen[ index ] = true;
		layout.sources.Append( id );
		++light.sourceCount;
		if ( !Punctuation( "," ) ) {
			break;
		}
		if ( !Next( ) ) {
			return false;
		}
	} while ( true );
	return Consume( "]" );
}

bool layoutParser_t::Light( ) {
	if ( layout.lights.Num( ) >= MAX_LIGHTS ) {
		return Fail( BESPIN_LAYOUT_LIMIT );
	}
	if ( !Consume( "{" ) ) {
		return false;
	}
	static const char *const fields[] = { "sources", "origin", "emitter", "radius", "rgb", "shadows", "direct", "key" };
	unsigned int			 mask	  = 0;
	bespinLayoutLight_t		 light	  = { };
	for ( ;; ) {
		int index = 0;
		while ( index < 8 && !Name( fields[ index ] ) ) {
			++index;
		}
		if ( index == 8 || ( mask & ( 1u << index ) ) != 0 ) {
			return Fail( BESPIN_LAYOUT_SYNTAX );
		}
		mask |= 1u << index;
		if ( !Next( ) || !Consume( ":" ) ) {
			return false;
		}
		float *vectors[] = { light.origin, light.emitter, light.radius, light.color };
		bool  *flags[]	 = { &light.shadows, &light.direct, &light.key };
		if ( !( index == 0	 ? Sources( light )
				: index <= 4 ? Vector( vectors[ index - 1 ] )
							 : Boolean( *flags[ index - 5 ] ) ) ) {
			return false;
		}
		if ( !Punctuation( "," ) ) {
			break;
		}
		if ( !Next( ) ) {
			return false;
		}
	}
	if ( mask != 255 || ( light.direct && light.key && !light.shadows ) ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	for ( int axis = 0; axis < 3; ++axis ) {
		if ( light.radius[ axis ] < 16 || light.radius[ axis ] > 8192 || light.color[ axis ] < 0 ) {
			return Fail( BESPIN_LAYOUT_SYNTAX );
		}
	}
	if ( !Consume( "}" ) ) {
		return false;
	}
	layout.lights.Append( light );
	hasDirect = hasDirect || light.direct;
	return true;
}

bool layoutParser_t::Lights( ) {
	if ( !Consume( "[" ) || !Light( ) ) {
		return false;
	}
	while ( Punctuation( "," ) ) {
		if ( !Next( ) || !Light( ) ) {
			return false;
		}
	}
	return Consume( "]" );
}

bool layoutParser_t::Analysis( ) {
	if ( !Consume( "{" ) ) {
		return false;
	}
	static const char *const fields[] = {
		"direct_count",			"shadow_count", "quality_evaluated", "receiver_samples", "relative_direct_deficit",
		"newly_unlit_fraction", "limitations" };
	unsigned int mask = 0;
	while ( !Punctuation( "}" ) ) {
		int index = 0;
		while ( index < 7 && !Name( fields[ index ] ) ) {
			++index;
		}
		if ( index == 7 || ( mask & ( 1u << index ) ) != 0 ) {
			return Fail( BESPIN_LAYOUT_SYNTAX );
		}
		mask |= 1u << index;
		if ( !Next( ) || !Consume( ":" ) ) {
			return false;
		}
		bool   ignoredBool;
		double ignoredNumber;
		if ( index == 6 ) {
			if ( token.type != TT_STRING || !Next( ) ) {
				return Fail( BESPIN_LAYOUT_SYNTAX );
			}
		} else if ( index == 2 ? !Boolean( ignoredBool ) : !Number( ignoredNumber ) ) {
			return false;
		}
		if ( !Punctuation( "," ) ) {
			break;
		}
		if ( !Next( ) || Punctuation( "}" ) ) {
			return Fail( BESPIN_LAYOUT_SYNTAX );
		}
	}
	return Consume( "}" );
}

bool layoutParser_t::Recipe( bespinLightRecipe_t &recipe ) {
	if ( !Consume( "{" ) ) {
		return false;
	}
	const char *const fields[]	 = { "group_distance", "max_direct", "coverage", "shadowless" };
	unsigned int	  seenFields = 0;
	if ( Punctuation( "}" ) ) {
		return Next( );
	}
	for ( ;; ) {
		int index = 0;
		while ( index < 4 && !Name( fields[ index ] ) ) {
			++index;
		}
		if ( index == 4 || ( seenFields & ( 1u << index ) ) != 0 ) {
			return Fail( BESPIN_LAYOUT_SYNTAX );
		}
		seenFields |= 1u << index;
		double value;
		if ( !Next( ) || !Consume( ":" ) || !Number( value ) ) {
			return false;
		}
		switch ( index ) {
			case 0:
				if ( value != 0 && value != 64 && value != 128 ) {
					return Fail( BESPIN_LAYOUT_SYNTAX );
				}
				recipe.groupDistance = float( value );
				break;
			case 1:
				if ( value < 1 || value > MAX_LIGHTS || value != int( value ) ) {
					return Fail( BESPIN_LAYOUT_SYNTAX );
				}
				recipe.maxDirect = int( value );
				break;
			case 2:
				if ( value < 0.95 || value > 1 ) {
					return Fail( BESPIN_LAYOUT_SYNTAX );
				}
				recipe.coverage = float( value );
				break;
			case 3:
				if ( value < 0 || value > 0.75 ) {
					return Fail( BESPIN_LAYOUT_SYNTAX );
				}
				recipe.shadowless = float( value );
				break;
		}
		if ( !Punctuation( "," ) ) {
			return Consume( "}" );
		}
		if ( !Next( ) ) {
			return false;
		}
	}
}

bool layoutParser_t::Parse( const char *expectedSha256, bespinLightRecipe_t *recipe ) {
	if ( !Next( ) || !Consume( "{" ) ) {
		return false;
	}
	const char *const		 fields[] = { "version", "title", "map", "bsp_sha256", recipe == NULL ? "lights" : "recipe",
										  "analysis" };
	const int				 fieldCount = recipe == NULL ? 6 : 5;
	unsigned int			 mask	  = 0;
	for ( ;; ) {
		if ( recipe == NULL && Name( "recipe" ) ) {
			return Fail( BESPIN_LAYOUT_UNSUPPORTED_RECIPE );
		}
		int index = 0;
		while ( index < fieldCount && !Name( fields[ index ] ) ) {
			++index;
		}
		if ( index == fieldCount || ( mask & ( 1u << index ) ) != 0 ) {
			return Fail( BESPIN_LAYOUT_SYNTAX );
		}
		mask |= 1u << index;
		if ( !Next( ) || !Consume( ":" ) ) {
			return false;
		}
		if ( index == 0 ) {
			double version;
			if ( !Number( version ) || version != 1 ) {
				return Fail( BESPIN_LAYOUT_IDENTITY );
			}
		} else if ( index < 4 ) {
			const char *expected[] = { "jk2", "ffa_bespin", expectedSha256 };
			if ( !String( expected[ index - 1 ] ) ) {
				return false;
			}
		} else if ( index == 4 ? !( recipe != NULL ? Recipe( *recipe ) : Lights( ) ) : !Analysis( ) ) {
			return false;
		}
		if ( !Punctuation( "," ) ) {
			break;
		}
		if ( !Next( ) ) {
			return false;
		}
	}
	if ( ( mask & 31 ) != 31 || ( recipe == NULL && !hasDirect ) || !Consume( "}" ) || token.type != TT_NAME ||
		 token != END_MARKER + 1 || lexer.GetLastWhiteSpaceEnd( ) != sourceSize + 1 ) {
		return Fail( BESPIN_LAYOUT_SYNTAX );
	}
	return true;
}
} // namespace

static bool ReadBespinLayoutInput( const char *text, int length, const char *expectedSha256,
								   const retainedLightSet_t &retained, const bspSettings_t &limits,
								   bespinLightLayout_t &layout, bespinLightRecipe_t *recipe,
								   bespinLayoutDiagnostic_t &diagnostic ) {
	layout.lights.Clear( );
	layout.sources.Clear( );
	diagnostic = bespinLayoutDiagnostic_t( );
	if ( !Sha256Text( expectedSha256 ) || retained.Count( ) <= 0 || retained.Count( ) > MAX_LIGHTS ) {
		diagnostic.error = BESPIN_LAYOUT_IDENTITY;
		return false;
	}
	const uint64_t overhead = MAX_LIGHTS * ( sizeof( bespinLayoutLight_t ) + sizeof( int ) ) + 65536;
	if ( text == NULL || length <= 0 || length > MAX_LAYOUT_BYTES ||
		 uint64_t( length ) + overhead > limits.memoryLimit ) {
		diagnostic.error = BESPIN_LAYOUT_LIMIT;
		return false;
	}
	if ( memchr( text, '\0', length ) != NULL ) {
		diagnostic.error = BESPIN_LAYOUT_SYNTAX;
		return false;
	}
	idList<char> input;
	input.SetNum( length + sizeof( END_MARKER ) );
	memcpy( input.Ptr( ), text, length );
	memcpy( input.Ptr( ) + length, END_MARKER, sizeof( END_MARKER ) );
	if ( recipe == NULL ) {
		layout.lights.Resize( retained.Count( ) );
		layout.sources.Resize( retained.Count( ) );
	}
	layoutParser_t parser( input.Ptr( ), length, retained, limits, layout, diagnostic );
	if ( !parser.Parse( expectedSha256, recipe ) ) {
		layout.lights.Clear( );
		layout.sources.Clear( );
		return false;
	}
	return true;
}

bool ReadBespinLightLayout( const char *text, int length, const char *expectedSha256,
							const retainedLightSet_t &retained, const bspSettings_t &limits,
							bespinLightLayout_t &layout, bespinLayoutDiagnostic_t &diagnostic ) {
	return ReadBespinLayoutInput( text, length, expectedSha256, retained, limits, layout, NULL, diagnostic );
}

bool ReadBespinLightRecipe( const char *text, int length, const char *expectedSha256,
							const retainedLightSet_t &retained, const bspSettings_t &limits,
							bespinLightRecipe_t &recipe, bespinLayoutDiagnostic_t &diagnostic ) {
	bespinLightLayout_t unusedLayout;
	bespinLightRecipe_t parsed;
	recipe = bespinLightRecipe_t( );
	if ( !ReadBespinLayoutInput( text, length, expectedSha256, retained, limits, unusedLayout, &parsed, diagnostic ) ) {
		return false;
	}
	recipe = parsed;
	return true;
}
}
