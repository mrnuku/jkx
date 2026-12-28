// Copyright (C) 2026 JKX
// The Academy menu owns the order and labels. Keep its subset of the
// voice bank (notably four spotting buttons) separate from the server list.
static bool VoiceMenuJK3MP( assetSet_t &assets, idStr &defs, idStr &materials ) {
	const char		*source = "ui/jamp/ingame_voicechat.menu";
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( source, ref ) || !assets.Read( ref, bytes, 128 * 1024 ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lexer( LEXFL_ONLYSTRINGS | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source ) ) {
		return false;
	}
	idToken	  token;
	idStrList labels;
	int		  commands = 0;
	defs += "entityDef jk3/hud/voicechat\n{\n";
	while ( lexer.ReadToken( &token ) ) {
		if ( !token.Icmp( "text" ) ) {
			if ( !lexer.ReadToken( &token ) || !token.StripLeadingOnce( "@MENUS_" ) ) {
				return false;
			}
			labels.Append( token );
		} else if ( !token.Icmp( "exec" ) ) {
			if ( !lexer.ReadToken( &token ) || !token.StripLeadingOnce( "voice_cmd " ) || token.IsEmpty( ) ||
				 strspn( token, "abcdefghijklmnopqrstuvwxyz_" ) != size_t( token.Length( ) ) ) {
				return false;
			}
			defs += va( "\"command%d\" \"%s\"\n", labels.Num( ) - 1, token.c_str( ) );
			++commands;
		}
	}
	const char *keys[ 43 ];
	if ( lexer.HadError( ) || labels.Num( ) != 42 || commands != 28 ) {
		return false;
	}
	// EV_VOICECMD_SOUND also accepts *spot_air. It has a caption but
	// no fifth spotting button in the authored menu.
	labels.Append( "VC_SPOT_AIR" );
	for ( int i = 0; i < labels.Num( ); ++i ) {
		keys[ i ] = labels[ i ].c_str( );
		defs += va( "\"label%d\" \"#str_%d\"\n", i, 91206000 + i );
	}
	defs += "}\n";
	const char *languages[] = { "english", "french", "german", "spanish" };
	for ( const char *language : languages ) {
		idStr output = "{\n";
		if ( !ReadAcademyMenuLabels( assets, language, keys, labels.Num( ), 91206000, output ) ) {
			common->Warning( "jkxQ3Convert: incomplete voice menu for %s", language );
			return false;
		}
		output += "}\n";
		if ( !WriteAsset( idStr( "strings/" ) + language + "_jk3mp_voice.lang", output.c_str( ), output.Length( ) ) ) {
			return false;
		}
	}
	return true;
}

static bool ArenaMenuBoxMP( assetSet_t &assets, const idStr &title, idStr &materials ) {
	assetReference_t ref;
	idList<byte>	 bytes;
	const char *images[] = { "menus/menu_box_dark.tga", "menus/menu_blendbox.jpg", "hud/static_menu.jpg" };
	idStr		paths[ 3 ];
	const bool		 overlay = title == "jk3";
	for ( int i = 0; i < ( overlay ? 3 : 1 ); ++i ) {
		const idStr file = idStr( "gfx/" ) + images[ i ];
		idStr		path = idStr( "textures/" ) + title + "/hud/" + images[ i ];
		if ( !assets.Find( file, ref ) || !assets.Read( ref, bytes, 1024 * 1024 ) ||
			 !BindCampaignImage( ref, bytes, path ) ) {
			return false;
		}
		paths[ i ] = path;
	}
	materials += title + "/hud/menu_box_ingame\n{\nnoShadows\n{\nblend blend\nmap " + paths[ 0 ] + "\nclamp\n}\n}\n";
	if ( !overlay ) {
		return true;
	}
	materials += "jk3/hud/menu_blendbox\n{\nnoShadows\n{\nblend add\nmap " + paths[ 1 ] +
				 "\nclamp\n}\n{\nblend gl_dst_color, gl_one\nmap " + paths[ 2 ] + "\nscroll time, 0\n}\n}\n";
	return true;
}
