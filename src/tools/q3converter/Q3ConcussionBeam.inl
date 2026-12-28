// Copyright (C) 2026 JKX
#include "Q3BeamLine.inl"

// FX_ConcAltShot always pairs a blue line with a shorter violet core.
// Import the ring independently so both campaigns and arenas use Academy
// media even when the Outcast presentation bundle isn't installed.
static bool ConcussionBeam( assetSet_t &assets ) {
	const char	*path = "effects/concussion/alt_ring.efx";
	idList<byte> bytes;
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	const image_t media[] = { { "gfx/effects/gcircle", "gfx/effects/gcircle.tga" },
							  { "gfx/misc/steam3", "gfx/misc/steam3.jpg" },
							  // gfx/misc/csparks aliases this image in effects.shader.
							  { "gfx/misc/csparks", "textures/flares/flare_ring2.png" },
							  { "gfx/effects/blueline", "gfx/effects/blueline.jpg" },
							  { "gfx/misc/whiteline2", "gfx/misc/whiteline2.jpg" } };
	// Both games use the same ring graph. Only arena sprites lose spin
	// over time and their rotation starts closer to the viewer.
	idStr ring;
	for ( int mode = 0; mode < 2; ++mode ) {
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
		if ( !lex.ExpectTokenString( "repeatDelay" ) || lex.ParseInt( ) <= 0 ) {
			return false;
		}
		const spriteRotation_t rotation = mode ? spriteRotation_t::ACADEMY_MP : spriteRotation_t::ACADEMY_SP;
		ring += mode ? "effect effects/jk3/concussion_ring_mp\n" : "effect effects/jk3/concussion_ring\n";
		ring += "{\nsize 128\n";
		for ( int i = 0; i < 3; ++i ) {
			if ( !lex.ExpectTokenString( i == 0 ? "OrientedParticle" : "Particle" ) ||
				 !Particle( lex, "ring", i, ring, 0, false, media, 3, true, NULL, false, false, NULL, NULL,
							"jk3/concussion", i == 0, false, false, rotation ) ) {
				return false;
			}
		}
		idToken extra;
		if ( lex.ReadToken( &extra ) || lex.HadError( ) ) {
			return false;
		}
		ring += "}\n";
	}
	idStr materials;
	for ( const image_t &image : media ) {
		idStr leaf = image.shader;
		leaf.StripPath( );
		idStr extension;
		idStr( image.source ).ExtractFileExtension( extension );
		idStr texture = "textures/jk3/concussion/" + leaf + "." + extension;
		if ( !CampaignImage( assets, image.source, texture ) ) {
			common->Warning( "jkxQ3Convert: cannot bind concussion image %s", image.source );
			return false;
		}
		const bool line = leaf == "blueline" || leaf == "whiteline2";
		materials += line ? "jk3/concussion_" : "jk3/concussion/";
		materials += leaf + "\n{\nnoShadows\ntranslucent\ntwoSided\n{\nblend ";
		materials += leaf == "csparks" ? "gl_src_alpha, gl_one" : "add";
		materials += "\nmap " + texture + "\nclamp\nvertexColor\n}\n}\n";
	}
	idStr beam = "effect effects/jk3/concussion_beam\n{\nsize 8192\n";
	AppendBeamLine( beam, "jk3/concussion", "blueline", 0.175f, 10, "1,1,1" );
	AppendBeamLine( beam, "jk3/concussion", "whiteline2", 0.15f, 7, "0.75,0.5,1" );
	return WriteText( "materials/jk3/concussion_beam.mtr", materials ) &&
		   WriteText( "effects/jk3/concussion_beam.fx", beam + "}\n" ) &&
		   WriteText( "effects/jk3/concussion_ring.fx", ring );
}
