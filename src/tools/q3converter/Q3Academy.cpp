// Academy campaign imports. Keep generated files out of the mounted asset paths
// until staging has checked ownership of the complete batch.
#include "Q3Academy.h"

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

} // namespace

bool ExportAcademyCampaign( assetSet_t &assets, const idCmdArgs &args ) {
	const idStr task = args.Argv( 3 );
	return task == "environment" && Environment( assets );
}
} // namespace q3converter
