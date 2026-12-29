// Copyright (C) 2026 JKX
#include "src/tools/q3converter/Q3Archive.h"
#include "src/tools/q3converter/Q3Shader.h"
#include "src/tools/q3converter/Q3Material.h"
#include "src/idlib/CryptoHash.h"

using namespace q3converter;

int MaterialFixtures( );
int ModelBackingFixture( const char *base, const char *overridePath );
int AssetFixture( const char *first, const char *second, const char *image );
int LibraryFixture( int argc, char **argv );

static bool Cancel( void *context ) {
	int &remaining = *static_cast<int *>( context );
	return --remaining < 0;
}

class verifySink_t : public idFile {
public:
	const unsigned char *expected = NULL;
	int					 length	  = 0;
	int					 offset	  = 0;
	int					 quota	  = 0x7fffffff;
	bool				 matches  = true;

	int Write( const void *source, int count ) override {
		const int remaining = quota - offset;
		const int copied	= count < remaining ? count : remaining;
		if ( copied <= 0 ) {
			return 0;
		}
		if ( copied > length - offset || memcmp( source, expected + offset, copied ) != 0 ) {
			matches = false;
			return -1;
		}
		offset += copied;
		return copied;
	}
};

static void PrintQuoted( const char *text ) {
	printf( "\"" );
	for ( int i = 0; text[ i ] != '\0'; ++i ) {
		const unsigned char c = static_cast<unsigned char>( text[ i ] );
		if ( c < 32 || c >= 127 ) {
			printf( "\\u%04x", unsigned( c ) );
		} else {
			if ( c == '\\' || c == '"' ) {
				printf( "\\" );
			}
			printf( "%c", c );
		}
	}
	printf( "\"" );
}

static int AuditShaders( archiveView_t &archive ) {
	uint64_t peak = archive.Diagnostic( ).peakMemoryBytes;
	printf( "{\"entries\":%d,\"duplicates\":%d,\"collisions\":%d,\"shaders\":[", archive.Count( ),
			archive.DuplicateCount( ), archive.CollisionCount( ) );
	idList<unsigned char> bytes;
	int					  count = 0;
	bool				  ok	= true;
	for ( int i = 0; i < archive.Count( ); ++i ) {
		const archiveEntry_t *entry	 = archive.Entry( i );
		const size_t		  length = strlen( entry->name );
		if ( length < 15 || strncmp( entry->name, "shaders/", 8 ) != 0 ||
			 strcmp( entry->name + length - 7, ".shader" ) != 0 || archive.Find( entry->name ) != i ) {
			continue;
		}
		if ( !archive.Read( i, bytes, 16u * 1024u * 1024u ) ) {
			ok = false;
			break;
		}
		if ( archive.Diagnostic( ).peakMemoryBytes > peak ) {
			peak = archive.Diagnostic( ).peakMemoryBytes;
		}
		verifySink_t sink;
		sink.expected = bytes.Ptr( );
		sink.length	  = bytes.Num( );
		if ( !archive.Stream( i, sink, 16u * 1024u * 1024u ) || !sink.matches || sink.offset != bytes.Num( ) ) {
			ok = false;
			break;
		}
		unsigned char digest[ 32 ];
		shaderSettings_t settings;
		settings.limits.memoryLimit -= size_t( archive.MemoryBytes( ) );
		shaderView_t shader;
		if ( !shader.Open( bytes.Ptr( ), bytes.Num( ), settings ) ) {
			ok = false;
			fprintf( stderr, "shader decode failed in %s: error %d at byte %d, line %d\n", entry->name,
					 int( shader.Diagnostic( ).error ), shader.Diagnostic( ).offset, shader.Diagnostic( ).line );
			break;
		}
		const uint64_t parsingMemory = shader.Diagnostic( ).requiredBytes + archive.MemoryBytes( );
		if ( parsingMemory > peak ) {
			peak = parsingMemory;
		}
		idCrypto::SHA256( bytes.Ptr( ), size_t( bytes.Num( ) ), digest );
		if ( count++ != 0 ) {
			printf( "," );
		}
		printf( "{\"name\":" );
		PrintQuoted( entry->name );
		int surfaceLights = 0;
		int suns		  = 0;
		int otherLighting = 0;
		for ( int directive = 0; directive < shader.DirectiveCount( ); ++directive ) {
			const shaderLightingKind_t kind = shader.LightingKind( directive );
			if ( kind == SHADER_LIGHT_SURFACE ) {
				++surfaceLights;
			} else if ( kind == SHADER_LIGHT_SUN || kind == SHADER_LIGHT_SUN_EXT ) {
				++suns;
			} else if ( kind != SHADER_LIGHT_NONE ) {
				++otherLighting;
			}
		}
		int				   planned			   = 0;
		int				   deferred			   = 0;
		char			   firstDiffuse[ 512 ] = { 0 };
		materialSettings_t materialSettings;
		materialSettings.limits.memoryLimit -= size_t( archive.MemoryBytes( ) );
		materialPlan_t		 plan;
		materialDiagnostic_t materialDiagnostic;
		for ( int definition = 0; definition < shader.Count( ); ++definition ) {
			if ( PlanMaterial( shader, definition, materialSettings, plan, materialDiagnostic ) && !plan.sourceFog ) {
				++planned;
				if ( firstDiffuse[ 0 ] == '\0' && plan.stages.Num( ) > 0 && plan.stages[ 0 ].diffuse ) {
					shader.CopyToken( shader.Shader( definition )->nameToken, firstDiffuse, sizeof( firstDiffuse ) );
				}
			} else {
				++deferred;
			}
		}
		printf( ",\"materialPlans\":%d,\"deferredMaterials\":%d,\"firstDiffuse\":", planned, deferred );
		PrintQuoted( firstDiffuse );
		printf( ",\"definitions\":%d,\"stages\":%d,\"directives\":%d,\"tokens\":%d,\"surfaceLights\":%d,\"suns\":%d,"
				"\"otherLighting\":%d,\"bytes\":%d,\"sha256\":\"",
				shader.Count( ), shader.StageCount( ), shader.DirectiveCount( ), shader.TokenCount( ), surfaceLights,
				suns, otherLighting, bytes.Num( ) );
		for ( int index = 0; index < 32; ++index ) {
			printf( "%02x", unsigned( digest[ index ] ) );
		}
		printf( "\"}" );
	}
	printf( "],\"ok\":%s,\"error\":%d,\"ordinal\":%d,\"peakMemoryBytes\":%llu}\n", ok ? "true" : "false",
			int( archive.Diagnostic( ).error ), archive.Diagnostic( ).ordinal,
			static_cast<unsigned long long>( peak ) );
	return ok ? 0 : 1;
}

int main( int argc, char **argv ) {
	if ( argc >= 7 && strcmp( argv[ 1 ], "--library" ) == 0 ) {
		return LibraryFixture( argc, argv );
	}
	if ( argc == 2 && strcmp( argv[ 1 ], "--materials" ) == 0 ) {
		return MaterialFixtures( );
	}
	if ( argc == 4 && strcmp( argv[ 1 ], "--model-backing" ) == 0 ) {
		return ModelBackingFixture( argv[ 2 ], argv[ 3 ] );
	}
	if ( argc == 5 && strcmp( argv[ 1 ], "--assets" ) == 0 ) {
		return AssetFixture( argv[ 2 ], argv[ 3 ], argv[ 4 ] );
	}
	if ( argc < 2 ) {
		return 2;
	}
	FILE *file		= fopen( argv[ 1 ], "rb" );
	int	  fileBytes = 0;
	if ( file != NULL ) {
		if ( fseek( file, 0, SEEK_END ) == 0 ) {
			const long length = ftell( file );
			if ( length >= 0 && uint64_t( length ) <= 0x7fffffffu ) {
				fileBytes = int( length );
			}
		}
		fclose( file );
	}
	bspSettings_t settings;
	if ( argc > 3 ) {
		settings.memoryLimit = size_t( strtoull( argv[ 3 ], NULL, 10 ) );
	}
	if ( argc > 4 ) {
		settings.maximumReferences = strtoull( argv[ 4 ], NULL, 10 );
	}
	const uint64_t limit	  = argc > 5 ? strtoull( argv[ 5 ], NULL, 10 ) : 64u * 1024u * 1024u;
	const char	  *cancelMode = argc > 6 ? argv[ 6 ] : "none";
	int			   remaining  = strcmp( cancelMode, "open" ) == 0 ? 0 : 0x7fffffff;
	settings.cancelled		  = Cancel;
	settings.context		  = &remaining;
	archiveView_t		  archive;
	bool				  ok	  = archive.Open( argv[ 1 ], fileBytes, settings );
	int					  index	  = -1;
	int					  ordinal = -1;
	idList<unsigned char> bytes;
	verifySink_t		  sink;
	char				  digestHex[ 65 ] = { 0 };
	if ( ok && argc > 2 && strcmp( argv[ 2 ], "--shaders" ) == 0 ) {
		return AuditShaders( archive );
	}
	if ( ok && argc > 2 && strcmp( argv[ 2 ], "-" ) != 0 ) {
		index						= archive.Find( argv[ 2 ] );
		const archiveEntry_t *entry = archive.Entry( index );
		ordinal						= entry != NULL ? entry->ordinal : -1;
		if ( strcmp( cancelMode, "read" ) == 0 ) {
			remaining = 0;
		}
		ok = archive.Read( index, bytes, limit );
		if ( ok ) {
			unsigned char digest[ 32 ];
			idCrypto::SHA256( bytes.Ptr( ), size_t( bytes.Num( ) ), digest );
			const char *hex = "0123456789abcdef";
			for ( int i = 0; i < 32; ++i ) {
				digestHex[ i * 2 ]	   = hex[ digest[ i ] >> 4 ];
				digestHex[ i * 2 + 1 ] = hex[ digest[ i ] & 15 ];
			}
			sink.expected = bytes.Ptr( );
			sink.length	  = bytes.Num( );
			if ( argc > 7 ) {
				sink.quota = atoi( argv[ 7 ] );
			}
			if ( strcmp( cancelMode, "stream" ) == 0 ) {
				remaining = 0;
			}
			ok = archive.Stream( index, sink, limit ) && sink.matches && sink.offset == bytes.Num( );
		}
	}
	const archiveDiagnostic_t &result = archive.Diagnostic( );
	printf( "{\"ok\":%s,\"entries\":%d,\"duplicates\":%d,\"collisions\":%d,\"selectedOrdinal\":%d,\"bytes\":%d,"
			"\"sha256\":\"%s\","
			"\"error\":%d,\"ordinal\":%d,\"references\":%llu,\"bytesRead\":%llu,\"bytesWritten\":%llu,"
			"\"peakMemoryBytes\":%llu}\n",
			ok ? "true" : "false", archive.Count( ), archive.DuplicateCount( ), archive.CollisionCount( ), ordinal,
			bytes.Num( ), digestHex, int( result.error ), result.ordinal,
			static_cast<unsigned long long>( result.references ), static_cast<unsigned long long>( result.bytesRead ),
			static_cast<unsigned long long>( result.bytesWritten ),
			static_cast<unsigned long long>( result.peakMemoryBytes ) );
	return ok ? 0 : 1;
}
