#include "Q3SaberProfile.inl"

// Resolve source identity here, never from mounted game data.
static bool SaberCatalog( assetSet_t &assets, idStr &definitions, idStr &jobs, idStr &defaultModel ) {
	idList<assetReference_t> files;
	if ( !assets.List( "ext_data/sabers", ".sab", files ) ) {
		return false;
	}
	idDict names;
	idDict meshes;
	idDict sounds;
	idDict defaults;
	SaberProfileDefaults( defaults );
	int	   authoredSounds = 0;
	int	   available = 0;
	for ( int i = 0; i < files.Num( ); ++i ) {
		idList<byte> bytes;
		const idStr	 path = files[ i ].name;
		if ( !Source( assets, path, bytes ) ) {
			return false;
		}
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags | LEXFL_ONLYSTRINGS );
		idToken name;
		while ( lex.ReadToken( &name ) ) {
			name.ToLower( );
			if ( !name.Length( ) || strspn( name, "abcdefghijklmnopqrstuvwxyz0123456789_" ) != name.Length( ) ||
				 names.FindKey( name ) || !lex.ExpectTokenString( "{" ) ) {
				common->Warning( "jkxQ3Convert: invalid saber %s in %s", name.c_str( ), path.c_str( ) );
				return false;
			}
			names.Set( name, path );
			idDict	data;
			int		restrictions = 0;
			idToken key;
			while ( lex.ReadToken( &key ) && key != "}" ) {
				idToken value;
				if ( !lex.ReadToken( &value ) || value == "}" || strpbrk( key, "\"{}\\\r\n" ) ||
					 strpbrk( value, "\"{}\\\r\n" ) ) {
					return false;
				}
				if ( !idStr::Icmpn( key, "inherit", 7 ) || !key.Icmp( "hilt" ) ||
					 ( !idStr::Icmpn( key, "sound", 5 ) && ( value.Find( ".." ) >= 0 || strpbrk( value, " ;+" ) ) ) ) {
					return false;
				}
				SaberProfileField( data, key, value, restrictions );
			}
			const int authoredFields = data.GetNumKeyVals( );
			data.SetDefaults( &defaults );
			const int blades = data.GetInt( "numBlades", "1" );
			idStr	  model	 = data.GetString( "saberModel" );
			model.ToLower( );
			if ( key != "}" || lex.HadError( ) || blades < 1 || blades > 8 || model.Find( "models/" ) != 0 ||
				 model.Find( ".." ) >= 0 ) {
				return false;
			}
			assetReference_t ref;
			if ( !assets.Find( model, ref ) ) {
				common->Printf( "Academy saber unavailable %s missing %s\n", name.c_str( ), model.c_str( ) );
				continue;
			}
			if ( name == "single_1" ) {
				defaultModel = model;
			}
			idStr	   stem = meshes.GetString( model );
			const bool invisible =
				model == "models/weapons2/noweap/noweap.glm" && data.GetFloat( "saberLength", "32" ) == 0;
			SaberBladeLimits( data, invisible );
			if ( !invisible && !stem.Length( ) ) {
				stem = "sab_" + name;
				meshes.Set( model, stem );
				jobs += va( "skeletal-skin %s *default - %s\n", model.c_str( ), stem.c_str( ) );
				definitions += va( "model %s_model {\nmesh models/jk3/%s.md5mesh\n}\n", stem.c_str( ), stem.c_str( ) );
			}
			definitions += va( "entityDef jk3_saber_%s {\n", name.c_str( ) );
			if ( !invisible ) {
				definitions += va( "\"hilt\" \"%s_model\"\n", stem.c_str( ) );
			}
			for ( int k = 0; k < data.GetNumKeyVals( ); ++k ) {
				const idKeyValue *entry = data.GetKeyVal( k );
				idStr			  value = entry->GetValue( );
				if ( !idStr::Icmpn( entry->GetKey( ), "sound", 5 ) ) {
					value.ToLower( );
					if ( !assets.Find( value, ref ) ) {
						value.SetFileExtension( "mp3" );
					}
					if ( !assets.Find( value, ref ) ) {
						common->Printf( "Academy saber %s missing sound %s\n", name.c_str( ), value.c_str( ) );
						continue;
					}
					if ( !sounds.FindKey( value ) ) {
						// Existing receipts reuse numbered sound jobs. Additional
						// default cues must not renumber the authored samples.
						idStr sound;
						if ( k < authoredFields ) {
							sound = va( "sab_audio_%d", authoredSounds++ );
						} else {
							sound = "sab_default_" + entry->GetKey( );
							sound.ToLower( );
						}
						sounds.Set( value, sound );
						jobs += va( "sound %s %s\n", value.c_str( ), sound.c_str( ) );
					}
					value = va( "sound/jk3/%s.wav", sounds.GetString( value ) );
				}
				definitions += va( "\"%s\" \"%s\"\n", entry->GetKey( ).c_str( ), value.c_str( ) );
			}
			for ( int blade = 1; blade <= blades; ++blade ) {
				if ( !AcademyBladeTag( assets, model, blade, definitions ) ) {
					common->Warning( "jkxQ3Convert: missing blade %d on %s", blade, model.c_str( ) );
					return false;
				}
			}
			definitions += "}\n";
			++available;
		}
	}
	common->Printf( "Academy sabers %d files %d definitions %d available %d models %d sounds\n", files.Num( ),
					names.GetNumKeyVals( ), available, meshes.GetNumKeyVals( ), sounds.GetNumKeyVals( ) );
	return defaultModel.Length( ) != 0;
}
