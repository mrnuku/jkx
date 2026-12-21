// Both releases ship the same single-surface sphere and plasma image. Keep the
// shell independent of the DEMP2 projectile sprite and its shorter impact flash.
static bool ExportDempShell( assetSet_t &assets ) {
	const idStr model	 = "models/jk2/demp2_shell.lwo";
	const idStr image	 = "textures/jk2/demp2_shell.jpg";
	const idStr material = "materials/jk2/demp2_shell.mtr";
	// BSE registers one named graph per effect file.
	const idStr paths[]	 = { model,
							 image,
							 material,
							 "effects/jk2/demp2_shell_1300_2.fx",
							 "effects/jk2/demp2_shell_1300_4.fx",
							 "effects/jk2/demp2_shell_1300_6.fx",
							 "effects/jk2/demp2_shell_800_2.fx",
							 "effects/jk2/demp2_shell_800_4.fx",
							 "effects/jk2/demp2_shell_800_6.fx" };
	int			existing = 0;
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

	bspSettings_t		  limits;
	idList<unsigned char> bytes;
	assetReference_t	  source;
	if ( !assets.Find( "models/items/sphere.md3", source ) || !assets.Read( source, bytes, 1024u * 1024u ) ||
		 assets.Diagnostic( ).references > limits.maximumReferences || assets.MemoryBytes( ) >= limits.memoryLimit ) {
		return false;
	}
	limits.maximumReferences -= assets.Diagnostic( ).references;
	limits.memoryLimit -= size_t( assets.MemoryBytes( ) );
	idList<surfaceMesh_t> meshes;
	if ( !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), limits, meshes ) || meshes.Num( ) != 1 ) {
		return false;
	}
	uint64_t	  output  = 4u * 1024u * 1024u;
	const char	 *surface = "jkx/demp2/shell";
	lwoSettings_t settings;
	settings.materialNames	   = &surface;
	settings.materialNameCount = 1;
	settings.geometry.limits   = limits;
	settings.outputLimit	   = output;
	lwoReport_t	  report;
	idFile_Memory file;
	if ( !WriteLwoStaticMeshes( meshes, file, settings, report ) || report.references > limits.maximumReferences ||
		 !assets.Find( "gfx/effects/plasma.jpg", source ) || !assets.Read( source, bytes, 1024u * 1024u ) ||
		 assets.Diagnostic( ).references > limits.maximumReferences - report.references ) {
		return false;
	}

	// gfx2.shader: gfx/effects/demp2shell uses two additive scrolling stages.
	idStr materials = "jkx/demp2/shell\n{\nnoShadows\ntranslucent\ntwoSided\n";
	materials += "{\nblend add\nmap " + image + "\nvertexColor\nscale 2,3\nscroll time,time * 0.5\n}\n";
	materials += "{\nblend add\nmap " + image + "\nvertexColor\nscale 3,2\nscroll time * 0.5,time * 2.6\n}\n}\n";
	// CG_AddFadeScaleModel grows slowly before bursting outwards, with a
	// matching RGB falloff. The source sphere's Z axis scales half as far.
	materials += "table dempShellCubic { clamp { ";
	for ( int i = 0; i <= 256; ++i ) {
		const float t = float( i ) / 256.0f;
		materials += va( "%s%.9f", i ? ", " : "", t * t * t );
	}
	materials += " } }\n";

	idStr	  graphs[ 6 ];
	const int durations[] = { 1300, 800 };
	int		  graph		  = 0;
	for ( int duration : durations ) {
		for ( int charge = 1; charge <= 3; ++charge ) {
			const int scale	  = charge * 2;
			graphs[ graph++ ] = va(
				"effect effects/jk2/demp2_shell_%d_%d\n{\nsize 384\n"
				"spawner \"shell\" { count 1,1\nmodel { duration %.1f,%.1f blend add "
				"material \"%s\" model \"%s\"\n"
				"start { size { point 0,0,0 } tint { point 1,1,1 } }\n"
				"motion { size { envelope \"dempShellCubic\" } tint { envelope \"dempShellCubic\" } }\n"
				"end { size { point %d,%d,%d } tint { point 0,0,0 } }\n}\n}\n}\n",
				duration, scale, duration * 0.001f, duration * 0.001f, surface, model.c_str( ), scale, scale, charge );
		}
	}

	idList<idStr> owned;
	bool		  complete = PublishSceneMedia( model, file.GetDataPtr( ), file.Length( ), output, owned ) &&
							 PublishSceneMedia( image, bytes.Ptr( ), bytes.Num( ), output, owned ) &&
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
