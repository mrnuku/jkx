// Copyright (C) 2026 JKX
// Both games ship two open cylinders, each with a separate life and two
// blended radius envelopes. Reject other graphs instead of losing stages.
static bool ThermalNumber( idLexer &lexer, const char *key, float &value ) {
	idToken number;
	if ( !lexer.ExpectTokenString( key ) || !lexer.ReadToken( &number ) || number.type != TT_NUMBER ) {
		return false;
	}
	value = number.GetFloatValue( );
	return value > 0.0f && value <= 8192.0f;
}

static bool ThermalRadius( idLexer &lexer, const char *field, idVec3 &radius ) {
	return lexer.ExpectTokenString( field ) && lexer.ExpectTokenString( "{" ) &&
		   ThermalNumber( lexer, "start", radius.x ) && ThermalNumber( lexer, "end", radius.y ) &&
		   ThermalNumber( lexer, "parms", radius.z ) && radius.z < 100.0f && lexer.ExpectTokenString( "flags" ) &&
		   lexer.ExpectTokenString( "nonlinear" ) && lexer.ExpectTokenString( "linear" ) &&
		   lexer.ExpectTokenString( "}" );
}

static bool ThermalShockwave( assetSet_t &assets, idStr &text ) {
	const char			 *path = "effects/thermal/shockwave.efx";
	assetReference_t	  source;
	idList<unsigned char> bytes;
	if ( !assets.Find( path, source ) || !assets.Read( source, bytes, 8192 ) ) {
		return false;
	}
	bytes.Append( 0 );
	idLexer lexer( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	lexer.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, path );
	text += "entityDef thermal_shockwave\n{\n\"spawnclass\" \"jkxThermalShockwave\"\n\"material\" "
			"\"jkx/thermal/shockwave\"\n";
	for ( int i = 0; i < 2; ++i ) {
		float  life;
		float  offset;
		idVec3 size;
		idVec3 size2;
		float  start;
		if ( !lexer.ExpectTokenString( "Cylinder" ) || !lexer.ExpectTokenString( "{" ) ||
			 !lexer.ExpectTokenString( "count" ) || !lexer.ExpectTokenString( "1" ) ||
			 !ThermalNumber( lexer, "life", life ) || life != int( life ) ||
			 !ThermalNumber( lexer, "origin", offset ) || !lexer.ExpectTokenString( "0" ) ||
			 !lexer.ExpectTokenString( "0" ) || !ThermalRadius( lexer, "size", size ) ||
			 !ThermalRadius( lexer, "size2", size2 ) || !lexer.ExpectTokenString( "length" ) ||
			 !lexer.ExpectTokenString( "{" ) || !ThermalNumber( lexer, "start", start ) ) {
			return false;
		}
		float end = start;
		if ( !lexer.CheckTokenString( "}" ) &&
			 ( !ThermalNumber( lexer, "end", end ) || !lexer.ExpectTokenString( "flags" ) ||
			   !lexer.ExpectTokenString( "linear" ) || !lexer.ExpectTokenString( "}" ) ) ) {
			return false;
		}
		const char *tail[] = { "alpha", "{",	  "start", "1.0",	 "end", "0.0",
							   "flags", "linear", "}",	   "shader", "[",	"gfx/misc/shockwave",
							   "]",		"}" };
		for ( const char *token : tail ) {
			if ( !lexer.ExpectTokenString( token ) ) {
				return false;
			}
		}
		text += va( "\"life%d\" \"%d\"\n\"extent%d\" \"%g %g %g\"\n", i, int( life ), i, offset, start, end );
		text += va( "\"size_%d\" \"%s\"\n", i, size.ToString( 4 ) );
		text += va( "\"size2_%d\" \"%s\"\n", i, size2.ToString( 4 ) );
	}
	text += "}\n";
	idToken spare;
	return !lexer.ReadToken( &spare ) && !lexer.HadError( );
}
