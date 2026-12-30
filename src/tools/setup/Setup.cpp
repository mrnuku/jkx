// Copyright (C) 2026 JKX
#include "../../idlib/precompiled.h"
#include "Setup.h"
#include "MapCache.h"
#include "../upscale/Upscale.h"
#include "LoadingProgress.h"

#if defined( USE_SDL3 ) && !defined( ID_DEDICATED )
#include "../../framework/Unzip.h"
#include "../../framework/VerifiedContent.h"
#include "../q3converter/Q3MapList.h"
#include "../../framework/DurableFile.h"
#include "../q3converter/Q3SourceIndex.h"
#include "../../sys/FolderPolicy.h"
#include <SDL3/SDL.h>

bool Common_HasStartupVariable( const char *match );

namespace jkxSetup {
namespace {
Settings settings;
idStr	 root;
idStr	 installRoot;
bool	 managed = false;
// Publish the verified SP subset to the game DLL without exposing setup workers
// or inferring an installation from the command-line jkx_configured switch.
idCVar campaignMaps( "jkx_managedCampaignMaps", "", CVAR_SYSTEM | CVAR_ROM,
					 "Installed JKX campaign destinations eligible for first-use preparation" );

void PublishCampaignMaps( ) {
	idStr ids = "|";
	for ( int i = 0; i < q3converter::MapCount( ); ++i ) {
		const char *id = q3converter::MapEntry( i ).id;
		if ( ( !settings.outcast.IsEmpty( ) && !idStr::Cmpn( id, "jk2/", 4 ) ) ||
			 ( !settings.academy.IsEmpty( ) && !idStr::Cmpn( id, "jk3/", 4 ) ) ) {
			if ( q3converter::FindInstalledMap( id ) && q3converter::FindMap( id, "sp", true ) ) {
				ids += id;
				ids += "|";
			}
		}
	}
	campaignMaps.SetString( ids );
}

idStr Join( const idStr &parent, const char *leaf ) {
	idStr path = parent;
	path.AppendPath( leaf );
	return path;
}

#include "Verification.inl"

bool ProbeDirectory( const idStr &directory ) {
	if ( !SDL_CreateDirectory( directory ) ) {
		return false;
	}
	const idStr probe = Join( directory, va( ".jkx-write-%llu", static_cast<unsigned long long>( SDL_GetTicksNS( ) ) ) );
	return openq4::DurableCreateExact( probe, "1", 1 ) && openq4::DurableRemoveExact( probe );
}

void VerificationLog( const idStr &installer, const Verification &check, bool passed ) {
	idStr result;
	if ( passed ) {
		result = va( "JKX verification passed: %d cached, %d hashed\n", check.cached,
					 check.packages.GetNumKeyVals( ) - check.cached );
	} else {
		result = "JKX verification failed: " + check.problem;
	}
	common->Printf( "%s", result.c_str( ) );
	// The normal log file cannot be opened through the VFS this early.
	openq4::DurableReplaceExact( Join( installer, "verification.log" ), result, result.Length( ) );
}

bool Automatic( ) {
	// Render settings, verification switches and +map are ordinary packaged
	// launches. Explicit developer filesystem roots remain independent.
	if ( cvarSystem->GetCVarBool( "r_hiddenWindow" ) || Common_HasStartupVariable( "fs_basepath" ) ||
		 Common_HasStartupVariable( "fs_savepath" ) || Common_HasStartupVariable( "fs_cachepath" ) ||
		 Common_HasStartupVariable( "fs_homepath" ) || Common_HasStartupVariable( "fs_devpath" ) ) {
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

const char *Validate( Settings &candidate, int sources ) {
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
	if ( ( sources & 1 ) && !candidate.outcast.IsEmpty( ) && !FindBase( candidate.outcast, false ) ) {
		return SetupError( BAD_OUTCAST );
	}
	if ( ( sources & 2 ) && !candidate.academy.IsEmpty( ) && !FindBase( candidate.academy, true ) ) {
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

const char *InstallRoot( ) {
	return installRoot.c_str( );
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

// Conversion runs before VFS startup. Only now are the selected packs,
// renderer image readers and compiled map cache available to the parent.
void PrepareSelection( ) {
	if ( !managed || !settings.prepare ) {
		return;
	}
	settings.prepare	= false;
	const bool	academy = settings.opener == "jk3";
	const char *map		= academy ? "jk3/yavin1" : "jk2/kejim_post";
	if ( !Common_HasStartupVariable( "ui_jediHome" ) ) {
		cvarSystem->SetCVarString( "ui_jediHome", academy ? "jk3sp" : "jk2sp" );
	}
	SetLoadingPresenter( map, ShowLoadingProgress );
	if ( !Prepare( map ) ) {
		common->Warning( "JKX preparation cancelled or failed for %s. Retry on map entry.", map );
		SetLoadingPresenter( nullptr, nullptr );
		CloseLoadingProgress( );
		StartInstallSteps( 0 );
		return;
	}
	CompleteInstallStep( );
#ifdef JKX_NCNN
	if ( settings.shared == "yes" && settings.model != "original" && BeginSharedProgress( ) ) {
		if ( jkxUpscale::PrepareShared( settings.model, SelectedTitles( settings ), Progress ) ) {
			CompleteInstallStep( );
		}
		EndProgress( );
	}
#endif
	SetLoadingPresenter( nullptr, nullptr );
	CloseLoadingProgress( );
	StartInstallSteps( 0 );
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
		// Isolated automation must never publish to the interactive installation.
		installRoot = root;
	} else {
		char *directory = SDL_GetPrefPath( "", "JKX" );
		if ( !directory ) {
			SDL_ShowSimpleMessageBox( SDL_MESSAGEBOX_ERROR, "JKX", SDL_GetError( ), nullptr );
			Sys_Quit( );
			return;
		}
		root = directory;
		SDL_free( directory );
		idStr( Sys_EXEPath( ) ).ExtractFilePath( installRoot );
		installRoot.BackSlashesToSlashes( );
	}
	root.BackSlashesToSlashes( );
	// Choose the destination before conversion. A busy publication lock below
	// must never redirect a second installer to a different copy.
	if ( !unattended && ( !openq4::folder_policy::IsSafeAbsoluteOSPath( installRoot ) ||
						  !ProbeDirectory( Join( installRoot, "installer" ) ) ||
						  !ProbeDirectory( Join( installRoot, "content/jkx" ) ) ) ) {
		common->Printf( "JKX installation directory is not writable, using %s for generated content\n", root.c_str( ) );
		installRoot = root;
	}
	// InstallWorker publishes to the content directory beside its working
	// directory. Keep both on the same volume for transactional replacement.
	// Serialize the entire selection, including setup.cfg. Each title also
	// holds the converter's publication lease during its own transaction.
	const idStr				 installer = Join( installRoot, "installer" );
	const idStr				 intent	   = Join( installer, "selection.pending" );
	const idStr				 products  = Join( installRoot, "content/jkx" );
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
	const idStr path  = Join( root, "setup.cfg" );
	settings.model	  = "auto";
	settings.schedule = "loading";
	settings.preset	  = "gameplay";
	const bool loaded = Load( path );
	if ( !unattended && !loaded && !SDL_GetPathInfo( path.c_str( ), nullptr ) ) {
		DiscoverSteam( );
	}
	const char *error = loaded ? Validate( settings, 0 ) : nullptr;
	if ( unattended && ( !loaded || error ) ) {
		common->Warning( "JKX missing or invalid setup profile %s", path.c_str( ) );
		Sys_Quit( );
		return;
	}
	const Settings previous = settings;
	Verification   before;
	const bool	   valid = loaded && !interrupted && before.Check( products, installer, SelectedTitles( settings ) );
	if ( !valid && unattended && !requested && !interrupted ) {
		VerificationLog( installer, before, false );
		Sys_Quit( );
		return;
	}
	if ( !valid && !error && loaded && !interrupted && !requested ) {
		error = before.problem.c_str( );
	}
	if ( requested || error || !valid ) {
		do {
			if ( !unattended && !ShowSetup( settings, error ) ) {
				Sys_Quit( );
				return;
			}
			const int selected = SelectedTitles( settings );
			// With a damaged index, recover both records from the last fully
			// verified installation. An interrupted publisher owns its journal.
			if ( !interrupted && !before.records && RestoreRecords( products, installer ) ) {
				before = Verification( );
				before.Check( products, installer, selected );
			}
			int installMask =
				( interrupted || !before.records ) ? selected : selected & ( before.affected | ~before.titles );
			if ( previous.outcast != settings.outcast && ( selected & 1 ) ) {
				installMask |= 1;
			}
			if ( previous.academy != settings.academy && ( selected & 2 ) ) {
				installMask |= 2;
			}
			if ( before.shared && !installMask ) {
				// Both titles can supply a shared package. Request only one.
				idStr source = settings.outcast;
				installMask	 = ( selected & 1 ) && ( selected == 1 || FindBase( source, false ) ) ? 1 : 2;
			}
			error				 = Validate( settings, installMask );
			bool	   cancelled = false;
			const bool convert	 = installMask || selected != before.titles || interrupted;
			if ( !unattended && !error ) {
				// Verification and one opener, plus optional shared material generation.
				StartInstallSteps( settings.shared == "yes" ? 3 : 2 );
			}
			if ( !error && convert ) {
				if ( !openq4::DurableReplaceExact( intent, "setup1\n", 7 ) ) {
					error = SetupError( SAVE_FAILED );
				} else {
					publication.Release( );
					const bool installed = InstallSelection( settings, cancelled, installMask );
					if ( cancelled || !publication.TryAcquire( Join( products, "jkx-publish.lock" ) ) ) {
						Sys_Quit( );
						return;
					}
					if ( !installed ) {
						error = SetupError( INSTALL_FAILED );
					}
				}
			}
			if ( !error ) {
				before = Verification( );
				if ( !unattended && !BeginVerification( ) ) {
					Sys_Quit( );
					return;
				}
				const bool verified = before.Check( products, installer, selected, !unattended );
				EndProgress( );
				if ( !verified && before.problem.IsEmpty( ) ) {
					Sys_Quit( );
					return;
				}
				if ( !verified ) {
					error = before.problem.c_str( );
				} else if ( !before.Backup( installer ) || ( !unattended && !Save( path, settings ) ) ||
							( convert && !openq4::DurableRemoveExact( intent ) ) ) {
					error = SetupError( SAVE_FAILED );
				}
			}
			if ( error && unattended ) {
				VerificationLog( installer, before, false );
				common->Warning( "JKX setup failed: %s", error );
				Sys_Quit( );
				return;
			}
		} while ( error );
		if ( !unattended ) {
			CompleteInstallStep( );
			settings.prepare = true;
		}
	}
	VerificationLog( installer, before, true );
	PublishCampaignMaps( );
	if ( unattended ) {
		managed = true;
		return;
	}
	cvarSystem->SetCVarBool( "jkx_configured", true );
	const idStr profile = Join( root, "player" );
	const idStr content = Join( installRoot, "content" );
	cvarSystem->SetCVarString( "fs_basepath", settings.quake4.c_str( ) );
	cvarSystem->SetCVarString( "fs_homepath", profile.c_str( ) );
	cvarSystem->SetCVarString( "fs_savepath", profile.c_str( ) );
	cvarSystem->SetCVarString( "fs_devpath", profile.c_str( ) );
	cvarSystem->SetCVarString( "fs_cachepath", content.c_str( ) );
	if ( !Common_HasStartupVariable( "jkx_upscalePath" ) ) {
		cvarSystem->SetCVarString( "jkx_upscalePath", content.c_str( ) );
	}
	cvarSystem->SetCVarString( "fs_game", "jkx" );
	managed = true;
}

} // namespace jkxSetup
#endif
