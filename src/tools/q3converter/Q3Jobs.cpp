// Copyright (C) 2026 JKX
#include "../../idlib/precompiled.h"
#ifdef JKX_SETUP
#include "Q3Convert.h"
#include "../setup/MapCache.h"
#include "../../framework/FileOverlay.h"
#include "../../framework/GameDirPolicy.h"

namespace q3converter {
namespace {
// A handled miss belongs to this conversion. Do not execute a stale plan
// or skip a required export because another run left an output on disk.
idFile *OpenJobOutput( const char *path ) {
	idFile *source = NULL;
	if ( idFileOverlayScope::ReadGenerated( path, source ) ) {
		return source;
	}
	return fileSystem->OpenExplicitFileRead( fileSystem->RelativePathToOSPath( path, "fs_savepath" ) );
}

// Job plans are native exporter outputs, never commands loaded from the VFS.
bool ReadPlan( const char *path, idStrList &lines, bool allowEmpty = false ) {
	if ( idStr::Cmpn( path, "jobs/", 5 ) || !idGameDirPolicy::IsPortableSegment( path + 5 ) ) {
		return false;
	}
	idFile	   *source = OpenJobOutput( path );
	idFileLocal file( source );
	if ( !source || source->Length( ) < 0 || source->Length( ) > 4 * 1024 * 1024 ) {
		return false;
	}
	if ( !source->Length( ) ) {
		return allowEmpty;
	}
	const int	 length = source->Length( );
	idList<char> data;
	data.SetNum( length + 1 );
	if ( source->Read( data.Ptr( ), length ) != length || memchr( data.Ptr( ), 0, length ) ) {
		return false;
	}
	data[ length ] = 0;
	idStr text	   = data.Ptr( );
	text.Replace( "\r\n", "\n" );
	idStr::Split( text, lines, '\n', '\0' );
	return lines.Num( ) > 0 || ( allowEmpty && !text.Cmp( "\n" ) );
}

bool Generated( const idStr &name ) {
	idFile	   *source = OpenJobOutput( name );
	idFileLocal file( source );
	return source && source->Length( ) > 0;
}

bool RunJob( const idStrList &words, const char *retail, bool allowVoice, campaignOutput_t *destination ) {
	if ( !words.Num( ) ) {
		return false;
	}
	for ( int i = 0; i < words.Num( ); ++i ) {
		const idStr &word = words[ i ];
		if ( word.IsEmpty( ) || word[ 0 ] == '/' || word.Find( ".." ) >= 0 ||
			 strspn( word, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_./|*-" ) !=
				 static_cast<size_t>( word.Length( ) ) ) {
			return false;
		}
	}
	idCmdArgs args;
	args.AppendArg( "jkxQ3Convert" );
	args.AppendArg( "--title" );
	args.AppendArg( "jk3" );
	const idStr &op = words[ 0 ];
	if ( op == "voice" && allowVoice && words.Num( ) == 2 && idGameDirPolicy::IsPortableSegment( words[ 1 ] ) ) {
		args.AppendArg( "campaign-assets" );
		args.AppendArg( retail );
		args.AppendArg( "voice" );
		args.AppendArg( words[ 1 ] );
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, args );
		return jkxSetup::Promote( destination ) && RunJobs( "jobs/voice.txt", retail, destination );
	}
	idStr output;
	if ( op == "sound" && words.Num( ) == 3 ) {
		output = "sound/jk3/" + words[ 2 ] + ".wav";
	} else if ( op == "skeletal-skin" && ( words.Num( ) == 5 || words.Num( ) == 6 ) ) {
		output = "models/jk3/" + words[ 4 ] + ".md5mesh";
	} else if ( op == "skeletal-clip" && words.Num( ) == 6 ) {
		output = "models/jk3/" + words[ 3 ] + ".md5anim";
	} else {
		return false;
	}
	// Several cast plans share the same animation library and voice samples.
	if ( Generated( output ) ) {
		return true;
	}
	args.AppendArg( "--namespace" );
	args.AppendArg( "jk3" );
	args.AppendArg( op );
	args.AppendArg( retail );
	for ( int i = 1; i < words.Num( ); ++i ) {
		args.AppendArg( words[ i ] );
	}
	if ( op == "skeletal-clip" && words[ 2 ] == "models/players/_humanoid/_humanoid.gla" ) {
		args.AppendArg( "anatomical" );
	}
	cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, args );
	return Generated( output ) || ( op == "sound" && destination && destination->HasOutput( output ) );
}

// Scene banks can reference clips and skins already supplied by the common
// character jobs. Run only leaf operations from a generated scene plan.
bool RunCast( const idStrList &words, const char *retail, campaignOutput_t *output ) {
	if ( words.Num( ) != 2 || words[ 0 ] != "cast" || !idGameDirPolicy::IsPortableSegment( words[ 1 ] ) ) {
		return false;
	}
	const idStr &stem = words[ 1 ];
	for ( const char *task : { "cast-plan", "cast" } ) {
		idCmdArgs args;
		args.AppendArg( "jkxQ3Convert" );
		args.AppendArg( "--title" );
		args.AppendArg( "jk3" );
		args.AppendArg( "campaign-assets" );
		args.AppendArg( retail );
		args.AppendArg( task );
		args.AppendArg( stem );
		cmdSystem->BufferCommandArgs( CMD_EXEC_NOW, args );
		if ( !jkxSetup::Promote( output ) ) {
			return false;
		}
		if ( !idStr::Cmp( task, "cast-plan" ) ) {
			const idStr path = "jobs/" + stem + ".txt";
			idStrList	lines;
			if ( !ReadPlan( path, lines, true ) || !fileSystem->RemoveFileChecked( path ) ) {
				return false;
			}
			for ( int i = 0; i < lines.Num( ); ++i ) {
				idStrList job;
				idStr::Split( lines[ i ], job, ' ', '\0' );
				if ( !RunJob( job, retail, false, output ) ) {
					common->Warning( "Failed Academy cast %s line %d: %s", path.c_str( ), i + 1, lines[ i ].c_str( ) );
					return false;
				}
			}
		}
	}
	return Generated( "def/jk3_" + stem + "_cast.def" );
}
} // namespace

bool RunJobs( const char *path, const char *retail, campaignOutput_t *output ) {
	idStrList lines;
	if ( !ReadPlan( path, lines ) || !fileSystem->RemoveFileChecked( path ) ) {
		return false;
	}
	// Only actor plans can dispatch voice banks. Their nested voice plans
	// contain sample jobs and cannot recursively dispatch another bank.
	const bool allowVoice = !idStr::Cmp( path, "jobs/duelists.txt" ) || !idStr::Cmp( path, "jobs/yavin1b.txt" );
	const bool cast		  = !idStr::Cmp( path, "jobs/cast-list.txt" );
	for ( int i = 0; i < lines.Num( ); ++i ) {
		idStrList words;
		// Skin combinations use literal pipes and asterisks inside a single field.
		idStr::Split( lines[ i ], words, ' ', '\0' );
		if ( !( cast ? RunCast( words, retail, output ) : RunJob( words, retail, allowVoice, output ) ) ) {
			common->Warning( "Failed Academy job %s line %d: %s", path, i + 1, lines[ i ].c_str( ) );
			return false;
		}
	}
	return true;
}
} // namespace q3converter
#endif
