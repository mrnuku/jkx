#include "../../idlib/precompiled.h"
#include "MapCache.h"
#ifdef JKX_SETUP
#include "Setup.h"
#include "../q3converter/Q3Convert.h"
#include "../q3converter/Q3MapList.h"
#include "../q3converter/Q3SourceIndex.h"
#include "../../idlib/CryptoHash.h"
#include "../../framework/GameDirPolicy.h"
#include <SDL3/SDL.h>


void MountConvertedContent( const char *path );

namespace jkxSetup {
#include "Lighting.inl"

namespace {
struct Recipe {
	idStr			  name;
	idStr			  key;
	idStrList		  requirements;
	idList<idStrList> commands;
};

idList<Recipe> catalog;
idStrList	   mounted;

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
	idToken		   t;
	while ( lexer.ReadToken( &t ) ) {
		Recipe r;
		if ( t != "map" || !lexer.ReadToken( &t ) || ( t.Icmpn( "jk2/", 4 ) && t.Icmpn( "jk3/", 4 ) ) ||
			 !idGameDirPolicy::IsPortableSegment( t.c_str( ) + 4 ) ) {
			return false;
		}
		const q3converter::mapEntry_t *map = q3converter::FindMap( t, "sp", false );
		if ( !map || map->derived || !idStr::Cmpn( map->options, "standalone_", 11 ) ) {
			common->Warning( "JKX: no on-demand release recipe for %s", t.c_str( ) );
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
		parsed.Append( r );
	}
	if ( lexer.HadError( ) ) {
		return false;
	}
	catalog = parsed;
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

bool Complete( const Recipe &r, const idStr &dir ) {
	for ( int i = 0; i < r.requirements.Num( ); ++i ) {
		if ( !Regular( dir + "/jkx/" + r.requirements[ i ] ) ) {
			common->Warning( "JKX missing %s", r.requirements[ i ].c_str( ) );
			return false;
		}
	}
	return !Regular( dir + "/jkx/maps/" + r.name + ".lin" );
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

bool Validate( const Recipe &r, const idStr &dir, idStrList &declarations ) {
	size_t len;
	char  *bytes = static_cast<char *>( SDL_LoadFile( dir + "/manifest", &len ) );
	if ( !bytes ) {
		return false;
	}
	idStr text = bytes;
	SDL_free( bytes );
	if ( !Complete( r, dir ) ) {
		return false;
	}
	idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_NOFATALERRORS | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
	lexer.LoadMemory( text, text.Length( ), "manifest" );
	idToken hash;
	if ( !lexer.ReadToken( &hash ) || hash != r.key ) {
		return false;
	}
	idToken key;
	int		checked = 0;
	while ( lexer.ReadToken( &hash ) ) {
		if ( hash == "complete" ) {
			return lexer.ReadTokenOnLine( &key ) && key == r.key && !lexer.ReadToken( &hash ) && !lexer.HadError( ) &&
				   checked >= r.requirements.Num( );
		}
		if ( !lexer.ReadTokenOnLine( &key ) || !Safe( key ) || hash != Digest( dir + "/jkx/" + key ) ) {
			return false;
		}
		if ( key.CheckExtension( ".def" ) || key.CheckExtension( ".mtr" ) || key.CheckExtension( ".sndshd" ) ||
			 key.CheckExtension( ".skin" ) || key.CheckExtension( ".fx" ) || key.CheckExtension( ".lipsync" ) ) {
			declarations.Append( key );
		}
		++checked;
	}
	return false;
}

bool Extract( const Recipe &r, const idStr &root, const idStr &path ) {
	const q3converter::mapEntry_t *map = q3converter::FindMap( r.name, "sp", false );
	if ( !map || map->derived ) {
		return false;
	}
	q3converter::sourceIndex_t	  index;
	q3converter::assetReference_t reference;
	const idStrList				  mods;
	idList<byte>				  bytes;
	return index.Open( root, !r.name.Icmpn( "jk3/", 4 ), mods, q3converter::bspSettings_t( ) ) &&
		   index.Assets( ).Find( map->source, reference ) && index.Assets( ).Read( reference, bytes ) &&
		   SDL_SaveFile( path, bytes.Ptr( ), bytes.Num( ) );
}
} // namespace

bool Promote( ) {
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
bool RunStage( const Recipe &r, const idStr &dir, int phase ) {
	size_t len;
	char  *folder = static_cast<char *>( SDL_LoadFile( dir + "/source", &len ) );
	if ( !folder ) {
		return false;
	}
	idStr retail = folder;
	SDL_free( folder );
	idStr bsp = dir + "/" + r.name.Mid( 4, r.name.Length( ) - 4 ) + ".bsp";
	if ( !phase && !Extract( r, retail, bsp ) ) {
		return false;
	}
	int current = 0;
	for ( int i = 0; i < r.commands.Num( ); ++i ) {
		const idStrList &row = r.commands[ i ];
		if ( row[ 0 ] == "restart" ) {
			++current;
			continue;
		}
		if ( current != phase ) {
			continue;
		}
		SDL_SaveFile( dir + "/progress", &i, sizeof( i ) );
		if ( row[ 0 ] == "jobs" ) {
			if ( !q3converter::RunJobs( row[ 1 ], retail ) ) {
				return false;
			}
			continue;
		}
		idCmdArgs args;
		for ( int j = 1; j < row.Num( ); ++j ) {
			idStr arg = row[ j ];
			arg.Replace( "@retail@", retail );
			arg.Replace( "@pending@", dir );
			arg.Replace( "@bsp@", bsp );
			args.AppendArg( arg );
			if ( args.Argc( ) != j || arg.Cmp( args.Argv( j - 1 ) ) ) {
				return false;
			}
		}
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, args );
		if ( !Promote( ) ) {
			return false;
		}
	}
	if ( current == phase ) {
		if ( !Complete( r, dir ) ) {
			return false;
		}
		SDL_RemovePath( bsp );
	}
	return phase <= current;
}

void Worker( const idCmdArgs &args ) {
	if ( !cvarSystem->GetCVarBool( "jkx_worker" ) || !cvarSystem->GetCVarBool( "r_hiddenWindow" ) ||
		 args.Argc( ) != 3 ) {
		return;
	}
	const Recipe *r	  = Lookup( args.Argv( 1 ) );
	idStr		  dir = cvarSystem->GetCVarString( "fs_savepath" );
	dir.BackSlashesToSlashes( );
	if ( !r || dir.Find( "/pending-" ) < 0 || !Regular( dir + "/source" ) ) {
		return;
	}
	const int phase = atoi( args.Argv( 2 ) );
	if ( phase == -1 ) {
		if ( !Regular( dir + "/jkx/maps/" + r->name + ".lightgridpack" ) ) {
			return;
		}
	} else if ( phase < 0 || !RunStage( *r, dir, phase ) ) {
		common->Warning( "JKX worker failed on %s phase %d", args.Argv( 1 ), phase );
		return;
	}
	SDL_SaveFile( dir + va( "/done-%d", phase ), r->key.c_str( ), r->key.Length( ) );
}

bool Launch( const Recipe &r, const idStr &dir, int phase ) {
	idStr		number	= va( "%d", phase );
	idStr		receipt = dir + "/done-" + number;
	idStr		map		= r.name;
	const char *args[]	= { Sys_EXEPath( ),
							"+set",
							"fs_game",
							"jkx",
							"+set",
							"fs_basepath",
							Active( )->quake4.c_str( ),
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
							dir.c_str( ),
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
							"gl",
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
							"+jkxBuildPhase",
							map.c_str( ),
							number.c_str( ),
							"+quit",
							nullptr };
	const char *launch[ sizeof( args ) / sizeof( args[ 0 ] ) + 64 ];
	int			argc = 0;
	while ( args[ argc ] && idStr::Cmp( args[ argc ], "+jkxBuildPhase" ) ) {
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
	while ( !SDL_WaitProcess( child, false, &code ) ) {
		size_t len;
		void  *data = SDL_LoadFile( dir + "/progress", &len );
		int	   step = 0;
		if ( data && len == sizeof( step ) ) {
			memcpy( &step, data, len );
		}
		SDL_free( data );
		if ( !Progress( step, phase < 0 ? 0 : r.commands.Num( ) ) ) {
			cancelled = true;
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

bool Build( const Recipe &r, const idStr &dir ) {
	const char *title  = r.name.Icmpn( "jk2/", 4 ) == 0 ? "jk2" : "jk3";
	idStr		folder = r.name.Icmpn( "jk2/", 4 ) == 0 ? Active( )->outcast : Active( )->academy;
	if ( !folder.Length( ) || !ValidSource( folder, !idStr::Icmp( title, "jk3" ) ) ) {
		if ( cvarSystem->GetCVarBool( "r_hiddenWindow" ) || !Repair( title ) ) {
			return false;
		}
		folder = r.name.Icmpn( "jk2/", 4 ) == 0 ? Active( )->outcast : Active( )->academy;
	}
	if ( !SDL_CreateDirectory( dir + "/jkx" ) || !SDL_SaveFile( dir + "/source", folder.c_str( ), folder.Length( ) ) ) {
		return false;
	}
	int count = 1;
	for ( int i = 0; i < r.commands.Num( ); ++i ) {
		if ( r.commands[ i ][ 0 ] == "restart" ) {
			++count;
		}
	}
	if ( !BeginProgress( r.name, false ) ) {
		return false;
	}
	bool ok = true;
	for ( int i = 0; i < count && ok; ++i ) {
		ok = Launch( r, dir, i );
	}
	EndProgress( );
	if ( !ok || !Complete( r, dir ) || !InstallGrid( r.name, dir ) ) {
		return false;
	}
	if ( !Regular( dir + "/jkx/maps/" + r.name + ".lightgridpack" ) && !cvarSystem->GetCVarBool( "r_hiddenWindow" ) &&
		 AskBake( r.name ) ) {
		if ( !BeginProgress( r.name, true ) ) {
			return false;
		}
		ok = Launch( r, dir, -1 );
		EndProgress( );
		if ( !ok || !Regular( dir + "/jkx/maps/" + r.name + ".lightgridpack" ) ) {
			return false;
		}
	}
	SDL_RemovePath( dir + "/source" );
	return Publish( r, dir );
}

void Precompute( const idCmdArgs &args ) {
	if ( !Active( ) || args.Argc( ) != 2 || !Lookup( args.Argv( 1 ) ) ) {
		common->Printf( "Use jkxPrepareMap <catalog name> from a configured installation\n" );
		return;
	}
	if ( Prepare( args.Argv( 1 ) ) ) {
		common->Printf( "JKX prepared %s\n", args.Argv( 1 ) );
	}
}

void Maps( const idCmdArgs & ) {
	if ( !Active( ) || !LoadCatalog( ) ) {
		return;
	}
	idStrList choices;
	for ( int i = 0; i < catalog.Num( ); ++i ) {
		const idStr &name = catalog[ i ].name;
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

bool Prepare( const char *name ) {
	if ( !Active( ) ) {
		return true;
	}
	if ( !LoadCatalog( ) ) {
		common->Warning( "JKX catalog unavailable" );
		return false;
	}
	const Recipe *r = Lookup( name );
	if ( !r ) {
		return true;
	}
	const idStr root = Root( );
	const idStr dir	 = root + "maps/" + r->key;
	if ( mounted.FindIndex( dir ) >= 0 && fileSystem->ReadFile( "maps/" + r->name + ".map", nullptr ) > 0 ) {
		return true;
	}
	idStrList declarations;
	if ( !Validate( *r, dir, declarations ) ) {
		const idStr	 pending = root + va( "pending-%llu", static_cast<unsigned long long>( SDL_GetTicksNS( ) ) );
		SDL_PathInfo info;
		if ( SDL_GetPathInfo( pending, &info ) || !Build( *r, pending ) ) {
			common->Warning( "JKX preparation failed for %s. See %s/jkx/logs/prepare.log", name, pending.c_str( ) );
			return false;
		}
		declarations.Clear( );
		if ( !Validate( *r, pending, declarations ) || !SDL_CreateDirectory( root + "maps" ) ) {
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
	mounted.Append( dir );
	return true;
}

void RegisterCommands( ) {
	cmdSystem->AddCommand( "jkxMaps", Maps, CMD_FL_SYSTEM, "select a game map" );
	cmdSystem->AddCommand( "jkxPrepareMap", Precompute, CMD_FL_TOOL, "prepare a map in advance" );
	cmdSystem->AddCommand( "jkxBuildPhase", Worker, CMD_FL_TOOL, "internal map preparation" );
}
} // namespace jkxSetup
#endif
