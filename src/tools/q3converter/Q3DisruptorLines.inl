// Copyright (C) 2026 JKX
#include "Q3BeamLine.inl"

static bool ExportDisruptorLines( assetSet_t &assets ) {
	const idStr material = "materials/jk2/disruptor_lines.mtr";
	const char *const images[] = { "gfx/effects/redline.jpg", "gfx/misc/whiteline2.jpg" };
	// BSE registers one named graph per effect file.
	const idStr paths[] = {
		"textures/jk2/disruptor_redline.jpg", "textures/jk2/disruptor_whiteline.jpg", material,
		"effects/jk2/disruptor_main_sp.fx",	  "effects/jk2/disruptor_main_mp.fx",	  "effects/jk2/disruptor_alt.fx",
		"effects/jk2/disruptor_full.fx" };
	int existing = 0;
	bool	  localImages[ 2 ] = { };
	const int count			   = int( sizeof( paths ) / sizeof( paths[ 0 ] ) );
	for ( int i = 0; i < count; ++i ) {
		const idStr &path = paths[ i ];
		if ( fileSystem->ReadFile( path, NULL ) > 0 ) {
			++existing;
			if ( i < 2 ) {
				localImages[ i ] = true;
			}
		} else if ( !RefreshFileSlotAvailable( path ) ) {
			return false;
		}
	}
	if ( existing != 0 ) {
		// The two images can be owned independently by the retail pack.
		// Require every graph and the declaration even when both are borrowed.
		if ( existing - int( localImages[ 0 ] ) - int( localImages[ 1 ] ) != count - 2 ) {
			return false;
		}
		for ( int i = 0; i < 2; ++i ) {
			if ( localImages[ i ] ) {
				continue;
			}
#ifdef JKX_SETUP
			assetReference_t source;
			idList<byte>	 bytes;
			idStr			 path;
			if ( assets.Find( images[ i ], source ) && assets.Read( source, bytes, 1024u * 1024u ) &&
				 InstalledImage( source.name, bytes, path ) ) {
				continue;
			}
#endif
			return false;
		}
		return true;
	}

	// Both MP clients widen the primary shot and keep it for another 30 ms.
	// FX_DisruptorAltShot overlays a shorter yellow line only at full charge.
	const char *const pathsByMode[] = { "main_sp", "main_mp", "alt", "full" };
	idStr			  graphs[ 4 ];
	for ( int i = 0; i < 4; ++i ) {
		idStr &effects = graphs[ i ];
		effects += va( "effect effects/jk2/disruptor_%s\n{\nsize 8192\n", pathsByMode[ i ] );
		AppendBeamLine( effects, "jk2/disruptor", "redline",
						i == 0	 ? 0.12f
						: i == 1 ? 0.15f
								 : 0.175f,
						i == 0	 ? 4
						: i == 1 ? 6
								 : 10,
						"1,1,1" );
		if ( i == 3 ) {
			AppendBeamLine( effects, "jk2/disruptor", "whiteline", 0.15f, 7, "0.8,0.7,0" );
		}
		effects += "}\n";
	}
	idStr		  materials;
	uint64_t	  work	 = bspSettings_t( ).maximumReferences;
	uint64_t	  output = 4u * 1024u * 1024u;
	idList<idStr> owned;
	bool complete = PanelImage( assets, "jk2/disruptor", "_redline", images[ 0 ], "add", "vertexColor", materials, work,
								output, owned ) &&
					PanelImage( assets, "jk2/disruptor", "_whiteline", images[ 1 ], "add", "vertexColor", materials,
								work, output, owned ) &&
					PublishSceneMedia( material, materials.c_str( ), materials.Length( ), output, owned );
	for ( int i = 0; complete && i < int( sizeof( graphs ) / sizeof( graphs[ 0 ] ) ); ++i ) {
		complete = PublishSceneMedia( paths[ i + 3 ], graphs[ i ].c_str( ), graphs[ i ].Length( ), output, owned );
	}
	if ( complete ) {
		return true;
	}
	for ( int i = owned.Num( ) - 1; i >= 0; --i ) {
		fileSystem->RemoveFileChecked( owned[ i ] );
	}
	return false;
}
