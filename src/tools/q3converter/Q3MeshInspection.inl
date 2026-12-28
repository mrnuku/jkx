// Copyright (C) 2026 JKX
static void ExportInspectionMesh( const bspView_t &bsp, int index, const char *stem, const lwoSettings_t &settings ) {
	const idStr path	   = idStr( "reports/" ) + outputNamespace.maps + "/" + stem;
	const idStr obj		   = path + ".obj";
	const idStr mtl		   = path + ".mtl";
	const idStr objPending = obj + ".pending";
	const idStr mtlPending = mtl + ".pending";
	if ( fileSystem->ReadFile( obj, NULL ) >= 0 || fileSystem->ReadFile( mtl, NULL ) >= 0 ||
		 fileSystem->ReadFile( objPending, NULL ) >= 0 || fileSystem->ReadFile( mtlPending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: inspection output already exists: %s", path.c_str( ) );
		return;
	}
	int	 vertices = 0;
	int	 faces	  = 0;
	bool written  = false;
	{
		idFileLocal geometry( fileSystem->OpenFileWrite( objPending ) );
		idFileLocal materials( fileSystem->OpenFileWrite( mtlPending ) );
		if ( static_cast<idFile *>( geometry ) != NULL && static_cast<idFile *>( materials ) != NULL ) {
			written = WriteInspectionMesh( bsp, index, stem, *static_cast<idFile *>( geometry ),
										   *static_cast<idFile *>( materials ), settings, vertices, faces );
		}
	}
	if ( written && fileSystem->PromoteFile( mtlPending, mtl ) ) {
		if ( fileSystem->PromoteFile( objPending, obj ) ) {
			common->Printf( "jkxQ3Convert: wrote inspection mesh %s (%d vertices, %d triangles)\n", obj.c_str( ),
							vertices, faces );
			return;
		}
		fileSystem->RemoveFileChecked( mtl );
	}
	fileSystem->RemoveFileChecked( objPending );
	fileSystem->RemoveFileChecked( mtlPending );
	common->Warning( "jkxQ3Convert: inspection mesh export failed for model %d", index );
}
