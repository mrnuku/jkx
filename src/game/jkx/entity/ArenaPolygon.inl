// Copyright (C) 2026 JKX
// The arena's optional stationary FX_AddPoly callers share the glass
// visibility test. Batch by material rather than spending a client entity
// for every clipped triangle of a minute-long saber trail.
static idCVar cg_showVehBounds( "cg_showVehBounds", "0", CVAR_GAME | CVAR_INTEGER, "Show predicted vehicle bounds" );
static idCVar cg_saberDynamicMarks( "cg_saberDynamicMarks", "0", CVAR_GAME | CVAR_INTEGER,
									"Use arena saber fragments" );
static idCVar cg_saberDynamicMarkTime( "cg_saberDynamicMarkTime", "60000", CVAR_GAME | CVAR_INTEGER,
									   "Arena saber fragment lifetime in milliseconds" );

class jkxArenaPolygons : public rvClientEntity {
public:
	CLASS_PROTOTYPE( jkxArenaPolygons );

	enum layer_t {
		BURN,
		HEAT,
		HULL,
		COUNT
	};

	static jkxArenaPolygons *Get( );
	~jkxArenaPolygons( ) override;
	void FreeEntityDef( ) override;
	void Think( ) override;
	void Add( layer_t layer, const idFixedWinding &vertices, const idVec4 &color, int life );

private:
	struct polygon_t {
		idVec5	points[ 9 ]; // triangle clipped by six planes
		idVec3	center;
		dword	color;
		int		size;
		int		life;
		layer_t layer;
		bool	visible;
	};

	static jkxArenaPolygons *batch;
	idList<polygon_t>		 polys;
	bool					 dirty	  = true;
	int						 instance = 0;
	int						 handle	  = -1;
	idRenderModel			*model	  = NULL;
};

CLASS_DECLARATION( rvClientEntity, jkxArenaPolygons )
END_CLASS

jkxArenaPolygons *jkxArenaPolygons::batch = NULL;

jkxArenaPolygons *jkxArenaPolygons::Get( ) {
	const idPlayer *player = gameLocal.GetLocalPlayer( );
	if ( !player || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || gameLocal.GetMSec( ) < 1 ||
		 gameLocal.mpGame.IsGameplayFrozen( ) ) {
		return NULL;
	}
	if ( !batch ) {
		jkxArenaPolygons *created = new jkxArenaPolygons;
		created->Spawn( );
		if ( created->entityNumber < 0 ) {
			return NULL;
		}
		batch			= created;
		batch->instance = player->GetInstance( );
	}
	return batch->instance == player->GetInstance( ) ? batch : NULL;
}

jkxArenaPolygons::~jkxArenaPolygons( ) {
	if ( this == batch ) {
		batch = NULL;
	}
	FreeEntityDef( );
	if ( model ) {
		renderModelManager->FreeModel( model );
	}
}

void jkxArenaPolygons::FreeEntityDef( ) {
	if ( handle >= 0 ) {
		gameRenderWorld->FreeEntityDef( handle );
		handle = -1;
		dirty  = true;
	}
}

void jkxArenaPolygons::Add( layer_t layer, const idFixedWinding &vertices, const idVec4 &color, int life ) {
	if ( life <= 0 || vertices.GetNumPoints( ) < 3 || vertices.GetNumPoints( ) > 9 ) {
		return;
	}
	if ( polys.Num( ) >= 1800 ) {
		dirty |= polys[ 0 ].visible;
		polys.RemoveIndex( 0 );
	}
	polygon_t &p = polys.Alloc( );
	p.size		 = vertices.GetNumPoints( );
	p.center	 = vertices.GetCenter( );
	p.color		 = PackColor( color );
	p.life		 = life;
	p.layer		 = layer;
	p.visible	 = false;
	for ( int i = 0; i < p.size; ++i ) {
		p.points[ i ] = vertices[ i ];
	}
}

void jkxArenaPolygons::Think( ) {
	idPlayer		   *local = gameLocal.GetLocalPlayer( );
	const renderView_t *view  = local ? local->GetRenderView( ) : NULL;
	if ( !local || local->GetInstance( ) != instance ) {
		polys.Clear( );
	}
	if ( !polys.Num( ) ) {
		FreeEntityDef( );
		batch = NULL;
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( gameLocal.mpGame.IsGameplayFrozen( ) ) {
		return;
	}
	int vertices[ COUNT ] = { };
	int indices[ COUNT ]  = { };
	for ( int i = 0; i < polys.Num( ); ++i ) {
		polygon_t	&p	   = polys[ i ];
		const idVec3 delta = view ? p.center - view->vieworg : vec3_origin;
		const bool	 visible =
			view && jkx::GlassVisible( delta * view->viewaxis[ 0 ], delta.LengthSqr( ), fx_nearCull.GetFloat( ) );
		dirty |= p.visible != visible;
		p.visible = visible;
		if ( visible ) {
			vertices[ p.layer ] += p.size;
			indices[ p.layer ] += 3 * ( p.size - 2 );
		}
	}
	if ( dirty ) {
		dirty							 = false;
		static const char *const names[] = { "jk3/saber/rivet", "jk3/saber/damage_glow", "jk3/vehicle/debug_bounds" };
		if ( !model ) {
			model = renderModelManager->AllocModel( );
		}
		model->InitEmpty( "_jk3mp_polygons" );
		idBounds bounds;
		bounds.Clear( );
		for ( int layer = 0; layer < COUNT; ++layer ) {
			if ( !vertices[ layer ] ) {
				continue;
			}
			const idMaterial *shader = declManager->FindMaterial( names[ layer ], false );
			if ( !shader ) {
				continue;
			}
			srfTriangles_t &tri = *model->AllocSurfaceTriangles( vertices[ layer ], indices[ layer ] );
			tri.numVerts = tri.numIndexes = 0;
			tri.bounds.Clear( );
			for ( int j = 0; j < polys.Num( ); ++j ) {
				const polygon_t &p = polys[ j ];
				if ( p.layer != layer || !p.visible ) {
					continue;
				}
				const int base = tri.numVerts;
				for ( int i = 0; i < p.size; ++i ) {
					idDrawVert &v = tri.verts[ tri.numVerts++ ];
					v.Clear( );
					v.xyz = p.points[ i ].ToVec3( );
					v.st.Set( p.points[ i ].s, p.points[ i ].t );
					v.SetColor( p.color );
					tri.bounds.AddPoint( v.xyz );
					if ( i >= 2 ) {
						tri.indexes[ tri.numIndexes++ ] = base;
						tri.indexes[ tri.numIndexes++ ] = base + i - 1;
						tri.indexes[ tri.numIndexes++ ] = base + i;
					}
				}
			}
			modelSurface_t surface = { };
			surface.geometry	   = &tri;
			surface.shader		   = shader;
			model->AddSurface( surface );
			bounds.AddBounds( tri.bounds );
		}
		if ( bounds.IsCleared( ) ) {
			FreeEntityDef( );
		} else {
			renderEntity_t entity = { };
			entity.hModel		  = model;
			entity.axis			  = mat3_identity;
			entity.bounds		  = bounds.Expand( 1 );
			entity.noShadow		  = true;
			entity.forceUpdate	  = true;
			if ( handle < 0 ) {
				handle = gameRenderWorld->AddEntityDef( &entity );
			} else {
				gameRenderWorld->UpdateEntityDef( handle, &entity );
			}
		}
	}
	int retained = 0;
	for ( int i = 0; i < polys.Num( ); ++i ) {
		polygon_t &p = polys[ i ];
		p.life -= gameLocal.GetMSec( );
		if ( p.life > 0 ) {
			if ( i != retained ) {
				polys[ retained ] = p;
			}
			++retained;
		} else {
			dirty |= p.visible;
		}
	}
	polys.SetNum( retained, false );
}

bool jkx::DynamicScorchJK3MP( const idVec3 &end, const idVec3 &direction, const idVec3 &normal, float distance ) {
	if ( !cg_saberDynamicMarks.GetInteger( ) ) {
		return false;
	}
	jkxArenaPolygons *batch = jkxArenaPolygons::Get( );
	if ( !batch ) {
		return true;
	}
	// CG_CreateSaberMarks projects a strip expanded by 0.65 on each side.
	// Clip to visible world triangles, just as for temporary actor shadows.
	const idVec3   mid		= end - direction * ( distance * 0.5f );
	const idVec3   across	= direction.Cross( normal );
	const float	   extent	= distance * 0.5f + 0.65f;
	const idPlane  planes[] = { idPlane( across, -0.65f ),		idPlane( -across, -0.65f ),
								idPlane( -direction, -extent ), idPlane( direction, -extent ),
								idPlane( -normal, -32 ),		idPlane( normal, -20 ) };
	const idBounds bounds	= idBounds( mid ).Expand( extent + 32 );
	int			   areas[ 64 ];
	const int	   count	 = gameRenderWorld->BoundsInAreas( bounds, areas, 64 );
	int			   fragments = 0;
	int			   vertices	 = 0;
	idRandom	   sample( gameLocal.framenum ^ idMath::Ftoi( mid * direction * 16 ) );
	for ( int i = 0; i < count; ++i ) {
		const idRenderModel *world = renderModelManager->CheckModel( va( "_area%i", areas[ i ] ) );
		if ( !world || !world->IsStaticWorldModel( ) ) {
			continue;
		}
		for ( int s = 0; s < world->NumBaseSurfaces( ); ++s ) {
			const modelSurface_t *surface = world->Surface( s );
			const srfTriangles_t *geo	  = surface ? surface->geometry : NULL;
			if ( !geo || !geo->verts || !geo->indexes || !surface->shader || surface->shader->NoFragment( ) ||
				 !geo->bounds.IntersectsBounds( bounds ) ) {
				continue;
			}
			for ( int k = 0; k + 2 < geo->numIndexes; k += 3 ) {
				idVec3	 triangle[ 3 ];
				idBounds face;
				face.Clear( );
				for ( int v = 0; v < 3; ++v ) {
					const idVec3 &point = geo->verts[ geo->indexes[ k + v ] ].xyz;
					face.AddPoint( point );
					triangle[ v ] = point - mid;
				}
				idPlane plane;
				if ( !face.IntersectsBounds( bounds ) ||
					 !plane.FromPoints( triangle[ 0 ], triangle[ 1 ], triangle[ 2 ] ) ||
					 plane.Normal( ) * normal < 0.1f ) {
					continue;
				}
				idFixedWinding winding( triangle, 3 );
				for ( const idPlane &clip : planes ) {
					if ( !winding.ClipInPlace( clip, 0.5f, true ) ) {
						break;
					}
				}
				const int size = winding.GetNumPoints( );
				if ( size < 3 || vertices + size > 384 ) {
					continue;
				}
				if ( ++fragments > 128 ||
					 !SaberFragmentJK3MP(
						 size, size >= 4 ? ( winding[ 0 ].ToVec3( ) - winding[ 3 ].ToVec3( ) ).LengthSqr( ) : 0 ) ) {
					return true;
				}
				vertices += size;
				for ( int j = 0; j < size; ++j ) {
					const idVec3 delta = winding[ j ].ToVec3( );
					winding[ j ].s	   = 0.5f + delta * direction * ( 0.05f + sample.RandomFloat( ) * 0.03f );
					winding[ j ].t	   = 0.5f + delta * across * ( 0.15f + sample.RandomFloat( ) * 0.05f );
					winding[ j ].ToVec3( ) += mid;
				}
				// rivetmark modulates the framebuffer without vertex color.
				// saberDamageGlow uses GL_ONE, GL_ONE and only vertex RGB, so
				// neither shader consumes CPoly's nonlinear alpha.
				batch->Add( jkxArenaPolygons::BURN, winding, colorBlack, cg_saberDynamicMarkTime.GetInteger( ) );
				const float red	  = 215 + sample.RandomFloat( ) * 40;
				const float green = 96 + sample.RandomFloat( ) * 32;
				const float blue  = sample.RandomFloat( ) * 15;
				batch->Add( jkxArenaPolygons::HEAT, winding, idVec4( red / 255, green / 255, blue / 255, 1 ), 100 );
			}
		}
	}
	return true;
}

void jkx::VehicleBoundsJK3MP( const idBounds &bounds ) {
	if ( !cg_showVehBounds.GetInteger( ) ) {
		return;
	}
	jkxArenaPolygons *batch = jkxArenaPolygons::Get( );
	if ( !batch ) {
		return;
	}
	for ( int face = 0; face < 6; ++face ) {
		idFixedWinding quad;
		for ( int corner = 0; corner < 4; ++corner ) {
			idVec3 point;
			for ( int axis = 0; axis < 3; ++axis ) {
				point[ axis ] = bounds[ CubeCornerJK3MP( face, corner, axis ) ][ axis ];
			}
			quad += idVec5( point, idVec2( 0, 0 ) );
		}
		batch->Add( jkxArenaPolygons::HULL, quad, idVec4( 1, 0, 0, 0.25f ), gameLocal.GetMSec( ) );
	}
}
