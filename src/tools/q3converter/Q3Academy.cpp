// Academy campaign imports. Keep generated files out of the mounted asset paths
// until staging has checked ownership of the complete batch.
#include "Q3Academy.h"
#include "../../idlib/LangDict.h"

namespace q3converter {
namespace {
const int lexerFlags =
	LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_ALLOWPATHNAMES;

bool WriteAsset( const idStr &name, const void *bytes, int size ) {
	const idStr path	= "q3campaign/" + name;
	const idStr pending = path + ".pending";
	if ( size <= 0 || fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		return false;
	}
	bool success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL && file->Write( bytes, size ) == size && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, path ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	common->Printf( "jkxQ3Convert: campaign output %s\n", name.c_str( ) );
	return true;
}

bool WriteText( const idStr &path, const idStr &text ) {
	return WriteAsset( path, text.c_str( ), text.Length( ) );
}

bool Source( assetSet_t &assets, const char *path, idList<byte> &bytes ) {
	assetReference_t ref;
	if ( !assets.Find( path, ref ) || !assets.Read( ref, bytes ) || !bytes.Num( ) ) {
		common->Warning( "jkxQ3Convert: missing Academy input %s", path );
		return false;
	}
	bytes.Append( 0 );
	return true;
}

bool CopyImage( assetSet_t &assets, const char *source, const idStr &path ) {
	idList<byte> bytes;
	return Source( assets, source, bytes ) && WriteAsset( path, bytes.Ptr( ), bytes.Num( ) - 1 );
}

struct image_t {
	const char *shader;
	const char *source;
};

const image_t images[] = {
	{ "gfx/effects/fire2", "gfx/effects/fire2.jpg" }, { "gfx/effects/fire3", "gfx/effects/fire3.jpg" },
	{ "gfx/effects/fire4", "gfx/effects/fire4.jpg" }, { "gfx/misc/black_smoke2", "gfx/effects/black_smoke2.tga" },
	{ "gfx/misc/steam", "gfx/misc/steam.jpg" },		  { "wake", "gfx/misc/splash.jpg" } };

struct range_t {
	double v[ 6 ] = { };
	int	   count  = 2;

	bool Read( const idDict &dict, const char *key, int width = 2, double fallback = 0 ) {
		count			  = width;
		const char *value = dict.GetString( key );
		if ( !*value ) {
			for ( int i = 0; i < width; ++i ) {
				v[ i ] = fallback;
			}
			return true;
		}
		int i = 0;
		while ( *value && i < width ) {
			char *end = NULL;
			v[ i ]	  = strtod( value, &end );
			if ( end == value || !( v[ i ] >= -1e8 && v[ i ] <= 1e8 ) ) {
				return false;
			}
			value = end;
			++i;
		}
		if ( width == 2 && i == 1 ) {
			v[ 1 ] = v[ 0 ];
			++i;
		}
		if ( width == 2 && v[ 0 ] > v[ 1 ] ) {
			const double first = v[ 0 ];
			v[ 0 ]			   = v[ 1 ];
			v[ 1 ]			   = first;
		}
		return !*value && i == width;
	}

	idStr Format( double divisor = 1, bool square = false ) const {
		idStr result;
		for ( int i = 0; i < count; ++i ) {
			if ( i ) {
				result += ",";
			}
			result += va( "%g", v[ i ] / divisor );
			if ( square ) {
				result += va( ",%g", v[ i ] / divisor );
			}
		}
		return result;
	}
};

bool Particle( idLexer &lex, const char *name, int index, idStr &output ) {
	idToken		token;
	idDict		fields;
	idList<int> shaders;
	idStr		prefix;
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	while ( lex.ReadToken( &token ) ) {
		if ( token == "}" ) {
			if ( prefix.IsEmpty( ) ) {
				break;
			}
			prefix.Clear( );
		} else if ( token.Icmp( "shaders" ) == 0 ) {
			if ( !lex.ExpectTokenString( "[" ) ) {
				return false;
			}
			while ( lex.ReadToken( &token ) && token != "]" ) {
				int i = 0;
				while ( i < int( sizeof( images ) / sizeof( images[ 0 ] ) ) && token.Icmp( images[ i ].shader ) != 0 ) {
					++i;
				}
				if ( i == int( sizeof( images ) / sizeof( images[ 0 ] ) ) ) {
					return false;
				}
				shaders.Append( i );
			}
		} else if ( !token.Icmp( "size" ) || !token.Icmp( "alpha" ) || !token.Icmp( "rgb" ) ) {
			if ( !prefix.IsEmpty( ) || !lex.ExpectTokenString( "{" ) ) {
				return false;
			}
			prefix = token + ".";
		} else {
			idStr value;
			lex.ReadRestOfLine( value );
			value.StripTrailingWhitespace( );
			fields.Set( prefix + token, value );
		}
	}
	range_t life;
	range_t count;
	range_t size;
	range_t end;
	range_t fade;
	range_t finalFade;
	range_t tint;
	range_t origin;
	range_t velocity;
	range_t acceleration;
	range_t gravity;
	range_t rotation;
	if ( token != "}" || !prefix.IsEmpty( ) || !shaders.Num( ) || !life.Read( fields, "life", 2, 1000 ) ||
		 !count.Read( fields, "count", 2, 1 ) || !size.Read( fields, "size.start", 2, 1 ) ||
		 !end.Read( fields, "size.end" ) || !fade.Read( fields, "alpha.start", 2, 1 ) ||
		 !finalFade.Read( fields, "alpha.end" ) || !tint.Read( fields, "rgb.start", 6, 1 ) ||
		 !origin.Read( fields, "origin", 6 ) || !velocity.Read( fields, "velocity", 6 ) ||
		 !acceleration.Read( fields, "acceleration", 6 ) || !gravity.Read( fields, "gravity" ) ||
		 !rotation.Read( fields, "rotation" ) ) {
		return false;
	}
	if ( !fields.FindKey( "size.end" ) ) {
		end = size;
	}
	acceleration.v[ 2 ] += gravity.v[ 0 ];
	acceleration.v[ 5 ] += gravity.v[ 1 ];
	for ( int i = 0; i < shaders.Num( ); ++i ) {
		const image_t &image	= images[ shaders[ i ] ];
		idStr		   material = image.shader;
		material.StripPath( );
		output += va( "emitter \"%s_%d_%d\" { duration 0.2,0.2 count ", name, index, i );
		output += count.Format( shaders.Num( ) ) + "\nsprite { duration " + life.Format( 1000 );
		output += idStr( image.source ).Find( ".tga" ) >= 0 ? "  material " : " blend add material ";
		output += "\"jk3/env/" + material + "\"\nstart { position { box " + origin.Format( ) + " } velocity { box " +
				  velocity.Format( );
		output += " } acceleration { box " + acceleration.Format( ) + " } rotate { box " + rotation.Format( 360 );
		output += " } size { box " + size.Format( 1, true ) + " } tint { box " + tint.Format( ) + " } fade { box " +
				  fade.Format( );
		output += " } }\nmotion { size { envelope linear } fade { envelope linear } }\nend { size { box ";
		output += end.Format( 1, true ) + " } fade { box " + finalFade.Format( ) + " } }\n}\n}\n";
	}
	return true;
}

bool Environment( assetSet_t &assets ) {
	idStr materials;
	for ( const image_t &image : images ) {
		idStr material = image.shader;
		material.StripPath( );
		idStr leaf = image.source;
		leaf.StripPath( );
		const idStr path = "textures/jk3/env/" + leaf;
		if ( !CopyImage( assets, image.source, path ) ) {
			return false;
		}
		materials += "jk3/env/" + material + "\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend ";
		materials += leaf.Find( ".tga" ) >= 0 ? "blend" : "add";
		materials += "\nmap " + path + "\nclamp\nvertexColor\n}\n}\n";
	}
	const char *effects[] = { "fire_wall", "waterfall_mist", "waterfall_splash" };
	for ( const char *name : effects ) {
		idList<byte> data;
		const idStr	 path = va( "effects/env/%s.efx", name );
		if ( !Source( assets, path, data ) ) {
			return false;
		}
		idLexer lex( ( const char * )data.Ptr( ), data.Num( ) - 1, path, lexerFlags );
		idStr	output = va( "effect effects/jk3/%s\n{\nsize 512\n", name );
		idToken token;
		int		index = 0;
		while ( lex.ReadToken( &token ) ) {
			if ( ( token.Icmp( "Particle" ) && token.Icmp( "OrientedParticle" ) ) ||
				 !Particle( lex, name, index, output ) ) {
				common->Warning( "jkxQ3Convert: bad particle %s line %d", name, lex.GetLineNum( ) );
				return false;
			}
			++index;
		}
		if ( lex.HadError( ) || index != ( idStr::Cmp( name, "waterfall_mist" ) == 0 ? 1 : 2 ) ||
			 !WriteText( va( "effects/jk3/%s.fx", name ), output + "}\n" ) ) {
			return false;
		}
	}
	return WriteText( "materials/jk3/env.mtr", materials );
}

struct caption_t {
	const char *table;
	const char *ref;
};

#define YAVIN_CAPTION( table, ref ) { table, ref },
const caption_t captions[] = {
#include "Q3AcademyCaptions.inc"
};
#undef YAVIN_CAPTION
const char *languages[] = { "english", "french", "german", "spanish" };

bool NextLine( const char *&cursor, idStr &line ) {
	if ( !*cursor ) {
		return false;
	}
	const char *start = cursor;
	while ( *cursor && *cursor != '\n' && *cursor != '\r' ) {
		++cursor;
	}
	line.Clear( );
	line.Append( start, int( cursor - start ) );
	while ( *cursor == '\r' || *cursor == '\n' ) {
		++cursor;
	}
	return true;
}

// The retail .str files contain literal embedded quotes. Preserve everything
// between the first and last quote of each LANG line.
bool StringTable( assetSet_t &assets, const char *language, const char *table, idDict &values ) {
	idList<byte> bytes;
	if ( !Source( assets, va( "strings/%s/%s.str", language, table ), bytes ) ) {
		return false;
	}
	idStr		converted;
	const char *cursor = ( const char * )bytes.Ptr( );
	// Keep the exact punctuation of the source strings. LangDict's runtime
	// legacy font conversion folds typographic characters to ASCII.
	if ( !LangDict_IsUtf8( cursor, bytes.Num( ) - 1 ) ) {
		const unsigned short punctuation[] = { 0x20AC, 0x0000, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
											   0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x0000, 0x017D, 0x0000,
											   0x0000, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
											   0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x0000, 0x017E, 0x0178 };
		for ( int i = 0; i < bytes.Num( ) - 1; ++i ) {
			const byte		   b  = bytes[ i ];
			const unsigned int cp = b >= 128 && b < 160 ? punctuation[ b - 128 ] : b;
			if ( !cp ) {
				return false;
			}
			char encoded[ UTF8_MAX_BYTES ];
			converted.Append( encoded, LangDict_EncodeUtf8( cp, encoded ) );
		}
		cursor = converted.c_str( );
	}
	idStr		line;
	idStr		ref;
	idStr		english;
	const idStr want = va( "LANG_%s", language );
	values.Clear( );
	while ( NextLine( cursor, line ) ) {
		const int split = line.Find( ' ' );
		const int tab	= line.Find( '\t' );
		const int n		= split < 0 || ( tab >= 0 && tab < split ) ? tab : split;
		if ( n <= 0 ) {
			continue;
		}
		const idStr key = line.Left( n );
		if ( key == "REFERENCE" ) {
			idLexer lex( line.c_str( ), line.Length( ), table, lexerFlags | LEXFL_ONLYSTRINGS );
			idToken token;
			if ( !lex.ReadToken( &token ) || !lex.ReadToken( &token ) ) {
				return false;
			}
			ref = token;
			english.Clear( );
		} else if ( !ref.IsEmpty( ) && ( key == "LANG_ENGLISH" || !key.Icmp( want ) ) ) {
			const int first = line.Find( '"' );
			const int last	= line.Last( '"' );
			if ( first < 0 || last <= first ) {
				return false;
			}
			idStr value = line.Mid( first + 1, last - first - 1 );
			if ( key == "LANG_ENGLISH" ) {
				english = value;
			}
			if ( !key.Icmp( want ) ) {
				if ( values.FindKey( ref ) ) {
					return false;
				}
				values.Set( ref, !value.Icmp( "#same" ) ? english.c_str( ) : value.c_str( ) );
			}
		}
	}
	return values.GetNumKeyVals( ) != 0;
}

bool AddString( idStr &output, int slot, idStr value ) {
	idStr check = value;
	check.StripTrailingWhitespace( );
	if ( check.IsEmpty( ) ) {
		return false;
	}
	value.Replace( "\\", "\\\\" );
	value.Replace( "\"", "\\\"" );
	value.Replace( "\t", "\\t" );
	output += va( "\"#str_%d\" \"%s\"\n", slot, value.c_str( ) );
	return true;
}

bool Presentation( assetSet_t &assets ) {
	for ( const char *language : languages ) {
		idDict values;
		idStr  text = "{\n";
		int	   slot = 91100000;
		idStr  table;
		for ( const caption_t &entry : captions ) {
			if ( table != entry.table ) {
				if ( values.GetNumKeyVals( ) ) {
					return false;
				}
				table = entry.table;
				if ( !StringTable( assets, language, table, values ) ) {
					return false;
				}
			}
			idStr value = values.GetString( entry.ref );
			if ( !values.FindKey( entry.ref ) ) {
				return false;
			}
			values.Delete( entry.ref );
			if ( !AddString( text, slot, value ) ) {
				// German Yavin reuses this Academy2 line with a blank translation.
				idDict fallback;
				if ( idStr::Cmp( entry.ref, "09ROP004_Y1" ) || !StringTable( assets, language, "academy2", fallback ) ||
					 !AddString( text, slot, fallback.GetString( "09ROP004" ) ) ) {
					return false;
				}
			}
			++slot;
		}
		if ( values.GetNumKeyVals( ) || !WriteText( va( "strings/%s_jk3_captions.lang", language ), text + "}\n" ) ) {
			return false;
		}
		text = "{\n";
		if ( !StringTable( assets, language, "objectives", values ) ||
			 !AddString( text, 91000001, values.GetString( "YAVIN1_OBJ1" ) ) ||
			 !AddString( text, 91000002, values.GetString( "YAVIN1_OBJ2" ) ) ||
			 !StringTable( assets, language, "sp_ingame", values ) ||
			 !AddString( text, 91000003, values.GetString( "MISSIONFAILED_ROSH" ) ) ||
			 !WriteText( va( "strings/%s_jk3_objectives.lang", language ), text + "}\n" ) ) {
			return false;
		}
	}
	return WriteText(
		"def/jk3_presentation.def",
		"entityDef jk3_presentation\n{\n\"objective_YAVIN1_OBJ1\" \"#str_91000001\"\n"
		"\"objective_YAVIN1_OBJ2\" \"#str_91000002\"\n\"failure_MISSIONFAILED_ROSH\" \"#str_91000003\"\n}\n" );
}

bool ReadGenerated( const idStr &path, idStr &text ) {
	void	 *buffer = NULL;
	const int length = fileSystem->ReadFile( path, &buffer );
	if ( !buffer ) {
		return false;
	}
	text = ( const char * )buffer;
	fileSystem->FreeFile( buffer );
	text.Replace( "\r\n", "\n" );
	return length > 0;
}

bool Script( const idCmdArgs &args, bool link ) {
	const idStr stem = args.Argv( 4 );
	idStr		script;
	if ( ( stem != "yavin1" && stem != "yavin1b" ) || !ReadGenerated( "maps/jk3/" + stem + ".script", script ) ) {
		return false;
	}
	if ( link ) {
		idDict seen;
		for ( int i = 5; i < args.Argc( ); ++i ) {
			idStr		part;
			const idStr name = args.Argv( i );
			if ( name.Find( stem + "_" ) != 0 || name.Find( ".." ) >= 0 || name.Find( '/' ) >= 0 ||
				 name.Find( '\\' ) >= 0 || seen.FindKey( name ) ||
				 !ReadGenerated( "script/jk3/" + name + ".script", part ) ||
				 part.Find( "void icarus_" + name + "( entity owner )" ) < 0 ) {
				return false;
			}
			seen.Set( name, "1" );
			script += "\n" + part;
		}
		return seen.GetNumKeyVals( ) && WriteText( "maps/jk3/" + stem + ".linked", script + "\nvoid main() {}\n" );
	}
	const char *cursor = script.c_str( );
	idStr		line;
	idStr		output;
	idDict		seen;
	const idStr prefix = "sound/jk3/" + stem + "_cue_";
	while ( NextLine( cursor, line ) ) {
		if ( line.Find( "// ICARUS sample " ) != 0 ) {
			continue;
		}
		line			= line.Mid( 17, line.Length( ) - 17 );
		const int split = line.Find( ' ' );
		if ( split <= prefix.Length( ) || line.Find( prefix ) != 0 ) {
			return false;
		}
		const idStr shader = line.Left( split );
		const idStr ref	   = line.Mid( split + 1, line.Length( ) - split - 1 );
		int			slot   = 91100000;
		for ( const caption_t &entry : captions ) {
			if ( !ref.Icmp( entry.ref ) ) {
				if ( seen.FindKey( shader ) ) {
					return false;
				}
				seen.Set( shader, "1" );
				output += va( "lipSync %s\n{\ntext \"#str_%d\"\n}\n", shader.c_str( ), slot );
				break;
			}
			++slot;
		}
	}
	return !output.IsEmpty( ) && WriteText( "lipsync/jk3_" + stem + "_captions.lipsync", output );
}

} // namespace

bool ExportAcademyCampaign( assetSet_t &assets, const idCmdArgs &args ) {
	const idStr task = args.Argv( 3 );
	if ( task == "presentation" ) {
		return Presentation( assets );
	}
	if ( task == "link" || task == "captions" ) {
		return Script( args, task == "link" );
	}
	return task == "environment" && Environment( assets );
}
} // namespace q3converter
