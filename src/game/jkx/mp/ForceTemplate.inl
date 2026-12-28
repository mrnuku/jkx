// Copyright (C) 2026 JKX
#include "ForceMenu.h"

static jkx::forceMenu_t *EditingForceMP( );
static idStrList presetNames[ 2 ];

static const char *PresetSideMP( int side ) {
	return side == 2 ? "dark" : "light";
}

static const char *PresetTitleMP( bool academy ) {
	return academy ? "jk3mp" : "jk2mp";
}

static int PresetIndexMP( int side, const char *name ) {
	const idStrList &names = presetNames[ side - 1 ];
	for ( int i = 0; i < names.Num( ); ++i ) {
		if ( !names[ i ].Icmp( name ) ) {
			return i + 1;
		}
	}
	return 0;
}

static void ListPresetsMP( jkx::forceMenu_t &menu ) {
	const idStr	  prefix	= PresetTitleMP( menu.academy );
	const idDict *templates = gameLocal.FindEntityDefDict( prefix + "_forcecfg", false );
	// Raven fills one array, Custom first, then dark and finally light.
	int remaining = ( menu.academy ? 16 : 128 ) - 1;
	for ( int side = 2; side >= 1; --side ) {
		idStrList &names = presetNames[ side - 1 ];
		names.Clear( );
		const idStr folder = PresetSideMP( side );
		const idStr match  = folder + "/";
		for ( int i = 0; templates && i < templates->GetNumKeyVals( ); ++i ) {
			const idStr &key = templates->GetKeyVal( i )->GetKey( );
			if ( !key.Icmpn( match, match.Length( ) ) && jkx::ForceTemplateName( key.c_str( ) + match.Length( ) ) ) {
				names.Append( key.c_str( ) + match.Length( ) );
			}
		}
		idFileList *files = fileSystem->ListFiles( "forcecfg/" + prefix + "/" + folder, ".fcf", true );
		for ( int i = 0; i < files->GetNumFiles( ); ++i ) {
			idStr name;
			idStr( files->GetFile( i ) ).ExtractFileBase( name );
			if ( jkx::ForceTemplateName( name ) && !PresetIndexMP( side, name ) ) {
				names.Append( name );
			}
		}
		fileSystem->FreeFileList( files );
		idStrListSortPaths( names );
		if ( names.Num( ) > remaining ) {
			names.SetNum( remaining );
		}
		remaining -= names.Num( );
	}
	menu.presetCount = presetNames[ menu.powers.side - 1 ].Num( );
}

const char *jkx::ForcePresetNameMP( int index ) {
	const forceMenu_t *menu = CurrentForceMenuMP( );
	if ( menu && index > 0 && index <= menu->presetCount ) {
		return presetNames[ menu->powers.side - 1 ][ index - 1 ].c_str( );
	}
	return common->GetLocalizedString( "#str_981209" );
}

static bool LoadPresetMP( bool academy, int side, const char *name, idStr &value ) {
	const idStr	  prefix	= PresetTitleMP( academy );
	const idDict *templates = gameLocal.FindEntityDefDict( prefix + "_forcecfg", false );
	const idStr	  root		= "forcecfg/" + prefix + "/";
	// Raven retries the opposite side when the selected file is absent.
	for ( int attempt = 0; attempt < 2; ++attempt ) {
		const idStr key = idStr( PresetSideMP( side ) ) + "/" + name;
		idFileLocal file( fileSystem->OpenFileRead( root + key + ".fcf", false ) );
		if ( static_cast<idFile *>( file ) != NULL ) {
			char	  data[ 25 ];
			const int size = file->Length( );
			if ( size < 22 || size > 24 || file->Read( data, size ) != size ||
				 !jkx::ValidForceTemplate( data, size ) ) {
				break;
			}
			data[ 22 ] = 0;
			value	   = data;
		} else if ( templates ) {
			value = templates->GetString( key );
		}
		if ( jkx::ValidForceTemplate( value, value.Length( ) ) ) {
			return true;
		}
		side = 3 - side;
	}
	gameLocal.Warning( "Missing or malformed Force preset %s", name );
	return false;
}

static void ApplyPresetMP( jkx::forceMenu_t &menu, const char *name, const char *request ) {
	const int side	 = menu.teamForce ? menu.teamForce : request[ 2 ] - '0';
	menu.presetCount = presetNames[ side - 1 ].Num( );
	const int index	 = PresetIndexMP( side, name );
	if ( index ) {
		menu.SelectPreset( index, request );
	} else {
		// A console-loaded file beyond the feeder limit is still editable.
		menu.powers = jkx::LegalizedForcePowers( request, menu.rank, menu.freeSaber, menu.teamForce, menu.teams,
												 menu.disabled, menu.academy );
		menu.touched = true;
		menu.preset = 0;
	}
}

static void SelectTemplateMP( jkx::forceMenu_t &menu, int next ) {
	if ( !next ) {
		menu.SelectPreset( 0, NULL );
		menu.presetCount = presetNames[ menu.powers.side - 1 ].Num( );
		return;
	}
	const idStr &name = presetNames[ menu.powers.side - 1 ][ next - 1 ];
	idStr		 value;
	if ( LoadPresetMP( menu.academy, menu.powers.side, name, value ) ) {
		ApplyPresetMP( menu, name, value );
	}
}

// UI_SaveForceTemplate stores the uncommitted allocation on the selected
// side, then rebuilds the feeder before looking up the new selection.
static bool SaveTemplateMP( bool academy, jkx::forceMenu_t *draft, const char *name, const idStr &request ) {
	if ( !jkx::ForceTemplateName( name ) || request.Length( ) != 22 ||
		 !jkx::ValidForceTemplate( request, request.Length( ) ) ) {
		return false;
	}
	const idStr path =
		va( "forcecfg/%s/%s/%s.fcf", PresetTitleMP( academy ), PresetSideMP( request[ 2 ] - '0' ), name );
	const idStr text = request + "\n";
	if ( fileSystem->WriteFile( path, text, text.Length( ) ) != text.Length( ) ) {
		gameLocal.Warning( "Cannot save Force preset %s", name );
		return false;
	}
	if ( draft ) {
		ListPresetsMP( *draft );
		ApplyPresetMP( *draft, name, request );
	}
	return true;
}

// Both retail UI_ForceConfigHandle implementations reserve slot zero for Custom.
// Keep the original request when browsing several templates in succession.
static void Cmd_ForcePreset_f( const idCmdArgs &args ) {
	const bool academy = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
	if ( !academy && gameLocal.GameVariant( ) != jkx::gameVariant_t::JK2MP ) {
		return;
	}
	static idStr	  custom[ 2 ];
	static idStr	  selected[ 2 ];
	idStr			 &previous = custom[ int( academy ) ];
	idStr			 &last	   = selected[ int( academy ) ];
	jkx::forceMenu_t *draft	   = EditingForceMP( );
	idStr			  request  = cvarSystem->GetCVarString( "forcepowers" );
	if ( draft ) {
		char pending[ 23 ];
		draft->Request( pending );
		request = pending;
	}
	const idStr	  prefix	= academy ? "jk3mp" : "jk2mp";
	const idDict *templates = gameLocal.FindEntityDefDict( prefix + "_forcecfg", false );
	const idStr	  root		= idStr( "forcecfg/" ) + prefix + "/";

	if ( !draft && last != request ) {
		previous.Clear( );
		last.Clear( );
	}
	if ( args.Argc( ) == 1 ) {
		gameLocal.Printf( "forcePreset [save|load] <name> or forcePreset custom (forcepowers %s)\n", request.c_str( ) );
		for ( int i = 0; templates && i < templates->GetNumKeyVals( ); ++i ) {
			const idStr &key = templates->GetKeyVal( i )->GetKey( );
			if ( key.Find( "/" ) > 0 ) {
				gameLocal.Printf( "%s\n", key.c_str( ) );
			}
		}
		for ( const char *folder : { "light", "dark" } ) {
			idFileList *files = fileSystem->ListFiles( root + folder, ".fcf", true );
			for ( int i = 0; i < files->GetNumFiles( ); ++i ) {
				idStr name;
				idStr( files->GetFile( i ) ).ExtractFileBase( name );
				gameLocal.Printf( "%s/%s\n", folder, name.c_str( ) );
			}
			fileSystem->FreeFileList( files );
		}
		return;
	}
	if ( args.Argc( ) == 2 && !idStr::Icmp( args.Argv( 1 ), "custom" ) ) {
		if ( draft ) {
			draft->SelectPreset( 0, NULL );
			draft->presetCount = presetNames[ draft->powers.side - 1 ].Num( );
		} else if ( !previous.IsEmpty( ) ) {
			cvarSystem->SetCVarString( "forcepowers", previous );
			last.Clear( );
			previous.Clear( );
		}
		return;
	}
	const char *name = args.Argv( 2 );
	if ( args.Argc( ) != 3 || !jkx::ForceTemplateName( name ) ) {
		gameLocal.Printf( "forcePreset [save|load] <name>\n" );
		return;
	}
	if ( !idStr::Icmp( args.Argv( 1 ), "save" ) ) {
		SaveTemplateMP( academy, draft, name, request );
		return;
	}
	if ( idStr::Icmp( args.Argv( 1 ), "load" ) ) {
		return;
	}
	idStr value;
	if ( LoadPresetMP( academy, request.Length( ) > 2 && request[ 2 ] == '2' ? 2 : 1, name, value ) ) {
		if ( draft ) {
			ApplyPresetMP( *draft, name, value );
			return;
		}
		if ( last.IsEmpty( ) ) {
			previous = request;
		}
		last = value;
		cvarSystem->SetCVarString( "forcepowers", value );
	}
}
