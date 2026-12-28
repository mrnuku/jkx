// Copyright (C) 2026 JKX
// CG_Credits_Init. Both archives provide one English roll, including the
// Academy language packs which explicitly reference the English copy.
static idStr CreditName( idStr name ) {
	name.ToLower( );
	bool first = true;
	for ( int i = 0; i < name.Length( ); ++i ) {
		const char c = name[ i ];
		if ( first ) {
			name[ i ] = idStr::ToUpper( c );
		}
		// Initials, hyphenated names and the original LucasArts casing.
		first = c == ' ' || c == '-' || c == '.' || c == '(' || c == ')' || c == '\'';
	}
	const int mc = name.Find( " Mc" );
	if ( mc >= 0 && mc + 3 < name.Length( ) ) {
		name[ mc + 3 ] = idStr::ToUpper( name[ mc + 3 ] );
	}
	name.Replace( "Lucasarts", "LucasArts" );
	return name;
}

static bool ExportCredits( assetSet_t &assets ) {
	const bool		 academy = outputNamespace.academy;
	assetReference_t ref;
	idList<byte>	 bytes;
	if ( !assets.Find( academy ? "strings/english/credits.str" : "strip/credits.sp", ref ) ||
		 !assets.Read( ref, bytes, 128 * 1024 ) ) {
		return false;
	}
	bytes.Append( 0 );
	const idStr source = reinterpret_cast<const char *>( bytes.Ptr( ) );
	const int	start  = source.Find( "\"(#CARD)" );
	const int	end	   = start < 0 ? -1 : source.Find( '"', start + 1 );
	if ( end < 0 ) {
		return false;
	}
	idStr text = source.Mid( start + 1, end - start - 1 );
	text.Replace( "\xa9", "\xc2\xa9" );
	text.Replace( "\xae", "\xc2\xae" );
	const idStr stem   = idStr( outputNamespace.assets ) + "_credits";
	idStr		output = "entityDef " + stem + " {\n";
	idStr		mode;
	int			cards = 0;
	int			rows  = 0;
	int			pos	  = 0;
	while ( pos < text.Length( ) ) {
		const int stop = text.Find( "\\n", true, pos );
		idStr	  line = text.Mid( pos, ( stop < 0 ? text.Length( ) : stop ) - pos );
		pos			   = stop < 0 ? text.Length( ) : stop + 2;
		if ( line.Icmpn( "(#", 2 ) == 0 ) {
			mode = line;
			continue;
		}
		const bool card	  = mode == "(#CARD)";
		const bool title  = mode == "(#TITLE)";
		const bool dotted = mode == "(#DOTENTRY)";
		if ( ( !card && !title && !dotted && mode != "(#LINE)" ) || ( card && rows ) ) {
			return false;
		}
		idStrList names;
		if ( card || dotted ) {
			int		  split = line.Find( ';' );
			const int first = split;
			while ( split >= 0 && split + 1 < line.Length( ) ) {
				const int begin = split + 1;
				split			= line.Find( ';', begin );
				idStr name		= CreditName( line.Mid( begin, ( split < 0 ? line.Length( ) : split ) - begin ) );
				if ( name.IsEmpty( ) ) {
					continue;
				}
				int index = names.Num( );
				while ( index > 0 ) {
					const idStr &prior = names[ index - 1 ];
					if ( idStr::Cmp( prior.c_str( ) + prior.Last( ' ' ) + 1, name.c_str( ) + name.Last( ' ' ) + 1 ) <=
						 0 ) {
						break;
					}
					--index;
				}
				names.Insert( name, index );
			}
			if ( first >= 0 ) {
				line.CapLength( first );
			}
		}
		if ( card || title ) {
			line.ToUpper( );
		}
		if ( card ) {
			output += va( "\"card%d\" \"%s\"\n\"count%d\" \"%d\"\n", cards, line.c_str( ), cards, names.Num( ) );
			for ( int i = 0; i < names.Num( ); ++i ) {
				output += va( "\"card%d_%d\" \"%s\"\n", cards, i, names[ i ].c_str( ) );
			}
			++cards;
		} else if ( dotted ) {
			for ( int i = 0; i < names.Num( ); ++i ) {
				output += va( "\"left%d\" \"%s\"\n\"right%d\" \"%s\"\n", rows, i ? "" : line.c_str( ), rows,
							  names[ i ].c_str( ) );
				++rows;
			}
		} else {
			rows += title ? 1 : 0;
			output += va( "\"row%d\" \"%s\"\n", rows, line.c_str( ) );
			rows += title ? 2 : 1;
		}
	}
	output += va( "\"cards\" \"%d\"\n\"rows\" \"%d\"\n}\n", cards, rows );
	if ( cards <= 0 || rows <= 0 ) {
		return false;
	}
	if ( academy ) {
		idStr music;
		for ( int i = 0; i < 2; ++i ) {
			const idStr cue	 = outputNamespace.Assets( "sound" ) + ( i ? "credits_dark" : "credits_light" );
			if ( !assets.Find( i ? "music/vjun3/vjun3_explore.mp3" : "music/endcredits.mp3", ref ) ) {
				return false;
			}
			const idStr file = RetailWavePath( ref.name );
			if ( fileSystem->ReadFile( file, NULL ) < 0 && !ExportResolvedSound( assets, ref, file ) ) {
				return false;
			}
			music += cue + "\n{\n" + file + "\n}\n";
		}
		if ( !PublishGeneratedFile( "sound/" + stem + ".sndshd", music.c_str( ), music.Length( ) ) ) {
			return false;
		}
	}
	return PublishGeneratedFile( "def/" + stem + ".def", output.c_str( ), output.Length( ) );
}
