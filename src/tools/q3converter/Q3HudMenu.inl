static bool ReadHudSource( assetSet_t &assets, const char *path, idList<byte> &bytes ) {
	assetReference_t ref;
	if ( !assets.Find( path, ref ) || !assets.Read( ref, bytes, 1024u * 1024u ) || !bytes.Num( ) ) {
		return false;
	}
	bytes.Append( 0 );
	return true;
}

static bool ExportHudMenu( assetSet_t &assets, bool academy, const char *list, const idStrList &media ) {
	const char	*standard = academy ? "ui/jahud.txt" : "ui/jk2hud.txt";
	idList<byte> bytes;
	// CG_LoadMenus retries the shipped list if the requested file is absent.
	if ( ( !list || !*list || !ReadHudSource( assets, list, bytes ) ) && !ReadHudSource( assets, standard, bytes ) ) {
		return false;
	}
	idStrList menus;
	if ( !HudMenuFiles( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, menus ) ) {
		return false;
	}
	idDict layout;
	for ( int i = 0; i < menus.Num( ); ++i ) {
		if ( ( !ReadHudSource( assets, menus[ i ], bytes ) && !ReadHudSource( assets, "ui/testhud.menu", bytes ) ) ||
			 !ReadHudMenus( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, academy, layout ) ) {
			return false;
		}
	}
	if ( !layout.FindKey( "lefthud" ) || !layout.FindKey( "righthud" ) ) {
		return false;
	}
	idStr definition = academy ? "entityDef academy_classic\n{\n" : "entityDef outcast_classic\n{\n";
	int	  meters	 = 0;
	for ( int i = 0; i < layout.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = layout.GetKeyVal( i );
		if ( HudMeterItem( entry->GetKey( ) ) ) {
			++meters;
		}
		definition += va( "\"%s\" \"%s\"\n", entry->GetKey( ).c_str( ), entry->GetValue( ).c_str( ) );
	}
	if ( !academy ) {
		definition += "}\n";
		return PublishGeneratedFile( "def/jk2_hud_menu.def", definition.c_str( ), definition.Length( ) );
	}
	if ( meters != 23 ) {
		return false;
	}
	const char *const languages[] = { "english", "french", "german", "spanish" };
	for ( const char *language : languages ) {
		idStr labels = "{\n";
		if ( !ReadClassicLabels( assets, language, definition, labels ) ) {
			return false;
		}
		labels += "}\n";
		if ( !PublishGeneratedFile( va( "strings/%s_jk3_classic.lang", language ), labels.c_str( ),
									labels.Length( ) ) ) {
			return false;
		}
	}
	definition += "}\nentityDef academy_hud_media\n{\n";
	for ( int i = 0; i < media.Num( ); ++i ) {
		definition += va( "\"mtr_hud%d\" \"%s\"\n", i, media[ i ].c_str( ) );
	}
	idStr			  sounds;
	const char *const cues[] = { "hud_select", "hud_change", "noforce" };
	for ( const char *cue : cues ) {
		definition += va( "\"snd_%s\" \"jk3/%s\"\n", cue, cue );
		sounds += va( "jk3/%s\n{\nglobal\nsound/jk3/%s.wav\n}\n", cue, cue );
	}
	definition += "}\n";
	return PublishGeneratedFile( "sound/jk3_classic.sndshd", sounds.c_str( ), sounds.Length( ) ) &&
		   PublishGeneratedFile( "def/jk3_classic.def", definition.c_str( ), definition.Length( ) );
}
