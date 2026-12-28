// Copyright (C) 2026 JKX
#include "GlassPolygon.h"

static idCVar fx_nearCull( "fx_nearCull", "16", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
						   "Academy multiplayer polygon near distance" );

// CG_InitGlass fills one common table per level. Keep the two draws for
// each intersection independent of whether that corner lies on an edge.
// Extend the original 20x20 layout to cover arena panes at minimum step.
static idVec2 glassOffsets[ 102 ][ 21 ];

static void GlassOffsets( ) {
	static int previous = -1;
	const int  seed		= idStr::IHash( gameLocal.GetMapName( ) );
	if ( previous == seed ) {
		return;
	}
	previous = seed;
	idRandom jitter( seed );
	for ( idVec2( &column )[ 21 ] : glassOffsets ) {
		for ( idVec2 &offset : column ) {
			offset.x = jitter.CRandomFloat( ) * 0.03f;
			offset.y = jitter.CRandomFloat( ) * 0.03f;
		}
	}
}

struct jkxGlass::fracture_t {
	struct shard_t {
		idVec3 origin;
		idVec3 offset[ 4 ];
		idVec2 uv[ 4 ];
		idVec3 velocity;
		idVec2 rotation;
		int	   angularStep;
		float  gravity;
		float  bounce;
		int	   delay;
		int	   life;
		bool   impact;
		bool   visible = false;

		void Advance( jkxGlass &pane, int age, int elapsed, bool academyArena, float nearCull,
					  const renderView_t &view );
	};

	idList<shard_t>	  shards;
	const idMaterial *material;
	idRenderModel	 *model	 = NULL;
	int				  handle = -1;
	int				  start;
	int				  last;

	void Build( const idVec3 *v, const idVec3 &point, const idVec3 &direction, float radius, int limit, int seed );
	void Present( jkxGlass &pane, const renderView_t &view, int age );
};

// CG_CalcHeightWidth averages the distances of the two opposite vertices
// to an edge. A skewed pane need not have parallel edges.
static float GlassSpan( const idVec3 &edge, const idVec3 &a, const idVec3 &b ) {
	const float length = edge.Length( );
	return length > 0 ? ( edge.Cross( a ).Length( ) + edge.Cross( b ).Length( ) ) * 0.5f / length : 0;
}

void jkxGlass::fracture_t::Build( const idVec3 *v, const idVec3 &point, const idVec3 &direction, float radius,
								  int limit, int seed ) {
	const float width  = GlassSpan( v[ 3 ] - v[ 0 ], v[ 1 ] - v[ 0 ], v[ 2 ] - v[ 0 ] );
	const float height = GlassSpan( v[ 1 ] - v[ 0 ], v[ 2 ] - v[ 0 ], v[ 3 ] - v[ 0 ] );
	if ( width <= 0 || height <= 0 ) {
		return;
	}
	const jkx::glassGrid_t grid = jkx::GlassGrid( width, height, gameLocal.isMultiplayer );
	idRandom			   random( seed );
	GlassOffsets( );
	// Generate each shared corner once. The MP step can require more
	// than the original 20 columns, so retain only two adjacent rows.
	// With the 0.01 minimum step, float accumulation can take 101
	// intervals to pass one, including both endpoints below.
	idVec2		corners[ 2 ][ 102 ];
	const float step = 1.0f / grid.rows;
	for ( int row = 0; row <= grid.rows; ++row ) {
		float x = 0;
		for ( int col = 0; col < 102; ++col ) {
			idVec2 &uv = corners[ row & 1 ][ col ];
			uv.Set( x, row * step );
			if ( col > 0 && col < grid.columns ) {
				uv.x -= glassOffsets[ col ][ row ].x;
			}
			if ( row > 0 && row < grid.rows ) {
				uv.y -= glassOffsets[ col ][ row ].y;
			}
			if ( row && col ) {
				shard_t &part = shards.Alloc( );
				part.uv[ 0 ]  = corners[ ( row - 1 ) & 1 ][ col - 1 ];
				part.uv[ 1 ]  = corners[ ( row - 1 ) & 1 ][ col ];
				part.uv[ 2 ]  = uv;
				part.uv[ 3 ]  = corners[ row & 1 ][ col - 1 ];
				part.origin.Zero( );
				for ( int i = 0; i < 4; ++i ) {
					const float s = part.uv[ i ].x;
					const float t = part.uv[ i ].y;
					part.offset[ i ] =
						( v[ 0 ] * ( 1 - s ) + v[ 1 ] * s ) * ( 1 - t ) + ( v[ 3 ] * ( 1 - s ) + v[ 2 ] * s ) * t;
					part.origin += part.offset[ i ] * 0.25f;
				}
				const float delay = ( part.offset[ 0 ] - point ).LengthSqr( ) * grid.decay -
									random.RandomFloat( ) * 32 - radius * radius;
				part.delay		  = delay > 1 ? int( Min( 6000.0f, delay + random.RandomFloat( ) * 200 ) ) : 0;
				for ( idVec3 &offset : part.offset ) {
					offset -= part.origin;
				}
				part.velocity.x = random.CRandomFloat( ) * 12;
				part.velocity.y = random.CRandomFloat( ) * 12;
				part.velocity.z = -1;
				if ( !part.delay ) {
					part.velocity += direction * 0.3f;
				}
				part.gravity	 = 600 + random.RandomFloat( ) * 100;
				part.bounce		 = 0.15f + random.RandomFloat( ) * 0.2f;
				part.angularStep = gameLocal.GetMSec( );
				part.rotation.x	 = random.CRandomFloat( ) * 40;
				part.rotation.y	 = random.CRandomFloat( ) * 40;
				part.life		 = jkx::GlassLifetime( gameLocal.isMultiplayer,
													   gameLocal.isMultiplayer ? 0.0f : random.RandomFloat( ) );
				part.impact =
					jkx::GlassImpact( gameLocal.isMultiplayer, gameLocal.isMultiplayer ? 0.0f : random.RandomFloat( ) );
				if ( limit && shards.Num( ) >= limit ) {
					return;
				}
			}
			if ( x >= 1 ) {
				break;
			}
			x += grid.widthStep;
		}
	}
}

void jkxGlass::fracture_t::shard_t::Advance( jkxGlass &pane, int age, int elapsed, bool academyArena, float nearCull,
											 const renderView_t &view ) {
	if ( age >= life ) {
		visible = false;
		return;
	}
	const idVec3 old = origin;
	if ( age > delay && elapsed > 0 && gravity > 0 ) {
		const float dt = MS2SEC( elapsed );
		velocity.z -= gravity * dt;
		const idVec3 end = origin + velocity * jkx::GlassTravel( gameLocal.isMultiplayer && !academyArena, dt );
		// Glass lacks FX_EXPENSIVE_PHYSICS. SP and Outcast MP first test
		// the endpoint. Academy MP skips this cheap trace on ordinary maps
		// (the release RMG predicate is opposite to its comment).
		const int mask = gameLocal.isMultiplayer ? CONTENTS_SOLID : MASK_SHOT_BOUNDINGBOX | CONTENTS_WATER;
		trace_t	  trace;
		if ( !academyArena && gameLocal.Contents( &pane, end, NULL, mat3_identity, mask, &pane ) &&
			 gameLocal.TracePoint( &pane, trace, origin, end, mask, &pane ) && trace.fraction < 1 ) {
			if ( impact ) {
				// NOIMPACT suppresses the child, but still consumes this shard.
				life	= 0;
				visible = false;
				if ( ( !trace.c.material || !( trace.c.material->GetSurfaceFlags( ) & SURF_NOIMPACT ) ) &&
					 *pane.spawnArgs.GetString( "fx_glass_impact" ) ) {
					gameLocal.PlayEffect( pane.spawnArgs, "fx_glass_impact", trace.endpos, trace.c.normal.ToMat3( ) );
				}
				return;
			}
			origin = trace.endpos;
			velocity.z -= gravity * dt * trace.fraction;
			velocity -= trace.c.normal * ( 2 * ( velocity * trace.c.normal ) );
			velocity *= bounce;
			if ( trace.c.normal.z > 0 && velocity.z < 4 ) {
				velocity.Zero( );
				gravity = 0;
			}
		} else {
			origin = end;
		}
	}
	const idVec3 delta = origin - view.vieworg;
	visible			   = jkx::GlassVisible( delta * view.viewaxis[ 0 ], delta.LengthSqr( ), nearCull );
	if ( !jkx::GlassRotate( gameLocal.isMultiplayer, visible, old != origin ) ) {
		return;
	}
	// CPoly rotates about Z and X using hundredths of a second.
	angularStep = jkx::GlassAngularStep( gameLocal.isMultiplayer, angularStep, elapsed );
	float sx;
	float cx;
	float sz;
	float cz;
	idMath::SinCos( DEG2RAD( rotation.x * angularStep * 0.01f ), sx, cx );
	idMath::SinCos( DEG2RAD( rotation.y * angularStep * 0.01f ), sz, cz );
	for ( idVec3 &p : offset ) {
		const float y = cx * p.y + sx * p.z;
		p.Set( cz * p.x + sz * y, -sz * p.x + cz * y, -sx * p.y + cx * p.z );
	}
}

void jkxGlass::fracture_t::Present( jkxGlass &pane, const renderView_t &view, int age ) {
	const bool	academyArena = gameLocal.isMultiplayer && pane.GetGameTitle( ) == jkx::GAME_JK3;
	const float nearCull	 = academyArena ? fx_nearCull.GetFloat( ) : 24.0f;
	int			count		 = 0;
	for ( int i = 0; i < shards.Num( ); ++i ) {
		shards[ i ].Advance( pane, age, gameLocal.time - last, academyArena, nearCull, view );
		count += int( shards[ i ].visible );
	}
	last = gameLocal.time;
	if ( !count ) {
		if ( handle >= 0 ) {
			gameRenderWorld->FreeEntityDef( handle );
			handle = -1;
		}
		return;
	}
	if ( !model ) {
		model = renderModelManager->AllocModel( );
	}
	model->InitEmpty( "_glass_shards" );
	srfTriangles_t &tri = *model->AllocSurfaceTriangles( count * 4, count * 6 );
	tri.numVerts		= 0;
	tri.numIndexes		= 0;
	tri.bounds.Clear( );
	for ( int i = 0; i < shards.Num( ); ++i ) {
		const shard_t &part = shards[ i ];
		if ( !part.visible ) {
			continue;
		}
		const dword color = PackColor( idVec4( 1, 1, 1, jkx::GlassAlpha( age, part.life ) ) );
		const int	base  = tri.numVerts;
		for ( int j = 0; j < 4; ++j ) {
			idDrawVert &v = tri.verts[ tri.numVerts++ ];
			v.Clear( );
			v.xyz = part.origin + part.offset[ j ];
			v.st  = part.uv[ j ];
			v.SetColor( color );
			tri.bounds.AddPoint( v.xyz );
		}
		const int indices[] = { 0, 1, 2, 0, 2, 3 };
		for ( const int index : indices ) {
			tri.indexes[ tri.numIndexes++ ] = base + index;
		}
	}
	modelSurface_t surface = { };
	surface.geometry	   = &tri;
	surface.shader		   = material;
	model->AddSurface( surface );
	renderEntity_t entity = { };
	entity.hModel		  = model;
	entity.axis			  = mat3_identity;
	entity.bounds		  = tri.bounds.Expand( 1 );
	entity.noShadow		  = true;
	entity.forceUpdate	  = true;
	if ( handle < 0 ) {
		handle = gameRenderWorld->AddEntityDef( &entity );
	} else {
		gameRenderWorld->UpdateEntityDef( handle, &entity );
	}
}

void jkxGlass::SendShards( const idVec3 &point, const idVec3 &direction, float radius ) {
	if ( gameLocal.isMultiplayer ) {
		const int area = gameLocal.pvs.GetPVSArea( GetPhysics( )->GetAbsBounds( ).GetCenter( ) );
		idBitMsg  msg;
		byte	  buffer[ 40 ];
		msg.Init( buffer, sizeof( buffer ) );
		msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
		msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
		msg.WriteByte( EVENT_GLASS );
		for ( int i = 0; i < 3; ++i ) {
			msg.WriteFloat( point[ i ] );
			msg.WriteFloat( direction[ i ] );
		}
		gameLocal.SendUnreliableMessagePVS( msg, this, area );
		idPlayer *local = gameLocal.GetLocalPlayer( );
		if ( !local || local->GetInstance( ) != GetInstance( ) ) {
			return;
		}
		if ( area >= 0 ) {
			const pvsHandle_t pvs	  = gameLocal.GetClientPVS( local, PVS_NORMAL );
			const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, area );
			gameLocal.pvs.FreeCurrentPVS( pvs );
			if ( !visible ) {
				return;
			}
		}
	}
	StartShards( point, direction, radius );
}

bool jkxGlass::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event != EVENT_GLASS ) {
		return idEntity::ClientReceiveEvent( event, time, msg );
	}
	if ( gameLocal.isClient && msg.GetRemainingReadBits( ) == 6 * 32 ) {
		idVec3 point;
		idVec3 direction;
		for ( int i = 0; i < 3; ++i ) {
			point[ i ]	   = msg.ReadFloat( );
			direction[ i ] = msg.ReadFloat( );
		}
		StartShards( point, direction, 40.0f );
	}
	return true;
}

void jkxGlass::StartShards( const idVec3 &point, const idVec3 &direction, float radius ) {
	idPlayer		   *local = gameLocal.GetLocalPlayer( );
	const renderView_t *view  = local ? local->GetRenderView( ) : NULL;
	// FX_AddPoly rejects new submissions while the effect clock is paused.
	if ( gameLocal.GetMSec( ) < 1 || ( gameLocal.isMultiplayer && gameLocal.mpGame.IsGameplayFrozen( ) ) || !view ||
		 shardEvent || ( gameLocal.isMultiplayer && local->GetInstance( ) != GetInstance( ) ) ) {
		return;
	}
	shardEvent				   = true;
	const idMaterial *material = declManager->FindMaterial( spawnArgs.GetString( "mtr_glass" ), false );
	if ( !material ) {
		return;
	}
	idVec3 first;
	idVec3 second;
	if ( !spawnArgs.GetVector( "glass_normal0", "", first ) ) {
		return;
	}
	const bool other = spawnArgs.GetVector( "glass_normal1", "", second ) &&
					   jkx::SecondGlassFace( first * view->viewaxis[ 0 ], second * view->viewaxis[ 0 ] );
	idVec3	   vertices[ 4 ];
	for ( int i = 0; i < 4; ++i ) {
		if ( !spawnArgs.GetVector( va( "glass_vertex%d", i + ( other ? 4 : 0 ) ), "", vertices[ i ] ) ) {
			return;
		}
	}
	fracture		   = new fracture_t;
	fracture->material = material;
	// An unreliable event can arrive during command rewind. Advance
	// only from the latest presented frame, as in UpdateShards.
	fracture->start = gameLocal.isClient ? Max( gameLocal.time, gameLocal.realClientTime ) : gameLocal.time;
	fracture->last	= fracture->start;
	fracture->Build( vertices, point, direction, radius, gameLocal.isMultiplayer ? spawnArgs.GetInt( "maxshards" ) : 0,
					 entityNumber ^ fracture->start );
	BecomeActive( TH_THINK );
}

void jkxGlass::ClearShards( ) {
	if ( fracture ) {
		if ( fracture->handle >= 0 ) {
			gameRenderWorld->FreeEntityDef( fracture->handle );
		}
		if ( fracture->model ) {
			renderModelManager->FreeModel( fracture->model );
		}
		delete fracture;
		fracture = NULL;
	}
}

jkxGlass::~jkxGlass( ) {
	ClearShards( );
}

void jkxGlass::UpdateShards( ) {
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	if ( !fracture || gameLocal.time < fracture->start ||
		 gameLocal.time - fracture->start >= jkx::GlassLifetime( gameLocal.isMultiplayer, 1.0f ) ) {
		ClearShards( );
		BecomeInactive( TH_THINK );
		return;
	}
	idPlayer		   *local = gameLocal.GetLocalPlayer( );
	const renderView_t *view  = local ? local->GetRenderView( ) : NULL;
	if ( view && ( !gameLocal.isMultiplayer || local->GetInstance( ) == GetInstance( ) ) ) {
		fracture->Present( *this, *view, gameLocal.time - fracture->start );
	} else {
		ClearShards( );
	}
}

void jkxGlass::Think( ) {
	idEntity::Think( );
	UpdateShards( );
}

void jkxGlass::ClientPredictionThink( ) {
	idEntity::ClientPredictionThink( );
	UpdateShards( );
}

bool jkxGlass::ClientStale( ) {
	ClearShards( );
	return idEntity::ClientStale( );
}

void jkxGlass::ThinkMatchPaused( int deltaMsec ) {
	idEntity::ThinkMatchPaused( deltaMsec );
	if ( fracture && deltaMsec > 0 ) {
		fracture->last += deltaMsec;
		fracture->start += deltaMsec;
	}
}
