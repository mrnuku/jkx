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

static void BindBinocularNumbers( idUserInterface &doc, float yaw ) {
	int			value  = int( ( yaw + 180 ) / 10 ) * 10;
	const float offset = yaw + 180 - value;
	doc.SetStateFloat( "bearingOffset", offset );
	for ( int i = -10; i < 30; i += 10 ) {
		value = ( value + 350 ) % 360;
		// CG_DrawBinocularNumbers hides the first bearing until it clears
		// the mask. The extra 200 is a display offset, not a compass heading.
		const idStr bearing = va( "bearing%d", ( i + 10 ) / 10 );
		doc.SetStateString( bearing, jkx::ShowBearing( i, offset ) ? va( "%d", value + 200 ) : "" );
	}
}

static void BindDisruptorScope( idUserInterface &doc, idPlayer &actor ) {
	// The disruptor spends a JK reserve, including the Siege double-ammo allowance.
	int maximum;
	const bool available =
		actor.weapon && actor.weapon->IsType( jkxWeapon::Type ) && actor.weapon->ReserveKey( maximum ) && maximum > 0;
	doc.SetStateBool( "reserve", available );
	doc.SetStateFloat( "ammo",
					   available ? jkx::OpticFraction( float( actor.weapon->TotalAmmoCount( ) ) / maximum ) : 0 );
	doc.SetStateBool( "blink", ( gameLocal.time & 512 ) != 0 );
	doc.SetStateFloat(
		"charge",
		available ? jkx::ScopeCharge( gameLocal.time, static_cast<jkxWeapon *>( actor.weapon )->NetworkChargeStart( ) )
				  : 0 );
}

static void BindGoggleMeterSP( idUserInterface &doc, idPlayer &actor, const char *title ) {
	// Base Academy archives omit the optional zoom.shader brackets.
	const bool bracket = declManager->FindMaterial( va( "%s/classic/bracket", title ), false ) != nullptr;
	const bool arrow   = declManager->FindMaterial( va( "%s/classic/bracket2", title ), false ) != nullptr;
	doc.SetStateBool( "bracket", bracket );
	doc.SetStateBool( "arrow", arrow );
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
	doc.SetStateFloat( "light", light );
	doc.SetStateFloat( "needle", pos2 - 220.f );
}

void idPlayerView::DrawGoggles( ) {
	const bool scope	  = player->IsZoomed( ) && player->spawnArgs.GetBool( "disruptor_zoom" );
	const bool binoculars = player->spawnArgs.GetBool( "binoculars_active" );
	const bool goggles	  = player->spawnArgs.GetBool( "goggles_active" );
	if ( !( scope || binoculars || goggles ) || gameLocal.inCinematic || player->health <= 0 ||
		 gameLocal.GetCamera( ) || player->GetPrivateCameraView( ) ) {
		return;
	}
	idUserInterface *doc = jkx::StatusDocument( jkx::STATUS_OPTICS );
	if ( !doc ) {
		return;
	}
	const bool	academy = player->GetGameTitle( ) == jkx::GAME_JK3;
	const char *title	= academy ? "jk3" : "jk2";
	const float pulse	= idMath::Sin( gameLocal.time * .01f );
	const float charge = jkx::OpticFraction( player->spawnArgs.GetInt( "battery_charge", "2500" ) / 2500.f );
	const bool	power	= gameLocal.isMultiplayer || charge > 0;
	doc->SetStateBool( "academy", academy );
	doc->SetStateBool( "arena", gameLocal.isMultiplayer );
	doc->SetStateString( "optic", scope ? "disruptor" : binoculars ? "binoculars" : "goggles" );
	doc->SetStateFloat( "level",
						jkx::ZoomScale( player->spawnArgs.GetFloat( "optics_fov" ), scope, gameLocal.isMultiplayer ) );
	doc->SetStateFloat( "pulse", pulse );
	doc->SetStateFloat( "indicator", jkx::OpticPulse( pulse ) );
	doc->SetStateFloat( "battery", charge );
	doc->SetStateBool( "power", power );
	doc->SetStateBool( "batteryBlink", charge < .2f && !( gameLocal.time & 256 ) );
	if ( scope ) {
		BindDisruptorScope( *doc, *player );
	} else if ( binoculars ) {
		idRandom random( gameLocal.time ^ player->entityNumber );
		if ( power ) {
			BindBinocularNumbers( *doc, player->viewAngles.yaw );
			doc->SetStateFloat( "red", .7f + random.CRandomFloat( ) * .1f );
			doc->SetStateFloat( "green", .8f + random.CRandomFloat( ) * .1f );
			doc->SetStateFloat( "blue", .7f + random.CRandomFloat( ) * .1f );
		}
		doc->SetStateBool( "flipped", binocularFlip && power );
		if ( gameLocal.isNewFrame && binocularFrame != gameLocal.framenum ) {
			binocularFrame = gameLocal.framenum;
			if ( random.RandomFloat( ) > .98f && ( gameLocal.time & 1024 ) ) {
				binocularFlip = !binocularFlip;
			}
		}
	} else {
		const char *mask = academy ? "jk3/classic/amp_mask" : "jk2/goggles/mask";
		doc->SetStateBool( "mask", declManager->FindMaterial( mask, false ) != nullptr );
		doc->SetStateBool( "side",
						   power && ( !gameLocal.isMultiplayer || !academy ) &&
							   declManager->FindMaterial( va( "%s/classic/side_bit", title ), false ) != nullptr );
		if ( power && !gameLocal.isMultiplayer ) {
			BindGoggleMeterSP( *doc, *player, title );
		}
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	doc->StateChanged( gameLocal.time );
	doc->Redraw( gameLocal.time );
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}
