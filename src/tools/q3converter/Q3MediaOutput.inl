// Copyright (C) 2026 JKX
static void ExportRoq( const char *base, const char *member, const char *stem ) {
	assetSet_t		 assets;
	assetReference_t reference;
	char			 logical[ 512 ];
	if ( !idGameDirPolicy::IsPortableSegment( stem ) || !archiveView_t::Normalize( member, logical ) ||
		 idStr::Cmpn( logical, "video/", 6 ) != 0 || !idStr::CheckExtension( logical, ".roq" ) ||
		 !OpenSources( base, assets ) || !assets.Find( logical, reference ) ) {
		common->Warning( "jkxQ3Convert: invalid or missing RoQ '%s'", member );
		return;
	}
	idList<unsigned char> bytes;
	if ( !assets.Read( reference, bytes, MAX_ROQ_BYTES ) || bytes.Num( ) < 8 ) {
		common->Warning( "jkxQ3Convert: could not read bounded RoQ '%s'", logical );
		return;
	}
	roqInfo_t info;
	uint64_t  work = bspSettings_t( ).maximumReferences;
	if ( !InspectRoq( bytes, info, work ) ) {
		common->Warning( "jkxQ3Convert: invalid RoQ stream '%s' at byte %d", logical, info.offset );
		return;
	}
	const idStr output	= outputNamespace.Assets( "video" ) + stem + ".roq";
	const idStr pending = output + ".pending";
	if ( fileSystem->ReadFile( output, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: RoQ output already exists: %s", output.c_str( ) );
		return;
	}
	bool written;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		written = static_cast<idFile *>( file ) != NULL && file->Write( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) &&
				  file->Sync( );
	}
	if ( !written || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		common->Warning( "jkxQ3Convert: failed to publish RoQ '%s'", output.c_str( ) );
		return;
	}
	common->Printf( "jkxQ3Convert: exported RoQ '%s' -> %s (%ux%u, %d frames, rate %u, %d audio chunks)\n", logical,
					output.c_str( ), info.width, info.height, info.frames, info.rate, info.audioChunks );
}

static bool PublishGeneratedFile( const idStr &output, const void *data, int length ) {
	const idStr pending = output + ".pending";
	bool		written;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		written = static_cast<idFile *>( file ) != NULL && file->Write( data, length ) == length && file->Sync( );
	}
	if ( !written || !fileSystem->PromoteFile( pending, output ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	return true;
}

// Only gameplay model exporters call this. Cinematic variants can share their mesh.
bool PublishWalkIKDefinition( const idStr &output, idStr definition ) {
	idLexer decl( LEXFL_ALLOWPATHNAMES | LEXFL_NOFATALERRORS );
	decl.LoadMemory( definition, definition.Length( ), output );
	idToken mesh;
	idToken token;
	idToken pose;
	if ( !decl.SkipUntilString( "mesh" ) || !decl.ReadToken( &mesh ) ) {
		return false;
	}
	while ( decl.SkipUntilString( "anim" ) && decl.ReadToken( &token ) ) {
		if ( token == "idle" ) {
			decl.ReadToken( &pose );
			break;
		}
	}
	idLexer		   rig( LEXFL_NOFATALERRORS );
	idStrList	   names;
	idList<int>	   parents;
	idList<idVec3> positions;
	if ( !rig.LoadFile( mesh ) || !rig.SkipUntilString( "joints" ) || !rig.ExpectTokenString( "{" ) ) {
		common->Warning( "walk IK: missing skeleton for %s", mesh.c_str( ) );
		return false;
	}
	while ( rig.ReadToken( &token ) && token != "}" ) {
		names.Append( token );
		int	   parent = rig.ParseInt( );
		idVec3 position;
		idVec3 rotation;
		if ( parent < -1 || parent >= parents.Num( ) || !rig.Parse1DMatrix( 3, position.ToFloatPtr( ) ) ||
			 !rig.Parse1DMatrix( 3, rotation.ToFloatPtr( ) ) ) {
			return false;
		}
		parents.Append( parent );
		positions.Append( position );
	}
	const char *const keys[]	 = { "waist", "hip1", "knee1", "ankle1", "foot1", "hip2", "knee2", "ankle2", "foot2" };
	const char *const bones[]	 = { "pelvis",	 "lfemurYZ", "ltibia", "ltalus", "ltarsal",
									 "rfemurYZ", "rtibia",	 "rtalus", "rtarsal" };
	const int		  ancestor[] = { -1, 0, 1, 2, 3, 0, 5, 6, 7 };
	int				  joints[ 9 ];
	idStr			  bindings;
	for ( int i = 0; i < 9; ++i ) {
		joints[ i ] = names.FindIndex( bones[ i ] );
		// On Academy's humanoid the boot is weighted to the terminal talus.
		// idIK_Walk samples the floor independently of the two-bone solve.
		if ( outputNamespace.academy && ( i == 4 || i == 8 ) && joints[ i ] < 0 ) {
			joints[ i ] = joints[ i - 1 ];
			bindings += va( "\"ik_%s\" \"%s\"\n", keys[ i ], bones[ i - 1 ] );
			continue;
		}
		int parent	= joints[ i ];
		if ( i && parent >= 0 ) {
			parent = parents[ parent ];
			while ( parent >= 0 && parent != joints[ ancestor[ i ] ] ) {
				parent = parents[ parent ];
			}
		}
		if ( parent < 0 || ( i && ( positions[ joints[ i ] ] - positions[ parent ] ).LengthSqr( ) < 0.001f ) ) {
			common->Warning( "walk IK: %s lacks usable %s chain (%s)", mesh.c_str( ), keys[ i ], bones[ i ] );
			return PublishGeneratedFile( output, definition, definition.Length( ) );
		}
		bindings += va( "\"ik_%s\" \"%s\"\n", keys[ i ], bones[ i ] );
	}
	if ( pose.IsEmpty( ) || fileSystem->ReadFile( pose, NULL ) <= 0 ) {
		common->Warning( "walk IK: %s lacks a reference idle animation", mesh.c_str( ) );
		return false;
	}
	const int idle = definition.Find( "anim idle " );
	if ( idle < 0 ) {
		return false;
	}
	if ( definition.Find( "anim ik_pose " ) < 0 ) {
		definition.Insert( va( "anim ik_pose \"%s\"\n", pose.c_str( ) ), idle );
	}
	definition += va( "\nentityDef walk_ik/%s\n{\n", mesh.c_str( ) );
	definition += bindings;
	definition += "\"ik_numLegs\" \"2\"\n\"ik_dir1\" \"\"\n\"ik_dir2\" \"\"\n"
				  "\"ik_smoothing\" \"0\"\n\"ik_waistSmoothing\" \"0\"\n\"ik_usePivot\" \"0\"\n"
				  "\"ik_footShift\" \"0\"\n\"ik_waistShift\" \"0\"\n\"ik_minWaistFloorDist\" \"0\"\n"
				  "\"ik_minWaistAnkleDist\" \"0\"\n\"ik_footSize\" \"4\"\n}\n";
	common->Printf( "walk IK: %s calibrated from %s\n", mesh.c_str( ), pose.c_str( ) );
	return PublishGeneratedFile( output, definition, definition.Length( ) );
}
