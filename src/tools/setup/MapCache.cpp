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
			 ( installer ? !setup.name.IsEmpty( ) || idStr::Cmp( map->id, "jk2/kejim_post" ) ||
							   idStr::Cmp( map->options, "standalone_post" )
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

bool RunExportRows( const Recipe &recipe, int begin, int end, int restart, const char *base,
					q3converter::campaignOutput_t &output, bool unionAssets = false ) {
	Recipe part;
	part.name = recipe.name;
	for ( int i = begin; i < end; ++i ) {
		const int index = part.commands.Append( recipe.commands[ i ] );
		if ( unionAssets && ( i == begin || i == end - 1 ) ) {
			// Omit the scene argument to consume BOTH Academy scripts and foliage sets.
			idStrList &row = part.commands[ index ];
			row.SetNum( row.Num( ) - 1 );
		}
	}
	part.commands.Append( recipe.commands[ restart ] );
	return RunCommands( part, "", 0, base, &output );
}

struct outcastRecipe_t {
	const Recipe *recipe  = NULL;
	int			  first	  = -1;
	int			  restart = -1;

	bool Read( const Recipe &source, bool post ) {
		recipe						  = &source;
		const idList<idStrList> &rows = source.commands;
		for ( int i = 0; i < rows.Num( ); ++i ) {
			const idStrList &row = rows[ i ];
			if ( row[ 0 ] == "restart" ) {
				restart = i;
				break;
			}
			if ( row[ 0 ] != "command" || row[ 1 ] != "jkxQ3Convert" ) {
				return false;
			}
			if ( first < 0 && row.FindIndex( "@bsp@" ) >= 0 ) {
				first = i;
			}
		}
		if ( first <= 0 || restart - first != ( post ? 3 : 2 ) || ( post && restart + 1 != rows.Num( ) ) ) {
			return false;
		}
		const char *stem = source.name.c_str( ) + 4;
		for ( int i = first; i < restart; ++i ) {
			const idStrList &row = rows[ i ];
			if ( row.Num( ) < 7 || row[ 2 ] != "--namespace" || row[ 3 ] != "jk2" || row[ 5 ] != "@bsp@" ) {
				return false;
			}
			if ( i == first ) {
				if ( row.Num( ) < 10 || row[ 4 ] != "scene" || row[ 6 ] != "0" || row[ 7 ] != stem ||
					 row[ 8 ] != "@retail@" || row.FindIndex( "brush-world" ) < 0 ) {
					return false;
				}
				// Standalone Post has no compiled Base destination.
				if ( post &&
					 ( row.FindIndex( "jk2-runners" ) < 0 || row.FindIndex( "jk2-next-base" ) >= 0 ||
					   row.FindIndex( "jk2-player-kyle" ) < 0 || row.FindIndex( "skip-provisional-ramps" ) < 0 ) ) {
					return false;
				}
			} else if ( i == restart - 1 ) {
				if ( row.Num( ) != 8 || row[ 4 ] != "waypoints" || row[ 6 ] != stem || row[ 7 ] != "@retail@" ) {
					return false;
				}
			} else if ( row.Num( ) != 7 || row[ 4 ] != "sight-grid" || row[ 6 ] != stem ) {
				return false;
			}
		}
		const char *suffixes[] = { ".map", ".entities.json", ".waypoints", ".script", ".sightgrid" };
		for ( int i = 0; i < ( post ? 5 : 3 ); ++i ) {
			if ( source.requirements.FindIndex( "maps/" + source.name + suffixes[ i ] ) < 0 ) {
				return false;
			}
		}
		return true;
	}
};

bool ExportOutcast( const char *base, q3converter::campaignOutput_t &output ) {
	const Recipe				  *pit	 = Lookup( "jk2/pit" );
	const q3converter::mapEntry_t *child = q3converter::FindMap( "jk2/pit2", "sp", false );
	if ( !pit || outcastSetup.name.IsEmpty( ) || !child || !child->derived || pit->name != child->source ) {
		common->Warning( "JKX Outcast setup requires Kejim Post, Pit and its Pit2 variant" );
		return false;
	}
	for ( int i = 0; i < q3converter::MapCount( ); ++i ) {
		const q3converter::mapEntry_t &map = q3converter::MapEntry( i );
		if ( !idStr::Cmpn( map.id, "jk2/", 4 ) && q3converter::FindMap( map.id, "sp", false ) && pit->name != map.id &&
			 outcastSetup.name != map.id && child != &map ) {
			common->Warning( "JKX unsupported Outcast campaign recipe %s", map.id );
			return false;
		}
	}
	outcastRecipe_t scenes[ 2 ];
	if ( !scenes[ 0 ].Read( outcastSetup, true ) || !scenes[ 1 ].Read( *pit, false ) ) {
		common->Warning( "JKX incomplete Outcast campaign recipes" );
		return false;
	}
	// The installer prefix includes Pit's actors, HUD and saber samples.
	if ( !RunExportRows( outcastSetup, 0, scenes[ 0 ].first, scenes[ 0 ].restart, base, output ) ) {
		return false;
	}
	for ( const outcastRecipe_t &scene : scenes ) {
		if ( !output.SelectScene( scene.recipe->name ) ||
			 !RunExportRows( *scene.recipe, scene.first, scene.restart, scene.restart, base, output ) ) {
			common->Warning( "JKX failed to export campaign scene %s", scene.recipe->name.c_str( ) );
			return false;
		}
	}
	return output.SelectScene( NULL ) && CheckRecipeOutputs( outcastSetup, output ) &&
		   CheckRecipeOutputs( *pit, output );
}

// The on-demand recipes are complete standalone exports. For installation,
// keep their actual command rows and split at the authored dependency edges.
bool AcademyCommand( const idStrList &row, const char *task, bool campaign ) {
	return row.Num( ) >= 7 && row[ 0 ] == "command" && row[ 1 ] == "jkxQ3Convert" && row[ 2 ] == "--title" &&
		   row[ 3 ] == "jk3" && row[ 4 ] == ( campaign ? "campaign-assets" : "--namespace" ) &&
		   row[ 5 ] == ( campaign ? "@retail@" : "jk3" ) && row[ 6 ] == task;
}

struct academyRecipe_t {
	const Recipe *recipe  = NULL;
	int			  first	  = -1;
	int			  tail	  = -1;
	int			  restart = -1;

	bool Read( const q3converter::mapEntry_t &map, bool followup ) {
		recipe = Lookup( map.id );
		if ( !recipe ) {
			return false;
		}
		const idList<idStrList> &rows = recipe->commands;
		const char				*stem = map.id + 4;
		for ( int i = 0; i < rows.Num( ); ++i ) {
			const idStrList &row = rows[ i ];
			if ( row[ 0 ] == "restart" ) {
				restart = i;
				break;
			}
			if ( AcademyCommand( row, "movies", true ) ) {
				if ( first >= 0 || row.Num( ) != 8 || row[ 7 ] != stem ) {
					return false;
				}
				first = i + 1;
			}
		}
		tail = restart - 3;
		if ( first < 0 || tail <= first + 1 ) {
			return false;
		}
		int i = first;
		if ( followup ) {
			const idStrList &grid = rows[ i++ ];
			if ( !AcademyCommand( grid, "sight-grid", false ) || grid.Num( ) != 9 || grid[ 7 ] != "@bsp@" ||
				 grid[ 8 ] != stem ) {
				return false;
			}
		}
		const idStrList &scene = rows[ i++ ];
		if ( !AcademyCommand( scene, "scene", false ) || scene.Num( ) < 11 || scene[ 7 ] != "@bsp@" ||
			 scene[ 8 ] != "0" || scene[ 9 ] != stem || scene[ 10 ] != "@retail@" ) {
			return false;
		}
		const idStrList &link = rows[ tail - 1 ];
		if ( !AcademyCommand( link, followup ? "captions" : "link-scene", true ) || link.Num( ) < 8 ||
			 link[ 7 ] != stem || ( followup ? i != tail - 1 : i >= tail - 1 ) || link.Num( ) != 8 + tail - 1 - i ) {
			return false;
		}
		for ( int j = 8; j < link.Num( ); ++j ) {
			const idStrList &callback = rows[ i++ ];
			if ( !AcademyCommand( callback, "icarus-translate", false ) || callback.Num( ) != 11 ||
				 callback[ 9 ] != link[ j ] || callback[ 10 ] != "actor-spawn" ) {
				return false;
			}
		}
		const idStrList &voice		= rows[ tail ];
		const idStrList &jobs		= rows[ tail + 1 ];
		const idStrList &vegetation = rows[ tail + 2 ];
		return AcademyCommand( voice, "voice", true ) && voice.Num( ) == 9 && voice[ 7 ] == "jaden_fmle" &&
			   voice[ 8 ] == stem && jobs[ 0 ] == "jobs" && jobs[ 1 ] == "jobs/voice.txt" &&
			   AcademyCommand( vegetation, "vegetation", true ) && vegetation.Num( ) == 8 && vegetation[ 7 ] == stem;
	}

	bool Run( int begin, int end, const char *base, q3converter::campaignOutput_t &output ) const {
		return RunExportRows( *recipe, begin, end, restart, base, output, begin == tail );
	}
};
} // namespace

bool ExportRecipe( const char *name, const char *base, q3converter::campaignOutput_t &output ) {
	const Recipe *recipe = Lookup( name );
	if ( !recipe || !RunCommands( *recipe, "", 0, base, &output ) ) {
		common->Warning( "JKX failed to export catalog recipe %s", name );
		return false;
	}
	return CheckRecipeOutputs( *recipe, output );
}

bool ExportCampaign( const char *title, const char *base, q3converter::campaignOutput_t &output ) {
	if ( !title || !base || !*base ) {
		return false;
	}
	if ( !idStr::Cmp( title, "jk2" ) ) {
		return ExportOutcast( base, output );
	}
	if ( idStr::Cmp( title, "jk3" ) ) {
		return false;
	}
	academyRecipe_t followup;
	academyRecipe_t opening;
	for ( int i = 0; i < q3converter::MapCount( ); ++i ) {
		const q3converter::mapEntry_t &map = q3converter::MapEntry( i );
		if ( idStr::Cmpn( map.id, "jk3/", 4 ) || !q3converter::FindMap( map.id, "sp", false ) ) {
			continue;
		}
		const bool extra = !idStr::Cmp( map.id, "jk3/yavin1b" );
		if ( ( !extra && idStr::Cmp( map.id, "jk3/yavin1" ) ) || !( extra ? followup : opening ).Read( map, extra ) ) {
			common->Warning( "JKX unsupported or incomplete Academy recipe %s", map.id );
			return false;
		}
	}
	if ( !followup.recipe || !opening.recipe ) {
		common->Warning( "JKX Academy campaign requires both Yavin recipes" );
		return false;
	}
	// The follow-up's base jobs include the opening cast plus its own actors and ja03.
	if ( !followup.Run( 0, followup.first, base, output ) ) {
		return false;
	}
	const academyRecipe_t *scenes[] = { &followup, &opening };
	for ( const academyRecipe_t *scene : scenes ) {
		if ( !output.SelectScene( scene->recipe->name ) || !scene->Run( scene->first, scene->tail, base, output ) ) {
			common->Warning( "JKX failed to export campaign scene %s", scene->recipe->name.c_str( ) );
			return false;
		}
	}
	return output.SelectScene( NULL ) && followup.Run( followup.tail, followup.restart, base, output ) &&
		   CheckRecipeOutputs( *followup.recipe, output ) && CheckRecipeOutputs( *opening.recipe, output );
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
