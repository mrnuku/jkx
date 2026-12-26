#include "../../idlib/precompiled.h"
#include "Setup.h"
#include "MapCache.h"

#if defined( USE_SDL3 ) && !defined( ID_DEDICATED )
#include "../../framework/Unzip.h"
#include "../../framework/DurableFile.h"
#include "../q3converter/Q3SourceIndex.h"
#include "../../sys/FolderPolicy.h"
#include <SDL3/SDL.h>

int Com_GetNumStartupCommandLines( );

namespace jkxSetup {
namespace {
Settings settings;
idStr	 root;
bool	 managed = false;

idStr Join( const idStr &parent, const char *leaf ) {
	idStr path = parent;
	path.AppendPath( leaf );
	return path;
}

bool Automatic( ) {
	if ( Com_GetNumStartupCommandLines( ) != 0 ) {
		return false;
	}
	idStr executable = Sys_EXEPath( );
	idStr name;
	executable.ExtractFileBase( name );
	if ( name.Icmp( "jkx" ) ) {
		return false;
	}
	const idStr	 catalog = Join( executable.StripFilename( ), "jkx/catalog.cfg" );
	SDL_PathInfo info;
	return SDL_GetPathInfo( catalog.c_str( ), &info ) && info.type == SDL_PATHTYPE_FILE;
}

bool Archive( const idStr &path, const char *entry = nullptr ) {
	unzFile file = unzOpen( path.c_str( ) );
	if ( !file ) {
		return false;
	}
	const bool valid = unzGoToFirstFile( file ) == UNZ_OK && ( !entry || unzLocateFile( file, entry, 2 ) == UNZ_OK );
	unzClose( file );
	return valid;
}

bool FindBase( idStr &folder, bool academy ) {
	if ( !openq4::folder_policy::IsSafeAbsoluteOSPath( folder.c_str( ) ) ) {
		return false;
	}
	folder.BackSlashesToSlashes( );
	const char *map		   = academy ? "maps/yavin1.bsp" : "maps/kejim_post.bsp";
	const char *suffixes[] = { "", "base", "GameData/base", "gamedata/base" };
	for ( const char *suffix : suffixes ) {
		const idStr base = Join( folder, suffix );
		idStrList	names;
		if ( q3converter::RetailArchives( base, academy, names, true ) && Archive( Join( base, names[ 0 ] ), map ) &&
			 Archive( Join( base, names[ 1 ] ) ) && Archive( Join( base, names[ 2 ] ) ) &&
			 Archive( Join( base, names[ 3 ] ) ) ) {
			folder = base;
			return true;
		}
	}
	return false;
}

void ProbeSteam( const char *parent, const char *subdirectory = "" ) {
	if ( !openq4::folder_policy::IsSafeAbsoluteOSPath( parent ) ) {
		return;
	}
	idStr library = parent;
	library.BackSlashesToSlashes( );
	library.AppendPath( subdirectory );
	library.AppendPath( "steamapps/common" );
	if ( !SDL_GetPathInfo( library.c_str( ), nullptr ) ) {
		return;
	}
	if ( settings.quake4.IsEmpty( ) && Archive( Join( library, "Quake 4/q4base/pak001.pk4" ) ) ) {
		settings.quake4 = Join( library, "Quake 4" );
	}
	if ( settings.outcast.IsEmpty( ) ) {
		idStr folder = Join( library, "Jedi Outcast" );
		if ( FindBase( folder, false ) ) {
			settings.outcast = folder;
		}
	}
	if ( settings.academy.IsEmpty( ) ) {
		idStr folder = Join( library, "Jedi Academy" );
		if ( FindBase( folder, true ) ) {
			settings.academy = folder;
		}
	}
}

void DiscoverSteam( ) {
	ProbeSteam( SDL_getenv( "OPENQ4_STEAM_LIBRARY" ) );
	ProbeSteam( SDL_getenv( "OPENQ4_STEAM_ROOT" ) );
	ProbeSteam( SDL_getenv( "STEAM_COMPAT_CLIENT_INSTALL_PATH" ) );
#if defined( _WIN32 )
	ProbeSteam( SDL_getenv( "ProgramFiles(x86)" ), "Steam" );
	ProbeSteam( SDL_getenv( "ProgramFiles" ), "Steam" );
	ProbeSteam( SDL_getenv( "LOCALAPPDATA" ), "Steam" );
#elif defined( __APPLE__ )
	ProbeSteam( SDL_GetUserFolder( SDL_FOLDER_HOME ), "Library/Application Support/Steam" );
#else
	const char *home = SDL_GetUserFolder( SDL_FOLDER_HOME );
	ProbeSteam( SDL_getenv( "XDG_DATA_HOME" ), "Steam" );
	ProbeSteam( home, ".local/share/Steam" );
	ProbeSteam( home, ".steam/steam" );
	ProbeSteam( home, ".steam/root" );
	ProbeSteam( home, ".var/app/com.valvesoftware.Steam/.local/share/Steam" );
#endif
}

const char *Validate( Settings &candidate, bool sources = true ) {
	if ( !openq4::folder_policy::IsSafeAbsoluteOSPath( candidate.quake4.c_str( ) ) ) {
		return SetupError( BAD_QUAKE );
	}
	idStr base = candidate.quake4;
	base.BackSlashesToSlashes( );
	base.StripTrailing( '/' );
	idStr leaf;
	base.ExtractFileName( leaf );
	if ( !leaf.Icmp( "q4base" ) ) {
		base.StripFilename( );
	}
	if ( !Archive( Join( base, "q4base/pak001.pk4" ) ) ) {
		return SetupError( BAD_QUAKE );
	}
	candidate.quake4 = base;
	if ( candidate.outcast.IsEmpty( ) && candidate.academy.IsEmpty( ) ) {
		return SetupError( NO_JEDI );
	}
	if ( sources && !candidate.outcast.IsEmpty( ) && !FindBase( candidate.outcast, false ) ) {
		return SetupError( BAD_OUTCAST );
	}
	if ( sources && !candidate.academy.IsEmpty( ) && !FindBase( candidate.academy, true ) ) {
		return SetupError( BAD_ACADEMY );
	}
	return nullptr;
}

// This file is data only. Never feed player paths to the command buffer.
bool Parse( const char *data, int length, Settings &result ) {
	idLexer lexer( data, length, "setup.cfg",
				   LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT | LEXFL_NOERRORS | LEXFL_NOWARNINGS );
	idToken token;
	if ( !lexer.ExpectTokenString( "setup1" ) ) {
		return false;
	}
	idStr *fields[] = { &result.quake4, &result.outcast,  &result.academy,
						&result.model,	&result.schedule, &result.preset };
	for ( idStr *field : fields ) {
		if ( !lexer.ReadToken( &token ) || token.type != TT_STRING ) {
			return false;
		}
		*field = token;
	}
	return !lexer.ReadToken( &token ) && !lexer.HadError( ) && ValidChoices( result );
}

bool Load( const idStr &path ) {
	size_t	   length = 0;
	char	  *data	  = static_cast<char *>( SDL_LoadFile( path.c_str( ), &length ) );
	Settings   candidate;
	const bool parsed = data && length < 65536 && Parse( data, static_cast<int>( length ), candidate );
	SDL_free( data );
	if ( parsed ) {
		settings = candidate;
	}
	return parsed;
}

// Only the installer index identifies managed scene packs. A loose export
// or an unavailable retail source must not trigger repair on an offline launch.
bool LegacyScenePacks( const idStr &path ) {
	SDL_PathInfo info;
	if ( !SDL_GetPathInfo( path, &info ) || info.type != SDL_PATHTYPE_FILE || info.size <= 0 || info.size >= 8192 ) {
		return false;
	}
	size_t length = 0;
	char  *bytes  = static_cast<char *>( SDL_LoadFile( path, &length ) );
	if ( !bytes || length != size_t( info.size ) ) {
		SDL_free( bytes );
		return false;
	}
	idStr text = bytes;
	SDL_free( bytes );
	idLexer lexer( LEXFL_NOFATALERRORS | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT );
	if ( !lexer.LoadMemory( text, text.Length( ), "installation.cfg" ) || !lexer.CheckTokenString( "jkxMedia" ) ||
		 !lexer.CheckTokenString( "2" ) ) {
		return false;
	}
	idToken token;
	while ( lexer.ReadToken( &token ) && token == "pack" && lexer.ReadTokenOnLine( &token ) ) {
		if ( token.CheckExtension( ".pk4" ) && ( !token.Cmpn( "maps_jk2_", 9 ) || !token.Cmpn( "maps_jk3_", 9 ) ) ) {
			return true;
		}
		lexer.SkipRestOfLine( );
	}
	return false;
}

bool Save( const idStr &path, const Settings &candidate ) {
	idStr		 data	  = "setup1\n";
	const idStr *fields[] = { &candidate.quake4, &candidate.outcast,  &candidate.academy,
							  &candidate.model,	 &candidate.schedule, &candidate.preset };
	for ( const idStr *field : fields ) {
		if ( field->Find( '"' ) >= 0 || field->Find( '\n' ) >= 0 || field->Find( '\r' ) >= 0 ) {
			return false;
		}
		data += "\"";
		data += *field;
		data += "\"\n";
	}
	return openq4::DurableReplaceExact( path, data.c_str( ), data.Length( ) );
}
} // namespace

bool ValidSource( idStr &folder, bool academy ) {
	return FindBase( folder, academy );
}

const Settings *Active( ) {
	return managed ? &settings : nullptr;
}

const char *Root( ) {
	return root.c_str( );
}

bool Repair( const char *title ) {
	if ( !managed || !title || ( idStr::Icmp( title, "jk2" ) && idStr::Icmp( title, "jk3" ) ) ) {
		return false;
	}
	const bool academy	 = !idStr::Icmp( title, "jk3" );
	Settings   candidate = settings;
	idStr	  &folder	 = academy ? candidate.academy : candidate.outcast;
	while ( LocateSource( folder, academy ) ) {
		if ( !FindBase( folder, academy ) ) {
			continue;
		}
		if ( !Save( Join( root, "setup.cfg" ), candidate ) ) {
			SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, "JKX", SetupError( SAVE_FAILED ), nullptr );
			return false;
		}
		settings = candidate;
		return true;
	}
	return false;
}

void Startup( ) {
	if ( cvarSystem->GetCVarBool( "jkx_worker" ) ) {
		return;
	}
	const bool requested  = cvarSystem->GetCVarBool( "jkx_setup" );
	const bool unattended = cvarSystem->GetCVarBool( "r_hiddenWindow" ) && cvarSystem->GetCVarBool( "jkx_configured" );
	if ( !requested && !unattended && !Automatic( ) ) {
		return;
	}
	if ( unattended ) {
		root = cvarSystem->GetCVarString( "fs_savepath" );
		if ( !openq4::folder_policy::IsSafeAbsoluteOSPath( root ) ) {
			Sys_Quit( );
			return;
		}
		root.AppendPath( "setup/" );
		root.StripTrailing( '/' );
		root += "/";
	} else {
		char *directory = SDL_GetPrefPath( "", "JKX" );
		if ( !directory ) {
			SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, "JKX", SDL_GetError( ), nullptr );
			Sys_Quit( );
			return;
		}
		root = directory;
		SDL_free( directory );
	}
	root.BackSlashesToSlashes( );
	// Serialize the entire selection, including setup.cfg. Each title also
	// holds the converter's publication lease during its own transaction.
	const idStr				 installer = Join( root, "installer" );
	const idStr				 intent	   = Join( installer, "selection.pending" );
	const idStr				 products  = Join( root, "content/jkx" );
	openq4::DurableFileLease selection;
	openq4::DurableFileLease publication;
	if ( !SDL_CreateDirectory( installer ) || !SDL_CreateDirectory( products ) ||
		 !selection.TryAcquire( Join( installer, "setup.lock" ) ) ||
		 !publication.TryAcquire( Join( products, "jkx-publish.lock" ) ) ) {
		if ( !unattended ) {
			SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, "JKX", SetupError( INSTALL_FAILED ), nullptr );
		}
		common->Warning( "JKX cannot acquire setup and publication locks" );
		Sys_Quit( );
		return;
	}
	const bool interrupted =
		openq4::DurableStatusExact( intent ) != openq4::DurableReadResult::Missing ||
		openq4::DurableStatusExact( Join( products, "jkx-publish.journal" ) ) != openq4::DurableReadResult::Missing;
	const idStr index		 = Join( products, "installation.cfg" );
	const bool	firstInstall = !unattended && !SDL_GetPathInfo( index, NULL );
	const bool	repair		 = !firstInstall && LegacyScenePacks( index );
	publication.Release( );
	const idStr path  = Join( root, "setup.cfg" );
	settings.model	  = "auto";
	settings.schedule = "background";
	settings.preset	  = "gameplay";
	const bool loaded = Load( path );
	if ( !unattended && !loaded && !SDL_GetPathInfo( path.c_str( ), nullptr ) ) {
		DiscoverSteam( );
	}
	const char *error = loaded ? Validate( settings, false ) : nullptr;
	if ( unattended && ( !loaded || error ) ) {
		common->Warning( "JKX missing or invalid setup profile %s", path.c_str( ) );
		Sys_Quit( );
		return;
	}
	if ( repair ) {
		common->Warning( "JKX installed scene packages require repair. Run setup again." );
	}
	if ( requested || !loaded || error || firstInstall || interrupted || ( repair && !unattended ) ) {
		do {
			if ( !unattended && !ShowSetup( settings, error ) ) {
				Sys_Quit( );
				return;
			}
			error = Validate( settings );
			bool cancelled = false;
			// A worker can be killed between title commits. Keep this marker
			// until both the selected packages and the settings are durable.
			if ( !error && !openq4::DurableReplaceExact( intent, "setup1\n", 7 ) ) {
				error = SetupError( SAVE_FAILED );
			}
			if ( !error && !InstallSelection( settings, cancelled ) ) {
				if ( cancelled ) {
					Sys_Quit( );
					return;
				}
				error = SetupError( INSTALL_FAILED );
			}
			if ( !error && !unattended && !Save( path, settings ) ) {
				error = SetupError( SAVE_FAILED );
			}
			if ( !error && !openq4::DurableRemoveExact( intent ) ) {
				error = SetupError( SAVE_FAILED );
			}
			if ( error && unattended ) {
				common->Warning( "JKX setup failed: %s", error );
				Sys_Quit( );
				return;
			}
		} while ( error );
	}
	if ( unattended ) {
		managed = true;
		return;
	}
	cvarSystem->SetCVarBool( "jkx_configured", true );
	const idStr profile = Join( root, "player" );
	const idStr content = Join( root, "content" );
	cvarSystem->SetCVarString( "fs_basepath", settings.quake4.c_str( ) );
	cvarSystem->SetCVarString( "fs_homepath", profile.c_str( ) );
	cvarSystem->SetCVarString( "fs_savepath", profile.c_str( ) );
	cvarSystem->SetCVarString( "fs_devpath", profile.c_str( ) );
	cvarSystem->SetCVarString( "fs_cachepath", content.c_str( ) );
	cvarSystem->SetCVarString( "fs_game", "jkx" );
	managed = true;
}

} // namespace jkxSetup
#endif
