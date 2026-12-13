// Outcast keeps the mask selected on an empty battery. Only its powered optics go dark.
void idPlayerView::UpdateGogglesBattery( ) {
	if ( gameLocal.isMultiplayer || player == NULL ||
		 ( !player->spawnArgs.GetBool( "goggles_active" ) && !player->spawnArgs.GetBool( "binoculars_active" ) ) ) {
		return;
	}
	if ( player->health <= 0 || gameLocal.inCinematic || gameLocal.GetCamera( ) != NULL ||
		 player->GetPrivateCameraView( ) != NULL || player->IsInVehicle( ) ) {
		player->spawnArgs.SetBool( "goggles_active", false );
		player->spawnArgs.SetBool( "binoculars_active", false );
		FreeGogglesLight( );
		return;
	}
	const int previous = player->spawnArgs.GetInt( "goggles_drain_time" );
	const int ticks	   = ( gameLocal.time - previous ) / 50;
	if ( ticks > 0 ) {
		const int charge = player->spawnArgs.GetInt( "battery_charge", "2500" );
		player->spawnArgs.SetInt(
			"battery_charge", Max( 0, charge - ticks * ( player->spawnArgs.GetBool( "binoculars_active" ) ? 1 : 2 ) ) );
		player->spawnArgs.SetInt( "goggles_drain_time", previous + ticks * 50 );
	}
}

void idPlayerView::FreeGogglesLight( ) {
	if ( gogglesFog != -1 ) {
		gameRenderWorld->FreeLightDef( gogglesFog );
		gogglesFog = -1;
	}
	if ( gogglesLight != -1 ) {
		gameRenderWorld->FreeLightDef( gogglesLight );
		gogglesLight = -1;
	}
}

void idPlayerView::PresentGoggles( const renderView_t &view ) {
	if ( !player->spawnArgs.GetBool( "goggles_active" ) || player->spawnArgs.GetInt( "battery_charge", "2500" ) <= 0 ||
		 gameLocal.GetCamera( ) != NULL || player->GetPrivateCameraView( ) != NULL ) {
		FreeGogglesLight( );
		return;
	}
	const renderLight_t *previous = gogglesLight >= 0 ? gameRenderWorld->GetRenderLight( gogglesLight ) : NULL;
	if ( previous != NULL && gogglesFog >= 0 && previous->origin == view.vieworg &&
		 previous->allowLightInViewID == view.viewID ) {
		return;
	}
	renderLight_t light = { };
	light.origin		= view.vieworg;
	light.axis			= mat3_identity;
	light.pointLight	= true;
	light.noShadows		= true;
	light.noSpecular	= true;
	light.detailLevel	= DEFAULT_LIGHT_DETAIL_LEVEL;
	light.lightRadius.Set( 4096.0f, 4096.0f, 4096.0f );
	light.shader							  = declManager->FindMaterial( "lights/jk2/light_amplification" );
	light.shaderParms[ SHADERPARM_RED ]		  = 1.0f;
	light.shaderParms[ SHADERPARM_GREEN ]	  = 1.0f;
	light.shaderParms[ SHADERPARM_BLUE ]	  = 1.0f;
	light.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	light.allowLightInViewID				  = view.viewID;
	if ( gogglesLight == -1 ) {
		gogglesLight = gameRenderWorld->AddLightDef( &light );
	} else {
		gameRenderWorld->UpdateLightDef( gogglesLight, &light );
	}
	// Outcast applies the amber color as depth fog over the amplified diffuse textures.
	light.shader = declManager->FindMaterial( "lights/jk2/goggles_fog" );
	if ( gogglesFog == -1 ) {
		gogglesFog = gameRenderWorld->AddLightDef( &light );
	} else {
		gameRenderWorld->UpdateLightDef( gogglesFog, &light );
	}
}

void idPlayerView::DrawGoggles( ) {
	const bool scope = player->IsZoomed( ) && player->spawnArgs.GetBool( "disruptor_zoom" );
	if ( !gameLocal.inCinematic && ( scope || player->spawnArgs.GetBool( "binoculars_active" ) ) ) {
		const bool viewport = renderSystem->GetUseUIViewportFor2D( );
		renderSystem->SetUseUIViewportFor2D( false );
		const float aspect =
			float( Max( 1, renderSystem->GetScreenWidth( ) ) ) / Max( 1, renderSystem->GetScreenHeight( ) );
		const float width =
			scope ? Min( float( SCREEN_WIDTH ), SCREEN_WIDTH * ( 4.0f / 3.0f ) / aspect ) : SCREEN_WIDTH;
		const float left = ( SCREEN_WIDTH - width ) * 0.5f;
		if ( left > 0.0f ) {
			renderSystem->SetColor4( 0, 0, 0, 1 );
			const idMaterial *solid = declManager->FindMaterial( "_white" );
			renderSystem->DrawStretchPic( 0, 0, left, SCREEN_HEIGHT, 0, 0, 1, 1, solid );
			renderSystem->DrawStretchPic( left + width, 0, left, SCREEN_HEIGHT, 0, 0, 1, 1, solid );
		}
		renderSystem->SetColor4( 1, 1, 1, 1 );
		const char *mask = scope ? "jk2/optics/disruptor" : "jk2/optics/binoculars";
		renderSystem->DrawStretchPic( left, 0, width, SCREEN_HEIGHT, 0, 0, 1, 1, declManager->FindMaterial( mask ) );
		if ( scope ) {
			// The retail scale sweeps 103 degrees across its 80-degree FOV range.
			const float level =
				idMath::ClampFloat( 0, 1, ( 80.0f - player->spawnArgs.GetFloat( "optics_fov" ) ) / 80.0f );
			const idVec2 uv[ 4 ] = { idVec2( 0, 0 ), idVec2( 1, 0 ), idVec2( 1, 1 ), idVec2( 0, 1 ) };
			idVec2		 corners[ 4 ];
			float		 sine;
			float		 cosine;
			idMath::SinCos( DEG2RAD( -103.0f * level ), sine, cosine );
			for ( int i = 0; i < 4; ++i ) {
				const float x = ( uv[ i ].x - 0.5f ) * SCREEN_WIDTH;
				const float y = ( uv[ i ].y - 0.5f ) * SCREEN_HEIGHT;
				corners[ i ].Set( SCREEN_WIDTH * 0.5f + ( x * cosine - y * sine ) * width / SCREEN_WIDTH,
								  SCREEN_HEIGHT * 0.5f + x * sine + y * cosine );
			}
			const idMaterial *insert = declManager->FindMaterial( "jk2/optics/insert" );
			renderSystem->DrawStretchTri( corners[ 0 ], corners[ 2 ], corners[ 1 ], uv[ 0 ], uv[ 2 ], uv[ 1 ], insert );
			renderSystem->DrawStretchTri( corners[ 0 ], corners[ 3 ], corners[ 2 ], uv[ 0 ], uv[ 3 ], uv[ 2 ], insert );
		}
		renderSystem->SetUseUIViewportFor2D( viewport );
		return;
	}
	if ( !player->spawnArgs.GetBool( "goggles_active" ) || gameLocal.inCinematic ) {
		return;
	}
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor4( 1, 1, 1, 1 );
	const int charge = player->spawnArgs.GetInt( "battery_charge", "2500" );
	if ( charge > 0 ) {
		renderSystem->DrawStretchPic( 34, 29, 580, 410, 0, 0, 1, 1, declManager->FindMaterial( "jk2/goggles/window" ) );
	}
	renderSystem->SetColor4( 0.15f, 0.15f, 0.15f, 1 );
	renderSystem->DrawStretchPic( 236, 357, 164, 16, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
	renderSystem->SetColor4( 1, 1, 1, 1 );
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 1, 1,
								  declManager->FindMaterial( "jk2/goggles/mask" ) );
	const float fraction = idMath::ClampFloat( 0, 1, charge / 2500.0f );
	renderSystem->SetColor4( 1, fraction, 0, 0.4f );
	renderSystem->DrawStretchPic( 247, 362.5f, fraction * 143, 6, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
	renderSystem->SetColor4( 1, 1, 1, 1 );
}
