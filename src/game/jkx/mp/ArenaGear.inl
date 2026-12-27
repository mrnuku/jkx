#include "ArenaGear.h"
#include "Orbit.h"
#include "../weapon/SaberWrist.h"
#include "../jk3mp/Refraction.h"

static void FreeGearMP( int &handle ) {
	if ( handle >= 0 ) {
		gameRenderWorld->FreeEntityDef( handle );
		handle = -1;
	}
}

static void ShowGearMP( int &handle, renderEntity_t &model ) {
	model.bounds = model.hModel->Bounds( &model );
	if ( handle < 0 ) {
		handle = gameRenderWorld->AddEntityDef( &model );
	} else {
		gameRenderWorld->UpdateEntityDef( handle, &model );
	}
}

void jkxMultiplayerPlayer::ClearGearMP( ) {
	FreeGearMP( carriedFlag );
	const bool hadOrbit = orbitHandles[ 0 ] >= 0;
	for ( int &handle : orbitHandles ) {
		FreeGearMP( handle );
	}
	if ( hadOrbit && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_ORBIT event=clear slot=%d\n", entityNumber );
	}
	for ( int &handle : gearHandles ) {
		FreeGearMP( handle );
	}
	if ( flagGlow >= 0 ) {
		gameRenderWorld->FreeLightDef( flagGlow );
		flagGlow = -1;
	}
	delete jetpackPose;
	jetpackPose = NULL;
}

static const idDict *JetpackMarkersMP( const idRenderModel &model ) {
	idStr stem;
	idStr( model.Name( ) ).ExtractFileBase( stem );
	// The importer emits one mesh per player skin but a single chest bolt
	// per GLM. Modular characters use the original family name directly.
	if ( stem.StripLeadingOnce( "mp3bot_" ) ) {
		while ( stem.Last( '_' ) > 0 ) {
			stem.CapLength( stem.Last( '_' ) );
			const idDict *markers = gameLocal.FindEntityDefDict( "jetpack/" + stem, false );
			if ( markers ) {
				return markers;
			}
		}
		return NULL;
	}
	return gameLocal.FindEntityDefDict( "jetpack/" + stem, false );
}

static float GearTriangleMP( int period ) {
	const int sample = ( gameLocal.time % period ) * 1024 / period;
	return ( sample < 256 ? sample : sample < 768 ? 512 - sample : sample - 1024 ) / 256.0f;
}

static bool RefractGearMP( renderEntity_t &shell, const renderView_t &view, int effect ) {
	if ( !jkx::RefractionCropJK3MP( shell, view, 256 ) ) {
		return false;
	}
	shell.shaderParms[ 8 ] = 1.0f / ( 2.0f + GearTriangleMP( 2500 ) );
	const bool dark		   = effect == jkx::shellDark;
	const bool shield	   = effect == jkx::shellProtection;
	const bool yellow	   = effect == jkx::shellLizard;
	shell.shaderParms[ 0 ] = shield ? 0 : dark ? 100.0f / 255 : 1;
	shell.shaderParms[ 1 ] = dark ? 0 : 1;
	shell.shaderParms[ 2 ] = dark || shield || yellow ? 0 : 1;
	shell.shaderParms[ 3 ] = ( shield || yellow ? 100.0f : 20.0f ) / 255;
	shell.customShader	   = declManager->FindMaterial( "jk3/deployables/refract" );
	return true;
}

// CG_AddWeaponWithPowerups draws the Academy view gun every electric
// frame. Its material choice is independent of the body flicker.
static void GearWeaponShockMP( rvViewWeapon &gun, bool active ) {
	renderEntity_t &model = *gun.GetRenderEntity( );
	if ( model.overlayShader ) {
		const char *name = model.overlayShader->GetName( );
		if ( idStr::Icmp( name, "jk2/electric" ) && idStr::Icmp( name, "jk2/fullbodyelectric2" ) ) {
			return;
		}
	} else if ( !active ) {
		return;
	}
	idRandom	random( gameLocal.framenum ^ gun.entityNumber );
	const char *material = random.RandomInt( 2 ) ? "jk2/electric" : "jk2/fullbodyelectric2";
	gun.SetOverlayShader( active ? declManager->FindMaterial( material ) : NULL );
	// Keep the body's fade register fully lit until the weapon effect stops.
	model.shaderParms[ 11 ] = active ? 1.0f : 0.0f;
	gun.UpdateVisuals( );
}

idRenderModel *jkxMultiplayerPlayer::CarriedFlagModelMP( int powerup ) {
	if ( GetAnimator( )->GetJointHandle( "lower_lumbar" ) == INVALID_JOINT ) {
		return NULL;
	}
	return renderModelManager->CheckModel( jkx::FlagModelMP(
		GetGameTitle( ) == jkx::GAME_JK3, jkx::CaptureYsalamiriMP( ), powerup == POWERUP_CTF_MARINEFLAG ) );
}

static bool OrbitHolocronMP( int &modelHandle, int &glowHandle, int slot, int power, const char *root,
							 const idVec3 &center, const renderEntity_t &body, const renderView_t *view ) {
	renderEntity_t model = { };
	if ( power >= 0 ) {
		model.hModel = renderModelManager->CheckModel( va( "models/%s/deployables/orbit%d.md3", root, power ) );
	}
	if ( !model.hModel ) {
		const bool removed = modelHandle >= 0;
		FreeGearMP( modelHandle );
		FreeGearMP( glowHandle );
		return removed;
	}
	const renderEntity_t *previous = modelHandle >= 0 ? gameRenderWorld->GetRenderEntity( modelHandle ) : NULL;
	const bool			  changed  = !previous || previous->hModel != model.hModel;
	// CG_Player uses two inclined paths and a faster horizontal one.
	// The phase repeats the end sample at the beginning of each cycle.
	const float phase = jkx::OrbitPhaseMP( gameLocal.time, slot ) * idMath::TWO_PI / 255.0f;
	const float angle = phase + ( slot == 0 ? 0 : slot == 1 ? idMath::PI : idMath::HALF_PI );
	const float s	  = idMath::Sin( angle );
	const float c	  = idMath::Cos( angle );
	model.origin	  = center + idVec3( 0, 0, 8 );
	if ( slot == 0 ) {
		model.origin += idVec3( c, s, c ) * 20;
		model.axis = idAngles( s * 30, RAD2DEG( angle ) + 90, 0 ).ToMat3( );
	} else if ( slot == 1 ) {
		model.origin += idVec3( s, c, c ) * 20;
		model.axis = idAngles( s * 30, 360 - RAD2DEG( angle ), 0 ).ToMat3( );
	} else {
		model.origin += idVec3( s, c, 0 ) * 20;
		model.axis[ 1 ].Set( s, c, 0 );
		model.axis[ 2 ].Set( 0, 0, 1 );
		model.axis[ 0 ] = model.axis[ 1 ].Cross( model.axis[ 2 ] );
	}
	model.entityNum				  = body.entityNum;
	model.suppressSurfaceInViewID = body.suppressSurfaceInViewID;
	model.noShadow				  = true;
	ShowGearMP( modelHandle, model );

	const int	   channels		 = jkx::OrbitGlowMP( power );
	const float	   pulse		 = idMath::Sin( gameLocal.time * 0.004f ) * 0.08f + 0.1f;
	renderEntity_t glow			 = { };
	glow.hModel					 = renderModelManager->FindModel( "_sprite" );
	glow.customShader			 = declManager->FindMaterial( va( "%s/deployables/orbit", root ) );
	glow.entityNum				 = body.entityNum;
	glow.suppressSurfaceInViewID = body.suppressSurfaceInViewID;
	glow.noShadow				 = true;
	glow.axis					 = view ? view->viewaxis : mat3_identity;
	// Retail places the glow 18 units up the half-sized axis. The mesh
	// is pre-scaled here, so the unit basis needs just nine.
	glow.origin = model.origin + model.axis[ 2 ] * 9;
	for ( int i = 0; i < 3; ++i ) {
		glow.shaderParms[ i ] = ( channels & ( 1 << i ) ) ? 1 : 0;
	}
	// FX_USE_ALPHA writes alpha independently of the additive RGB layers.
	const float alpha							 = pulse * 12 * ( channels == 1 ? 3.0f : channels == 6 ? 0.5f : 1.5f );
	glow.shaderParms[ SHADERPARM_ALPHA ]		 = idMath::ClampFloat( 0, 1, alpha );
	glow.shaderParms[ SHADERPARM_SPRITE_WIDTH ]	 = pulse * 120;
	glow.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = pulse * 120;
	ShowGearMP( glowHandle, glow );
	return changed;
}

void jkxMultiplayerPlayer::PresentGearMP( ) {
	if ( !gameLocal.isNewFrame ) {
		return;
	}
	const bool academy = GetGameTitle( ) == jkx::GAME_JK3;
	if ( academy && weaponViewModel && IsLocalClient( ) ) {
		GearWeaponShockMP( *weaponViewModel.GetEntity( ),
						   health > 0 && !spectating && !IsHidden( ) && shockDeadline > gameLocal.time );
	}
	const bool pack		  = academy && predicted.jetpack.carried;
	const bool protection = gameLocal.isClient
								? equipment.life == predicted.life && ( equipment.flags & jkx::invulnerableGearMP )
								: invulnerableTimer > gameLocal.time;
	const int  effects	  = jkx::ArenaShellsMP( HasYsalamiri( ), HasForceBoon( ), HasEnlightenment( false ),
												HasEnlightenment( true ), protection );
	const bool red		  = PowerUpActive( POWERUP_CTF_MARINEFLAG );
	const bool blue		  = PowerUpActive( POWERUP_CTF_STROGGFLAG );
	const bool neutral	  = PowerUpActive( POWERUP_CTF_ONEFLAG );
	const int  held		  = holocronBits && jkx::HolocronMP( ) ? holocronBits : 0;
	idPlayer  *viewer	  = gameLocal.GetLocalPlayer( );
	const int  handle	  = GetModelDefHandle( );
	if ( !viewer || viewer->GetInstance( ) != GetInstance( ) || fl.networkStale || health <= 0 || spectating ||
		 IsHidden( ) || wasHidden || Cloaked( ) || handle < 0 ||
		 !( pack || effects || red || blue || neutral || held ) ) {
		ClearGearMP( );
		return;
	}
	const renderEntity_t *body = gameRenderWorld->GetRenderEntity( handle );
	if ( !body || !body->hModel ) {
		ClearGearMP( );
		return;
	}
	const jointHandle_t spine = red || blue ? GetAnimator( )->GetJointHandle( "lower_lumbar" ) : INVALID_JOINT;
	renderEntity_t		flag  = { };
	if ( spine != INVALID_JOINT && body->joints && spine < body->numJoints ) {
		flag.hModel = CarriedFlagModelMP( red ? POWERUP_CTF_MARINEFLAG : POWERUP_CTF_STROGGFLAG );
	}
	if ( flag.hModel ) {
		// CG_PlayerFlag offsets right relative to the carrier, but takes
		// the pole's yaw from the animated lumbar bolt's positive X axis.
		const idMat3   lumbar = body->joints[ spine ].ToMat3( ) * body->axis;
		const idAngles tilt( jkx::CarriedFlagPitchMP( viewAngles.pitch ), lumbar[ 0 ].ToYaw( ) + 270,
							 viewAngles.roll + 20 );
		flag.origin = body->origin + body->joints[ spine ].ToVec3( ) * body->axis;
		flag.origin.z -= 12;
		flag.origin -= idAngles( 0, viewAngles.yaw, 0 ).ToMat3( )[ 1 ] * 8;
		flag.axis = tilt.ToMat3( );
		flag.origin += flag.axis[ 0 ] * 24;
		flag.entityNum				 = entityNumber;
		flag.suppressSurfaceInViewID = body->suppressSurfaceInViewID;
		flag.suppressShadowInViewID	 = body->suppressShadowInViewID;
		ShowGearMP( carriedFlag, flag );
	} else {
		FreeGearMP( carriedFlag );
	}
	idVec3 origin = body->origin;
	origin.z += GetPhysics( )->GetBounds( )[ 0 ].z + 24;
	bool orbitChanged = false;
	int	 submitted	  = 0;
	if ( held || orbitHandles[ 0 ] >= 0 || orbitHandles[ 2 ] >= 0 || orbitHandles[ 4 ] >= 0 ) {
		for ( int slot = 0; slot < 3; ++slot ) {
			const int power = jkx::OrbitPowerMP( held, slot );
			orbitChanged |= OrbitHolocronMP( orbitHandles[ slot * 2 ], orbitHandles[ slot * 2 + 1 ], slot, power,
											 academy ? "jk3" : "jk2", origin, *body, viewer->GetRenderView( ) );
			if ( power >= 0 && orbitHandles[ slot * 2 ] >= 0 && orbitHandles[ slot * 2 + 1 ] >= 0 ) {
				submitted |= 1 << power;
			}
		}
	}
	if ( orbitChanged && d_predictionLog.GetBool( ) ) {
		gameLocal.Printf( "JKX_ORBIT event=%s slot=%d held=%d submitted=%d suppress=%d viewer=%d\n",
						  submitted ? "show" : "clear", entityNumber, held, submitted, body->suppressSurfaceInViewID,
						  viewer->entityNumber );
	}
	if ( red || blue || neutral ) {
		idRandom	  random( gameLocal.framenum ^ ( entityNumber << 8 ) );
		const float	  radius = 200 + random.RandomInt( 32 );
		renderLight_t light	 = { };
		light.origin		 = origin;
		light.axis			 = mat3_identity;
		light.pointLight	 = true;
		light.noShadows		 = true;
		light.detailLevel	 = DEFAULT_LIGHT_DETAIL_LEVEL;
		light.lightRadius.Set( radius, radius, radius );
		light.shaderParms[ 0 ]					  = blue ? 0.2f : 1;
		light.shaderParms[ 1 ]					  = neutral ? 1 : 0.2f;
		light.shaderParms[ 2 ]					  = red ? 0.2f : 1;
		light.shaderParms[ SHADERPARM_TIMESCALE ] = 1;
		if ( flagGlow < 0 ) {
			flagGlow = gameRenderWorld->AddLightDef( &light );
		} else {
			gameRenderWorld->UpdateLightDef( flagGlow, &light );
		}
	} else if ( flagGlow >= 0 ) {
		gameRenderWorld->FreeLightDef( flagGlow );
		flagGlow = -1;
	}
	int count = 0;
	if ( pack ) {
		renderEntity_t model   = { };
		const idDict  *markers = JetpackMarkersMP( *body->hModel );
		if ( jkx::SampleActorBolt( *GetAnimator( ), gameLocal.time, markers, "chestg", model.origin, model.axis, NULL,
								   body, NULL ) ) {
			if ( !jetpackPose ) {
				jetpackPose = new idAnimator;
				jetpackPose->SetModel( "jk3mp_jetpack" );
			}
			model.hModel = jetpackPose->ModelHandle( );
			if ( model.hModel ) {
				model.axis					  = idAngles( 0, -90, 0 ).ToMat3( ) * model.axis;
				model.entityNum				  = entityNumber;
				model.suppressSurfaceInViewID = body->suppressSurfaceInViewID;
				model.suppressShadowInViewID  = body->suppressShadowInViewID;
				jetpackPose->GetJoints( &model.numJoints, &model.joints );
				ShowGearMP( gearHandles[ count++ ], model );
			}
		}
	}
	const renderView_t *view = effects ? viewer->GetRenderView( ) : NULL;
	origin.z += 9;
	idVec3 dir = view ? origin - view->vieworg : vec3_origin;
	if ( view && dir.Normalize( ) > 0.1f ) {
		const char	  *names[] = { jkx::YsalamiriShellMP( ( red || blue ) && jkx::CaptureYsalamiriMP( ), red, blue ),
								   "boon", "light", "dark", "invulnerable" };
		const char	  *root	   = academy ? "jk3" : "jk2";
		idRenderModel *sphere  = renderModelManager->CheckModel( va( "models/%s/deployables/testboom.md3", root ) );
		const bool	   refract = academy && ( !view->viewID || view->viewID != entityNumber + 1 ) &&
								 cvarSystem->GetCVarBool( "cg_renderToTextureFX" );
		for ( int i = 0; sphere && i <= jkx::shellProtection; ++i ) {
			if ( !( effects & ( 1 << i ) ) ) {
				continue;
			}
			renderEntity_t shell = { };
			shell.hModel		 = sphere;
			shell.entityNum		 = entityNumber;
			shell.noShadow = shell.noSelfShadow = true;
			shell.origin						= origin;
			const float scale					= jkx::ArenaShellScaleMP( i, academy );
			idAngles	angles					= dir.ToAngles( );
			angles.roll += 180;
			if ( academy ) {
				angles.pitch += 180;
				shell.axis = angles.ToMat3( ) * scale;
			} else {
				shell.axis = idMat3( -dir, ( -dir ).Cross( view->viewaxis[ 2 ] ), -view->viewaxis[ 2 ] ) * scale;
			}
			shell.customShader	   = declManager->FindMaterial( va( "%s/deployables/%s", root, names[ i ] ) );
			shell.shaderParms[ 3 ] = Min( 1.0f, 1 + 0.5f * GearTriangleMP( 2000 ) );
			ShowGearMP( gearHandles[ count++ ], shell );
			if ( refract ) {
				shell.origin -= dir * 40;
				angles.pitch -= 180;
				shell.axis = angles.ToMat3( ) * ( scale * 0.5f );
				if ( RefractGearMP( shell, *view, i ) ) {
					ShowGearMP( gearHandles[ count++ ], shell );
				}
			}
		}
	}
	for ( ; count < 9; ++count ) {
		FreeGearMP( gearHandles[ count ] );
	}
}
