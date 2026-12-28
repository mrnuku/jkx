// Copyright (C) 2026 JKX
#include "../ai/SightGrid.h"
#include "../weapon/WeaponSaber.h"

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

static const idMaterial *OpticArt( const char *title, const char *name ) {
	return declManager->FindMaterial( va( "%s/classic/%s", title, name ) );
}

static void OpticPic( const char *title, const char *name, float x, float y, float w, float h ) {
	const idMaterial *material = name ? OpticArt( title, name ) : declManager->FindMaterial( "_white" );
	renderSystem->DrawStretchPic( x, y, w, h, 0, 0, 1, 1, material );
}

static void DrawBinocularNumbers( const char *title, float yaw, bool power ) {
	renderSystem->SetColor( colorBlack );
	OpticPic( title, NULL, 212, 367, 200, 40 );
	if ( !power ) {
		return;
	}
	static const char *const numbers[] = { "c_zero", "c_one", "c_two",	 "c_three", "c_four",
										   "c_five", "c_six", "c_seven", "c_eight", "c_nine" };
	renderSystem->SetColor4( .2f, .4f, .2f, .3f );
	int			value  = int( ( yaw + 180 ) / 10 ) * 10;
	const float offset = yaw + 180 - value;
	for ( int i = -10; i < 30; i += 10 ) {
		value = ( value + 350 ) % 360;
		// CG_DrawBinocularNumbers hides the first bearing until it clears
		// the mask. The extra 200 is a display offset, not a compass heading.
		if ( jkx::ShowBearing( i, offset ) ) {
			const int x		  = int( 155 + i * 10 + offset * 10 );
			int		  divisor = 100;
			for ( int digit = 0; digit < 3; ++digit ) {
				OpticPic( title, numbers[ ( value + 200 ) / divisor % 10 ], x + digit * 22, 374, 24, 14 );
				divisor /= 10;
			}
			OpticPic( title, NULL, 245 + ( i - 1 ) * 10 + offset * 10, 376, 6, 6 );
		}
	}
	OpticPic( title, "zoomnumoverlay", 212, 367, 200, 28 );
}

static void DrawScopePart( const idMaterial *material, float cx, float cy, float w, float h, float angle,
						   float scale ) {
	const idVec2 uv[ 4 ] = { idVec2( 0, 0 ), idVec2( 1, 0 ), idVec2( 1, 1 ), idVec2( 0, 1 ) };
	idVec2		 corners[ 4 ];
	float		 sine;
	float		 cosine;
	idMath::SinCos( DEG2RAD( angle ), sine, cosine );
	for ( int i = 0; i < 4; ++i ) {
		const float x = ( uv[ i ].x - .5f ) * w;
		const float y = ( uv[ i ].y - .5f ) * h;
		corners[ i ].Set( 320 + ( cx - 320 + x * cosine - y * sine ) * scale, cy + x * sine + y * cosine );
	}
	renderSystem->DrawStretchTri( corners[ 0 ], corners[ 2 ], corners[ 1 ], uv[ 0 ], uv[ 2 ], uv[ 1 ], material );
	renderSystem->DrawStretchTri( corners[ 0 ], corners[ 3 ], corners[ 2 ], uv[ 0 ], uv[ 3 ], uv[ 2 ], material );
}

static void DrawDisruptorScope( idPlayer &actor, const char *title, float level, float pulse ) {
	const float aspect =
		float( Max( 1, renderSystem->GetScreenWidth( ) ) ) / Max( 1, renderSystem->GetScreenHeight( ) );
	const float scale = Min( 1.f, ( 4.f / 3.f ) / aspect );
	const float left  = 320 * ( 1 - scale );
	if ( left > 0 ) {
		renderSystem->SetColor( colorBlack );
		OpticPic( title, NULL, 0, 0, left, 480 );
		OpticPic( title, NULL, 640 - left, 0, left, 480 );
	}
	renderSystem->SetColor( colorWhite );
	OpticPic( title, "cropcircle2", left, 0, 640 * scale, 480 );
	renderSystem->SetColor4( 1, 1, 1, level >= 99 ? .7f + pulse * .3f : 1.f );
	DrawScopePart( OpticArt( title, "cropcircle" ), 320, 240, 640, 480, -level, scale );
	if ( !actor.weapon || !actor.weapon->IsType( jkxWeapon::Type ) ) {
		return;
	}
	// The disruptor spends a JK reserve, including the Siege double-ammo allowance.
	int maximum;
	if ( !actor.weapon->ReserveKey( maximum ) || maximum <= 0 ) {
		return;
	}
	const float ammo  = jkx::OpticFraction( float( actor.weapon->TotalAmmoCount( ) ) / Max( 1, maximum ) );
	const bool	blink = ammo < .15f && ( gameLocal.time & 512 );
	renderSystem->SetColor4( blink ? 0.f : Min( 1.f, ( 1 - ammo ) * 2 ), blink ? 0.f : Min( 1.f, ammo * 1.5f ), 0, 1 );
	const idMaterial *tick = OpticArt( title, "tick" );
	for ( float i = 18.5f; i <= 18.5f + ammo * 58; i += 3 ) {
		const float angle = ( i + 90.f ) / 57.296f;
		DrawScopePart( tick, 320 + idMath::Sin( angle ) * 190, 240 + idMath::Cos( angle ) * 190, 12, 24, 90 - i,
					   scale );
	}
	const float charge =
		jkx::ScopeCharge( gameLocal.time, static_cast<jkxWeapon *>( actor.weapon )->NetworkChargeStart( ) );
	if ( charge > 0 ) {
		renderSystem->SetColor( colorWhite );
		renderSystem->DrawStretchPic( 320 - 63 * scale, 435, 134 * charge * scale, 34, 0, 0, charge, 1,
									  OpticArt( title, "crop_charge" ) );
	}
}

static void DrawGoggleMeterSP( idPlayer &actor, const char *title ) {
	const idMaterial *side = declManager->FindMaterial( va( "%s/classic/side_bit", title ), false );
	const idMaterial *bracket = declManager->FindMaterial( va( "%s/classic/bracket", title ), false );
	const idMaterial *arrow	  = declManager->FindMaterial( va( "%s/classic/bracket2", title ), false );
	if ( side ) {
		renderSystem->DrawStretchPic( 570, 140, 12, 160, 0, 0, 1, 1, side );
	}
	if ( !bracket && !arrow ) {
		return;
	}
	const idPhysics *physics = actor.GetPhysics( );
	const idVec3	 origin	 = physics->GetOrigin( ) - physics->GetGravityNormal( ) * 24.f;
	const float		 saber	 = actor.weapon && actor.weapon->IsType( jkxWeaponSaber::Type )
								   ? static_cast<jkxWeaponSaber *>( actor.weapon )->BladeLightFractionSP( )
								   : 0.f;
	const float		 light	 = jkx::GoggleLightOffsetSP( jk2::DirectedLightLevel( origin ), saber );
	const float pos2 = 220 + idMath::Cos( gameLocal.time * .0004f + light * .05f ) * 40 +
					   idMath::Sin( gameLocal.time * .0013f + 1 ) * 20 + idMath::Sin( gameLocal.time * .0021f ) * 5;
	// Both zoom.shader brackets use rgbGen identity, ignoring the HUD's random color.
	if ( bracket ) {
		renderSystem->DrawStretchPic( 565, 220 + light, 22, 8, 0, 0, 1, 1, bracket );
	}
	if ( arrow ) {
		renderSystem->DrawStretchPic( 558, pos2, 14, 5, 0, 0, 1, 1, arrow );
	}
}

void idPlayerView::DrawGoggles( ) {
	const bool scope	  = player->IsZoomed( ) && player->spawnArgs.GetBool( "disruptor_zoom" );
	const bool binoculars = player->spawnArgs.GetBool( "binoculars_active" );
	const bool goggles	  = player->spawnArgs.GetBool( "goggles_active" );
	if ( !( scope || binoculars || goggles ) || gameLocal.inCinematic || player->health <= 0 ||
		 gameLocal.GetCamera( ) || player->GetPrivateCameraView( ) ) {
		return;
	}
	const char *title	 = player->GetGameTitle( ) == jkx::GAME_JK3 ? "jk3" : "jk2";
	const bool	viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const float level  = jkx::ZoomScale( player->spawnArgs.GetFloat( "optics_fov" ), scope, gameLocal.isMultiplayer );
	const float pulse  = idMath::Sin( gameLocal.time * .01f );
	const float charge = jkx::OpticFraction( player->spawnArgs.GetInt( "battery_charge", "2500" ) / 2500.f );
	const bool	power  = gameLocal.isMultiplayer || charge > 0;
	const float red	   = charge < .2f && !( gameLocal.time & 256 ) ? 0.f : 1.f;
	if ( scope ) {
		DrawDisruptorScope( *player, title, level, pulse );
	} else if ( binoculars ) {
		if ( power ) {
			renderSystem->SetColor( colorWhite );
			OpticPic( title, "zoomwindow", 34, 48, 570, 362 );
		}
		DrawBinocularNumbers( title, player->viewAngles.yaw, power );
		if ( !gameLocal.isMultiplayer ) {
			renderSystem->SetColor4( .15f, .15f, .15f, 1 );
			OpticPic( title, NULL, 50, 389, 161, 16 );
		}
		const float value = jkx::OpticPulse( pulse );
		if ( power ) {
			renderSystem->SetColor4( value, value, value, 1 );
			OpticPic( title, "bincircle", 82, 94, 16, 16 );
		}
		// Both zoom.shader masks use rgbGen identity, independent of
		// the circle and arrow colors left by each HUD drawing order.
		renderSystem->SetColor( colorWhite );
		OpticPic( title, "binmask", 0, 0, 640, 480 );
		idRandom random( gameLocal.time ^ player->entityNumber );
		if ( power ) {
			const float r = random.CRandomFloat( );
			const float g = random.CRandomFloat( );
			const float b = random.CRandomFloat( );
			renderSystem->SetColor4( .7f + r * .1f, .8f + g * .1f, .7f + b * .1f, 1 );
			OpticPic( title, "binsidearrow", 4, 282 - level, 16, 16 );
		} else {
			renderSystem->SetColor4( .15f, .15f, .15f, 1 );
		}
		const bool flipped = binocularFlip && power;
		OpticPic( title, "bintoptri", flipped ? 330 : 307, flipped ? 60 : 40, flipped ? -26 : 26, flipped ? -30 : 30 );
		if ( gameLocal.isNewFrame && binocularFrame != gameLocal.framenum ) {
			binocularFrame = gameLocal.framenum;
			if ( random.RandomFloat( ) > .98f && ( gameLocal.time & 1024 ) ) {
				binocularFlip = !binocularFlip;
			}
		}
		if ( power && !gameLocal.isMultiplayer ) {
			renderSystem->SetColor4( red, charge * red, 0, .2f );
			OpticPic( title, NULL, 60, 394.5f, charge * 141, 5 );
		}
	} else {
		renderSystem->SetColor( colorWhite );
		if ( power ) {
			renderSystem->DrawStretchPic( 34, 29, 580, 410, 0, 0, 1, 1,
										  declManager->FindMaterial( "jk2/goggles/window" ) );
			if ( !gameLocal.isMultiplayer ) {
				DrawGoggleMeterSP( *player, title );
			} else if ( player->GetGameTitle( ) == jkx::GAME_JK2 ) {
				OpticPic( title, "side_bit", 570, 140, 12, 160 );
			}
		}
		renderSystem->SetColor4( .15f, .15f, .15f, 1 );
		OpticPic( title, NULL, 236, 357, 164, 16 );
		if ( power ) {
			renderSystem->SetColor4( red, charge * red, 0, .4f );
			OpticPic( title, NULL, 247, 362.5f, charge * 143, 6 );
			const float value = jkx::OpticPulse( pulse );
			renderSystem->SetColor4( value, value, value, 1 );
			OpticPic( title, "bincircle", 65, 94, 16, 16 );
		}
		renderSystem->SetColor( colorWhite );
		const char *mask = player->GetGameTitle( ) == jkx::GAME_JK3 ? "jk3/classic/amp_mask" : "jk2/goggles/mask";
		if ( const idMaterial *material = declManager->FindMaterial( mask, false ) ) {
			renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, material );
		}
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
