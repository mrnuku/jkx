// Copyright (C) 2026 JKX
// Native conversion of the 256 western glyphs and the footer of dfontdat_t.
// Never send fontdat structures to the game or depend on host packing.
static int ArenaFontShort( const byte *bytes ) {
	const int value = bytes[ 0 ] | ( int( bytes[ 1 ] ) << 8 );
	return value > 32767 ? value - 65536 : value;
}

static bool ArenaFont( assetSet_t &assets, const idStr &root, const char *font, idStr &defs, idStr &materials ) {
	assetReference_t ref;
	idList<byte>	 bytes;
	const idStr		 source	  = idStr( "fonts/" ) + font;
	const idStr		 material = root + "/" + font;
	idStr			 atlas;
	if ( !assets.Image( source, ref ) ) {
		common->Warning( "jkxQ3Convert: missing atlas for %s", source.c_str( ) );
		return false;
	}
	atlas = outputNamespace.Assets( "textures" ) + ref.name;
	if ( !assets.Read( ref, bytes, 2u * 1024u * 1024u ) || !BindCampaignImage( ref, bytes, atlas ) ||
		 !assets.Find( source + ".fontdat", ref ) || !assets.Read( ref, bytes, 7180 ) || bytes.Num( ) != 7180 ) {
		return false;
	}
	const byte *footer = bytes.Ptr( ) + 256 * 28;
	const int	point  = ArenaFontShort( footer );
	// Raven's older font files (notably Academy arialnb) omit the vertical
	// metrics. tr_font derives the descent from the point size in that case.
	const int storedHeight = ArenaFontShort( footer + 2 );
	const int height	   = storedHeight ? storedHeight : point;
	const int descent	   = storedHeight ? ArenaFontShort( footer + 6 ) : ( point + 5 ) / 10 + 2;
	if ( point < 1 || point > 256 || height < 1 || height > 256 || descent < 0 || descent > height ) {
		return false;
	}
	// DrawStretchPic leaves glyph vertices white. SetColor supplies the
	// surface shader parameters for text, focus pulses and drop shadows.
	materials += material + "\n{\nnoShadows\ntranslucent\n{\nblend blend\nmap " + atlas + "\nclamp\ncolored\n}\n}\n";
	defs += "entityDef " + material + "\n{\n";
	defs += va( "\"point\" \"%d\"\n\"baseline\" \"%d\"\n", point, height - ( descent >> 1 ) );
	for ( int i = 32; i < 256; ++i ) {
		const byte *glyph	= bytes.Ptr( ) + i * 28;
		const int	advance = ArenaFontShort( glyph + 4 );
		if ( !advance ) {
			continue;
		}
		const int width	   = ArenaFontShort( glyph );
		const int rows	   = ArenaFontShort( glyph + 2 );
		const int offset   = ArenaFontShort( glyph + 6 );
		const int baseline = int( ReadWaveU32( glyph + 8 ) );
		if ( width < 0 || width > 256 || rows < 0 || rows > 256 || advance < 0 || advance > 256 || offset < -256 ||
			 offset > 256 || baseline < -256 || baseline > 256 ) {
			return false;
		}
		float uv[ 4 ];
		for ( int coord = 0; coord < 4; ++coord ) {
			const unsigned int bits = ReadWaveU32( glyph + 12 + coord * 4 );
			memcpy( &uv[ coord ], &bits, sizeof( bits ) );
			if ( !( uv[ coord ] >= 0.0f && uv[ coord ] <= 1.0f ) ) {
				return false;
			}
		}
		defs += va( "\"glyph%d\" \"%d %d %d %d %d %.9g %.9g %.9g %.9g\"\n", i, width, rows, advance, offset, baseline,
					uv[ 0 ], uv[ 1 ], uv[ 2 ], uv[ 3 ] );
	}
	defs += "}\n";
	return true;
}

static bool WriteArenaTextTable( const idStr &title, const char *language, const idStr &table ) {
	if ( table.Length( ) <= 2 ) {
		return true;
	}
	const idStr output = table + "}\n";
	return WriteAsset( "strings/" + idStr( language ) + "_" + title + "mp_server.lang", output.c_str( ),
					   output.Length( ) );
}

static bool ReadServerStringsJK2( assetSet_t &assets, const char *source, const char *prefix, idStr &defs,
								  idStr *tables ) {
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 1024u * 1024u ) ) {
		return false;
	}
	bytes.Append( 0 );
	idStrList names;
	for ( int pos = 0; pos < bytes.Num( ) - 1; ) {
		const int start = pos;
		while ( pos < bytes.Num( ) - 1 && bytes[ pos ] != '\n' ) {
			++pos;
		}
		bytes[ pos++ ]	 = 0;
		const char *line = reinterpret_cast<const char *>( bytes.Ptr( ) + start );
		idLexer		lexer( line, pos - start - 1, source, LEXFL_ONLYSTRINGS | LEXFL_NOFATALERRORS );
		idToken		key;
		idToken		name;
		if ( lexer.ReadToken( &key ) && key == "REFERENCE" && lexer.ReadToken( &name ) && name.Icmp( prefix ) ) {
			if ( names.Num( ) >= 256 ||
				 strspn( name, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789" ) !=
					 size_t( name.Length( ) ) ) {
				return false;
			}
			names.Append( name );
		}
	}
	idList<const char *>	   keys;
	idList<jk2ObjectiveText_t> entries;
	for ( int i = 0; i < names.Num( ); ++i ) {
		keys.Append( names[ i ].c_str( ) );
	}
	entries.SetNum( names.Num( ) );
	if ( !keys.Num( ) || !ReadJK2ObjectiveText( assets, source, entries.Ptr( ), keys.Ptr( ), keys.Num( ) ) ) {
		return false;
	}
	for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
		idStr &table = tables[ language ];
		for ( int i = 0; i < names.Num( ); ++i ) {
			const jk2ObjectiveText_t &entry = entries[ i ];
			if ( !language ) {
				defs += va( "\"%s_%s\" \"#str_%d\"\n", prefix, names[ i ].c_str( ), entry.stringId );
			}
			if ( !entry.texts[ language ].IsEmpty( ) ) {
				AppendJK2ObjectiveString( table, entry.stringId, entry.texts[ language ] );
			}
		}
	}
	return true;
}

static bool ServerStringsJK2( assetSet_t &assets, idStr &defs ) {
	idStr tables[ jk2ObjectiveLanguageCount ];
	for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
		tables[ language ] = "{\n";
	}
	if ( !ReadServerStringsJK2( assets, "strip/mp_svgame.sp", "SVINGAME", defs, tables ) ||
		 !ReadServerStringsJK2( assets, "strip/mp_ingame.sp", "INGAMETEXT", defs, tables ) ) {
		return false;
	}
	for ( int language = 0; language < jk2ObjectiveLanguageCount; ++language ) {
		if ( !WriteArenaTextTable( "jk2", jk2ObjectiveLanguages[ language ].language, tables[ language ] ) ) {
			return false;
		}
	}
	return true;
}

static bool ServerStringsJK3( assetSet_t &assets, idStr &defs ) {
	// Team overlays resolve the same Siege keys as target_print even when
	// a map pack and its reusable translations are installed separately.
	if ( !ExportAcademyTargetPrint( assets ) ) {
		return false;
	}
	for ( int i = 0; i < academyTargetCount; ++i ) {
		defs += va( "\"siege_%s\" \"#str_%d\"\n", academyTargetKeys[ i ], academyTargetBase + i );
	}
	const char *tables[]	= { "mp_svgame", "mp_ingame" };
	const char *languages[] = { "english", "french", "german", "spanish" };
	idDict		keys;
	for ( const char *language : languages ) {
		idStr output = "{\n";
		for ( const char *section : tables ) {
			idDict values;
			if ( !ReadArenaTextTable( assets, language, section, values ) ) {
				return false;
			}
			for ( int i = 0; i < values.GetNumKeyVals( ); ++i ) {
				const idKeyValue *entry = values.GetKeyVal( i );
				const idStr		  key	= idStr( section ) + "_" + entry->GetKey( );
				if ( strspn( key, "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_0123456789" ) !=
					 size_t( key.Length( ) ) ) {
					return false;
				}
				if ( language == languages[ 0 ] ) {
					const int id = 91205000 + keys.GetNumKeyVals( );
					keys.SetInt( key, id );
					defs += va( "\"%s\" \"#str_%d\"\n", key.c_str( ), id );
				}
				const int id = keys.GetInt( key );
				if ( id ) {
					idStr value = entry->GetValue( );
					value.Replace( "\\n", "\n" );
					AppendJK2ObjectiveString( output, id, value );
				}
			}
		}
		if ( !WriteArenaTextTable( "jk3", language, output ) ) {
			return false;
		}
	}
	return true;
}

static bool InterfaceCue( assetSet_t &assets, const assetReference_t &sample, const idStr &name, idStr &shaders ) {
	// Keep the announcer shader IDs stable even when the titles use
	// different speakers for the same 40mom cue.
	idStr	  path;
	idStrList owned;
	if ( !PublishRetailSound( true, assets, sample, path, owned, 16u * 1024u * 1024u, NULL, NULL ) ) {
		return false;
	}
	shaders += name + "\n{\nglobal\n" + path + "\n}\n";
	return true;
}

static bool ArenaAnnouncements( assetSet_t &assets, const idStr &title ) {
	const char *voice = outputNamespace.academy ? "protocol" : "mothma";
	idStr		shaders;
	// The Academy registration still names the CTY and personal lead clips,
	// but its protocol bank ends at 046. Only bind samples that exist.
	const int cues[] = { 0,	 1,	 2,	 3,	 4,	 5,	 6,	 10, 32, 35, 36, 37, 38, 39,
						 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52 };
	for ( int cue : cues ) {
		const idStr		 source = cue ? va( "sound/chars/%s/misc/40mom%03d.mp3", voice, cue ) : "sound/player/talk.mp3";
		assetReference_t sample;
		if ( !assets.Find( source, sample ) ) {
			if ( outputNamespace.academy && cue > 46 ) {
				continue;
			}
			return false;
		}
		const idStr name = "sound/" + title + ( cue ? va( "/interface/40mom%03d", cue ) : "/interface/talk" );
		if ( !InterfaceCue( assets, sample, name, shaders ) ) {
			return false;
		}
	}
	// Both main.menu and ingame.menu name WAVs while the shipped samples
	// are MP3s. Outcast has no separate escape cue.
	const char *const controls[] = { "menuroam",	"button1",		"esc",		 "choose_color",
									 "choose_head", "choose_torso", "transition" };
	for ( const char *control : controls ) {
		if ( !outputNamespace.academy && ( !idStr::Icmp( control, "esc" ) || !idStr::Icmp( control, "transition" ) ||
										   !idStr::Icmpn( control, "choose_", 7 ) ) ) {
			continue;
		}
		assetReference_t sample;
		if ( !assets.Find( va( "sound/interface/%s.mp3", control ), sample ) ||
			 !InterfaceCue( assets, sample, "sound/" + title + "/interface/" + control, shaders ) ) {
			return false;
		}
	}
	if ( outputNamespace.academy ) {
		// CG_DrawRadar requests a WAV but assets0 ships the MP3. The alarm
		// follows the predicted impact direction instead of playing globally.
		const char *const alarms[] = { "impactalarm", "lockalarm1", "lockalarm2", "lockalarm3" };
		for ( const char *alarm : alarms ) {
			idStr path;
			if ( !BindCampaignSound( assets, va( "sound/vehicles/common/%s.mp3", alarm ), path ) ) {
				return false;
			}
			shaders +=
				va( "jk3/vehicles/common/%s\n{\nminDistance 80\nmaxDistance 1200\n%s\n}\n", alarm, path.c_str( ) );
		}
	}
	return WriteAsset( "sound/" + title + "_arena.sndshd", shaders.c_str( ), shaders.Length( ) );
}

#include "Q3VoiceMenu.inl"
#include "Q3TeamMenu.inl"
#include "Q3PlayerSetup.inl"
#include "Q3Controls.inl"

// Outcast shares levelshots/ between campaigns and arenas. Academy's
// arena names start with mp/, leaving its campaign folder independent.
static bool ExportArenaPreview( assetSet_t &assets, const idStr &title, const idStr &stem ) {
	const idStr		 source = ArenaPreviewSource( stem );
	assetReference_t ref;
	if ( source.IsEmpty( ) || !assets.Find( source, ref ) ) {
		return true;
	}
	idList<byte> bytes;
	roqInfo_t	 info;
	uint64_t	 work = bspSettings_t( ).maximumReferences;
	if ( !assets.Read( ref, bytes, MAX_ROQ_BYTES ) || !InspectRoq( bytes, info, work ) ) {
		common->Warning( "jkxQ3Convert: invalid preview %s, using levelshot", source.c_str( ) );
		return true;
	}
	return WriteAsset( "video/" + title + "/" + stem + ".roq", bytes.Ptr( ), bytes.Num( ) );
}

static bool MenuLevelshots( assetSet_t &assets, const idStr &title, idStr *campaignMaterials ) {
	const bool				 academy	 = outputNamespace.academy;
	const bool				 campaign	 = campaignMaterials != NULL;
	const bool				 arenaFolder = academy && !campaign;
	idList<assetReference_t> shots;
	idList<assetReference_t> scripts;
	if ( !assets.List( arenaFolder ? "levelshots/mp" : "levelshots", ".jpg", shots, bspSettings_t( ), false ) ||
		 ( ( !academy || !campaign ) && !assets.List( "scripts", ".arena", scripts ) ) ) {
		return false;
	}
	assetReference_t source;
	if ( !academy && assets.Find( "scripts/arenas.txt", source ) ) {
		scripts.Insert( source, 0 );
	}
	idStrList	 lists;
	idList<byte> bytes;
	for ( int i = 0; i < scripts.Num( ); ++i ) {
		if ( !assets.Read( scripts[ i ], bytes, 1024 * 1024 ) || !bytes.Num( ) ||
			 memchr( bytes.Ptr( ), 0, bytes.Num( ) ) ) {
			return false;
		}
		bytes.Append( 0 );
		lists.Append( reinterpret_cast<const char *>( bytes.Ptr( ) ) );
	}
	int written = 0;
	for ( int i = 0; i < shots.Num( ); ++i ) {
		idStr name;
		idStr( shots[ i ].name ).ExtractFileBase( name );
		name.ToLower( );
		if ( name.IsEmpty( ) || strspn( name, "abcdefghijklmnopqrstuvwxyz0123456789_-" ) != size_t( name.Length( ) ) ) {
			continue;
		}
		const idStr stem = arenaFolder ? idStr( "mp/" ) + name : name;
		arena_t		arena;
		for ( int j = 0; j < lists.Num( ); ++j ) {
			if ( !ReadArena( lists[ j ], lists[ j ].Length( ), stem, academy, arena ) ) {
				return false;
			}
		}
		// Save and loading menus can request a levelshot before any BSP is installed.
		// Partition the winning artwork by arena metadata, independently of maps/.
		if ( arena.Playable( ) == campaign ) {
			continue;
		}
		if ( !campaign && !ExportArenaPreview( assets, title, stem ) ) {
			return false;
		}
		const idStr path  = "textures/" + title + "/levelshots/" + stem + ".jpg";
		idStr		image = path;
		if ( !assets.Read( shots[ i ], bytes, 4 * 1024 * 1024 ) || bytes.Num( ) < 3 || bytes[ 0 ] != 0xff ||
			 bytes[ 1 ] != 0xd8 || !BindCampaignImage( shots[ i ], bytes, image ) || ( !campaign && image != path ) ) {
			return false;
		}
		if ( campaign ) {
			*campaignMaterials += title + "/controls/levelshots/" + stem +
								  "\n{\nnoShadows\n{\nblend blend\nclamp\nmap " + image + "\ncolored\n}\n}\n";
		}
		++written;
	}
	return campaign || written > 0;
}

#include "Q3ControlArt.inl"

static void ExportArenaText( const char *base ) {
	assetSet_t	assets;
	const idStr title = outputNamespace.academy ? "jk3" : "jk2";
	const idStr root  = title + "/hud";
	idStr		materials;
	idStr		defs;
	if ( !OpenSources( base, assets ) ) {
		return;
	}
	idStrList fonts;
	if ( !ExportHomeMedia( assets, title, fonts ) ) {
		common->Warning( "jkxQ3Convert: incomplete %s home media", title.c_str( ) );
		return;
	}
	// The match HUD also draws OCR text independently of main.menu.
	fonts.AddUnique( "ocr_a" );
	for ( int i = 0; i < fonts.Num( ); ++i ) {
		if ( !ArenaFont( assets, root, fonts[ i ], defs, materials ) ) {
			common->Warning( "jkxQ3Convert: incomplete %s menu font %s", title.c_str( ), fonts[ i ].c_str( ) );
			return;
		}
	}
	if ( !MenuLevelshots( assets, title, NULL ) ) {
		common->Warning( "jkxQ3Convert: incomplete %s arena levelshots", title.c_str( ) );
		return;
	}
	// CG_DrawChar selects the left half of a 16 by 16 atlas cell.
	idStr			 grid = "textures/" + root + "/charsgrid_med.tga";
	assetReference_t gridSource;
	idList<byte>	 gridBytes;
	if ( !assets.Find( "gfx/2d/charsgrid_med.tga", gridSource ) ||
		 !assets.Read( gridSource, gridBytes, 1024u * 1024u ) || !BindCampaignImage( gridSource, gridBytes, grid ) ) {
		common->Warning( "jkxQ3Convert: missing arena character grid" );
		return;
	}
	materials += root + "/charsgrid_med\n{\nnoShadows\ntranslucent\n{\nblend blend\nmap " + grid +
				 "\nclamp\nvertexColor\n}\n}\n";
	// CG_AddScorePlum uses the full-size number set, including minus at index ten.
	const char *numbers[] = { "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "minus" };
	for ( int i = 0; i < 11; ++i ) {
		const idStr		 material = root + va( "/plum%d", i );
		idStr			 image	  = "textures/" + material + ".tga";
		assetReference_t ref;
		idList<byte>	 bytes;
		if ( !assets.Find( va( "gfx/2d/numbers/%s.tga", numbers[ i ] ), ref ) ||
			 !assets.Read( ref, bytes, 1024u * 1024u ) || !BindCampaignImage( ref, bytes, image ) ) {
			common->Warning( "jkxQ3Convert: missing arena digit %s", numbers[ i ] );
			return;
		}
		materials +=
			material + "\n{\nnoShadows\ntranslucent\n{\nblend blend\nmap " + image + "\nclamp\nvertexColor\n}\n}\n";
	}
	defs += "entityDef " + root + "/server\n{\n";
	if ( !( outputNamespace.academy ? ServerStringsJK3( assets, defs ) : ServerStringsJK2( assets, defs ) ) ) {
		common->Warning( "jkxQ3Convert: incomplete arena strings" );
		return;
	}
	defs += "}\n";
	idStr templates;
	if ( !ExportControlPage( assets, title ) || !PlayerSetupMP( assets, title, defs, materials ) ) {
		common->Warning( "jkxQ3Convert: incomplete %s player setup", title.c_str( ) );
		return;
	}
	if ( ( !outputNamespace.academy || VoiceMenuJK3MP( assets, defs, materials ) ) &&
		 ArenaTeamImagesMP( assets, title, materials, defs ) && ArenaAnnouncements( assets, title ) &&
		 ArenaMenuBoxMP( assets, title, materials ) && BuildForceTemplates( assets, title + "mp", templates ) &&
		 WriteAsset( "def/" + title + "mp_forcecfg.def", templates.c_str( ), templates.Length( ) ) &&
		 WriteAsset( "def/" + title + "mp_hud_text.def", defs.c_str( ), defs.Length( ) ) &&
		 WriteAsset( "materials/" + title + "/hud_text.mtr", materials.c_str( ), materials.Length( ) ) ) {
		common->Printf( "jkxQ3Convert: exported %s arena text\n", title.c_str( ) );
	}
}
