#include "../../idlib/precompiled.h"
#include "MapCache.h"
#ifdef JKX_SETUP
#include "Setup.h"
#include "../q3converter/Q3Convert.h"
#include "../q3converter/Q3Archive.h"
#include "../q3converter/Q3MapList.h"
#include "../../idlib/CryptoHash.h"
#include "../../framework/GameDirPolicy.h"
#include "../../sys/FolderPolicy.h"
#include <SDL3/SDL.h>


void MountConvertedContent( const char *path );

namespace jkxSetup {
static bool PrepareMap( const char *name, bool bake );
#include "Lighting.inl"

namespace {
struct installProgress_t {
	int	 step;
	int	 total;
	char item[ 640 ];
};

idStr installProgressPath;

struct Recipe {
	idStr			  name;
	idStr			  key;
	idStrList		  requirements;
	idList<idStrList> commands;
};

idList<Recipe> catalog;
// Only setup executes this export recipe. Map selection compiles the
// installed scene after the converter has fitted its projector lights.
Recipe	  outcastSetup;
idStrList mounted;

bool Regular( const idStr &name ) {
	SDL_PathInfo info;
	return SDL_GetPathInfo( name, &info ) && info.type == SDL_PATHTYPE_FILE && info.size > 0;
}

bool Safe( const idStr &path ) {
	return path.Length( ) && path[ 0 ] != '/' && path.Find( ".." ) < 0 && path.Find( ":" ) < 0 &&
		   path.Find( "\\" ) < 0 && path.Find( "\"" ) < 0 && path.Find( "\n" ) < 0 && path.Find( "\r" ) < 0;
}

// Only the distribution catalog can request a build. Server and save data
// may select a known key but never provide commands, filenames or roots.
bool LoadCatalog( ) {
	if ( catalog.Num( ) ) {
		return true;
	}
	idStr path = Sys_EXEPath( );
	path.StripFilename( ).AppendPath( "jkx/catalog.cfg" );
	size_t len	 = 0;
	char  *bytes = static_cast<char *>( SDL_LoadFile( path, &len ) );
	if ( !bytes ) {
		return false;
	}
	idStr data = bytes;
	SDL_free( bytes );
	idLexer lexer( LEXFL_NOFATALERRORS | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
	lexer.LoadMemory( data, data.Length( ), "jkx/catalog.cfg" );
	idList<Recipe> parsed;
	Recipe		   setup;
	idToken		   t;
	while ( lexer.ReadToken( &t ) ) {
		Recipe	   r;
		const bool installer = t == "setup";
		if ( ( !installer && t != "map" ) || !lexer.ReadToken( &t ) ||
			 ( t.Icmpn( "jk2/", 4 ) && t.Icmpn( "jk3/", 4 ) ) ||
			 !idGameDirPolicy::IsPortableSegment( t.c_str( ) + 4 ) ) {
			return false;
		}
		const q3converter::mapEntry_t *map = q3converter::FindMap( t, "sp", false );
		if ( !map || map->derived ||
			 ( installer ? !setup.name.IsEmpty( ) || idStr::Cmpn( map->id, "jk2/", 4 ) ||
							   idStr::Cmpn( map->options, "standalone_", 11 )
						 : !idStr::Cmpn( map->options, "standalone_", 11 ) ) ) {
			common->Warning( "JKX: invalid or duplicate %s recipe for %s", installer ? "setup" : "on-demand",
							 t.c_str( ) );
			return false;
		}
		for ( int i = 0; i < parsed.Num( ); ++i ) {
			if ( !parsed[ i ].name.Icmp( map->id ) ) {
				return false;
			}
		}
		r.name = map->id;
		if ( !lexer.ReadToken( &t ) || t.Length( ) != 64 || strspn( t, "0123456789abcdef" ) != 64 ||
			 !lexer.ExpectTokenString( "{" ) ) {
			return false;
		}
		r.key = t;
		while ( lexer.ReadToken( &t ) && t != "}" ) {
			if ( t == "require" ) {
				if ( !lexer.ReadTokenOnLine( &t ) || !Safe( t ) ) {
					return false;
				}
				r.requirements.Append( t );
			} else {
				idStrList row;
				row.Append( t );
				while ( lexer.ReadTokenOnLine( &t ) ) {
					row.Append( t );
				}
				if ( !( ( row[ 0 ] == "restart" && row.Num( ) == 1 ) || ( row[ 0 ] == "jobs" && row.Num( ) == 2 ) ||
						( row[ 0 ] == "command" && row.Num( ) > 2 &&
						  ( row[ 1 ] == "jkxQ3Convert" || row[ 1 ] == "dmap" ) ) ) ) {
					return false;
				}
				r.commands.Append( row );
			}
		}
		if ( t != "}" || !r.requirements.Num( ) || !r.commands.Num( ) ) {
			return false;
		}
		if ( installer ) {
			setup = r;
		} else {
			parsed.Append( r );
		}
	}
	if ( lexer.HadError( ) ) {
		return false;
	}
	catalog = parsed;
	outcastSetup = setup;
	return catalog.Num( ) > 0;
}

const Recipe *Lookup( const char *name ) {
	if ( LoadCatalog( ) ) {
		for ( int i = 0; i < catalog.Num( ); ++i ) {
			if ( !catalog[ i ].name.Icmp( name ) ) {
				return &catalog[ i ];
			}
		}
	}
	return nullptr;
}

SDL_EnumerationResult SDLCALL Collect( void *user, const char *, const char *name ) {
	static_cast<idStrList *>( user )->Append( name );
	return SDL_ENUM_CONTINUE;
}

bool Files( const idStr &base, const idStr &prefix, idStrList &out, int depth = 0 ) {
	if ( depth > 32 ) {
		return false;
	}
	idStrList names;
	if ( !SDL_EnumerateDirectory( base + prefix, Collect, &names ) ) {
		common->Warning( "JKX enumeration failed %s: %s", prefix.c_str( ), SDL_GetError( ) );
		return false;
	}
	bool ok = true;
	for ( int i = 0; i < names.Num( ) && ok; ++i ) {
		idStr		 key = prefix + names[ i ];
		SDL_PathInfo info;
		ok = Safe( key ) && SDL_GetPathInfo( base + key, &info );
		if ( ok && info.type == SDL_PATHTYPE_DIRECTORY ) {
			ok = Files( base, key + "/", out, depth + 1 );
		} else if ( ok && info.type == SDL_PATHTYPE_FILE ) {
			out.Append( key );
		} else {
			ok = false;
		}
	}
	if ( !ok ) {
		common->Warning( "JKX enumeration rejected a path under %s: %s", prefix.c_str( ), SDL_GetError( ) );
	}
	return ok;
}

idStr Digest( const idStr &path ) {
	SDL_IOStream *file = SDL_IOFromFile( path, "rb" );
	if ( !file ) {
		return "";
	}
	idCrypto::SHA256Stream hash;
	byte				   chunk[ 65536 ];
	size_t				   n;
	while ( ( n = SDL_ReadIO( file, chunk, sizeof( chunk ) ) ) != 0 ) {
		hash.Update( chunk, n );
	}
	const bool ok = SDL_GetIOStatus( file ) == SDL_IO_STATUS_EOF;
	SDL_CloseIO( file );
	if ( !ok ) {
		return "";
	}
	byte digest[ 32 ];
	hash.Final( digest );
	idStr result;
	for ( int i = 0; i < 32; ++i ) {
		result += va( "%02x", digest[ i ] );
	}
	return result;
}

#include "InstalledScene.inl"

bool Receipt( const idStr &path, const idStr &key ) {
	size_t	   length  = 0;
	void	  *data	   = SDL_LoadFile( path, &length );
	const bool matches = data && length == size_t( key.Length( ) ) && !memcmp( data, key.c_str( ), length );
	SDL_free( data );
	return matches;
}

bool GeometryMatches( const idStr &stem ) {
	const char *extensions[] = { ".proc", ".cm", ".aas32" };
	const char *formats[]	 = { "PROC", "CM", "DewmAAS" };
	idStr		crc;
	for ( int i = 0; i < 3; ++i ) {
		SDL_IOStream *file = SDL_IOFromFile( stem + extensions[ i ], "rb" );
		if ( !file ) {
			return false;
		}
		char		 header[ 129 ];
		const size_t count = SDL_ReadIO( file, header, sizeof( header ) - 1 );
		SDL_CloseIO( file );
		header[ count ] = 0;
		idLexer lexer( header, int( count ), "geometry", LEXFL_ONLYSTRINGS | LEXFL_NOERRORS | LEXFL_NOWARNINGS );
		idToken token;
		if ( !lexer.ReadToken( &token ) || token != formats[ i ] || !lexer.ReadToken( &token ) ||
			 !lexer.ReadToken( &token ) || !token.Length( ) || token.Length( ) > 10 ||
			 strspn( token, "0123456789" ) != size_t( token.Length( ) ) ||
			 ( token.Length( ) == 10 && token.Cmp( "4294967295" ) > 0 ) || ( i && token != crc ) ) {
			return false;
		}
		crc = token;
	}
	return true;
}

bool Complete( const Recipe &r, const idStr &dir ) {
	for ( int i = 0; i < r.requirements.Num( ); ++i ) {
		if ( !Regular( dir + "/jkx/" + r.requirements[ i ] ) ) {
			common->Warning( "JKX missing %s", r.requirements[ i ].c_str( ) );
			return false;
		}
	}
	const idStr stem = dir + "/jkx/maps/" + r.name;
	return !Regular( stem + ".lin" ) && !Regular( stem + ".procc" ) && GeometryMatches( stem );
}

bool Publish( const Recipe &r, const idStr &dir ) {
	if ( !Complete( r, dir ) ) {
		return false;
	}
	idStrList all;
	idStr	  base = dir + "/jkx/";
	if ( !Files( base, "", all ) ) {
		return false;
	}
	idStr manifest = r.key + "\n";
	for ( int i = 0; i < all.Num( ); ++i ) {
		idStr &key = all[ i ];
		if ( !key.Icmpn( "logs/", 5 ) || !key.Icmpn( "config", 6 ) || key.CheckExtension( ".cfg" ) ||
			 key.CheckExtension( ".log" ) ) {
			continue;
		}
		if ( key.CheckExtension( ".pk4" ) || key.CheckExtension( ".dll" ) || key.CheckExtension( ".so" ) ) {
			return false;
		}
		idStr hash = Digest( base + key );
		if ( !hash.Length( ) ) {
			return false;
		}
		manifest += hash + " \"" + key + "\"\n";
	}
	// Do not accept a manifest truncated at a valid file boundary.
	manifest += "complete " + r.key + "\n";
	return SDL_SaveFile( dir + "/manifest", manifest.c_str( ), manifest.Length( ) );
}

struct CachedScene {
	idStrList geometry;
	idStrList declarations;
	idStr	  gridHash;
	bool	  local = false;
};

bool Validate( const Recipe &r, const idStr &dir, CachedScene &cached ) {
	const idStr grid	 = "maps/" + r.name + ".lightgrid";
	bool		metadata = false;
	size_t len;
	char  *bytes = static_cast<char *>( SDL_LoadFile( dir + "/manifest", &len ) );
	if ( !bytes ) {
		return false;
	}
	idStr text = bytes;
	SDL_free( bytes );
	if ( len != size_t( text.Length( ) ) || !Receipt( dir + "/done-0", r.key ) || !Complete( r, dir ) ) {
		return false;
	}
	idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_NOFATALERRORS | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
	lexer.LoadMemory( text, text.Length( ), "manifest" );
	idToken hash;
	if ( !lexer.ReadToken( &hash ) || hash != r.key ) {
		return false;
	}
	idToken key;
	idStrList checked;
	while ( lexer.ReadToken( &hash ) ) {
		if ( hash == "complete" ) {
			cached.local = Receipt( dir + "/done--1", r.key );
			return metadata == Regular( dir + "/jkx/" + grid ) &&
				   ( !cached.gridHash.IsEmpty( ) ) == Regular( dir + "/jkx/" + grid + "pack" ) &&
				   ( !cached.local || !cached.gridHash.IsEmpty( ) ) && lexer.ReadTokenOnLine( &key ) && key == r.key &&
				   !lexer.ReadToken( &hash ) && !lexer.HadError( ) && checked.Num( ) == r.requirements.Num( );
		}
		if ( !lexer.ReadTokenOnLine( &key ) || !Safe( key ) || hash != Digest( dir + "/jkx/" + key ) ) {
			return false;
		}
		if ( key.CheckExtension( ".def" ) || key.CheckExtension( ".mtr" ) || key.CheckExtension( ".sndshd" ) ||
			 key.CheckExtension( ".skin" ) || key.CheckExtension( ".fx" ) || key.CheckExtension( ".lipsync" ) ) {
			cached.declarations.Append( key );
		}
		const idStr aas = "maps/" + r.name + ".aas";
		if ( r.requirements.FindIndex( key ) >= 0 || !key.Cmpn( aas, aas.Length( ) ) ) {
			cached.geometry.Append( key );
		}
		if ( key == grid + "pack" ) {
			cached.gridHash = hash;
		} else if ( key == grid ) {
			metadata = true;
		}
		if ( r.requirements.FindIndex( key ) >= 0 ) {
			if ( checked.FindIndex( key ) >= 0 ) {
				return false;
			}
			checked.Append( key );
		}
	}
	return false;
}

} // namespace

bool Promote( q3converter::campaignOutput_t *output, bool sharedScene ) {
	if ( output ) {
		return output->PromoteCampaign( sharedScene );
	}
	idStr game = cvarSystem->GetCVarString( "fs_savepath" );
	game += "/jkx/";
	idStr		 source = game + "q3campaign/";
	SDL_PathInfo info;
	if ( !SDL_GetPathInfo( source, &info ) ) {
		return true;
	}
	idStrList files;
	if ( !Files( source, "", files ) ) {
		return false;
	}
	for ( int i = 0; i < files.Num( ); ++i ) {
		idStr dst	 = game + files[ i ];
		idStr parent = dst;
		if ( !SDL_CreateDirectory( parent.StripFilename( ) ) || !SDL_RenamePath( source + files[ i ], dst ) ) {
			common->Warning( "JKX promotion failed %s: %s", dst.c_str( ), SDL_GetError( ) );
			return false;
		}
	}
	fileSystem->ClearDirCache( );
	return true;
}

namespace {
bool RunCommands( const Recipe &r, const idStr &dir, int phase, const idStr &retail,
				  q3converter::campaignOutput_t *output ) {
	// Keep the catalog token stable for installed recipes. The converter
	// resolves it through the same winning archive index as other inputs.
	const idStr bsp		= idStr( "@" ) + r.name;
	int			current = 0;
	for ( int i = 0; i < r.commands.Num( ); ++i ) {
		const idStrList &row = r.commands[ i ];
		if ( row[ 0 ] == "restart" ) {
			++current;
			continue;
		}
		if ( current != phase ) {
			continue;
		}
		if ( output ) {
			if ( row[ 0 ] == "command" && row[ 1 ] != "jkxQ3Convert" ) {
				return false;
			}
			common->Printf( "JKX %s export %d/%d: %s\n", r.name.c_str( ), i + 1, r.commands.Num( ),
							row[ row.Num( ) - 1 ].c_str( ) );
			const idStr &item = row[ row.Num( ) - 1 ];
			InstallProgress( i, r.commands.Num( ) - 1, item == "@retail@" ? r.name : item, 0 );
		} else {
			SDL_SaveFile( dir + "/progress", &i, sizeof( i ) );
		}
		if ( row[ 0 ] == "jobs" ) {
			if ( !q3converter::RunJobs( row[ 1 ], retail, output ) ) {
				return false;
			}
			continue;
		}
		idCmdArgs args;
		bool	  sightGrid = false;
		for ( int j = 1; j < row.Num( ); ++j ) {
			idStr arg = row[ j ];
			if ( output && arg.Find( "@pending@" ) >= 0 ) {
				return false;
			}
			if ( arg == "@bsp@" && row[ j - 1 ] == "sight-grid" ) {
				sightGrid = true;
			}
			arg.Replace( "@retail@", retail );
			arg.Replace( "@pending@", dir );
			arg.Replace( "@bsp@", bsp );
			args.AppendArg( arg );
			if ( args.Argc( ) != j || arg.Cmp( args.Argv( j - 1 ) ) ) {
				return false;
			}
		}
		if ( sightGrid ) {
			// Previous catalogs passed only the extracted BSP and stem.
			args.AppendArg( retail );
			if ( args.Argc( ) != row.Num( ) || retail.Cmp( args.Argv( row.Num( ) - 1 ) ) ) {
				return false;
			}
		}
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, args );
		// The vegetation pass reads the joined scene set. Keep its generated
		// meshes and wind profiles with the maps that define them.
		const bool sharedScene = args.Argc( ) == 6 && !idStr::Cmp( args.Argv( 3 ), "campaign-assets" ) &&
								 !idStr::Cmp( args.Argv( 5 ), "vegetation" );
		if ( !Promote( output, sharedScene ) ) {
			return false;
		}
	}
	if ( output ) {
		return current > phase;
	}
	if ( current == phase ) {
		if ( !Complete( r, dir ) ) {
			return false;
		}
	}
	return phase <= current;
}

void InstallWorker( const idCmdArgs &args ) {
	if ( !cvarSystem->GetCVarBool( "jkx_worker" ) || !cvarSystem->GetCVarBool( "r_hiddenWindow" ) ||
		 args.Argc( ) != 3 || ( idStr::Cmp( args.Argv( 1 ), "jk2" ) && idStr::Cmp( args.Argv( 1 ), "jk3" ) ) ||
		 ( idStr::Cmp( args.Argv( 2 ), "0" ) && idStr::Cmp( args.Argv( 2 ), "1" ) ) ) {
		return;
	}
	idStr dir = cvarSystem->GetCVarString( "fs_savepath" );
	dir.BackSlashesToSlashes( );
	dir.StripTrailing( '/' );
	idStr leaf;
	dir.ExtractFileName( leaf );
	if ( leaf != "installer" || !openq4::folder_policy::IsSafeAbsoluteOSPath( dir ) ) {
		return;
	}
	idStr destination = dir;
	destination.StripFilename( ).AppendPath( "content/jkx" );
	const bool	remove = args.Argv( 2 )[ 0 ] == '1';
	const char *title  = args.Argv( 1 );
	idStr		base;
	if ( !remove ) {
		size_t size	  = 0;
		char  *source = static_cast<char *>( SDL_LoadFile( dir + "/source", &size ) );
		if ( source && size < 65536 && size == strlen( source ) ) {
			base = source;
		}
		SDL_free( source );
		if ( base.IsEmpty( ) || !ValidSource( base, !idStr::Cmp( title, "jk3" ) ) ) {
			common->Warning( "JKX invalid installer source for %s", title );
			return;
		}
	}
	installProgressPath = dir + "/progress";
	const bool success	= q3converter::InstallTitle( title, remove ? NULL : base.c_str( ), destination );
	installProgressPath.Clear( );
	if ( !success || !SDL_SaveFile( dir + "/done-" + args.Argv( 2 ), title, strlen( title ) ) ) {
		common->Warning( "JKX installation failed for %s", title );
	}
}

void Worker( const idCmdArgs &args ) {
	if ( !cvarSystem->GetCVarBool( "jkx_worker" ) || !cvarSystem->GetCVarBool( "r_hiddenWindow" ) ||
		 args.Argc( ) != 3 ) {
		return;
	}
	const q3converter::mapEntry_t *map = q3converter::FindMap( args.Argv( 1 ), "sp", false );
	Recipe						   r;
	idStr		  dir = cvarSystem->GetCVarString( "fs_savepath" );
	dir.BackSlashesToSlashes( );
	if ( !map || dir.Find( "/pending-" ) < 0 || !InstalledRecipe( *map, r ) ) {
		return;
	}
	const int phase = atoi( args.Argv( 2 ) );
	if ( phase == -1 ) {
		if ( !Regular( dir + "/jkx/maps/" + r.name + ".lightgridpack" ) ) {
			return;
		}
	} else if ( phase != 0 || !RunCommands( r, dir, phase, "", NULL ) ) {
		common->Warning( "JKX worker failed on %s phase %d", args.Argv( 1 ), phase );
		return;
	}
	SDL_SaveFile( dir + va( "/done-%d", phase ), r.key.c_str( ), r.key.Length( ) );
}

bool Launch( const Recipe &r, const idStr &dir, int phase, const Settings *install = NULL,
			 bool *userCancelled = NULL ) {
	idStr		number	= va( "%d", phase );
	idStr		receipt = dir + "/done-" + number;
	idStr		map		= r.name;
	const char	   *command	 = install ? "+jkxInstallTitle" : "+jkxBuildPhase";
	const Settings *settings = install ? install : Active( );
	const idStr		cache	 = install ? dir : idStr( Root( ) ) + "content";
	const char	   *args[]	 = { Sys_EXEPath( ),
								 "+set",
								 "fs_game",
								 "jkx",
								 "+set",
								 "fs_basepath",
								 settings->quake4.c_str( ),
								 "+set",
								 "fs_savepath",
								 dir.c_str( ),
								 "+set",
								 "fs_homepath",
								 dir.c_str( ),
								 "+set",
								 "fs_devpath",
								 dir.c_str( ),
								 "+set",
								 "fs_cachepath",
								 cache.c_str( ),
								 "+set",
								 "com_binaryRead",
								 "0",
								 "+set",
								 "com_binaryWrite",
								 "0",
								 "+set",
								 "jkx_worker",
								 "1",
								 "+set",
								 "com_gameMode",
								 "SP",
								 "+set",
								 "si_gameType",
								 "singleplayer",
								 "+set",
								 "win_allowMultipleInstances",
								 "1",
								 "+set",
								 "sys_allowMultipleInstances",
								 "1",
								 "+set",
								 "win_noActivate",
								 "1",
								 "+set",
								 "win_viewlog",
								 "0",
								 "+set",
								 "r_hiddenWindow",
								 "1",
								 "+set",
								 "r_renderApi",
								 !idStr::Icmp( cvarSystem->GetCVarString( "r_renderApi" ), "vulkan" ) ? "vulkan" : "gl",
								 "+set",
								 "r_fullscreen",
								 "0",
								 "+set",
								 "r_fullscreenDesktop",
								 "0",
								 "+set",
								 "r_borderless",
								 "0",
								 "+set",
								 "r_borderlessDefaultMigrated",
								 "1",
								 "+set",
								 "s_volume",
								 "0",
								 "+set",
								 "s_musicVolume",
								 "0",
								 "+set",
								 "com_skipLogoVideos",
								 "1",
								 "+set",
								 "com_skipModVideos",
								 "1",
								 "+set",
								 "g_autoSkipCinematics",
								 "1",
								 "+set",
								 "ui_autoJoin",
								 "0",
								 "+set",
								 "logFile",
								 "1",
								 "+set",
								 "logFileName",
								 "logs/prepare.log",
								 "+set",
								 "com_skipLoadingContinue",
								 "1",
								 "+set",
								 "com_loadingContinueAutoAdvance",
								 "1",
								 command,
								 map.c_str( ),
								 number.c_str( ),
								 "+quit",
								 nullptr };
	const char *launch[ sizeof( args ) / sizeof( args[ 0 ] ) + 64 ];
	int			argc = 0;
	while ( args[ argc ] && idStr::Cmp( args[ argc ], command ) ) {
		launch[ argc ] = args[ argc ];
		++argc;
	}
	int	  suffix = argc;
	idStr limit;
	if ( phase == -1 ) {
		size_t size;
		char  *data = static_cast<char *>( SDL_LoadFile( dir + "/jkx/maps/" + map + ".proc", &size ) );
		if ( !data ) {
			return false;
		}
		const char *areas = strstr( data, "/* numAreas = */" );
		const int	count = areas ? atoi( areas + strlen( "/* numAreas = */" ) ) : 1;
		SDL_free( data );
		limit			   = va( "limit%d", Max( 1, 8192 / Max( 1, count ) ) );
		const char *bake[] = { "+set",
							   "r_useLightGrid",
							   "0",
							   "+set",
							   "r_lightGridPreload",
							   "0",
							   "+set",
							   "r_useLightPortalFlow",
							   "1",
							   "+set",
							   "r_surfaceLights",
							   "3",
							   "+set",
							   "r_untaggedLights",
							   "1",
							   "+set",
							   "r_subLights",
							   "1",
							   "+set",
							   "r_shadows",
							   "1",
							   "+set",
							   "r_useShadowMap",
							   "0",
							   "+devmap",
							   map.c_str( ),
							   "+wait",
							   "160",
							   "+set",
							   "g_stopTime",
							   "1",
							   "+bakeLightGrids",
							   "force",
							   "size64",
							   "samples64",
							   "blends1",
							   "bounce2",
							   limit.c_str( ),
							   "grid",
							   "(",
							   "64",
							   "64",
							   "128",
							   ")",
							   nullptr };
		for ( int i = 0; bake[ i ]; ++i ) {
			launch[ argc++ ] = bake[ i ];
		}
	}
	while ( args[ suffix ] ) {
		launch[ argc++ ] = args[ suffix++ ];
	}
	launch[ argc ]	   = nullptr;
	SDL_Process *child = SDL_CreateProcess( launch, false );
	if ( !child ) {
		common->Warning( "JKX worker: %s", SDL_GetError( ) );
		return false;
	}
	int	 code	   = 0;
	bool cancelled = false;
	installProgress_t current	= { };
	while ( !SDL_WaitProcess( child, false, &code ) ) {
		size_t len;
		void  *data = SDL_LoadFile( dir + "/progress", &len );
		int	   step = 0;
		if ( install && data && len == sizeof( current ) ) {
			memcpy( &current, data, len );
			current.item[ sizeof( current.item ) - 1 ] = 0;
		} else if ( data && len == sizeof( step ) ) {
			memcpy( &step, data, len );
		}
		SDL_free( data );
		if ( !( install ? Progress( current.step, current.total, current.item )
						: Progress( step, phase < 0 ? 0 : r.commands.Num( ) ) ) ) {
			cancelled = true;
			if ( userCancelled ) {
				*userCancelled = true;
			}
			SDL_KillProcess( child, true );
			SDL_WaitProcess( child, true, &code );
			break;
		}
		SDL_Delay( 50 );
	}
	SDL_DestroyProcess( child );
	size_t	   len;
	char	  *done = static_cast<char *>( SDL_LoadFile( receipt, &len ) );
	const bool ok	= !cancelled && code == 0 && done && !r.key.Cmp( done );
	SDL_free( done );
	return ok;
}

bool Build( const Recipe &r, const idStr &dir, const idStr &reuse, const idStrList &geometry, const Lighting &grid,
			bool bake ) {
	const idStr stem   = dir + "/jkx/maps/" + r.name;
	idStr		parent = stem;
	parent.StripFilename( );
	if ( !SDL_CreateDirectory( parent ) ) {
		return false;
	}
	if ( !reuse.IsEmpty( ) ) {
		// Keep the mounted generation intact until the replacement validates.
		common->Printf( "JKX reusing compiled geometry for %s\n", r.name.c_str( ) );
		for ( int i = 0; i < geometry.Num( ); ++i ) {
			const idStr &path = geometry[ i ];
			if ( !SDL_CopyFile( reuse + "/jkx/" + path, dir + "/jkx/" + path ) ) {
				return false;
			}
		}
		if ( !SDL_CopyFile( reuse + "/done-0", dir + "/done-0" ) ) {
			return false;
		}
	} else {
		if ( !BeginProgress( r.name, false ) ) {
			return false;
		}
		const bool ok = Launch( r, dir, 0 );
		EndProgress( );
		if ( !ok ) {
			return false;
		}
	}
	if ( !Complete( r, dir ) ) {
		return false;
	}
	if ( !bake && !grid.hash.IsEmpty( ) ) {
		if ( !InstallGrid( grid, stem + ".lightgridpack" ) ) {
			return false;
		}
	} else if ( bake || ( !cvarSystem->GetCVarBool( "r_hiddenWindow" ) && AskBake( r.name ) ) ) {
		if ( !BeginProgress( r.name, true ) ) {
			return false;
		}
		const bool ok = Launch( r, dir, -1 );
		EndProgress( );
		if ( !ok || !Regular( dir + "/jkx/maps/" + r.name + ".lightgridpack" ) ) {
			return false;
		}
	}
	return Publish( r, dir );
}

void Precompute( const idCmdArgs &args ) {
	const bool bake = args.Argc( ) == 3 && !idStr::Icmp( args.Argv( 2 ), "bake" );
	if ( !Active( ) || ( args.Argc( ) != 2 && !bake ) || !q3converter::FindMap( args.Argv( 1 ), "sp", false ) ) {
		common->Printf( "Use jkxPrepareMap <catalog name> [bake] from a configured installation\n" );
		return;
	}
	if ( PrepareMap( args.Argv( 1 ), bake ) ) {
		common->Printf( "JKX prepared %s\n", args.Argv( 1 ) );
	}
}

void Maps( const idCmdArgs & ) {
	if ( !Active( ) || !LoadCatalog( ) ) {
		return;
	}
	idStrList choices;
	for ( int i = 0; i < q3converter::MapCount( ); ++i ) {
		const idStr name = q3converter::MapEntry( i ).id;
		if ( !q3converter::FindMap( name, "sp", false ) ) {
			continue;
		}
		if ( ( !name.Icmpn( "jk2/", 4 ) ? Active( )->outcast : Active( )->academy ).Length( ) ) {
			choices.Append( name );
		}
	}
	int index = ChooseMap( choices );
	if ( index >= 0 ) {
		idCmdArgs cmd;
		cmd.AppendArg( "map" );
		cmd.AppendArg( choices[ index ] );
		cmdSystem->BufferCommandArgs( CMD_EXEC_APPEND, cmd );
	}
}
} // namespace

void InstallProgress( int step, int total, const char *item, uint64_t bytes ) {
	if ( installProgressPath.IsEmpty( ) ) {
		return;
	}
	installProgress_t current = { };
	current.step			  = step;
	current.total			  = total;
	if ( bytes ) {
		idStr::snPrintf( current.item, sizeof( current.item ), "%llu B   %s", static_cast<unsigned long long>( bytes ),
						 item );
	} else {
		idStr::Copynz( current.item, item, sizeof( current.item ) );
	}
	SDL_SaveFile( installProgressPath, &current, sizeof( current ) );
}

bool InstallSelection( const Settings &settings, bool &cancelled, int installMask ) {
	cancelled = false;
	idStr dir = Root( );
	dir.AppendPath( "installer" );
	// Finish requested installs before retiring a deselected title.
	for ( int phase = 0; phase <= 1; ++phase ) {
		for ( int i = 0; i < 2; ++i ) {
			const idStr &source = i ? settings.academy : settings.outcast;
			// A cancelled selection can have committed a title that is
			// absent from the last saved setup.cfg. Consult its actual pack.
			const idStr pack = idStr( Root( ) ) + ( i ? "content/jkx/assets_jk33.pk4" : "content/jkx/assets_jk23.pk4" );
			if ( phase ? !source.IsEmpty( ) || !Regular( pack ) : source.IsEmpty( ) || !( installMask & ( 1 << i ) ) ) {
				continue;
			}
			Recipe request;
			request.name	 = i ? "jk3" : "jk2";
			request.key		 = request.name;
			const idStr done = dir + va( "/done-%d", phase );
			SDL_RemovePath( done );
			SDL_RemovePath( dir + "/progress" );
			if ( SDL_GetPathInfo( done, NULL ) ||
				 ( !phase && !SDL_SaveFile( dir + "/source", source.c_str( ), source.Length( ) ) ) ||
				 !BeginInstallProgress( request.name ) ) {
				SDL_RemovePath( dir + "/source" );
				return false;
			}
			const bool ok = Launch( request, dir, phase, &settings, &cancelled );
			EndProgress( );
			SDL_RemovePath( dir + "/source" );
			if ( !ok ) {
				return false;
			}
		}
	}
	return true;
}

namespace {
bool CheckRecipeOutputs( const Recipe &recipe, q3converter::campaignOutput_t &output ) {
	for ( int i = 0; i < recipe.requirements.Num( ); ++i ) {
		const idStr &path = recipe.requirements[ i ];
		// Native map compilation runs in a later worker after the restart boundary.
		if ( idStr::CheckExtension( path, ".proc" ) || idStr::CheckExtension( path, ".cm" ) ||
			 idStr::CheckExtension( path, ".aas32" ) ) {
			continue;
		}
		if ( !output.HasOutput( path ) ) {
			common->Warning( "JKX missing recipe output %s", path.c_str( ) );
			return false;
		}
	}
	return true;
}

// The catalog authors the order. Setup shares a prefix only if it supplies
// every other scene's reusable requirements, then runs the per-BSP rows.
// Voice cue indices and foliage names depend on the complete scene set.
bool CampaignTask( const idStrList &row, const char *task ) {
	return row.Num( ) >= 7 && row[ 0 ] == "command" && row[ 1 ] == "jkxQ3Convert" && row[ 2 ] == "--title" &&
		   row[ 3 ] == "jk3" && row[ 4 ] == "campaign-assets" && row[ 5 ] == "@retail@" && row[ 6 ] == task;
}

struct exportRecipe_t {
	const Recipe *recipe  = NULL;
	int			  first	  = -1;
	int			  pending = -1;
	int			  restart = -1;

	bool Requires( const char *suffix ) const {
		return recipe->requirements.FindIndex( "maps/" + recipe->name + suffix ) >= 0;
	}

	bool Read( const Recipe &source ) {
		recipe				   = &source;
		const bool	academy	   = !source.name.Cmpn( "jk3/", 4 );
		const char *stem	   = source.name.c_str( ) + 4;
		bool		movies	   = false;
		bool		scene	   = false;
		bool		grid	   = false;
		bool		waypoints  = false;
		bool		captions   = false;
		bool		voice	   = false;
		bool		jobs	   = false;
		bool		vegetation = false;
		idStrList	callbacks;
		for ( int i = 0; i < source.commands.Num( ); ++i ) {
			const idStrList &row = source.commands[ i ];
			if ( row[ 0 ] == "restart" ) {
				restart = i;
				break;
			}
			if ( row[ 0 ] == "jobs" ) {
				if ( first < 0 && !movies ) {
					continue;
				}
				if ( !voice || jobs || row[ 1 ] != "jobs/voice.txt" ) {
					return false;
				}
				jobs = true;
				continue;
			}
			if ( row[ 0 ] != "command" || row[ 1 ] != "jkxQ3Convert" ) {
				return false;
			}
			if ( CampaignTask( row, "movies" ) ) {
				if ( !academy || movies || first >= 0 || row.Num( ) != 8 || row[ 7 ] != stem ) {
					return false;
				}
				movies = true;
				continue;
			}
			if ( first < 0 ) {
				if ( row.FindIndex( "@bsp@" ) < 0 ) {
					if ( movies ) {
						return false;
					}
					continue;
				}
				if ( academy && !movies ) {
					return false;
				}
				first = i;
			}
			if ( CampaignTask( row, "voice" ) || CampaignTask( row, "vegetation" ) ) {
				if ( !captions || row[ row.Num( ) - 1 ] != stem ) {
					return false;
				}
				if ( pending < 0 ) {
					pending = i;
				}
				if ( CampaignTask( row, "voice" ) ) {
					if ( voice || row.Num( ) != 9 || row[ 7 ].IsEmpty( ) ) {
						return false;
					}
					voice = true;
				} else {
					if ( vegetation || row.Num( ) != 8 ) {
						return false;
					}
					vegetation = true;
				}
				continue;
			}
			if ( captions ) {
				return false;
			}
			if ( CampaignTask( row, "captions" ) || CampaignTask( row, "link-scene" ) ) {
				if ( !scene || row.Num( ) != 8 + callbacks.Num( ) || row[ 7 ] != stem ||
					 CampaignTask( row, "link-scene" ) != ( callbacks.Num( ) > 0 ) ) {
					return false;
				}
				for ( int j = 0; j < callbacks.Num( ); ++j ) {
					if ( row[ j + 8 ] != callbacks[ j ] ) {
						return false;
					}
				}
				captions = true;
				continue;
			}
			const int cmd = academy ? 6 : 4;
			if ( row.Num( ) < cmd + 3 || row[ cmd - 2 ] != "--namespace" || row[ cmd - 1 ] != source.name.Left( 3 ) ||
				 ( academy && ( row[ 2 ] != "--title" || row[ 3 ] != "jk3" ) ) ) {
				return false;
			}
			if ( academy && row[ cmd ] == "icarus-translate" ) {
				if ( !scene || row.Num( ) != 11 || row[ 7 ] != "@retail@" || row[ 10 ] != "actor-spawn" ||
					 callbacks.FindIndex( row[ 9 ] ) >= 0 ) {
					return false;
				}
				callbacks.Append( row[ 9 ] );
			} else if ( row[ cmd + 1 ] != "@bsp@" ) {
				return false;
			} else if ( row[ cmd ] == "scene" ) {
				if ( scene || row.Num( ) < cmd + 6 || row[ cmd + 2 ] != "0" || row[ cmd + 3 ] != stem ||
					 row[ cmd + 4 ] != "@retail@" || row.FindIndex( "brush-world" ) < 0 ) {
					return false;
				}
				if ( &source == &outcastSetup &&
					 ( row.FindIndex( "jk2-runners" ) < 0 || row.FindIndex( "jk2-next-base" ) >= 0 ||
					   row.FindIndex( "jk2-player-kyle" ) < 0 || row.FindIndex( "skip-provisional-ramps" ) < 0 ) ) {
					return false;
				}
				scene = true;
			} else if ( row[ cmd ] == "sight-grid" ) {
				if ( grid || row.Num( ) != cmd + 3 || row[ cmd + 2 ] != stem ) {
					return false;
				}
				grid = true;
			} else if ( row[ cmd ] == "waypoints" ) {
				if ( !scene || waypoints || row.Num( ) != cmd + 4 || row[ cmd + 2 ] != stem ||
					 row[ cmd + 3 ] != "@retail@" ) {
					return false;
				}
				waypoints = true;
			} else {
				return false;
			}
		}
		if ( restart < 0 || first <= 0 || !scene || !Requires( ".map" ) || !Requires( ".entities.json" ) ||
			 grid != Requires( ".sightgrid" ) || waypoints != Requires( ".waypoints" ) ) {
			return false;
		}
		if ( academy ) {
			return captions && voice && jobs && vegetation && Requires( ".script" ) && Requires( ".foliage" );
		}
		pending = restart;
		return waypoints && ( &source != &outcastSetup ||
							  ( grid && Requires( ".script" ) && restart + 1 == source.commands.Num( ) ) );
	}

	bool Covers( const idList<exportRecipe_t> &scenes ) const {
		idDict supplied;
		for ( int i = 0; i < recipe->requirements.Num( ); ++i ) {
			supplied.Set( recipe->requirements[ i ], "1" );
		}
		for ( int i = 0; i < scenes.Num( ); ++i ) {
			const Recipe &other = *scenes[ i ].recipe;
			if ( recipe == &other ) {
				continue;
			}
			const idStr prefix	 = "maps/" + other.name + ".";
			idStr		captions = "lipsync/" + other.name + "_captions.lipsync";
			captions.Replace( "jk3/", "jk3_" );
			for ( int j = 0; j < other.requirements.Num( ); ++j ) {
				const idStr &path = other.requirements[ j ];
				if ( path.Cmpn( prefix, prefix.Length( ) ) && path != captions && !supplied.FindKey( path ) ) {
					return false;
				}
			}
		}
		return true;
	}

	bool Run( int begin, int end, const char *base, q3converter::campaignOutput_t &output ) const {
		if ( begin == end ) {
			return true;
		}
		Recipe part;
		part.name = recipe->name;
		for ( int i = begin; i < end; ++i ) {
			const int  index = part.commands.Append( recipe->commands[ i ] );
			idStrList &row	 = part.commands[ index ];
			if ( i >= pending && ( CampaignTask( row, "voice" ) || CampaignTask( row, "vegetation" ) ) ) {
				// Omit the scene qualifier to consume every script and foliage set.
				row.SetNum( row.Num( ) - 1 );
			}
		}
		part.commands.Append( recipe->commands[ restart ] );
		return RunCommands( part, "", 0, base, &output );
	}
};
} // namespace

bool ExportRecipe( const char *name, const char *base, q3converter::campaignOutput_t &output ) {
	const q3converter::mapEntry_t *map	  = q3converter::FindMap( name, "sp", false );
	const Recipe				  *recipe = map && !map->derived ? SceneDependencies( *map ) : NULL;
	if ( !recipe || !RunCommands( *recipe, "", 0, base, &output ) ) {
		common->Warning( "JKX failed to export catalog recipe %s", name );
		return false;
	}
	return CheckRecipeOutputs( *recipe, output );
}

bool ExportCampaign( const char *title, const char *base, q3converter::campaignOutput_t &output ) {
	if ( !title || !base || !*base || ( idStr::Cmp( title, "jk2" ) && idStr::Cmp( title, "jk3" ) ) ||
		 !LoadCatalog( ) ) {
		return false;
	}
	idList<exportRecipe_t> scenes;
	for ( int i = 0; i < q3converter::MapCount( ); ++i ) {
		const q3converter::mapEntry_t &map = q3converter::MapEntry( i );
		if ( idStr::Cmpn( map.id, title, 3 ) || !q3converter::FindMap( map.id, "sp", false ) ) {
			continue;
		}
		const Recipe *recipe = SceneDependencies( map );
		if ( !recipe || ( !map.derived && !scenes.Alloc( ).Read( *recipe ) ) ) {
			common->Warning( "JKX missing or invalid campaign prerequisites for %s", map.id );
			return false;
		}
	}
	const exportRecipe_t *provider = NULL;
	for ( int i = 0; i < scenes.Num( ); ++i ) {
		if ( scenes[ i ].Covers( scenes ) ) {
			provider = &scenes[ i ];
			break;
		}
	}
	if ( !provider ) {
		common->Warning( "JKX no campaign recipe supplies all shared %s requirements", title );
		return false;
	}
	if ( !provider->Run( 0, provider->first, base, output ) ) {
		return false;
	}
	// The provider establishes shared declarations before the dependent scenes.
	for ( int i = -1; i < scenes.Num( ); ++i ) {
		if ( i >= 0 && provider == &scenes[ i ] ) {
			continue;
		}
		const exportRecipe_t &scene	   = i < 0 ? *provider : scenes[ i ];
		bool				  restored = false;
		if ( !output.SelectScene( scene.recipe->name ) || !output.RestoreScene( scene.recipe->key, restored ) ||
			 ( !restored && ( !scene.Run( scene.first, scene.pending, base, output ) || !output.RecordScene( ) ) ) ) {
			common->Warning( "JKX failed to export campaign scene %s", scene.recipe->name.c_str( ) );
			return false;
		}
	}
	if ( !output.SelectScene( NULL ) || !provider->Run( provider->pending, provider->restart, base, output ) ) {
		return false;
	}
	for ( int i = 0; i < scenes.Num( ); ++i ) {
		if ( !CheckRecipeOutputs( *scenes[ i ].recipe, output ) ) {
			return false;
		}
	}
	return true;
}

bool Prepare( const char *name ) {
	return PrepareMap( name, false );
}

static bool PrepareMap( const char *name, bool bake ) {
	if ( !Active( ) ) {
		return true;
	}
	if ( !LoadCatalog( ) ) {
		common->Warning( "JKX catalog unavailable" );
		return false;
	}
	const q3converter::mapEntry_t *map = q3converter::FindMap( name, "sp", false );
	if ( !map ) {
		return idStr::Icmpn( name, "jk2/", 4 ) && idStr::Icmpn( name, "jk3/", 4 );
	}
	Recipe compiled;
	if ( !InstalledRecipe( *map, compiled ) ) {
		return false;
	}
	const Recipe *r	   = &compiled;
	const idStr root = Root( );
	const idStr dir	 = root + "maps/" + r->key;
	if ( mounted.FindIndex( dir ) >= 0 && fileSystem->ReadFile( "maps/" + r->name + ".proc", nullptr ) > 0 ) {
		if ( bake && !Receipt( dir + "/done--1", r->key ) ) {
			common->Warning( "Restart before baking mounted scene %s", name );
			return false;
		}
		return true;
	}
	CachedScene cached;
	const bool	valid = Validate( *r, dir, cached );
	Lighting	grid;
	if ( !bake && !( valid && cached.local ) && !ReadGrid( r->name, grid ) ) {
		common->Warning( "JKX invalid release lighting for %s", name );
		return false;
	}
	if ( !valid || ( !cached.local && ( bake || cached.gridHash != grid.hash ) ) ) {
		const idStr	 pending = root + va( "pending-%llu", static_cast<unsigned long long>( SDL_GetTicksNS( ) ) );
		SDL_PathInfo info;
		if ( SDL_GetPathInfo( pending, &info ) ||
			 !Build( *r, pending, valid ? dir : idStr( ), cached.geometry, grid, bake ) ) {
			common->Warning( "JKX preparation failed for %s. See %s/jkx/logs/prepare.log", name, pending.c_str( ) );
			return false;
		}
		cached = CachedScene( );
		if ( !Validate( *r, pending, cached ) || ( bake && !cached.local ) ||
			 ( !cached.local && cached.gridHash != grid.hash ) || !SDL_CreateDirectory( root + "maps" ) ) {
			return false;
		}
		idStr backup   = pending + "-previous";
		bool  existing = SDL_GetPathInfo( dir, &info );
		if ( existing && !SDL_RenamePath( dir, backup ) ) {
			return false;
		}
		if ( !SDL_RenamePath( pending, dir ) ) {
			if ( existing ) {
				SDL_RenamePath( backup, dir );
			}
			return false;
		}
	}
	MountConvertedContent( dir );
	idStrList &declarations = cached.declarations;
	for ( int i = 0; i < declarations.Num( ); ++i ) {
		idStr	  &path = declarations[ i ];
		declType_t type = DECL_ENTITYDEF;
		if ( path.CheckExtension( ".mtr" ) ) {
			type = DECL_MATERIAL;
		} else if ( path.CheckExtension( ".skin" ) ) {
			type = DECL_SKIN;
		} else if ( path.CheckExtension( ".sndshd" ) ) {
			type = DECL_SOUND;
		} else if ( path.CheckExtension( ".fx" ) ) {
			type = DECL_EFFECT;
		} else if ( path.CheckExtension( ".lipsync" ) ) {
			type = DECL_LIPSYNC;
		}
		if ( !DeclManager_RegisterFile( path, type ) ) {
			return false;
		}
	}
	mounted.AddUnique( dir );
	return true;
}

void RegisterCommands( ) {
	cmdSystem->AddCommand( "jkxMaps", Maps, CMD_FL_SYSTEM, "select a game map" );
	cmdSystem->AddCommand( "jkxPrepareMap", Precompute, CMD_FL_TOOL, "prepare a map in advance" );
	cmdSystem->AddCommand( "jkxBuildPhase", Worker, CMD_FL_TOOL, "internal map preparation" );
	cmdSystem->AddCommand( "jkxInstallTitle", InstallWorker, CMD_FL_TOOL, "internal title installation" );
}
} // namespace jkxSetup
#endif
