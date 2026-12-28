// Copyright (C) 2026 JKX
#include "Q3Shader.h"
#include <math.h>
#include <float.h>
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
bool shaderView_t::Fail( shaderError_t error ) {
	diagnostic.error  = error;
	diagnostic.offset = position;
	diagnostic.line	  = line;
	return false;
}

bool shaderView_t::Poll( ) {
	if ( diagnostic.references == settings.limits.maximumReferences ) {
		return Fail( SHADER_WORK_LIMIT );
	}
	if ( ( diagnostic.references & 1023 ) == 0 && settings.limits.cancelled != NULL &&
		 settings.limits.cancelled( settings.limits.context ) ) {
		return Fail( SHADER_CANCELLED );
	}
	++diagnostic.references;
	return true;
}

bool shaderView_t::Step( ) {
	if ( !Poll( ) ) {
		return false;
	}
	if ( data[ position ] == '\n' ) {
		++line;
	}
	++position;
	return true;
}

bool shaderView_t::AddToken( const shaderToken_t &token, bool store ) {
	if ( tokenCount == settings.maximumTokens ) {
		return Fail( SHADER_TOKEN_LIMIT );
	}
	if ( store ) {
		tokens[ tokenCount ] = token;
	}
	++tokenCount;
	return true;
}

bool shaderView_t::Scan( bool store ) {
	position   = 0;
	line	   = 1;
	tokenCount = 0;
	while ( position < dataLength ) {
		const unsigned char c = data[ position ];
		if ( c == 0 ) {
			while ( position < dataLength ) {
				if ( data[ position ] > 32 ) {
					return Fail( SHADER_BAD_PADDING );
				}
				if ( !Step( ) ) {
					return false;
				}
			}
			break;
		}
		if ( c == '\n' ) {
			const shaderToken_t token = { position, 1, line, SHADER_NEWLINE };
			if ( !AddToken( token, store ) || !Step( ) ) {
				return false;
			}
			continue;
		}
		if ( c <= 32 ) {
			if ( !Step( ) ) {
				return false;
			}
			continue;
		}
		if ( c == '/' && position + 1 < dataLength && data[ position + 1 ] == '/' ) {
			while ( position < dataLength && data[ position ] != '\n' && data[ position ] != 0 ) {
				if ( !Step( ) ) {
					return false;
				}
			}
			continue;
		}
		if ( c == '/' && position + 1 < dataLength && data[ position + 1 ] == '*' ) {
			if ( !Step( ) || !Step( ) ) {
				return false;
			}
			while ( position + 1 < dataLength && data[ position ] != 0 &&
					!( data[ position ] == '*' && data[ position + 1 ] == '/' ) ) {
				if ( data[ position ] == '\n' ) {
					const shaderToken_t token = { position, 1, line, SHADER_NEWLINE };
					if ( !AddToken( token, store ) ) {
						return false;
					}
				}
				if ( !Step( ) ) {
					return false;
				}
			}
			if ( position + 1 >= dataLength || data[ position ] == 0 ) {
				return Fail( SHADER_BAD_SYNTAX );
			}
			if ( !Step( ) || !Step( ) ) {
				return false;
			}
			continue;
		}
		shaderTokenKind_t kind = SHADER_TEXT;
		if ( c == '{' ) {
			kind = SHADER_OPEN;
		} else if ( c == '}' ) {
			kind = SHADER_CLOSE;
		} else if ( c == '(' ) {
			kind = SHADER_LPAREN;
		} else if ( c == ')' ) {
			kind = SHADER_RPAREN;
		}
		shaderToken_t token = { position, 1, line, kind };
		if ( kind != SHADER_TEXT ) {
			if ( !Step( ) || !AddToken( token, store ) ) {
				return false;
			}
			continue;
		}
		const bool quoted = c == '"';
		if ( quoted ) {
			if ( !Step( ) ) {
				return false;
			}
			token.offset = position;
		}
		while ( position < dataLength ) {
			const unsigned char ch = data[ position ];
			if ( quoted ? ch == '"' : ch <= 32 || ch == '{' || ch == '}' || ch == '(' || ch == ')' ) {
				break;
			}
			if ( ch == 0 || position - token.offset == settings.maximumTokenBytes ) {
				return Fail( ch == 0 ? SHADER_BAD_SYNTAX : SHADER_TOKEN_LIMIT );
			}
			if ( !Step( ) ) {
				return false;
			}
		}
		token.length = position - token.offset;
		if ( quoted && ( position >= dataLength || data[ position ] != '"' ) ) {
			return Fail( SHADER_BAD_SYNTAX );
		}
		if ( quoted && !Step( ) ) {
			return false;
		}
		if ( !AddToken( token, store ) ) {
			return false;
		}
	}
	sourceLines = line;
	return true;
}

bool shaderView_t::SkipLines( int &cursor ) {
	while ( cursor < tokens.Num( ) && tokens[ cursor ].kind == SHADER_NEWLINE ) {
		if ( !Poll( ) ) {
			return false;
		}
		++cursor;
	}
	return true;
}

bool shaderView_t::Structure( bool store ) {
	shaderCount	   = 0;
	stageCount	   = 0;
	directiveCount = 0;
	int cursor	   = 0;
	while ( SkipLines( cursor ) && cursor < tokens.Num( ) ) {
		position = tokens[ cursor ].offset;
		line	 = tokens[ cursor ].line;
		if ( shaderCount == settings.maximumShaders ) {
			return Fail( SHADER_RECORD_LIMIT );
		}
		if ( tokens[ cursor ].kind != SHADER_TEXT || tokens[ cursor ].length == 0 ) {
			return Fail( SHADER_BAD_SYNTAX );
		}
		shaderRecord_t shader = { cursor++, stageCount, 0, directiveCount, 0, position, 0 };
		if ( shader.offset > 0 && data[ shader.offset - 1 ] == '"' ) {
			--shader.offset;
		}
		if ( !SkipLines( cursor ) ) {
			return false;
		}
		if ( cursor >= tokens.Num( ) || tokens[ cursor ].kind != SHADER_OPEN ) {
			return Fail( SHADER_BAD_SYNTAX );
		}
		++cursor;
		int			  stageIndex = -1;
		shaderStage_t stage		 = { };
		bool		  closed	 = false;
		while ( SkipLines( cursor ) && cursor < tokens.Num( ) ) {
			position = tokens[ cursor ].offset;
			line	 = tokens[ cursor ].line;
			if ( !Poll( ) ) {
				return false;
			}
			const shaderTokenKind_t kind = tokens[ cursor ].kind;
			if ( kind == SHADER_OPEN ) {
				if ( stageIndex != -1 ) {
					return Fail( SHADER_BAD_SYNTAX );
				}
				if ( stageCount == settings.maximumStages ) {
					return Fail( SHADER_RECORD_LIMIT );
				}
				stageIndex = stageCount++;
				stage	   = shaderStage_t{ shaderCount, directiveCount, 0, position, 0 };
				++shader.stageCount;
				++cursor;
			} else if ( kind == SHADER_CLOSE ) {
				++cursor;
				if ( stageIndex != -1 ) {
					stage.length = position + 1 - stage.offset;
					if ( store ) {
						stages[ stageIndex ] = stage;
					}
					stageIndex = -1;
				} else {
					shader.length = position + 1 - shader.offset;
					closed		  = true;
					break;
				}
			} else {
				if ( kind != SHADER_TEXT || tokens[ cursor ].length == 0 ||
					 directiveCount == settings.maximumDirectives ) {
					return Fail( directiveCount == settings.maximumDirectives ? SHADER_RECORD_LIMIT
																			  : SHADER_BAD_SYNTAX );
				}
				shaderDirective_t directive = { shaderCount, stageIndex, cursor, 0 };
				while ( cursor < tokens.Num( ) && tokens[ cursor ].kind != SHADER_NEWLINE &&
						tokens[ cursor ].kind != SHADER_OPEN && tokens[ cursor ].kind != SHADER_CLOSE ) {
					if ( !Poll( ) ) {
						return false;
					}
					++directive.tokenCount;
					++cursor;
				}
				if ( store ) {
					directives[ directiveCount ] = directive;
				}
				++directiveCount;
				++shader.directiveCount;
				if ( stageIndex != -1 ) {
					++stage.directiveCount;
				}
			}
		}
		if ( diagnostic.error != SHADER_OK ) {
			return false;
		}
		if ( !closed ) {
			position = dataLength;
			line	 = sourceLines;
			return Fail( SHADER_BAD_SYNTAX );
		}
		if ( store ) {
			shaders[ shaderCount ] = shader;
		}
		++shaderCount;
	}
	return diagnostic.error == SHADER_OK;
}

bool shaderView_t::Open( const unsigned char *source, int length, const shaderSettings_t &options ) {
	valid = false;
	tokens.Clear( );
	shaders.Clear( );
	stages.Clear( );
	directives.Clear( );
	settings   = options;
	diagnostic = shaderDiagnostic_t( );
	position   = 0;
	line	   = 1;
	data	   = source;
	dataLength = length;
	if ( length < 0 || ( length != 0 && source == NULL ) || length > settings.maximumInputBytes ||
		 settings.maximumTokenBytes < 0 || settings.maximumTokens < 0 || settings.maximumShaders < 0 ||
		 settings.maximumStages < 0 || settings.maximumDirectives < 0 ) {
		return Fail( SHADER_BAD_SOURCE );
	}
	if ( uint64_t( length ) + sizeof( shaderView_t ) + 4096 > settings.limits.memoryLimit ) {
		return Fail( SHADER_MEMORY_LIMIT );
	}
	if ( settings.limits.cancelled != NULL && settings.limits.cancelled( settings.limits.context ) ) {
		return Fail( SHADER_CANCELLED );
	}
	if ( !Scan( false ) ) {
		return false;
	}
	uint64_t required =
		uint64_t( length ) + sizeof( shaderView_t ) + 4096 + uint64_t( tokenCount ) * sizeof( shaderToken_t );
	if ( required > settings.limits.memoryLimit ) {
		return Fail( SHADER_MEMORY_LIMIT );
	}
	tokens.SetNum( tokenCount );
	if ( !Scan( true ) || !Structure( false ) ) {
		tokens.Clear( );
		return false;
	}
	required += uint64_t( shaderCount ) * sizeof( shaderRecord_t ) + uint64_t( stageCount ) * sizeof( shaderStage_t ) +
				uint64_t( directiveCount ) * sizeof( shaderDirective_t );
	diagnostic.requiredBytes = required;
	if ( required > settings.limits.memoryLimit ) {
		tokens.Clear( );
		return Fail( SHADER_MEMORY_LIMIT );
	}
	shaders.SetNum( shaderCount );
	stages.SetNum( stageCount );
	directives.SetNum( directiveCount );
	if ( !Structure( true ) ) {
		tokens.Clear( );
		shaders.Clear( );
		stages.Clear( );
		directives.Clear( );
		return false;
	}
	valid = true;
	return true;
}

bool shaderView_t::IsValid( ) const {
	return valid;
}

int shaderView_t::SourceBytes( ) const {
	return valid ? dataLength : 0;
}

int shaderView_t::Count( ) const {
	return valid ? shaders.Num( ) : 0;
}

int shaderView_t::StageCount( ) const {
	return valid ? stages.Num( ) : 0;
}

int shaderView_t::DirectiveCount( ) const {
	return valid ? directives.Num( ) : 0;
}

int shaderView_t::TokenCount( ) const {
	return valid ? tokens.Num( ) : 0;
}

uint64_t shaderView_t::MemoryBytes( ) const {
	return sizeof( shaderView_t ) + 4096 + uint64_t( tokens.NumAllocated( ) ) * sizeof( shaderToken_t ) +
		   uint64_t( shaders.NumAllocated( ) ) * sizeof( shaderRecord_t ) +
		   uint64_t( stages.NumAllocated( ) ) * sizeof( shaderStage_t ) +
		   uint64_t( directives.NumAllocated( ) ) * sizeof( shaderDirective_t );
}

const shaderDiagnostic_t &shaderView_t::Diagnostic( ) const {
	return diagnostic;
}

const shaderRecord_t *shaderView_t::Shader( int index ) const {
	return valid && index >= 0 && index < shaders.Num( ) ? &shaders[ index ] : NULL;
}

const shaderStage_t *shaderView_t::Stage( int index ) const {
	return valid && index >= 0 && index < stages.Num( ) ? &stages[ index ] : NULL;
}

const shaderDirective_t *shaderView_t::Directive( int index ) const {
	return valid && index >= 0 && index < directives.Num( ) ? &directives[ index ] : NULL;
}

const shaderToken_t *shaderView_t::Token( int index ) const {
	return valid && index >= 0 && index < tokens.Num( ) ? &tokens[ index ] : NULL;
}

const char *shaderView_t::TokenData( int index ) const {
	const shaderToken_t *token = Token( index );
	return token != NULL ? reinterpret_cast<const char *>( data + token->offset ) : NULL;
}

bool shaderView_t::CopyToken( int index, char *out, int capacity ) const {
	const shaderToken_t *token = Token( index );
	if ( token == NULL || out == NULL || capacity <= token->length ) {
		return false;
	}
	memcpy( out, data + token->offset, token->length );
	out[ token->length ] = '\0';
	return true;
}

bool shaderView_t::Number( int index, float &value ) const {
	const shaderToken_t *token = Token( index );
	if ( token == NULL || token->kind != SHADER_TEXT || token->length < 1 || token->length > 128 ) {
		return false;
	}
	const char *text	 = TokenData( index );
	int			cursor	 = 0;
	bool		negative = false;
	if ( text[ cursor ] == '+' || text[ cursor ] == '-' ) {
		negative = text[ cursor++ ] == '-';
	}
	double number = 0;
	int	   digits = 0;
	while ( cursor < token->length && text[ cursor ] >= '0' && text[ cursor ] <= '9' ) {
		number = number * 10 + text[ cursor++ ] - '0';
		++digits;
	}
	if ( cursor < token->length && text[ cursor ] == '.' ) {
		++cursor;
		double place = 0.1;
		while ( cursor < token->length && text[ cursor ] >= '0' && text[ cursor ] <= '9' ) {
			number += double( text[ cursor++ ] - '0' ) * place;
			place *= 0.1;
			++digits;
		}
	}
	if ( digits == 0 ) {
		return false;
	}
	if ( cursor < token->length && ( text[ cursor ] == 'e' || text[ cursor ] == 'E' ) ) {
		++cursor;
		bool inverse = false;
		if ( cursor < token->length && ( text[ cursor ] == '+' || text[ cursor ] == '-' ) ) {
			inverse = text[ cursor++ ] == '-';
		}
		const int first	   = cursor;
		int		  exponent = 0;
		while ( cursor < token->length && text[ cursor ] >= '0' && text[ cursor ] <= '9' ) {
			exponent = exponent * 10 + text[ cursor++ ] - '0';
			if ( exponent > 128 ) {
				return false;
			}
		}
		if ( cursor == first ) {
			return false;
		}
		number *= pow( 10.0, inverse ? -exponent : exponent );
	}
	if ( number > FLT_MAX ) {
		return false;
	}
	const float result = float( negative ? -number : number );
	if ( cursor != token->length || !bspView_t::FloatIsFinite( result ) ) {
		return false;
	}
	value = result;
	return true;
}

bool shaderView_t::Equal( int index, const char *text ) const {
	const shaderToken_t *token = Token( index );
	if ( token == NULL || text == NULL ) {
		return false;
	}
	for ( int i = 0; i < token->length; ++i ) {
		if ( text[ i ] == '\0' || idGameDirPolicy::LowerASCII( static_cast<unsigned char>( text[ i ] ) ) !=
									  idGameDirPolicy::LowerASCII( data[ token->offset + i ] ) ) {
			return false;
		}
	}
	return text[ token->length ] == '\0';
}

int shaderView_t::FindShader( const char *name, int after ) const {
	if ( after < -1 || after >= Count( ) ) {
		return -1;
	}
	for ( int i = after + 1; i < Count( ); ++i ) {
		if ( Equal( shaders[ i ].nameToken, name ) ) {
			return i;
		}
	}
	return -1;
}

int shaderView_t::FindDirective( int shader, int stage, const char *name, int after ) const {
	const shaderRecord_t *record = Shader( shader );
	if ( record == NULL || after < -1 || after >= DirectiveCount( ) ) {
		return -1;
	}
	int first = after + 1;
	if ( first < record->firstDirective ) {
		first = record->firstDirective;
	}
	for ( int i = first; i < record->firstDirective + record->directiveCount; ++i ) {
		if ( directives[ i ].stage == stage && Equal( directives[ i ].firstToken, name ) ) {
			return i;
		}
	}
	return -1;
}

bool DecodeShaderFogParameters( const shaderView_t &source, int directiveIndex, float color[ 3 ], float &depth ) {
	const shaderDirective_t *directive = source.Directive( directiveIndex );
	if ( directive == NULL || directive->stage != -1 || directive->tokenCount != 7 ) {
		return false;
	}
	const int key = directive->firstToken;
	if ( !source.Equal( key, "fogparms" ) || source.Token( key + 1 )->kind != SHADER_LPAREN ||
		 source.Token( key + 5 )->kind != SHADER_RPAREN || !source.Number( key + 6, depth ) || depth <= 0 ) {
		return false;
	}
	for ( int channel = 0; channel < 3; ++channel ) {
		if ( !source.Number( key + 2 + channel, color[ channel ] ) || color[ channel ] < 0 || color[ channel ] > 1 ) {
			return false;
		}
	}
	return true;
}

shaderLightingKind_t shaderView_t::LightingKind( int index ) const {
	const shaderDirective_t *directive = Directive( index );
	if ( directive == NULL || directive->stage != -1 ) {
		return SHADER_LIGHT_NONE;
	}
	const int key = directive->firstToken;
	if ( Equal( key, "q3map_surfacelight" ) || Equal( key, "surfacelight" ) ) {
		return SHADER_LIGHT_SURFACE;
	}
	if ( Equal( key, "q3map_sun" ) || Equal( key, "sun" ) ) {
		return SHADER_LIGHT_SUN;
	}
	if ( Equal( key, "q3map_sunext" ) ) {
		return SHADER_LIGHT_SUN_EXT;
	}
	if ( Equal( key, "q3map_lightimage" ) ) {
		return SHADER_LIGHT_IMAGE;
	}
	if ( Equal( key, "q3map_lightrgb" ) || Equal( key, "lightcolor" ) ) {
		return SHADER_LIGHT_RGB;
	}
	if ( Equal( key, "q3map_bounce" ) || Equal( key, "q3map_skylight" ) ) {
		return SHADER_LIGHT_OTHER;
	}
	if ( Equal( key, "q3map_lightsubdivide" ) ) {
		return SHADER_LIGHT_SUBDIVIDE;
	}
	const shaderToken_t *token	= Token( key );
	const char			*prefix = "q3map_light";
	if ( token->length >= 11 ) {
		bool matches = true;
		for ( int i = 0; i < 11; ++i ) {
			matches = matches && idGameDirPolicy::LowerASCII( data[ token->offset + i ] ) == prefix[ i ];
		}
		if ( matches ) {
			return SHADER_LIGHT_OTHER;
		}
	}
	return SHADER_LIGHT_NONE;
}
} // namespace q3converter
