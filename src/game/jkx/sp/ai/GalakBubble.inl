// Copyright (C) 2026 JKX
jkxGalakMech::~jkxGalakMech( ) {
	StopLaser( );
	ClearShield( );
}

void jkxGalakMech::Hide( ) {
	StopLaser( );
	ClearShield( );
	jkxNPC::Hide( );
}

void jkxGalakMech::ClearShield( ) {
	if ( shieldHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( shieldHandle );
		shieldHandle = -1;
	}
	if ( shieldModel ) {
		renderModelManager->FreeModel( shieldModel );
		shieldModel = NULL;
	}
}

// RB_CalcSpecularAlpha uses the renderer-wide synthetic light for procedural
// surfaces. Its direction is evaluated in world space, independently of the rig.
static byte BubbleSpecular( const idVec3 &normal, const idVec3 &point, const idVec3 &eye ) {
	idVec3 light = idVec3( -960, 1980, 96 ) - point;
	light.Normalize( );
	idVec3 view = eye - point;
	view.Normalize( );
	const idVec3 reflected = normal * ( 2 * ( light * normal ) ) - light;
	const float	 facing	   = idMath::ClampFloat( 0, 1, reflected * view );
	return static_cast<byte>( 255 * facing * facing * facing * facing );
}

void jkxGalakMech::PresentShield( ) {
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer ? viewer->GetRenderView( ) : NULL;
	const int			bands  = jk2::GalakBands( gameLocal.time - spawnArgs.GetInt( "shieldRaised", "-1000" ) );
	idVec3				origin;
	idMat3				joint;
	if ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK2 || !view || !ShieldActive( ) || IsHidden( ) ||
		 !bands || !jkx::MonsterJointJK3( *this, "*antenna_effect", origin, joint ) ) {
		ClearShield( );
		return;
	}
	if ( !shieldModel ) {
		shieldModel = renderModelManager->AllocModel( );
	}
	shieldModel->InitEmpty( "_galak_shield" );
	const int		sides	 = 36;
	const int		stride	 = sides + 1;
	srfTriangles_t *tris	 = shieldModel->AllocSurfaceTriangles( stride * ( bands + 1 ), 6 * sides * bands );
	tris->numVerts			 = 0;
	tris->numIndexes		 = 0;
	tris->tangentsCalculated = true;
	tris->bounds.Clear( );
	const float pain = jk2::GalakRipple( gameLocal.time - spawnArgs.GetInt( "shieldRipple", "-1000" ) );
	for ( int i = 0; i <= bands; ++i ) {
		const float t	   = i * 0.05f;
		const float radius = jk2::GalakRadius( t );
		for ( int j = 0; j <= sides; ++j ) {
			const float u = static_cast<float>( j ) / sides;
			float		sine;
			float		cosine;
			idMath::SinCos( u * idMath::TWO_PI, sine, cosine );
			idDrawVert &v = tris->verts[ tris->numVerts++ ];
			v.Clear( );
			v.xyz.Set( radius * cosine, radius * sine, jk2::GalakHeight( t ) );
			v.normal = v.xyz;
			v.normal.Normalize( );
			const int phase = int( 0.1f * v.xyz.x + 0.1f * v.xyz.y );
			v.st.Set( u, t + idMath::Cos( phase + gameLocal.time * 0.001f ) * pain );
			v.color[ 0 ] = v.color[ 1 ] = v.color[ 2 ] = 255;
			v.color[ 3 ]							   = BubbleSpecular( v.normal, origin + v.xyz, view->vieworg );
			tris->bounds.AddPoint( v.xyz );
			if ( i < bands && j < sides ) {
				const int offsets[] = { 0, stride, 1, 1, stride, stride + 1 };
				for ( int offset : offsets ) {
					tris->indexes[ tris->numIndexes++ ] = i * stride + j + offset;
				}
			}
		}
	}
	modelSurface_t surface = { };
	surface.geometry	   = tris;
	surface.shader		   = declManager->FindMaterial( "jk2/body/irid_shield" );
	shieldModel->AddSurface( surface );
	renderEntity_t bubble = { };
	bubble.hModel		  = shieldModel;
	bubble.origin		  = origin;
	bubble.axis.Identity( );
	bubble.bounds	   = tris->bounds.Expand( 1 );
	bubble.noShadow	   = true;
	bubble.forceUpdate = true;
	if ( shieldHandle == -1 ) {
		shieldHandle = gameRenderWorld->AddEntityDef( &bubble );
	} else {
		gameRenderWorld->UpdateEntityDef( shieldHandle, &bubble );
	}
}
