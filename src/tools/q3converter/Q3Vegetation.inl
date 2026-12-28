// Copyright (C) 2026 JKX
// Raven vertical surface sprites, placed once on the original RBSP triangles.
// World cells are independent of brush reconstruction, collision and lighting.
struct spriteLayer_t {
	idStr material;
	float width;
	float height;
	float density;
	float fade;
	float limit;
	float varianceX = 0;
	float varianceY = 0;
	float wind		= 0;
	float idle		= 0;
	bool  hanging	= false;
};

static bool ReadLayer( assetSet_t &assets, const shaderView_t &view, int stage, spriteLayer_t &layer, idDict &images,
					   idStr &materials ) {
	const shaderStage_t *record = view.Stage( stage );
	for ( int i = record->firstDirective; i < record->firstDirective + record->directiveCount; i++ ) {
		const shaderDirective_t *line = view.Directive( i );
		const int				 key  = line->firstToken;
		if ( view.Equal( key, "map" ) || view.Equal( key, "clampmap" ) ) {
			char image[ 256 ];
			if ( line->tokenCount != 2 || !view.CopyToken( key + 1, image, sizeof( image ) ) ) {
				return false;
			}
			idStr name = image;
			name.StripFileExtension( );
			name.ToLower( );
			if ( name.Find( ".." ) != -1 || name.Icmpn( "gfx/sprites/", 12 ) ) {
				return false;
			}
			layer.material = "textures/jk3/vegetation/" + name;
			if ( !images.FindKey( name ) ) {
				assetReference_t source;
				idList<byte>	 bytes;
				idStr			 path = layer.material + ".tga";
				if ( !assets.Find( name + ".tga", source ) || !assets.Read( source, bytes ) || !bytes.Num( ) ||
					 !BindCampaignImage( source, bytes, path ) ) {
					return false;
				}
				path.StripFileExtension( );
				images.SetBool( name, true );
				materials += layer.material + "\n{\n twoSided\n forceShadows\n nonsolid\n { blend diffusemap\n map " +
							 path + "\n alphaTest 0.75294\n vertexColor\n }\n}\n";
			}
		} else if ( view.Equal( key, "surfaceSprites" ) ) {
			if ( line->tokenCount != 6 || !view.Equal( key + 1, "vertical" ) || !view.Number( key + 2, layer.width ) ||
				 !view.Number( key + 3, layer.height ) || !view.Number( key + 4, layer.density ) ||
				 !view.Number( key + 5, layer.fade ) ) {
				return false;
			}
			layer.limit = layer.fade * 1.33f;
		} else if ( view.Equal( key, "ssHangDown" ) ) {
			layer.hanging = true;
		} else if ( view.Equal( key, "ssVariance" ) ) {
			if ( !view.Number( key + 1, layer.varianceX ) || !view.Number( key + 2, layer.varianceY ) ) {
				return false;
			}
		} else if ( view.Equal( key, "ssFadeMax" ) || view.Equal( key, "ssWind" ) || view.Equal( key, "ssWindIdle" ) ) {
			float &value = view.Equal( key, "ssFadeMax" ) ? layer.limit
														  : ( view.Equal( key, "ssWind" ) ? layer.wind : layer.idle );
			if ( !view.Number( key + 1, value ) ) {
				return false;
			}
		}
	}
	return !layer.material.IsEmpty( ) && layer.density >= 1 && layer.width > 0 && layer.height > 0 && layer.fade > 0 &&
		   layer.limit > layer.fade;
}

struct spriteCell_t {
	idStr key;
	idStr data;
	int	  count = 0;
};

// Expanded BSP surfaces keep their original surface index even when no MD3
// matches. Only associate static, unbound pieces with an upright trunk.
struct windPiece_t {
	idStr	 model;
	idVec3	 origin;
	idBounds bounds;
	bool	 trunk;
};

static bool ClassifyWindPieces( const bspView_t &bsp, const bspModel_t &world, const idStr &stem, const idMapFile &map,
								idDict &profiles ) {
	idDict placements;
	for ( int i = 1; i < map.GetNumEntities( ); ++i ) {
		const idDict &args	= map.GetEntity( i )->epairs;
		const char	 *model = args.GetString( "model" );
		if ( idStr::Icmpn( model, "models/jk3/compiled/", 20 ) ) {
			continue;
		}
		const bool eligible = !placements.FindKey( model ) &&
							  !idStr::Icmp( args.GetString( "classname" ), "func_static" ) && !args.FindKey( "bind" ) &&
							  args.GetMatrix( "rotation", "1 0 0 0 1 0 0 0 1" ) == mat3_identity;
		placements.SetInt( model, eligible ? i : -1 );
	}
	idList<windPiece_t> pieces;
	for ( int i = world.firstSurface; i < world.firstSurface + world.surfaceCount; ++i ) {
		const idStr model = va( "models/jk3/compiled/surface_%s_%d.lwo", stem.c_str( ), i );
		const int	index = placements.GetInt( model, "-1" );
		if ( index < 0 ) {
			continue;
		}
		bspSurface_t surface;
		bspShader_t	 shader;
		if ( !bsp.ReadSurface( i, surface ) || !bsp.ReadShader( surface.shader, shader ) ) {
			return false;
		}
		const idStr name = shader.name;
		if ( !name.Icmp( "models/map_objects/yavin/fern3b" ) || !name.Icmp( "models/map_objects/yavin/fern3" ) ||
			 !name.Icmp( "models/map_objects/yavin/plant" ) ) {
			profiles.Set( model, "fern" );
			continue;
		}
		if ( !name.Icmp( "models/map_objects/yavin/grass_b" ) ) {
			profiles.Set( model, "grass" );
			continue;
		}
		const bool trunk = !name.Icmp( "models/map_objects/yavin/tree09" );
		if ( !trunk && name.Icmp( "models/map_objects/yavin/tree09a" ) &&
			 name.Icmp( "models/map_objects/yavin/tree09b" ) && name.Icmp( "models/map_objects/yavin/tree09d" ) &&
			 name.Icmp( "models/map_objects/yavin/vines" ) ) {
			continue;
		}
		windPiece_t &piece = pieces.Alloc( );
		piece.model		   = model;
		piece.trunk		   = trunk;
		piece.origin	   = map.GetEntity( index )->epairs.GetVector( "origin" );
		piece.bounds.Clear( );
		for ( int j = 0; j < surface.indexCount; ++j ) {
			int			corner;
			bspVertex_t vertex;
			if ( !bsp.ReadIndex( surface.firstIndex + j, corner ) ||
				 !bsp.ReadVertex( surface.firstVertex + corner, vertex ) ) {
				return false;
			}
			piece.bounds.AddPoint( idVec3( vertex.xyz[ 0 ], vertex.xyz[ 1 ], vertex.xyz[ 2 ] ) );
		}
	}
	for ( int i = 0; i < pieces.Num( ); ++i ) {
		const windPiece_t &trunk = pieces[ i ];
		const idVec3	   size	 = trunk.bounds[ 1 ] - trunk.bounds[ 0 ];
		if ( !trunk.trunk || size.z <= Max( size.x, size.y ) ) {
			continue;
		}
		idBounds	tree = trunk.bounds;
		idList<int> group;
		for ( int j = 0; j < pieces.Num( ); ++j ) {
			const windPiece_t &part = pieces[ j ];
			if ( !trunk.bounds.IntersectsBounds( part.bounds ) || profiles.FindKey( part.model ) ) {
				continue;
			}
			group.Append( j );
			tree.AddBounds( part.bounds );
		}
		if ( group.Num( ) < 2 ) {
			continue;
		}
		idVec3 root = trunk.bounds.GetCenter( );
		root.z		= tree[ 0 ].z;
		for ( int j = 0; j < group.Num( ); ++j ) {
			const windPiece_t &part	  = pieces[ group[ j ] ];
			const idVec3	   offset = root - part.origin;
			profiles.Set( part.model, va( "treePart ( %.6f %.6f %.6f %.6f )", offset.x, offset.y, offset.z,
										  tree[ 1 ].z - root.z ) );
		}
		common->Printf( "Vegetation: %s shared root for %d surfaces\n", trunk.model.c_str( ), group.Num( ) );
	}
	return true;
}

static bool ExportSprites( assetSet_t &assets, const shaderLibrary_t &library, const idMapFile &map, const char *path,
						   idDict &images, idStr &materials, idDict &profiles ) {
	idStr stem;
	idStr( path ).ExtractFileBase( stem );
	idList<byte> bytes;
	bspView_t	 bsp;
	bspModel_t	 world;
	if ( !Source( assets, "maps/" + stem + ".bsp", bytes ) || !bsp.Open( bytes.Ptr( ), bytes.Num( ) - 1 ) ||
		 !bsp.ReadModel( 0, world ) ) {
		return false;
	}
	if ( !ClassifyWindPieces( bsp, world, stem, map, profiles ) ) {
		return false;
	}
	idRandom random( 1977 );
	float	 chart[ 256 ];
	for ( float &value : chart ) {
		value = random.RandomFloat( );
	}
	idList<spriteCell_t> cells;
	idDict				 lookup;
	int					 total = 0;
	for ( int k = 0; k < bsp.RecordCount( LUMP_SHADERS ); k++ ) {
		bspShader_t shader;
		if ( !bsp.ReadShader( k, shader ) ) {
			return false;
		}
		const int found = library.Find( shader.name );
		if ( found < 0 ) {
			continue;
		}
		const libraryDefinition_t *def	  = library.Definition( found );
		const shaderView_t		  &view	  = library.File( def->file )->view;
		const shaderRecord_t	  *record = view.Shader( def->shader );
		for ( int j = record->firstStage; j < record->firstStage + record->stageCount; j++ ) {
			if ( view.FindDirective( def->shader, j, "surfaceSprites" ) < 0 ) {
				continue;
			}
			spriteLayer_t layer = { };
			if ( !ReadLayer( assets, view, j, layer, images, materials ) ) {
				common->Warning( "Unsupported sprite layer %s", shader.name );
				return false;
			}
			const int before = total;
			for ( int i = world.firstSurface; i < world.firstSurface + world.surfaceCount; i++ ) {
				bspSurface_t surface;
				if ( !bsp.ReadSurface( i, surface ) ) {
					return false;
				}
				if ( surface.shader != k ) {
					continue;
				}
				if ( !surface.indexCount ) {
					common->Warning( "Untriangulated sprite surface %d", i );
					continue;
				}
				for ( int t = 0; t < surface.indexCount; t += 3 ) {
					idVec3 p[ 3 ];
					idVec3 rgb[ 3 ];
					bool   valid = true;
					for ( int v = 0; v < 3; v++ ) {
						int			index;
						bspVertex_t vertex;
						if ( !bsp.ReadIndex( surface.firstIndex + t + v, index ) ||
							 !bsp.ReadVertex( surface.firstVertex + index, vertex ) ) {
							return false;
						}
						for ( int a = 0; a < 3; a++ ) {
							p[ v ][ a ]	  = vertex.xyz[ a ];
							rgb[ v ][ a ] = vertex.color[ 0 ][ a ];
						}
						if ( ( layer.hanging ? -1 : 1 ) * vertex.normal[ 2 ] < 0.5f ) {
							valid = false;
						}
					}
					const float area = idMath::Fabs( ( p[ 1 ] - p[ 0 ] ).Cross( p[ 2 ] - p[ 0 ] ).z );
					if ( !valid || area <= 1 ) {
						continue;
					}
					const float step = layer.density * idMath::InvSqrt( area );
					if ( step < 0.001f ) {
						return false;
					}
					byte	   cursor = byte( int( p[ 0 ].x + p[ 0 ].y + p[ 1 ].x + p[ 1 ].y + p[ 2 ].x + p[ 2 ].y ) );
					const byte stride = byte( int( p[ 0 ].x + p[ 1 ].y + p[ 2 ].z ) ) | 3;
					for ( float x = 0; x < 1; x += step ) {
						for ( float y = 0; y < 1 - x; y += step ) {
							const float a = x + chart[ cursor ] * step;
							cursor += stride;
							const float b = y + chart[ cursor ] * step;
							cursor += stride;
							const float c = 1 - a - b;
							if ( c < 0 ) {
								continue;
							}
							const float fade = chart[ cursor ];
							cursor += stride;
							const idVec3 pos   = p[ 0 ] * a + p[ 1 ] * b + p[ 2 ] * c;
							const idVec3 color = rgb[ 0 ] * a + rgb[ 1 ] * b + rgb[ 2 ] * c;
							const float	 width = layer.width * ( 1 + layer.varianceX * chart[ cursor ] ) *
												 ( chart[ byte( cursor + 1 ) ] > 0.5f ? -1 : 1 );
							const float	 height =
								layer.height * ( 1 + layer.varianceY * chart[ cursor ] ) * ( layer.hanging ? -1 : 1 );
							const idStr key =
								va( "%d_%d_%d_%d_%d", k, j, int( idMath::Floor( pos.x / 512 ) ),
									int( idMath::Floor( pos.y / 512 ) ), int( idMath::Floor( pos.z / 512 ) ) );
							int slot = lookup.GetInt( key, "-1" );
							if ( slot < 0 ) {
								slot = cells.Num( );
								lookup.SetInt( key, slot );
								spriteCell_t &entry = cells.Alloc( );
								entry.key			= key;
								entry.data			= va( "\"%s\" %g %g %g %g\n", layer.material.c_str( ), layer.fade,
														  layer.limit, layer.wind, layer.idle );
							}
							spriteCell_t &cell = cells[ slot ];
							if ( ++cell.count > 8000 || ++total > 1000000 ) {
								return false;
							}
							cell.data += va( "%.3f %.3f %.3f %.3f %.3f %.4f %.4f %d %d %d\n", pos.x, pos.y, pos.z,
											 width, height, random.RandomFloat( ) * idMath::PI, fade, int( color.x ),
											 int( color.y ), int( color.z ) );
						}
					}
				}
			}
			common->Printf( "Surface sprites %s %s count=%d\n", stem.c_str( ), layer.material.c_str( ),
							total - before );
		}
	}
	idStr manifest;
	for ( int i = 0; i < cells.Num( ); i++ ) {
		const idStr model = "models/jk3/vegetation/" + stem + "/" + cells[ i ].key + ".foliage";
		if ( !WriteText( model, cells[ i ].data ) ) {
			return false;
		}
		manifest += "\"" + model + "\"\n";
	}
	return !manifest.IsEmpty( ) && WriteText( "maps/jk3/" + stem + ".foliage", manifest );
}
