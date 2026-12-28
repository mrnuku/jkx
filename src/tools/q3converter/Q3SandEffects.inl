// Copyright (C) 2026 JKX
// AI_SandCreature and its animation events share the spray. Share the campaign
// creature bundle's output budget and rollback list for all sidecars.
static bool ExportSandEffects( assetSet_t &assets, uint64_t &output, idList<idStr> &owned ) {
	idStr		sounds;
	const char *names[] = { "sand_move", "sand_move_breach", "sand_spray", "sand_dive" };
	for ( const char *name : names ) {
		idStr		  effect;
		idList<idStr> samples;
		if ( !BuildSandPulse( assets, name, effect, samples ) ||
			 !PublishSceneMedia( va( "effects/jk3/sand/%s.fx", name ), effect.c_str( ), effect.Length( ), output,
								 owned ) ) {
			return false;
		}
		if ( !samples.Num( ) ) {
			continue;
		}
		sounds += va( "jk3/sand/%s\n{\nminDistance 40\nmaxDistance 600\n", name );
		for ( int i = 0; i < samples.Num( ); ++i ) {
			idFile_Memory audio;
			idStr		  leaf = samples[ i ];
			leaf.StripPath( );
			leaf.SetFileExtension( "wav" );
			const idStr path = "sound/jk3/sand/" + leaf;
			if ( !BuildCampaignSound( assets, samples[ i ], audio ) ||
				 !PublishSceneMedia( path, audio.GetDataPtr( ), audio.Length( ), output, owned ) ) {
				return false;
			}
			sounds += path + "\n";
		}
		sounds += "}\n";
	}
	// danger.shader offsets the mark above the sand. Both shaders
	// modulate alpha rather than adding light to the surface.
	idStr		materials;
	const char *images[] = { "textures/danger/sand_decal1.png", "gfx/effects/wclouda.tga", "gfx/misc/steam.jpg",
							 "gfx/sprites/cry_rock_md.tga" };
	for ( int i = 0; i < 4; ++i ) {
		assetReference_t ref;
		idList<byte>	 bytes;
		idStr			 leaf = images[ i ];
		leaf.StripPath( );
		idStr path = "textures/jk3/sand/" + leaf;
		if ( !assets.Find( images[ i ], ref ) || !assets.Read( ref, bytes ) ||
			 !PublishSceneImage( ref, bytes, path, output, owned ) ) {
			return false;
		}
		leaf.StripFileExtension( );
		materials += i ? "jk3/sand/" + leaf + "\n{\n" : idStr( "jk3/sand/sand_decal\n{\npolygonOffset\n" );
		materials += "translucent\nnoShadows\ntwoSided\n{\n";
		materials += i == 2 ? "blend add\n" : "blend blend\n";
		materials += "map " + path + "\nvertexColor\n}\n}\n";
	}
	return PublishSceneMedia( "materials/jk3/sand.mtr", materials.c_str( ), materials.Length( ), output, owned ) &&
		   PublishSceneMedia( "sound/jk3_sand.sndshd", sounds.c_str( ), sounds.Length( ), output, owned );
}
