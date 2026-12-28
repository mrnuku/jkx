// Copyright (C) 2026 JKX
// Immutable Raven shader records: raw tokens, source lines and stage ownership.
#ifndef __Q3_CONVERTER_SHADER_H__
#define __Q3_CONVERTER_SHADER_H__
#include "Q3Bsp.h"

namespace q3converter {
enum shaderError_t {
	SHADER_OK,
	SHADER_BAD_SOURCE,
	SHADER_BAD_SYNTAX,
	SHADER_BAD_PADDING,
	SHADER_TOKEN_LIMIT,
	SHADER_RECORD_LIMIT,
	SHADER_MEMORY_LIMIT,
	SHADER_WORK_LIMIT,
	SHADER_CANCELLED
};

enum shaderTokenKind_t {
	SHADER_TEXT,
	SHADER_OPEN,
	SHADER_CLOSE,
	SHADER_LPAREN,
	SHADER_RPAREN,
	SHADER_NEWLINE
};

enum shaderLightingKind_t {
	SHADER_LIGHT_NONE,
	SHADER_LIGHT_SURFACE,
	SHADER_LIGHT_SUN,
	SHADER_LIGHT_SUN_EXT,
	SHADER_LIGHT_IMAGE,
	SHADER_LIGHT_RGB,
	SHADER_LIGHT_SUBDIVIDE,
	SHADER_LIGHT_OTHER
};

struct shaderSettings_t {
	bspSettings_t limits;
	int			  maximumInputBytes = 16 * 1024 * 1024;
	int			  maximumTokenBytes = 65536;
	int			  maximumTokens		= 2 * 1024 * 1024;
	int			  maximumShaders	= 65536;
	int			  maximumStages		= 262144;
	int			  maximumDirectives = 1024 * 1024;
};

struct shaderDiagnostic_t {
	shaderError_t error			= SHADER_OK;
	int			  offset		= 0;
	int			  line			= 1;
	uint64_t	  references	= 0;
	uint64_t	  requiredBytes = 0;
};

struct shaderToken_t {
	int				  offset;
	int				  length;
	int				  line;
	shaderTokenKind_t kind;
};

struct shaderRecord_t {
	int nameToken;
	int firstStage;
	int stageCount;
	int firstDirective;
	int directiveCount;
	int offset;
	int length;
};

struct shaderStage_t {
	int shader;
	int firstDirective;
	int directiveCount;
	int offset;
	int length;
};

struct shaderDirective_t {
	int shader;
	int stage; // Absolute stage index; -1 means global shader directive.
	int firstToken;
	int tokenCount;
};

class shaderView_t {
public:
	bool Open( const unsigned char *source, int length, const shaderSettings_t &options = shaderSettings_t( ) );
	bool IsValid( ) const;
	int Count( ) const;
	int StageCount( ) const;
	int DirectiveCount( ) const;
	int TokenCount( ) const;
	int SourceBytes( ) const;
	uint64_t MemoryBytes( ) const;
	const shaderDiagnostic_t &Diagnostic( ) const;
	const shaderRecord_t *Shader( int index ) const;
	const shaderStage_t *Stage( int index ) const;
	const shaderDirective_t *Directive( int index ) const;
	const shaderToken_t *Token( int index ) const;
	const char *TokenData( int index ) const;
	bool CopyToken( int index, char *out, int capacity ) const;
	bool Equal( int index, const char *text ) const;
	bool Number( int index, float &value ) const;
	// Enumerate matches explicitly; this view does not impose library precedence.
	int FindShader( const char *name, int after = -1 ) const;
	int FindDirective( int shader, int stage, const char *name, int after = -1 ) const;
	shaderLightingKind_t LightingKind( int directive ) const;

private:
	int						  sourceLines = 1;
	const unsigned char		 *data		  = NULL;
	int						  dataLength  = 0;
	bool					  valid		  = false;
	shaderSettings_t		  settings;
	shaderDiagnostic_t		  diagnostic;
	idList<shaderToken_t>	  tokens;
	idList<shaderRecord_t>	  shaders;
	idList<shaderStage_t>	  stages;
	idList<shaderDirective_t> directives;
	int						  position		 = 0;
	int						  line			 = 1;
	int						  tokenCount	 = 0;
	int						  shaderCount	 = 0;
	int						  stageCount	 = 0;
	int						  directiveCount = 0;
	bool Fail( shaderError_t error );
	bool Poll( );
	bool Step( );
	bool AddToken( const shaderToken_t &token, bool store );
	bool Scan( bool store );
	bool Structure( bool store );
	bool SkipLines( int &cursor );
};

bool DecodeShaderFogParameters( const shaderView_t &source, int directiveIndex, float color[ 3 ], float &depth );
} // namespace q3converter
#endif
