// Copyright (C) 2026 JKX
// CG_DistortionOrb uses testboom's authored UVs with a screen capture in
// place of its ordinary texture. Bake the half-size, inverted Z basis here.
static bool ExportRepeaterOrb( assetSet_t &assets ) {
	const char			 *model	   = "q3campaign/models/jk3/repeater_orb.lwo";
	const char			 *material = "q3campaign/materials/jk3_repeater_orb.mtr";
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	idList<surfaceMesh_t> meshes;
	lwoSettings_t		  settings;
	if ( fileSystem->ReadFile( model, NULL ) >= 0 || fileSystem->ReadFile( material, NULL ) >= 0 ||
		 !assets.Find( "models/weaphits/testboom.md3", reference ) ||
		 !assets.Read( reference, bytes, 64u * 1024u * 1024u ) ||
		 !ReadStaticMd3( bytes.Ptr( ), bytes.Num( ), settings.geometry.limits, meshes ) ) {
		return false;
	}
	idList<const char *> shaders;
	for ( int i = 0; i < meshes.Num( ); ++i ) {
		shaders.Append( "jk3/repeater_orb" );
		surfaceMesh_t &mesh = meshes[ i ];
		for ( int j = 0; j < mesh.vertices.Num( ); ++j ) {
			meshVertex_t &v = mesh.vertices[ j ];
			v.xyz[ 0 ] *= 0.5f;
			v.xyz[ 1 ] *= 0.5f;
			v.xyz[ 2 ] *= -0.5f;
			v.normal[ 2 ] = -v.normal[ 2 ];
		}
		for ( int j = 0; j < mesh.indices.Num( ); j += 3 ) {
			const int first		  = mesh.indices[ j ];
			mesh.indices[ j ]	  = mesh.indices[ j + 2 ];
			mesh.indices[ j + 2 ] = first;
		}
	}
	settings.materialNames	   = shaders.Ptr( );
	settings.materialNameCount = shaders.Num( );
	lwoReport_t report;
	bool		success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( model ) );
		success =
			static_cast<idFile *>( file ) && WriteLwoStaticMeshes( meshes, *file, settings, report ) && file->Sync( );
	}
	if ( success ) {
		static const char shader[] = "jk3/repeater_orb\n{\nnoShadows\ntwoSided\ntranslucent\n{\n"
									 "map _currentRender\ntranslate parm4, parm5\nscale parm6, parm7\n"
									 "color 0.78431372549, 0.78431372549, 1, 1\n}\n}\n"
									 "jk3/force/refraction\n{\nnoShadows\ntwoSided\ntranslucent\n{\n"
									 "blend gl_src_alpha, gl_src_color\nmap _currentRender\nrotate parm8\n"
									 "translate parm4, parm5\nscale parm6, parm7\ncolor 1, 1, 1, parm3\n}\n}\n";
		idFileLocal		  file( fileSystem->OpenFileWrite( material ) );
		const int		  length = sizeof( shader ) - 1;
		success = static_cast<idFile *>( file ) && file->Write( shader, length ) == length && file->Sync( );
	}
	if ( !success ) {
		fileSystem->RemoveFileChecked( model );
		fileSystem->RemoveFileChecked( material );
		return false;
	}
	common->Printf( "jkxQ3Convert: campaign output models/jk3/repeater_orb.lwo\n" );
	common->Printf( "jkxQ3Convert: campaign output materials/jk3_repeater_orb.mtr\n" );
	return true;
}
