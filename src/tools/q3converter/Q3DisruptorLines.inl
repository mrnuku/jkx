static void AppendDisruptorLine( idStr &effects, const char *layer, float duration, int width, const char *tint ) {
	effects += va( "spawner \"%s\" { count 1,1 locked\n"
				   "line { duration %.3f,%.3f blend add material \"jk2/disruptor_%s\"\n"
				   "start { size { point 0.1 } tint { point %s } fade { point 1 } "
				   "length { line 0,0,0,0,0,0 useEndOrigin } }\n"
				   "motion { size { envelope linear } fade { envelope linear } }\n"
				   "end { size { point %d } fade { point 0 } }\n}\n}\n",
				   layer, duration, duration, layer, tint, width );
}

static bool ExportDisruptorLines( assetSet_t &assets ) {
	const idStr material = "materials/jk2/disruptor_lines.mtr";
	// BSE registers one named graph per effect file.
	const idStr paths[] = {
		"textures/jk2/disruptor_redline.jpg", "textures/jk2/disruptor_whiteline.jpg", material,
		"effects/jk2/disruptor_main_sp.fx",	  "effects/jk2/disruptor_main_mp.fx",	  "effects/jk2/disruptor_alt.fx",
		"effects/jk2/disruptor_full.fx" };
	int existing = 0;
	for ( const idStr &path : paths ) {
		if ( fileSystem->ReadFile( path, NULL ) > 0 ) {
			++existing;
		} else if ( !RefreshFileSlotAvailable( path ) ) {
			return false;
		}
	}
	if ( existing != 0 ) {
		return existing == int( sizeof( paths ) / sizeof( paths[ 0 ] ) );
	}

	// Both MP clients widen the primary shot and keep it for another 30 ms.
	// FX_DisruptorAltShot overlays a shorter yellow line only at full charge.
	const char *const pathsByMode[] = { "main_sp", "main_mp", "alt", "full" };
	idStr			  graphs[ 4 ];
	for ( int i = 0; i < 4; ++i ) {
		idStr &effects = graphs[ i ];
		effects += va( "effect effects/jk2/disruptor_%s\n{\nsize 8192\n", pathsByMode[ i ] );
		AppendDisruptorLine( effects, "redline",
							 i == 0	  ? 0.12f
							 : i == 1 ? 0.15f
									  : 0.175f,
							 i == 0	  ? 4
							 : i == 1 ? 6
									  : 10,
							 "1,1,1" );
		if ( i == 3 ) {
			AppendDisruptorLine( effects, "whiteline", 0.15f, 7, "0.8,0.7,0" );
		}
		effects += "}\n";
	}
	idStr		  materials;
	uint64_t	  work	 = bspSettings_t( ).maximumReferences;
	uint64_t	  output = 4u * 1024u * 1024u;
	idList<idStr> owned;
	bool complete = PanelImage( assets, "jk2/disruptor", "_redline", "gfx/effects/redline.jpg", "add", "vertexColor",
								materials, work, output, owned ) &&
					PanelImage( assets, "jk2/disruptor", "_whiteline", "gfx/misc/whiteline2.jpg", "add", "vertexColor",
								materials, work, output, owned ) &&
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
