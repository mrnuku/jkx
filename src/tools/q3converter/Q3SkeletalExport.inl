// Copyright (C) 2026 JKX
// G_Dismember enables one authored cap on the detached subtree and one on the remaining body.
struct limbMeshes_t {
	const char *root;
	const char *parent;
	const char *limbSuffix;
	const char *bodySuffix;
};

static const limbMeshes_t humanoidCuts[] = {
	{ "r_hand", "r_arm", "_hand", "_wrist" },		  { "l_hand", "l_arm", "_l_hand", "_without_l_hand" },
	{ "r_arm", "torso", "_r_arm", "_without_r_arm" }, { "l_arm", "torso", "_l_arm", "_without_l_arm" },
	{ "head", "torso", "_head", "_without_head" },	  { "torso", "hips", "_torso", "_without_torso" },
	{ "r_leg", "hips", "_r_leg", "_without_r_leg" },  { "l_leg", "hips", "_l_leg", "_without_l_leg" } };

static bool WriteLimbMesh( const idStr &path, const glmView_t &mesh, const glaView_t &skeleton,
						   const idList<const char *> &materials, idList<idStr> &owned ) {
	const idStr pending = path + ".pending";
	bool		wrote	= false;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		wrote = static_cast<idFile *>( file ) &&
				WriteMd5Mesh( *file, mesh, skeleton, bspSettings_t( ), materials.Ptr( ), true ) && file->Sync( );
	}
	if ( !wrote || !fileSystem->PromoteFile( pending, path ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	owned.Append( path );
	return true;
}

// BG_GetRootSurfNameWithVariant tries the base surface, then a through h.
// The corresponding cap uses the chosen variant only on its own side.
static int LimbRoot( const idList<glmSurface_t> &surfaces, const idList<const char *> &materials, const char *root,
					 bool variants ) {
	for ( int suffix = -1; suffix < ( variants ? 8 : 0 ); ++suffix ) {
		idStr candidate = root;
		if ( suffix >= 0 ) {
			candidate.Append( static_cast<char>( 'a' + suffix ) );
		}
		for ( int i = 0; i < surfaces.Num( ); ++i ) {
			if ( materials[ i ] && !candidate.Icmp( surfaces[ i ].name ) ) {
				return i;
			}
		}
	}
	// Academy modular skins hide the common parent, not the whole limb.
	// Keep every visible child (including other limbs on a detached torso).
	if ( outputNamespace.academy && !variants && ( !idStr::Icmp( root, "head" ) || !idStr::Icmp( root, "torso" ) ) ) {
		const idStr parent = idStr( root ) + "_off";
		for ( int i = 0; i < surfaces.Num( ); ++i ) {
			if ( parent.Icmp( surfaces[ i ].name ) ) {
				continue;
			}
			for ( int child = 0; child < surfaces.Num( ); ++child ) {
				if ( materials[ child ] && surfaces[ child ].parent == i ) {
					return i;
				}
			}
		}
	}
	return -1;
}

static bool ExportLimbMeshes( assetSet_t &assets, const glmView_t &mesh, const glaView_t &skeleton, const char *stem,
							  const idList<const char *> &materials, uint64_t held, bool actorFill,
							  idList<idStr> &owned, const idList<ravenSkinEntry_t> &skin ) {
	idList<glmSurface_t> surfaces;
	surfaces.SetNum( mesh.SurfaceCount( ) );
	for ( int i = 0; i < surfaces.Num( ); ++i ) {
		if ( !mesh.ReadSurface( i, surfaces[ i ] ) ) {
			return false;
		}
	}
	idDict			exportedCaps;
	uint64_t		work	  = bspSettings_t( ).maximumReferences;
	uint64_t		output	  = 512u * 1024u * 1024u;
	uint64_t		imageWork = output;
	shaderLibrary_t library;
	if ( !library.Open( assets ) || library.Diagnostic( ).references > work ) {
		return false;
	}
	work -= library.Diagnostic( ).references;
	const shaderView_t			implicit;
	const idList<unsigned char> bytes;
	idList<idStr>				stumpMaterials;
	stumpMaterials.SetNum( surfaces.Num( ) );
	// A newly supported earlier cut may share its shader with a later cut.
	// Keep the cached binding of that shader for unchanged partitions.
	for ( int i = 0; i < surfaces.Num( ); ++i ) {
		glmSurface_t cap = surfaces[ i ];
		if ( idStr::FindText( cap.name, "_cap_" ) < 0 || cap.name[ 0 ] == '*' ) {
			continue;
		}
		const idStr materialStem = va( "%s_skin_%d", stem, i );
		if ( fileSystem->ReadFile( outputNamespace.Assets( "materials" ) + materialStem + ".mtr", NULL ) <= 0 ) {
			continue;
		}
		cap.flags &= ~2u;
		bool		hidden = false;
		const char *shader =
			outputNamespace.academy ? RavenSurfaceShader( cap, skin, &hidden, "_default" ) : cap.shader;
		if ( !hidden && shader && idStr::Icmp( shader, "_default" ) ) {
			exportedCaps.Set( shader, outputNamespace.Assets( "textures" ) + materialStem + "/material" );
		}
	}
	for ( const limbMeshes_t &cut : humanoidCuts ) {
		const bool variants =
			outputNamespace.academy && idStr::Icmp( cut.root, "head" ) && idStr::Icmp( cut.root, "torso" );
		const int limb = LimbRoot( surfaces, materials, cut.root, variants );
		if ( limb < 0 ) {
			common->Printf( "jkxQ3Convert: %s has no visible %s root\n", stem, cut.root );
			continue;
		}
		const int	stub	  = LimbRoot( surfaces, materials, cut.parent, variants );
		int			caps[ 2 ] = { -1, -1 };
		const idStr limbCap	  = va( "%s_cap_%s_off", variants ? surfaces[ limb ].name : cut.root, cut.parent );
		const idStr bodyCap =
			va( "%s_cap_%s_off", variants && stub >= 0 ? surfaces[ stub ].name : cut.parent, cut.root );
		for ( int i = 0; i < surfaces.Num( ); ++i ) {
			const char *name = surfaces[ i ].name;
			if ( !limbCap.Icmp( name ) ) {
				caps[ 0 ] = i;
			} else if ( !bodyCap.Icmp( name ) ) {
				caps[ 1 ] = i;
			}
		}
		if ( caps[ 0 ] < 0 && caps[ 1 ] < 0 ) {
			common->Printf( "jkxQ3Convert: %s has no complete %s separation\n", stem, cut.root );
			continue;
		}
		idStr capMaterials[ 2 ];
		for ( int side = 0; side < 2; ++side ) {
			// MP cg_ents detaches the root independently of its two optional caps.
			// Some retail heads have a neck stump only on the torso.
			bool hidden = false;
			if ( caps[ side ] < 0 ) {
				common->Printf( "jkxQ3Convert: %s has no %s surface\n", stem,
								side ? bodyCap.c_str( ) : limbCap.c_str( ) );
			} else {
				glmSurface_t cap = surfaces[ caps[ side ] ];
				// A separation makes the hidden cap visible. Academy binds its material through the skin.
				cap.flags &= ~2u; // G2SURFACEFLAG_OFF
				const char *capShader =
					outputNamespace.academy ? RavenSurfaceShader( cap, skin, &hidden, "_default" ) : cap.shader;
				if ( !capShader && !hidden ) {
					common->Warning( "jkxQ3Convert: missing cap shader for %s on %s", cap.name, stem );
					return false;
				}
				if ( hidden ) {
					// A double-off cap has no skin binding. Keep the rest of the limb.
					common->Printf( "jkxQ3Convert: %s suppresses %s through its skin\n", stem, cap.name );
				} else if ( !idStr::Icmp( capShader, "_default" ) ) {
					capMaterials[ side ] = capShader;
					common->Printf( "jkxQ3Convert: %s has no skin entry for %s, using the default shader\n", stem,
									cap.name );
				} else if ( exportedCaps.FindKey( capShader ) ) {
					capMaterials[ side ] = exportedCaps.GetString( capShader );
				} else {
					char normalized[ 512 ];
					if ( !archiveView_t::Normalize( capShader, normalized ) ) {
						return false;
					}
					const idStr materialStem = va( "%s_skin_%d", stem, caps[ side ] );
					if ( fileSystem->ReadFile( outputNamespace.Assets( "materials" ) + materialStem + ".mtr", NULL ) >
						 0 ) {
						capMaterials[ side ] = outputNamespace.Assets( "textures" ) + materialStem + "/material";
					} else {
						const libraryDefinition_t *shader = library.Definition( library.FindModelShader( normalized ) );
						const libraryFile_t		  *source = shader ? library.File( shader->file ) : NULL;
						const uint64_t			   extra =
							library.MemoryBytes( ) -
							( source ? source->view.MemoryBytes( ) + source->bytes.NumAllocated( ) : 0 );
						if ( !ExportMaterial( assets, source ? source->view : implicit, source ? source->bytes : bytes,
											  shader ? shader->shader : -1, held + extra, materialStem,
											  capMaterials[ side ], owned, work, output, imageWork,
											  shader ? NULL : normalized, NULL, actorFill ) ) {
							return false;
						}
					}
					exportedCaps.Set( capShader, capMaterials[ side ] );
				}
			}
			idList<const char *> selected;
			idList<int>			 nestedStumps;
			selected.SetNum( materials.Num( ) );
			for ( int i = 0; i < surfaces.Num( ); ++i ) {
				int ancestor = i;
				int depth	 = 0;
				while ( ancestor >= 0 && ancestor != limb ) {
					if ( ancestor >= surfaces.Num( ) || ++depth > surfaces.Num( ) ) {
						return false;
					}
					ancestor = surfaces[ ancestor ].parent;
				}
				selected[ i ] = ( ancestor == limb ) == ( side == 0 ) ? materials[ i ] : NULL;
				// humanoidCuts lists hands before arms, and upper limbs before the torso.
				if ( side == 0 && ancestor == limb && !stumpMaterials[ i ].IsEmpty( ) ) {
					nestedStumps.Append( i );
				}
			}
			if ( caps[ side ] >= 0 ) {
				selected[ caps[ side ] ] = hidden ? NULL : capMaterials[ side ].c_str( );
				if ( side == 1 ) {
					stumpMaterials[ caps[ side ] ] = capMaterials[ side ];
				}
			}
			const idStr path =
				outputNamespace.Assets( "models" ) + stem + ( side ? cut.bodySuffix : cut.limbSuffix ) + ".md5mesh";
			if ( !WriteLimbMesh( path, mesh, skeleton, selected, owned ) ) {
				return false;
			}
			if ( nestedStumps.Num( ) ) {
				for ( int index = 0; index < nestedStumps.Num( ); ++index ) {
					const int i	  = nestedStumps[ index ];
					selected[ i ] = stumpMaterials[ i ].c_str( );
				}
				const idStr nested = outputNamespace.Assets( "models" ) + stem + cut.limbSuffix + "_cut.md5mesh";
				if ( !WriteLimbMesh( nested, mesh, skeleton, selected, owned ) ) {
					return false;
				}
			}
		}
	}
	idList<const char *> bodyMaterials = materials;
	bool				 hasStump	   = false;
	for ( int i = 0; i < stumpMaterials.Num( ); ++i ) {
		if ( !stumpMaterials[ i ].IsEmpty( ) ) {
			bodyMaterials[ i ] = stumpMaterials[ i ].c_str( );
			hasStump		   = true;
		}
	}
	if ( hasStump ) {
		const idStr path	= outputNamespace.Assets( "models" ) + stem + "_cut_body.md5mesh";
		glmView_t	trace	  = mesh;
		const idStr tracePath = outputNamespace.Assets( "models" ) + stem + "_cut_trace.md5mesh";
		return WriteLimbMesh( path, mesh, skeleton, bodyMaterials, owned ) && trace.SelectLod( 10 ) &&
			   WriteLimbMesh( tracePath, trace, skeleton, bodyMaterials, owned );
	}
	return true;
}

static void InspectSkeletalTags( const glmView_t &mesh, const glaView_t &skeleton ) {
	int rigidTags		= 0;
	int unsupportedTags = 0;
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			common->Warning( "jkxQ3Convert: unable to read skeletal surface %d", i );
			return;
		}
		if ( ( surface.flags & 1u ) == 0 ) {
			continue;
		}
		ravenRigidTag_t tag;
		glaBone_t		bone;
		if ( !ReadRavenRigidTag( mesh, skeleton, i, tag ) || !skeleton.ReadBone( tag.bone, bone ) ) {
			common->Warning( "jkxQ3Convert: unsupported Raven tag '%s' (surface %d)", surface.name, i );
			++unsupportedTags;
			continue;
		}
		common->Printf( "jkxQ3Convert: Raven tag '%s' surface %d bone %d '%s' origin (%.9g %.9g %.9g) "
						"axes (%.9g %.9g %.9g) (%.9g %.9g %.9g) (%.9g %.9g %.9g)\n",
						surface.name, i, tag.bone, bone.name, tag.origin[ 0 ], tag.origin[ 1 ], tag.origin[ 2 ],
						tag.axis[ 0 ][ 0 ], tag.axis[ 0 ][ 1 ], tag.axis[ 0 ][ 2 ], tag.axis[ 1 ][ 0 ],
						tag.axis[ 1 ][ 1 ], tag.axis[ 1 ][ 2 ], tag.axis[ 2 ][ 0 ], tag.axis[ 2 ][ 1 ],
						tag.axis[ 2 ][ 2 ] );
		++rigidTags;
	}
	common->Printf( "jkxQ3Convert: %d rigid Raven tags, %d unsupported (%d bones, %d frames)\n", rigidTags,
					unsupportedTags, skeleton.BoneCount( ), skeleton.FrameCount( ) );
}

struct skeletalAttachment_t {
	const char *tagName;
	idStr		joint;
	idVec3		offset;
	idAngles	angles;
	idMat3	   *sourceAxis = NULL;
};

static bool ReadSkeletalAttachment( const glmView_t &mesh, const glaView_t &skeleton, skeletalAttachment_t &attachment,
									bool surfaceBolt = false ) {
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( idStr::Icmp( surface.name, attachment.tagName ) != 0 ) {
			continue;
		}
		ravenRigidTag_t tag;
		glaBone_t		bone;
		const bool		found = surfaceBolt ? ReadRavenRigidSurfaceBolt( mesh, skeleton, i, tag )
											: ReadRavenRigidTag( mesh, skeleton, i, tag );
		if ( !found || !skeleton.ReadBone( tag.bone, bone ) ) {
			return false;
		}
		idVec3 first;
		idVec3 second;
		idVec3 third;
		// Use the full Ghoul2 tag basis and undo the converted child's +90 degree Z rotation.
		for ( int j = 0; j < 3; ++j ) {
			attachment.offset[ j ] = float( tag.origin[ j ] );
			first[ j ]	= -float( tag.axis[ 1 ][ j ] );
			second[ j ]			   = float( tag.axis[ 0 ][ j ] );
			third[ j ]			   = float( tag.axis[ 2 ][ j ] );
		}
		attachment.joint  = bone.name;
		attachment.angles = idMat3( first, second, third ).ToAngles( );
		if ( attachment.sourceAxis ) {
			*attachment.sourceAxis = idMat3( second, -first, third );
		}
		return true;
	}
	return false;
}

// A rigid GLM uses Raven's identity skeleton. Export its original bind pose
// for native entities which do not own an animator.
static bool WriteRigidGlm( idFile &file, const glmView_t &mesh, const char *const *materials ) {
	if ( mesh.BoneCount( ) != 1 || materials == NULL ) {
		return false;
	}
	idList<surfaceMesh_t> meshes;
	idList<const char *>  names;
	bspSettings_t		  limits;
	uint64_t			  memory = 0;
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		if ( materials[ i ] == NULL ) {
			continue;
		}
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		const uint64_t indices = uint64_t( surface.triangles ) * 3;
		memory +=
			sizeof( surfaceMesh_t ) + uint64_t( surface.vertices ) * sizeof( meshVertex_t ) + indices * sizeof( int );
		if ( memory > limits.memoryLimit || indices > idMath::INT_MAX ) {
			return false;
		}
		surfaceMesh_t &output = meshes.Alloc( );
		output.vertices.SetNum( surface.vertices );
		output.indices.SetNum( static_cast<int>( indices ) );
		for ( int j = 0; j < surface.vertices; ++j ) {
			glmVertex_t source;
			if ( !mesh.ReadVertex( i, j, source ) ) {
				return false;
			}
			meshVertex_t &vertex = output.vertices[ j ];
			vertex				 = meshVertex_t( );
			vertex.xyz[ 0 ]		 = -source.position[ 1 ];
			vertex.xyz[ 1 ]		 = source.position[ 0 ];
			vertex.xyz[ 2 ]		 = source.position[ 2 ];
			vertex.normal[ 0 ]	 = -source.normal[ 1 ];
			vertex.normal[ 1 ]	 = source.normal[ 0 ];
			vertex.normal[ 2 ]	 = source.normal[ 2 ];
			vertex.st[ 0 ]		 = source.uv[ 0 ];
			vertex.st[ 1 ]		 = source.uv[ 1 ];
			for ( int channel = 0; channel < 4; ++channel ) {
				vertex.color[ 0 ][ channel ] = 1.0f;
			}
		}
		for ( int j = 0; j < surface.triangles; ++j ) {
			uint32_t triangle[ 3 ];
			if ( !mesh.ReadTriangle( i, j, triangle ) ) {
				return false;
			}
			for ( int k = 0; k < 3; ++k ) {
				output.indices[ j * 3 + k ] = static_cast<int>( triangle[ k ] );
			}
		}
		output.renderable = true;
		output.valid	  = true;
		names.Append( materials[ i ] );
	}
	lwoSettings_t settings;
	settings.geometry.limits   = limits;
	settings.materialNames	   = names.Ptr( );
	settings.materialNameCount = names.Num( );
	lwoReport_t report;
	return WriteLwoStaticMeshes( meshes, file, settings, report );
}

// UI_SaberAttachToChar needs the complete hand frame. OpenJK's wrist
// mount instead uses the hand-side cap. Preserve blended influences on
// each triangle vertex and leave the arm-side cut marker independent.
static bool AppendSaberBolt( const glmView_t &mesh, const glaView_t &skeleton, int surface, const char *tag,
							 idStr &markers ) {
	idStr binding;
	for ( int vertex = 0; vertex < 3; ++vertex ) {
		ravenTagInfluence_t parts[ 4 ];
		const int			count = ReadRavenTagOrigin( mesh, skeleton, surface, parts, vertex );
		if ( !count ) {
			return false;
		}
		for ( int i = 0; i < count; ++i ) {
			if ( strpbrk( parts[ i ].joint, "\"\\\r\n" ) ) {
				return false;
			}
			const idStr key = va( "bolt_%s_%d_%d", tag, vertex, i );
			binding +=
				va( "\"%s\" \"%s\"\n\"%s_offset\" \"%s\"\n\"%s_weight\" \"%.9g\"\n", key.c_str( ), parts[ i ].joint,
					key.c_str( ), parts[ i ].offset.ToString( 8 ), key.c_str( ), parts[ i ].weight );
		}
	}
	markers += binding;
	return true;
}

static bool ExportSightAttachment( const glmView_t &mesh, const glaView_t &skeleton, const char *stem,
								   bool optional = false ) {
	const idStr meshPath = outputNamespace.Assets( "models" ) + stem + ".md5mesh";
	idStr		sight	 = va( "entityDef sight/%s\n{\n", meshPath.c_str( ) );
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( idStr::Icmp( surface.name, "*head_eyes" ) == 0 ) {
			skeletalAttachment_t eyes = { "*head_eyes", idStr( ), vec3_origin, ang_zero };
			if ( !ReadSkeletalAttachment( mesh, skeleton, eyes ) ) {
				if ( !optional ) {
					common->Warning( "jkxQ3Convert: invalid eye attachment on %s", stem );
					return false;
				}
				common->Printf( "jkxQ3Convert: %s has no rigid eye tag, retaining native eye height\n", stem );
				break;
			}
			sight += va( "\"joint\" \"%s\"\n\"offset\" \"%s\"\n\"forward\" \"%s\"\n", eyes.joint.c_str( ),
						 eyes.offset.ToString( 8 ), eyes.angles.ToForward( ).ToString( 8 ) );
			break;
		}
	}
	// CG_BreathPuffs tests *head_front independently of the eye bolt.
	// Missing tags suppress the effect rather than using the eye height.
	if ( outputNamespace.academy ) {
		skeletalAttachment_t breath = { "*head_front", idStr( ), vec3_origin, ang_zero };
		if ( ReadSkeletalAttachment( mesh, skeleton, breath ) ) {
			sight += va( "\"breath_joint\" \"%s\"\n\"breath_offset\" \"%s\"\n\"breath_angles\" \"%s\"\n",
						 breath.joint.c_str( ), breath.offset.ToString( 8 ), breath.angles.ToString( 8 ) );
		}
	}
	sight += "}\n";
	sight += va( "entityDef hitMarkers/%s\n{\n", meshPath.c_str( ) );
	static const char *const names[] = { "*l_hand",		"*r_hand",		"*l_leg_foot",
										 "*r_leg_foot", "*hips_l_knee", "*hips_r_knee" };
	static const char *const cutTags[] = { "*hips_cap_r_leg",	"*hips_cap_l_leg",	"*hips_cap_torso",
										   "*torso_cap_r_arm",	"*torso_cap_l_arm", "*r_arm_cap_r_hand",
										   "*l_arm_cap_l_hand", "*torso_cap_head" };
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		const bool right = !idStr::Icmp( surface.name, "*r_hand_cap_r_arm" );
		if ( right || !idStr::Icmp( surface.name, "*l_hand_cap_l_arm" ) ) {
			if ( !AppendSaberBolt( mesh, skeleton, i, right ? "r_wrist" : "l_wrist", sight ) ) {
				common->Warning( "jkxQ3Convert: unsupported optional wrist tag %s on %s", surface.name, stem );
			}
			continue;
		}
		// CG_General samples the full posed triangle on each side before
		// recentering a loose limb. Hand caps use the wrist bolts above.
		for ( const char *tag : { "*head_cap_torso", "*torso_cap_hips", "*l_arm_cap_torso", "*r_arm_cap_torso",
								  "*l_leg_cap_hips", "*r_leg_cap_hips" } ) {
			if ( !idStr::Icmp( tag, surface.name ) && !AppendSaberBolt( mesh, skeleton, i, tag + 1, sight ) ) {
				common->Warning( "jkxQ3Convert: unsupported optional cap bolt %s on %s", tag, stem );
			}
		}
		for ( const char *tag : cutTags ) {
			if ( idStr::Icmp( tag, surface.name ) ) {
				continue;
			}
			if ( !AppendSaberBolt( mesh, skeleton, i, tag + 1, sight ) ) {
				common->Warning( "jkxQ3Convert: unsupported optional stub bolt %s on %s", tag, stem );
			}
			skeletalAttachment_t cap = { tag, idStr( ), vec3_origin, ang_zero };
			if ( !ReadSkeletalAttachment( mesh, skeleton, cap ) ) {
				common->Warning( "Unsupported cut tag %s on %s", tag, stem );
				break;
			}
			// G_GetHitLocFromSurfName tests both directions against the tag's negative Y axis.
			sight += va( "\"%s_joint\" \"%s\"\n\"%s_origin\" \"%s\"\n\"%s_normal\" \"%s\"\n", tag, cap.joint.c_str( ),
						 tag, cap.offset.ToString( 8 ), tag, cap.angles.ToForward( ).ToString( 8 ) );
			break;
		}
		for ( const char *name : names ) {
			if ( idStr::Icmp( name, surface.name ) != 0 ) {
				continue;
			}
			if ( outputNamespace.academy && ( !idStr::Icmp( name, "*r_hand" ) || !idStr::Icmp( name, "*l_hand" ) ) &&
				 !AppendSaberBolt( mesh, skeleton, i, name + 1, sight ) ) {
				common->Warning( "jkxQ3Convert: unsupported optional hand frame %s on %s", name, stem );
			}
			ravenTagInfluence_t parts[ 4 ];
			const int			count = ReadRavenTagOrigin( mesh, skeleton, i, parts );
			if ( count == 0 ) {
				common->Warning( "Invalid hit marker %s on %s", name, stem );
				return false;
			}
			sight += va( "\"%s\" \"%d\"\n", name, count );
			for ( int j = 0; j < count; ++j ) {
				sight += va( "\"%s_joint%d\" \"%s\"\n\"%s_offset%d\" \"%s\"\n\"%s_weight%d\" \"%.9g\"\n", name, j,
							 parts[ j ].joint, name, j, parts[ j ].offset.ToString( 8 ), name, j, parts[ j ].weight );
			}
		}
	}
	sight += "}\n";
	const idStr sightPath = va( "def/%s_sight_%s.def", outputNamespace.assets, stem );
	return PublishGeneratedFile( sightPath, sight.c_str( ), sight.Length( ) );
}

static bool ExportNpcAnimationLibrary( assetSet_t &assets, const glmView_t &mesh, const glaView_t &skeleton,
									   const idList<unsigned char> &skeletonBytes, const char *skeletonMember,
									   const char *stem, bool anatomicalHumanoid ) {
	idStr config = skeletonMember;
	config.StripFilename( );
	config += "/animation.cfg";
	assetReference_t		 reference;
	idList<unsigned char>	 bytes;
	idList<ravenNamedClip_t> clips;
	idStr					 invalidClip;
	if ( !assets.Find( config, reference ) || !assets.Read( reference, bytes, 1024 * 1024 ) ||
		 !ReadRavenAnimationTable( bytes.Ptr( ), bytes.Num( ), skeleton.FrameCount( ), clips, invalidClip ) ) {
		common->Warning( "jkxQ3Convert: NPC %s could not read animation table %s (clip %s)", stem, config.c_str( ),
						 invalidClip.c_str( ) );
		return false;
	}

	const int radius = Md5AnimationRadiusClass( mesh, skeleton );
	if ( radius == 0 ) {
		common->Warning( "jkxQ3Convert: invalid shared animation bounds for %s", stem );
		return false;
	}
	char skeletonHash[ 65 ];
	char tableHash[ 65 ];
	HashSourceBytes( skeletonBytes, skeletonHash );
	HashSourceBytes( bytes, tableHash );
	idStr library = outputNamespace.Assets( "models" ) +
					va( "anims/v2_%.20s_%.20s_%d_%d", skeletonHash, tableHash, int( anatomicalHumanoid ), radius );
	// GLA import scales joint translations after hashing the source bytes.
	// Scaled actors can share a bounds class with an ordinary player.
	if ( skeleton.ImportScale( ) != 1.0f ) {
		library += va( "_s%08x", idMath_FloatBits( skeleton.ImportScale( ) ) );
	}
	const idStr index	  = library + "/clips";
	idStr		inventory = va( "version 1\nsource \"%s\"\n", config.c_str( ) );
	int			exported  = 0;
	int			unused	  = 0;
	for ( int i = 0; i < clips.Num( ); ++i ) {
		const ravenNamedClip_t &entry = clips[ i ];
		const ravenClip_t	   &clip  = entry.clip;
		if ( clip.count == 0 ) {
			inventory += va( "unused \"%s\"\n", entry.name.c_str( ) );
			++unused;
			continue;
		}
		// Aliases with identical source ranges and timing share one file.
		const idStr path =
			library + va( "/%d_%d_%d_%d.md5anim", clip.first, clip.count, clip.frameRate, clip.loopFrames );
		if ( fileSystem->ReadFile( path, NULL ) <= 0 ) {
			idFile_Memory payload;
			if ( !WriteMd5Anim( payload, mesh, skeleton, clip.first, clip.count, clip.frameRate, bspSettings_t( ), 0.0f,
								anatomicalHumanoid, radius ) ||
				 !PublishGeneratedFile( path, payload.GetDataPtr( ), payload.Length( ) ) ) {
				common->Warning( "jkxQ3Convert: NPC %s failed clip %s in %s", stem, entry.name.c_str( ),
								 config.c_str( ) );
				return false;
			}
		}
		inventory += va( "clip \"%s\" \"%s\" %d %d %d %d\n", entry.name.c_str( ), path.c_str( ), clip.first, clip.count,
						 clip.loopFrames, clip.frameRate );
		++exported;
	}
	if ( exported == 0 || !PublishGeneratedFile( index, inventory.c_str( ), inventory.Length( ) ) ) {
		return false;
	}
	if ( !ExportSightAttachment( mesh, skeleton, stem, !anatomicalHumanoid ) ) {
		return false;
	}
	const idStr actor	= outputNamespace.Assets( "models" ) + stem + ".q3anims";
	const idStr binding = va( "\"%s\"\n", index.c_str( ) );
	if ( !PublishGeneratedFile( actor, binding.c_str( ), binding.Length( ) ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: NPC %s animation coverage %d/%d (%d unused slots), %s\n", stem, exported,
					clips.Num( ) - unused, unused, config.c_str( ) );
	return true;
}

// Academy's level animation banks extend a model's normal animation.cfg.
// A matching bone count alone does not establish a compatible bind pose.
static bool CompatibleAnimationBank( assetSet_t &assets, const char *path, const glaView_t &bank, int maximumInput ) {
	assetReference_t	  reference;
	idList<unsigned char> bytes;
	glaView_t			  base;
	if ( !assets.Find( path, reference ) || !assets.Read( reference, bytes, maximumInput ) ||
		 !base.Open( bytes.Ptr( ), bytes.Num( ) ) || base.BoneCount( ) != bank.BoneCount( ) ) {
		return false;
	}
	for ( int i = 0; i < base.BoneCount( ); ++i ) {
		glaBone_t source;
		glaBone_t candidate;
		if ( !base.ReadBone( i, source ) || !bank.ReadBone( i, candidate ) ||
			 idStr::Cmp( source.name, candidate.name ) != 0 || source.parent != candidate.parent ||
			 memcmp( source.bind, candidate.bind, sizeof( source.bind ) ) != 0 ||
			 memcmp( source.inverseBind, candidate.inverseBind, sizeof( source.inverseBind ) ) != 0 ) {
			return false;
		}
	}
	return true;
}

static bool ExportIonShield( assetSet_t &assets, const idStr &root, idStr &def, uint64_t &work, uint64_t &output,
							 idList<idStr> &owned );

// Ghoul2 strips the "_off" suffix on load. Keep the separately toggled
// force_shield out of the body's trace mesh and use the same joint layout.
static bool ExportAssassinShield( assetSet_t &assets, const glmView_t &mesh, const glaView_t &skeleton,
								  const idList<ravenSkinEntry_t> &skin, const char *stem, idList<idStr> &owned ) {
	const idStr path	= outputNamespace.Assets( "models" ) + stem + "_shield.md5mesh";
	const idStr pending = path + ".pending";
	if ( fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		return false;
	}
	const idStr			 root	  = idStr( outputNamespace.assets ) + "/" + stem + "_skin_ion";
	const idStr			 material = root + "_shield";
	idList<const char *> materials;
	for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
		glmSurface_t surface;
		if ( !mesh.ReadSurface( i, surface ) ) {
			return false;
		}
		if ( idStr::Icmp( surface.name, "force_shield_off" ) ) {
			materials.Append( NULL );
			continue;
		}
		surface.flags &= ~2u;
		const char *shader = RavenSurfaceShader( surface, skin );
		if ( !shader || idStr::Icmp( shader, "gfx/misc/ion_shield" ) ) {
			return false;
		}
		materials.Append( material.c_str( ) );
	}
	uint64_t work	= bspSettings_t( ).maximumReferences;
	uint64_t output = 1024u * 1024u;
	idStr	 def;
	if ( !ExportIonShield( assets, root, def, work, output, owned ) ) {
		return false;
	}
	bool written;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		written = static_cast<idFile *>( file ) &&
				  WriteMd5Mesh( *file, mesh, skeleton, bspSettings_t( ), materials.Ptr( ), false ) && file->Sync( );
	}
	if ( !written || !fileSystem->PromoteFile( pending, path ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	owned.Append( path );
	return true;
}

// A NULL stem requests read-only tag inspection using the same input checks.
static void ExportSkeletal( const char *base, const char *meshMember, const char *skeletonMember, const char *stem,
							const int *clip = NULL, const char *clipName = NULL, const char *skinMember = NULL,
							float rootSpeed = 0.0f, bool actorFill = false, idList<idStr> *bundle = NULL,
							skeletalAttachment_t *attachment = NULL, const char *hiddenSurface = NULL,
							const char *entityModeShader = NULL, int attachmentCount = 1, bool rigidModel = false,
							idVec3 *weaponMuzzle = NULL, bool anatomicalHumanoid = false, bool libraryOnly = false,
							bool refreshMesh = false, bool markersOnly = false, bool contactTag = false,
							bool portrait = false, float importScale = 1.0f, const char *enabledSurface = NULL,
							bool separateSlots = false ) {
	if ( stem != NULL && !idGameDirPolicy::IsPortableSegment( stem ) ) {
		common->Warning( "jkxQ3Convert: invalid skeletal output stem" );
		return;
	}
	assetSet_t			  assets;
	assetReference_t	  meshReference;
	assetReference_t	  skeletonReference;
	idList<unsigned char> meshBytes;
	idList<unsigned char> skeletonBytes;
	const int			  maximumInput = 64 * 1024 * 1024;
	const bool			  useDefault   = idStr::Cmp( skeletonMember, "*default" ) == 0;
	if ( rigidModel && ( !useDefault || clip != NULL || clipName != NULL ) ) {
		common->Warning( "jkxQ3Convert: a rigid GLM requires the default skeleton and no clip" );
		return;
	}
	if ( useDefault && clipName != NULL ) {
		common->Warning( "jkxQ3Convert: the built-in GLM skeleton has no named animation clips" );
		return;
	}
	if ( !OpenSources( base, assets ) || !assets.Find( meshMember, meshReference ) ||
		 !assets.Read( meshReference, meshBytes, maximumInput ) ||
		 ( !useDefault && ( !assets.Find( skeletonMember, skeletonReference ) ||
							!assets.Read( skeletonReference, skeletonBytes, maximumInput ) ) ) ) {
		common->Warning( "jkxQ3Convert: could not read the GLM and GLA inputs" );
		return;
	}
	glaView_t skeleton;
	glmView_t mesh;
	const bool validSkeleton =
		useDefault ? skeleton.OpenDefault( )
				   : skeleton.Open( skeletonBytes.Ptr( ), skeletonBytes.Num( ), bspSettings_t( ), importScale );
	if ( !validSkeleton || !mesh.Open( meshBytes.Ptr( ), meshBytes.Num( ), skeleton ) ) {
		common->Warning( "jkxQ3Convert: invalid GLM mesh or mismatched GLM/GLA skeleton" );
		return;
	}
	if ( !useDefault ) {
		char		expected[ 512 ];
		const idStr animation = idStr( mesh.AnimationPath( ) ) + ".gla";
		if ( !archiveView_t::Normalize( animation, expected ) ||
			 ( idStr::Icmp( expected, skeletonReference.name ) != 0 &&
			   !( outputNamespace.academy && clipName != NULL &&
				  CompatibleAnimationBank( assets, expected, skeleton, maximumInput ) ) ) ) {
			common->Warning( "jkxQ3Convert: GLM references '%s', supplied GLA is '%s'", animation.c_str( ),
							 skeletonReference.name );
			return;
		}
	}
	if ( markersOnly ) {
		if ( ExportSightAttachment( mesh, skeleton, stem ) ) {
			common->Printf( "jkxQ3Convert: exported skeletal markers for %s\n", stem );
		}
		return;
	}
	if ( attachment != NULL ) {
		for ( int i = 0; i < attachmentCount; ++i ) {
			if ( !ReadSkeletalAttachment( mesh, skeleton, attachment[ i ] ) ) {
				common->Warning( "jkxQ3Convert: invalid attachment '%s' in '%s'", attachment[ i ].tagName, meshMember );
				return;
			}
		}
	}
	if ( contactTag ) {
		if ( !useDefault || !stem || !outputNamespace.academy ) {
			common->Warning( "jkxQ3Convert: contact tag needs a rigid Academy weapon" );
			return;
		}
		ravenRigidTag_t tag;
		bool			found = false;
		for ( int i = 0; i < mesh.SurfaceCount( ); ++i ) {
			glmSurface_t surface;
			if ( !mesh.ReadSurface( i, surface ) ) {
				return;
			}
			if ( idStr::Icmp( surface.name, "*weapon" ) ) {
				continue;
			}
			if ( found || !ReadRavenRigidTag( mesh, skeleton, i, tag ) ) {
				common->Warning( "jkxQ3Convert: bad contact tag on %s", meshMember );
				return;
			}
			found = true;
		}
		if ( !found ) {
			common->Warning( "jkxQ3Convert: missing contact tag on %s", meshMember );
			return;
		}
		// Convert both the origin and positive Y into MD5 mesh space.
		const idVec3 base( -float( tag.origin[ 1 ] ), float( tag.origin[ 0 ] ), float( tag.origin[ 2 ] ) );
		const idVec3 axis( -float( tag.axis[ 1 ][ 1 ] ), float( tag.axis[ 1 ][ 0 ] ), float( tag.axis[ 1 ][ 2 ] ) );
		const idStr path = va( "def/%s.def", stem );
		idStr		definition;
		sprintf( definition,
				 "model %s_model {\nmesh models/jk3/%s.md5mesh\n}\nentityDef %s {\n"
				 "\"spawnclass\" \"idAnimatedEntity\"\n\"model\" \"%s_model\"\n"
				 "\"weapon_attachment\" \"1\"\n\"noclipmodel\" \"1\"\n\"remove\" \"1\"\n"
				 "\"joint\" \"rhang_tag_bone\"\n\"angles\" \"0 -90 0\"\n"
				 "\"contact_origin\" \"%s\"\n\"contact_axis\" \"%s\"\n}\n",
				 stem, stem, stem, stem, base.ToString( 7 ), axis.ToString( 7 ) );
		if ( fileSystem->ReadFile( path, NULL ) >= 0 ||
			 !PublishGeneratedFile( path, definition.c_str( ), definition.Length( ) ) ) {
			common->Warning( "jkxQ3Convert: cannot publish %s", path.c_str( ) );
			return;
		}
	}
	if ( weaponMuzzle != NULL ) {
		bool found = false;
		for ( int i = 0; useDefault && i < mesh.SurfaceCount( ); ++i ) {
			glmSurface_t surface;
			if ( !mesh.ReadSurface( i, surface ) ) {
				return;
			}
			if ( idStr::Icmp( surface.name, "*flash" ) != 0 ) {
				continue;
			}
			ravenRigidTag_t tag;
			if ( found || !ReadRavenRigidTag( mesh, skeleton, i, tag ) ) {
				common->Warning( "jkxQ3Convert: invalid or duplicate held weapon muzzle in '%s'", meshMember );
				return;
			}
			// The SDK MD5 mesh applies +90 degrees around source Z.
			weaponMuzzle->Set( -float( tag.origin[ 1 ] ), float( tag.origin[ 0 ] ), float( tag.origin[ 2 ] ) );
			found = true;
		}
		if ( !found ) {
			common->Warning( "jkxQ3Convert: held weapon has no rigid muzzle in '%s'", meshMember );
			return;
		}
	}
	if ( stem == NULL ) {
		if ( attachment == NULL ) {
			InspectSkeletalTags( mesh, skeleton );
		}
		return;
	}
	assetReference_t jk2Reference;
	const bool		 actorLibrary =
		!useDefault && clip == NULL && clipName == NULL && idStr::Icmpn( meshMember, "models/players/", 15 ) == 0 &&
		( libraryOnly || outputNamespace.academy || assets.Find( "maps/kejim_post.bsp", jk2Reference ) );
	if ( libraryOnly ) {
		if ( !actorLibrary || !ExportNpcAnimationLibrary( assets, mesh, skeleton, skeletonBytes, skeletonReference.name,
														  stem, anatomicalHumanoid ) ) {
			common->Warning( "jkxQ3Convert: NPC animation library is incomplete for %s", stem );
		}
		return;
	}
	int namedRange[ 3 ];
	bool closeCycle = false;
	if ( clipName != NULL ) {
		idStr config = skeletonReference.name;
		config.StripFilename( );
		config += "/animation.cfg";
		assetReference_t	  reference;
		idList<unsigned char> bytes;
		ravenClip_t			  authored;
		if ( !assets.Find( config, reference ) || !assets.Read( reference, bytes, 1024 * 1024 ) ||
			 !ReadRavenClip( bytes.Ptr( ), bytes.Num( ), clipName, skeleton.FrameCount( ), authored ) ) {
			common->Warning( "jkxQ3Convert: missing or invalid clip '%s' in '%s'", clipName, config.c_str( ) );
			return;
		}
		namedRange[ 0 ] = authored.first;
		namedRange[ 1 ] = authored.count;
		namedRange[ 2 ] = authored.frameRate;
		closeCycle		= rootSpeed > 0.0f && ( authored.loopFrames == 0 || authored.loopFrames == authored.count );
		clip			= namedRange;
		common->Printf( "jkxQ3Convert: Raven clip %s: first %d, count %d, loop %d, source rate %d\n", clipName,
						authored.first, authored.count, authored.loopFrames, authored.frameRate );
	}
	const idStr output	= outputNamespace.Assets( "models" ) + stem +
						  ( rigidModel ? ".lwo" : ( clip != NULL ? ".md5anim" : ".md5mesh" ) );
	const idStr pending = output + ".pending";
	if ( ( !refreshMesh && fileSystem->ReadFile( output, NULL ) >= 0 ) || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		common->Warning( "jkxQ3Convert: skeletal output already exists: %s", output.c_str( ) );
		return;
	}
	idList<idStr>		 owned;
	idList<idStr>		 nativeMaterials;
	idList<const char *> materials;
	const uint64_t		 held = uint64_t( meshBytes.NumAllocated( ) ) + skeletonBytes.NumAllocated( );
	idList<ravenSkinEntry_t> skin;
	const bool character = outputNamespace.academy && skinMember && !idStr::Cmp( skinMember, "playerchoice" ) &&
						   actorLibrary && anatomicalHumanoid &&
						   idStr( meshMember ) == idStr( "models/players/" ) + stem + "/model.glm";
	const bool bound =
		character
			? BindCharacterMaterials( assets, mesh, stem, held, nativeMaterials, materials, owned )
			: skinMember == NULL || BindSkeletalMaterials( assets, mesh, skinMember, stem, held, nativeMaterials,
														   materials, owned, actorFill, hiddenSurface, entityModeShader,
														   refreshMesh, skin, enabledSurface, separateSlots );
	bool	   written = false;
	if ( bound ) {
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		if ( static_cast<idFile *>( file ) != NULL ) {
			if ( rigidModel ) {
				written = WriteRigidGlm( *file, mesh, materials.Ptr( ) );
			} else if ( clip != NULL ) {
				written = WriteMd5Anim( *file, mesh, skeleton, clip[ 0 ], clip[ 1 ], clip[ 2 ], bspSettings_t( ),
										rootSpeed, anatomicalHumanoid, 0, closeCycle );
			} else {
				written = WriteMd5Mesh( *file, mesh, skeleton, bspSettings_t( ), materials.Ptr( ), anatomicalHumanoid );
			}
			written = written && file->Sync( );
		}
	}
	if ( written && actorLibrary && anatomicalHumanoid && materials.Num( ) && !character && !portrait ) {
		written = ExportLimbMeshes( assets, mesh, skeleton, stem, materials, held, actorFill, owned, skin );
		if ( !written ) {
			common->Warning( "jkxQ3Convert: could not export limb meshes for %s", stem );
		}
	}
	if ( written && actorLibrary && !refreshMesh && outputNamespace.academy && skinMember &&
		 !idStr::Icmp( meshMember, "models/players/assassin_droid/model.glm" ) &&
		 !idStr::Icmp( skinMember, "models/players/assassin_droid/model_default.skin" ) ) {
		written = ExportAssassinShield( assets, mesh, skeleton, skin, stem, owned );
	}
	if ( written && actorLibrary && refreshMesh ) {
		written = ExportSightAttachment( mesh, skeleton, stem );
	} else if ( written && actorLibrary ) {
		written = ExportNpcAnimationLibrary( assets, mesh, skeleton, skeletonBytes, skeletonReference.name, stem,
											 anatomicalHumanoid );
	}
	if ( written && actorLibrary && anatomicalHumanoid && materials.Num( ) && !character && !portrait ) {
		// WP_SaberDamageForTrace requests Ghoul2 LOD 10. Keep the display and attachment meshes at LOD 0.
		const idStr tracePath	 = outputNamespace.Assets( "models" ) + stem + "_saber_trace.md5mesh";
		const idStr tracePending = tracePath + ".pending";
		{
			idFileLocal file( fileSystem->OpenFileWrite( tracePending ) );
			written = static_cast<idFile *>( file ) && mesh.SelectLod( 10 ) &&
					  WriteMd5Mesh( *file, mesh, skeleton, bspSettings_t( ), materials.Ptr( ), true ) && file->Sync( );
		}
		written = written && fileSystem->PromoteFile( tracePending, tracePath );
		if ( written ) {
			owned.Append( tracePath );
		} else {
			fileSystem->RemoveFileChecked( tracePending );
		}
	}
	if ( !written || !fileSystem->PromoteFile( pending, output ) ) {
		if ( bound ) {
			fileSystem->RemoveFileChecked( pending );
		}
		for ( int i = 0; i < owned.Num( ); ++i ) {
			fileSystem->RemoveFileChecked( owned[ i ] );
		}
		common->Warning( "jkxQ3Convert: skeletal model export failed" );
		return;
	}
	if ( bundle != NULL ) {
		for ( int i = 0; i < owned.Num( ); ++i ) {
			bundle->Append( owned[ i ] );
		}
		bundle->Append( output );
	}
	if ( rigidModel ) {
		common->Printf( "jkxQ3Convert: wrote rigid GLM as native LWO %s\n", output.c_str( ) );
	} else if ( clip != NULL ) {
		common->Printf( "jkxQ3Convert: wrote native MD5 animation %s (%d frames at %d fps)\n", output.c_str( ),
						clip[ 1 ], ( clip[ 2 ] < 0 ? -clip[ 2 ] : clip[ 2 ] ) );
	} else if ( skinMember != NULL && strcmp( skinMember, "-" ) == 0 ) {
		common->Printf( "jkxQ3Convert: wrote native MD5 mesh %s with bound embedded Raven shaders\n", output.c_str( ) );
	} else if ( skinMember != NULL ) {
		common->Printf( "jkxQ3Convert: wrote native MD5 mesh %s with bound Raven skin %s\n", output.c_str( ),
						skinMember );
	} else {
		common->Printf( "jkxQ3Convert: wrote native MD5 mesh %s; source material names retained\n", output.c_str( ) );
	}
}
