// Copyright (C) 2026 JKX
#include "Disruptor.h"

CLASS_DECLARATION( rvClientEntity, jkxThermalShockwave )
END_CLASS

void jkxThermalShockwave::Detonate( const idEntity &source, const idVec3 &position, const idVec3 *shipNormal,
									const char *impactProfile ) {
	const char *profile = impactProfile ? impactProfile : ( shipNormal ? "ship_shockwave" : "thermal_shockwave" );
	idPlayer   *viewer	= gameLocal.GetLocalPlayer( );
	if ( !viewer || viewer->GetInstance( ) != source.GetInstance( ) ||
		 !gameLocal.FindEntityDefDict( profile, false ) ) {
		return;
	}
	// The missile can be removed before the longer cylinder expires.
	idDict args;
	args.Set( "classname", profile );
	if ( impactProfile && viewer->GetRenderView( ) ) {
		args.SetFloat( "impactDistanceSquared", ( position - viewer->GetRenderView( )->vieworg ).LengthSqr( ) );
	}
	rvClientEntity *effect = NULL;
	if ( gameLocal.SpawnClientEntityDef( args, &effect ) && effect ) {
		if ( effect->entityNumber < 0 || !effect->IsType( jkxThermalShockwave::Type ) ) {
			effect->PostEventMS( &EV_Remove, 0 );
			return;
		}
		effect->SetOrigin( position );
		if ( shipNormal ) {
			const idMat3 frame = shipNormal->ToMat3( );
			effect->SetAxis( idMat3( frame[ 1 ], frame[ 2 ], frame[ 0 ] ) );
		}
		static_cast<jkxThermalShockwave *>( effect )->startTime =
			jkx::SmokeClock( gameLocal.isClient, gameLocal.time, gameLocal.realClientTime );
		effect->Think( );
	}
}

void jkxThermalShockwave::Save( idSaveGame *savefile ) const {
	savefile->WriteInt( startTime );
}

void jkxThermalShockwave::Restore( idRestoreGame *savefile ) {
	savefile->ReadInt( startTime );
}

void jkxThermalShockwave::FreeEntityDef( ) {
	for ( int &handle : handles ) {
		if ( handle != -1 ) {
			gameRenderWorld->FreeEntityDef( handle );
			handle = -1;
		}
	}
}

jkxThermalShockwave::~jkxThermalShockwave( ) {
	FreeEntityDef( );
	for ( idRenderModel *model : models ) {
		if ( model ) {
			renderModelManager->FreeModel( model );
		}
	}
}

void jkxThermalShockwave::Think( ) {
	DrawRings( gameLocal.FindEntityDefDict( spawnArgs.GetString( "classname", "thermal_shockwave" ), false ), false );
}

void jkxThermalShockwave::DrawRings( const idDict *profile, bool impact, int seed ) {
	const int elapsed = jkx::SmokeClock( gameLocal.isClient, gameLocal.time, gameLocal.realClientTime ) - startTime;
	// A rewind before dispatch kills the burst. A negative age caused
	// by a scheduled delay below still belongs to the active burst.
	if ( elapsed < 0 ) {
		FreeEntityDef( );
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	bool	  alive	  = false;
	const int count	  = profile ? idMath::ClampInt( 0, 4, profile->GetInt( "rings", "2" ) ) : 0;
	for ( int i = 0; i < count; ++i ) {
		if ( !jkx::ImpactVisibleJK3( profile->GetFloat( va( "cull%d", i ) ),
									 spawnArgs.GetFloat( "impactDistanceSquared" ),
									 gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) ) {
			continue;
		}
		const int age  = elapsed - profile->GetInt( va( "delay%d", i ) );
		int		  life = profile->GetInt( va( "life%d", i ) );
		if ( impact && life ) {
			// Choose once per burst, reproducibly on restore, without a gameplay draw.
			const int longest = profile->GetInt( va( "maxLife%d", i ) );
			if ( longest > life ) {
				idRandom sample( seed + i );
				life += sample.RandomInt( longest - life + 1 );
			}
		}
		if ( jkx::CylinderVisible( age, life ) ) {
			DrawCylinder( i, *profile, float( age ) / life, impact );
			alive = true;
		} else {
			alive |= age < 0 && life > 0;
			if ( handles[ i ] != -1 ) {
				gameRenderWorld->FreeEntityDef( handles[ i ] );
				handles[ i ] = -1;
			}
		}
	}
	if ( !alive ) {
		PostEventMS( &EV_Remove, 0 );
	}
}

void jkxThermalShockwave::DrawCylinder( int ring, const idDict &profile, float age, bool impact ) {
	const idVec3 size	= profile.GetVector( va( "size_%d", ring ) );
	const idVec3 size2	= profile.GetVector( va( "size2_%d", ring ) );
	const idVec3 extent = profile.GetVector( va( "extent%d", ring ) );
	const float length = jkx::ThermalRadius( extent.y, extent.z, profile.GetFloat( va( "lengthSplit%d", ring ) ), age );
	// Like RB_SurfaceCylinder, put size2 at origin (T=1) and size at
	// oldorigin (T=0). Thermal uses world up, hit rings use the contact normal.
	const float			radii[] = { jkx::ThermalRadius( size2.x, size2.y, size2.z, age ),
									jkx::ThermalRadius( size.x, size.y, size.z, age ) };
	const idMat3	   &axis	= GetAxis( );
	const idVec3		base	= GetOrigin( ) + axis[ 2 ] * extent.x;
	const idVec3		center	= base + axis[ 2 ] * ( length * 0.5f );
	idPlayer		   *viewer	= gameLocal.GetLocalPlayer( );
	const renderView_t *view	= viewer ? viewer->GetRenderView( ) : NULL;
	if ( view ) {
		const bool	 academyArena = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP;
		const idVec3 delta		  = base - view->vieworg;
		const float	 nearCull	  = academyArena ? cvarSystem->GetCVarFloat( "fx_nearCull" ) : 0.0f;
		if ( !jkx::CylinderInView( academyArena, delta * view->viewaxis[ 0 ], delta.LengthSqr( ), nearCull ) ) {
			// CCylinder::Update keeps its original clock while outside the view.
			if ( handles[ ring ] != -1 ) {
				gameRenderWorld->FreeEntityDef( handles[ ring ] );
				handles[ ring ] = -1;
			}
			return;
		}
	}
	const int sides = jkx::ThermalSides( gameLocal.isMultiplayer, view ? ( center - view->vieworg ).Length( ) : 0.0f,
										 view ? view->fov_x : 90.0f );
	idRenderModel *&model = models[ ring ];
	if ( !model ) {
		model = renderModelManager->AllocModel( );
	}
	model->InitEmpty( "_thermal_shockwave" );
	srfTriangles_t *tris	 = model->AllocSurfaceTriangles( 2 * ( sides + 1 ), 6 * sides );
	tris->numVerts			 = 0;
	tris->numIndexes		 = 0;
	tris->tangentsCalculated = true;
	tris->bounds.Clear( );
	for ( int i = 0; i <= sides; ++i ) {
		const float u = float( i ) / sides;
		float		sine;
		float		cosine;
		idMath::SinCos( u * idMath::TWO_PI, sine, cosine );
		for ( int end = 0; end < 2; ++end ) {
			idDrawVert &v = tris->verts[ tris->numVerts++ ];
			v.Clear( );
			v.xyz.Set( cosine * radii[ end ], sine * radii[ end ], end * length );
			v.st.Set( u, 1.0f - end );
			tris->bounds.AddPoint( v.xyz );
		}
		if ( i < sides ) {
			const int offsets[] = { 0, 1, 2, 2, 1, 3 };
			for ( int offset : offsets ) {
				tris->indexes[ tris->numIndexes++ ] = i * 2 + offset;
			}
		}
	}
	modelSurface_t surface = { };
	surface.geometry	   = tris;
	surface.shader		   = declManager->FindMaterial( profile.GetString( "material" ) );
	model->AddSurface( surface );
	renderEntity_t effect = { };
	effect.hModel		  = model;
	effect.origin		  = base;
	effect.axis			  = axis;
	effect.noShadow		  = true;
	effect.forceUpdate	  = true;
	effect.bounds		  = tris->bounds.Expand( 1.0f );
	// Fade the additive stage through its RGB modulation.
	const idVec4 tint  = profile.GetVec4( va( "tint%d", ring ), impact ? "0 0 0 0" : "1 1 1 1" );
	const float	 split = profile.GetFloat( va( "alphaSplit%d", ring ) );
	const float alpha = tint.w * ( profile.GetBool( "constantAlpha" ) ? 1.0f : jkx::ThermalRadius( 1, 0, split, age ) );
	for ( int i = 0; i < 3; ++i ) {
		effect.shaderParms[ i ] = tint[ i ] * alpha;
	}
	effect.shaderParms[ SHADERPARM_ALPHA ] = alpha;
	if ( handles[ ring ] == -1 ) {
		handles[ ring ] = gameRenderWorld->AddEntityDef( &effect );
	} else {
		gameRenderWorld->UpdateEntityDef( handles[ ring ], &effect );
	}
}
