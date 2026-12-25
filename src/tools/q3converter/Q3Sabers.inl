#include "Q3SaberProfile.inl"

// Match idSoundShader::SetDefaultText under the extensionless decl key.
// A local implicit WAV works in SP, but WriteDecl cannot transmit it.
static bool BindSaberSound( assetSet_t &assets, idStr &shaders, const char *source, const char *stem ) {
	idStr sample;
	if ( !BindCampaignSound( assets, source, sample ) ) {
		return false;
	}
	shaders += va( "sound/jk3/%s\n{\n%s\n}\n", stem, sample.c_str( ) );
	return true;
}

static bool SaberPresentationMedia( assetSet_t &assets, idStr &shaders ) {
	for ( int i = 1; i <= 9; ++i ) {
		if ( !BindSaberSound( assets, shaders, va( "sound/weapons/saber/saberblock%d.mp3", i ),
							  va( "sab_block%d", i ) ) ) {
			return false;
		}
	}
	for ( int i = 1; i <= 4; ++i ) {
		if ( !BindSaberSound( assets, shaders, va( "sound/weapons/sword/swing%d.mp3", i ),
							  va( "sab_sword_swing%d", i ) ) ) {
			return false;
		}
	}
	for ( int i = 1; i <= 7; ++i ) {
		assetReference_t ref;
		const idStr		 source = va( "sound/weapons/sword/fall%d.mp3", i );
		if ( assets.Find( source, ref ) ) {
			if ( !BindSaberSound( assets, shaders, source.c_str( ), va( "sab_sword_fall%d", i ) ) ) {
				return false;
			}
		} else {
			common->Printf( "Academy sword fall sample unavailable %s\n", source.c_str( ) );
		}
	}
	return CopyImage( assets, "gfx/effects/sabers/swordtrail.jpg", "textures/jk3/swordtrail.jpg" ) &&
		   CopyImage( assets, "gfx/damage/saberburnmark2.tga", "textures/jk3/saberburnmark2.tga" ) &&
		   CopyImage( assets, "gfx/damage/saberglowmark.jpg", "textures/jk3/saberglowmark.jpg" );
}

// Resolve source identity here, never from mounted game data.
static bool SaberCatalog( assetSet_t &assets, idStr &definitions, idStr &jobs, idStr &defaultModel,
						  idStr *shaders = NULL ) {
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
			idDict	menu;
			int		restrictions = 0;
			idToken key;
			while ( lex.ReadToken( &key ) && key != "}" ) {
				idToken value;
				if ( !lex.ReadToken( &value ) || value == "}" || strpbrk( key, "\"{}\\\r\n" ) ||
					 strpbrk( value, "\"{}\\\r\n" ) ) {
					return false;
				}
				if ( !idStr::Icmpn( key, "inherit", 7 ) || !key.Icmp( "hilt" ) ||
					 ( SaberAudioField( key ) && ( value.Find( ".." ) >= 0 || strpbrk( value, " ;+" ) ) ) ) {
					return false;
				}
				SaberMenuField( menu, key, value );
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
			SaberMenuBlades( menu, blades, data );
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
				if ( SaberAudioField( entry->GetKey( ) ) ) {
					value.ToLower( );
					if ( !assets.Find( value, ref ) ) {
						value.SetFileExtension( "mp3" );
					}
					if ( !assets.Find( value, ref ) ) {
						common->Printf( "Academy saber %s missing sound %s\n", name.c_str( ), value.c_str( ) );
						continue;
					}
					if ( !sounds.FindKey( value ) ) {
						// Networked declarations use numbered cue IDs. Additional
						// default cues must not renumber the authored samples.
						idStr sound;
						if ( k < authoredFields ) {
							sound = va( "sab_audio_%d", authoredSounds++ );
						} else {
							sound = "sab_default_" + entry->GetKey( );
							sound.ToLower( );
						}
						sounds.Set( value, sound );
						if ( shaders && !BindSaberSound( assets, *shaders, value.c_str( ), sound.c_str( ) ) ) {
							return false;
						}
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
