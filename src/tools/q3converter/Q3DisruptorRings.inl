// Copyright (C) 2026 JKX
// The three disruptor impacts have identical cylinder blocks in the
// two games. The thermal bundle already owns gfx/misc/shockwave.
static bool DisruptorCylinder( idLexer &lex, idStr &output, int index ) {
	int		life	= 0;
	int		longest = 0;
	idVec4	tint( 1, 1, 1, 1 );
	idVec3	radii[ 2 ] = { idVec3( 1, 1, 0 ), idVec3( 1, 1, 0 ) };
	idToken field;
	while ( lex.ReadToken( &field ) && field != "}" ) {
		if ( !field.Icmp( "life" ) ) {
			life = lex.ParseInt( );
			idToken maximum;
			longest = lex.CheckTokenType( TT_NUMBER, 0, &maximum ) ? maximum.GetIntValue( ) : life;
		} else if ( !field.Icmp( "rgb" ) ) {
			if ( !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "start" ) ) {
				return false;
			}
			for ( int i = 0; i < 3; ++i ) {
				tint[ i ] = lex.ParseFloat( );
			}
			if ( !lex.ExpectTokenString( "}" ) ) {
				return false;
			}
		} else if ( !field.Icmp( "size" ) || !field.Icmp( "size2" ) || !field.Icmp( "alpha" ) ) {
			const bool alpha = !field.Icmp( "alpha" );
			if ( !lex.ExpectTokenString( "{" ) ) {
				return false;
			}
			const float start = lex.CheckTokenString( "start" ) ? lex.ParseFloat( ) : 1.f;
			if ( !lex.ExpectTokenString( "end" ) ) {
				return false;
			}
			const float end = lex.ParseFloat( );
			if ( !lex.ExpectTokenString( "flags" ) || !lex.ExpectTokenString( "linear" ) ||
				 !lex.ExpectTokenString( "}" ) || ( alpha && end != 0 ) ) {
				return false;
			}
			if ( alpha ) {
				tint.w = start;
			} else {
				radii[ field.Icmp( "size" ) ? 1 : 0 ].Set( start, end, 0 );
			}
		} else if ( !field.Icmp( "length" ) ) {
			if ( !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "start" ) || lex.ParseFloat( ) != 1 ||
				 !lex.ExpectTokenString( "}" ) ) {
				return false;
			}
		} else if ( !field.Icmp( "shader" ) || !field.Icmp( "shaders" ) ) {
			if ( !lex.ExpectTokenString( "[" ) || !lex.ExpectTokenString( "gfx/misc/shockwave" ) ||
				 !lex.ExpectTokenString( "]" ) ) {
				return false;
			}
		} else {
			return false;
		}
	}
	if ( field != "}" || life <= 0 || longest < life || longest > 10000 || lex.HadError( ) ) {
		return false;
	}
	output +=
		va( "\"life%d\" \"%d\"\n\"maxLife%d\" \"%d\"\n\"extent%d\" \"0 1 1\"\n", index, life, index, longest, index );
	output += va( "\"size_%d\" \"%s\"\n", index, radii[ 0 ].ToString( 4 ) );
	output += va( "\"size2_%d\" \"%s\"\n", index, radii[ 1 ].ToString( 4 ) );
	output += va( "\"tint%d\" \"%s\"\n", index, tint.ToString( 4 ) );
	return true;
}

static bool DisruptorRings( assetSet_t &assets, idStr &output ) {
	const char *const names[]	 = { "wall_impact", "alt_miss", "alt_hit" };
	const char *const profiles[] = { "wall", "miss", "hit" };
	for ( int i = 0; i < 3; ++i ) {
		const idStr			  path = va( "effects/disruptor/%s.efx", names[ i ] );
		assetReference_t	  source;
		idList<unsigned char> bytes;
		if ( !assets.Find( path, source ) || !assets.Read( source, bytes, 65536 ) ) {
			return false;
		}
		bytes.Append( 0 );
		idLexer lex( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
		lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, path );
		output += va( "entityDef disruptor_%s_ring\n{\n\"spawnclass\" \"jkxDisruptorImpact\"\n"
					  "\"material\" \"jkx/thermal/shockwave\"\n",
					  profiles[ i ] );
		idToken type;
		int		count = 0;
		while ( lex.ReadToken( &type ) ) {
			if ( !type.Icmp( "Cylinder" ) ) {
				if ( !lex.ExpectTokenString( "{" ) || !DisruptorCylinder( lex, output, count ) ) {
					return false;
				}
				++count;
			} else if ( !lex.SkipBracedSection( true ) ) {
				return false;
			}
		}
		if ( count != ( i ? 2 : 1 ) || lex.HadError( ) ) {
			return false;
		}
		output += "}\n";
	}
	return true;
}
