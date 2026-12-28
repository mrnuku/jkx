// Copyright (C) 2026 JKX
// Outcast and Academy share the two death_smoke stages and the scrolling
// burn texture. Publish the shared material once for all four clients.
static bool Disintegration( assetSet_t &assets ) {
	const image_t media[] = { { "gfx/effects/alpha_smoke2", "gfx/effects/alpha_smoke2.tga" },
							  { "gfx/misc/black_smoke2", "gfx/effects/black_smoke2.tga" },
							  { "gfx/effects/whiteFlare", "gfx/effects/whiteflare.jpg" } };
	idList<byte>  bytes;
	const char	 *path = "effects/disruptor/death_smoke.efx";
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
	idStr	effects	  = "effect effects/jk2/disruptor_death_smoke\n{\nsize 128\n";
	idStr	materials = "jkx/disruptor/char\n{\nnoShadows\ntranslucent\npolygonOffset\n"
						"{\nblend blend\nmap _white\nvertexColor\n}\n}\n"
						"jkx/disruptor/burn\n{\nnoShadows\ntranslucent\npolygonOffset\n"
						"{\nblend add\nmap ";
	for ( int i = 0; i < 2; ++i ) {
		if ( !lex.ExpectTokenString( "Particle" ) ||
			 !Particle( lex, "death_smoke", i, effects, 0, false, media, 3, true, &materials, false, false, NULL, "jk2",
						"jkx/disruptor/death" ) ) {
			return false;
		}
	}
	idToken extra;
	if ( lex.ReadToken( &extra ) || lex.HadError( ) ) {
		return false;
	}
	idStr burn = "textures/jk2/disruptor/burn.tga";
	if ( !CampaignImage( assets, "gfx/effects/burn.tga", burn ) ) {
		return false;
	}
	materials += burn + "\nvertexColor\nscale 4,3\nscroll 1,0.6\n}\n}\n";
	for ( const image_t &image : media ) {
		idStr leaf = image.shader;
		leaf.StripPath( );
		idStr file = image.source;
		file.StripPath( );
		idStr texture = "textures/jk2/disruptor/" + file;
		if ( !CampaignImage( assets, image.source, texture ) ) {
			return false;
		}
		materials += "jkx/disruptor/death/" + leaf + "\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend ";
		materials += file.Find( ".jpg" ) >= 0 ? "add" : "blend";
		materials += "\nmap " + texture + "\nclamp\nvertexColor\n}\n}\n";
	}
	return WriteText( "materials/jk2/disintegration.mtr", materials ) &&
		   WriteText( "effects/jk2/disruptor_death_smoke.fx", effects + "}\n" );
}
