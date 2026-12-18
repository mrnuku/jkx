#include "../../Game_local.h"
#include "WeaponPresentation.h"

static idCVar g_weaponBloom( "g_weaponBloom", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							 "use HDR emission for lightsabers and blaster bolts when bloom is active" );

bool jkxWeaponPresentation::UseHDRBloom( ) {
	// Match the normal HDR scene and bloom gates. Display HDR is independent.
	return g_weaponBloom.GetBool( ) && cvarSystem->GetCVarBool( "r_bloom" ) &&
		   cvarSystem->GetCVarFloat( "r_bloomIntensity" ) > 0.0001f && cvarSystem->GetCVarBool( "r_hdrSceneTarget" ) &&
		   cvarSystem->GetCVarBool( "r_hdrToneMap" ) && !cvarSystem->GetCVarBool( "r_skipPostProcess" );
}

static idCVar g_chargeLight( "g_chargeLight", "1", CVAR_GAME | CVAR_BOOL,
							 "cast a dynamic light while charging supported JKX weapons" );

jkxWeaponPresentation::~jkxWeaponPresentation( ) {
	Clear( );
}

void jkxWeaponPresentation::Clear( ) {
	ClearChargePresentation( );
	if ( muzzleLightHandle != -1 ) {
		gameRenderWorld->FreeLightDef( muzzleLightHandle );
		muzzleLightHandle = -1;
	}
	muzzleEnd = 0;
}

int jkxWeaponPresentation::LightId( ) const {
	return chargeLightHandle != -1 ? chargeLight.lightId : ( muzzleLightHandle != -1 ? muzzleLight.lightId : 0 );
}

void jkxWeaponPresentation::MoveDrawnCharge( const idVec3 &origin, bool firstPerson ) {
	if ( chargeSprite != -1 ) {
		const renderEntity_t *current = gameRenderWorld->GetRenderEntity( chargeSprite );
		if ( current && ( current->weaponDepthHackInViewID != 0 ) == firstPerson && current->origin != origin ) {
			renderEntity_t sprite = *current;
			sprite.origin		  = origin;
			gameRenderWorld->UpdateEntityDef( chargeSprite, &sprite );
		}
	}
	if ( chargeLightHandle != -1 && ( chargeLight.allowLightInViewID != 0 ) == firstPerson && !chargeLightClipped &&
		 chargeLight.origin != origin ) {
		chargeLight.origin = origin;
		gameRenderWorld->UpdateLightDef( chargeLightHandle, &chargeLight );
	}
}

void jkxWeaponPresentation::ClearChargeLight( ) {
	if ( chargeLightHandle != -1 ) {
		gameRenderWorld->FreeLightDef( chargeLightHandle );
		chargeLightHandle = -1;
	}
}

void jkxWeaponPresentation::ClearChargePresentation( ) {
	ClearChargeLight( );
	if ( chargeSprite != -1 ) {
		gameRenderWorld->FreeEntityDef( chargeSprite );
		chargeSprite = -1;
	}
}

void jkxWeaponPresentation::PresentChargeLight( idActor &actor, const idVec3 &muzzle, int viewID, int start,
												int fullChargeTime, const idVec3 &color ) {
	if ( !g_chargeLight.GetBool( ) || g_perfTest_weaponNoFX.GetBool( ) ) {
		ClearChargeLight( );
		return;
	}
	const idMaterial *shader = declManager->FindMaterial( "lights/charge", false );
	if ( shader == NULL || shader->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearChargeLight( );
		return;
	}
	const float	 progress	= idMath::ClampFloat( 0.0f, 1.0f, float( gameLocal.time - start ) / fullChargeTime );
	const float	 radius		= 32.0f + 268.0f * progress;
	const float	 brightness = 0.15f + 0.50f * progress;
	trace_t		 trace;
	const idVec3 eye = actor.GetEyePosition( );
	gameLocal.TracePoint( &actor, trace, eye, muzzle, MASK_SOLID, &actor );
	chargeLightClipped = trace.fraction < 1.0f;
	idVec3 origin	   = muzzle;
	if ( chargeLightClipped ) {
		idVec3		ray		 = muzzle - eye;
		const float distance = ray.Normalize( );
		origin				 = eye + ray * Max( 0.0f, trace.fraction * distance - 2.0f );
	}

	chargeLight.origin		= origin;
	chargeLight.axis		= mat3_identity;
	chargeLight.pointLight	= true;
	chargeLight.detailLevel = DEFAULT_LIGHT_DETAIL_LEVEL;
	chargeLight.lightRadius.Set( radius, radius, radius );
	chargeLight.shader = shader;
	// Keep the ID outside the saved native weapon-light slots.
	chargeLight.lightId								 = 0x10000 + actor.entityNumber;
	chargeLight.allowLightInViewID					 = viewID;
	chargeLight.shaderParms[ SHADERPARM_RED ]		 = color.x * brightness;
	chargeLight.shaderParms[ SHADERPARM_GREEN ]		 = color.y * brightness;
	chargeLight.shaderParms[ SHADERPARM_BLUE ]		 = color.z * brightness;
	chargeLight.shaderParms[ SHADERPARM_TIMESCALE ]	 = 1.0f;
	chargeLight.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( start );
	if ( chargeLightHandle == -1 ) {
		chargeLightHandle = gameRenderWorld->AddLightDef( &chargeLight );
	} else {
		gameRenderWorld->UpdateLightDef( chargeLightHandle, &chargeLight );
	}
}

void jkxWeaponPresentation::PresentCharge( idActor &actor, jkx::weapon_t weapon, const idDict &definition,
										   const idVec3 &origin, const renderView_t *view, int viewID, int start ) {
	const char *materialName   = "jkx/charge/bryar";
	int			fullChargeTime = 1000;
	idVec3		fallbackColor( 0.85f, 0.65f, 0.10f );
	if ( weapon == jkx::weapon_t::WP_DEMP2 ) {
		materialName = "jkx/charge/demp2";
		fallbackColor.Set( 0.60f, 0.60f, 1.0f );
	} else if ( weapon == jkx::weapon_t::WP_BOWCASTER ) {
		materialName   = "jkx/charge/bowcaster";
		fullChargeTime = 800;
		fallbackColor.Set( 0.10f, 0.80f, 0.10f );
	} else if ( weapon != jkx::weapon_t::WP_BRYAR_PISTOL ) {
		ClearChargePresentation( );
		return;
	}
	if ( start < 0 || actor.health <= 0 || actor.IsHidden( ) || g_perfTest_weaponNoFX.GetBool( ) ) {
		ClearChargePresentation( );
		return;
	}
	idVec4 flashColor;
	if ( definition.GetVec4( "flashColor", "0 0 0 0", flashColor ) && flashColor.ToVec3( ).LengthSqr( ) > 0.0f ) {
		fallbackColor = flashColor.ToVec3( );
	}
	PresentChargeLight( actor, origin, viewID, start, fullChargeTime, fallbackColor );
	const float progress = idMath::ClampFloat( 0.0f, 1.0f, MS2SEC( gameLocal.time - start ) );
	float size = ( 1.5f + 6.0f * progress ) * ( idStr::Icmp( materialName, "jkx/charge/demp2" ) == 0 ? 1.75f : 1.0f );
	renderEntity_t sprite = { };
	sprite.entityNum	  = actor.entityNumber;
	sprite.origin		  = origin;

	sprite.axis			= view != NULL ? view->viewaxis : actor.viewAxis;
	if ( weapon == jkx::weapon_t::WP_BRYAR_PISTOL ) {
		idRandom random( gameLocal.time ^ actor.entityNumber );
		size		= 6.0f * ( progress + 0.5f * random.RandomFloat( ) );
		sprite.axis = idAngles( 0.0f, 0.0f, 360.0f * random.RandomFloat( ) ).ToMat3( ) * sprite.axis;
		if ( viewID && actor.IsType( idPlayer::Type ) && g_viewKick.GetFloat( ) > 0.0f ) {
			idPlayer &player = static_cast<idPlayer &>( actor );
			if ( !player.IsVRHandAiming( ) ) {
				const float shake = gameLocal.time - start > fullChargeTime ? 0.1f : progress * progress * 0.3f;
				player.playerView.StartCameraShake( shake * g_viewKick.GetFloat( ), 100 );
			}
		}
	}
	sprite.hModel		= renderModelManager->FindModel( "_sprite" );
	sprite.customShader = declManager->FindMaterial( materialName, false );
	if ( sprite.customShader == NULL ) {
		if ( chargeSprite != -1 ) {
			gameRenderWorld->FreeEntityDef( chargeSprite );
			chargeSprite = -1;
		}
		return;
	}
	sprite.noShadow								   = true;
	sprite.weaponDepthHackInViewID				   = viewID;
	sprite.bounds								   = idBounds( vec3_origin ).Expand( size );
	sprite.shaderParms[ SHADERPARM_RED ]		   = 0.7f;
	sprite.shaderParms[ SHADERPARM_GREEN ]		   = 0.7f;
	sprite.shaderParms[ SHADERPARM_BLUE ]		   = 0.7f;
	sprite.shaderParms[ SHADERPARM_ALPHA ]		   = 0.7f;
	sprite.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = size;
	sprite.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = size;
	if ( chargeSprite == -1 ) {
		chargeSprite = gameRenderWorld->AddEntityDef( &sprite );
		if ( developer.GetBool( ) ) {
			gameLocal.Printf( "WEAPON_CHARGE actor=%s weapon=%s origin=%s\n", actor.GetName( ),
							  jkxWeaponFire::DefinitionName( weapon ), origin.ToString( ) );
		}

	} else {
		gameRenderWorld->UpdateEntityDef( chargeSprite, &sprite );
	}
}

void jkxWeaponPresentation::Fired( idActor &actor, const idDict &definition, bool alternate, const idVec3 &origin,
								   const idMat3 &axis, int viewID ) {
	ClearChargePresentation( );
	const char *sound = definition.GetString( alternate ? "snd_alt_fire" : "snd_fire" );
	if ( sound[ 0 ] == '\0' ) {
		sound = definition.GetString( "snd_fire" );
	}
	if ( sound[ 0 ] != '\0' ) {
		actor.StartSoundShader( declManager->FindSound( sound, false ), SND_CHANNEL_WEAPON, 0, false, NULL );
	}
	const char *effect = definition.GetString( alternate ? "fx_altmuzzleflash" : "fx_muzzleflash" );
	if ( effect[ 0 ] == '\0' ) {
		effect = definition.GetString( "fx_muzzleflash" );
	}
	if ( developer.GetBool( ) ) {
		gameLocal.Printf( "WEAPON_CUE actor=%s weapon=%s alt=%d sound=%s effect=%s\n", actor.GetName( ),
						  definition.GetString( "classname" ), int( alternate ), sound, effect );
	}
	if ( g_perfTest_weaponNoFX.GetBool( ) ||
		 jkxWeaponFire::FromClass( definition.GetString( "weaponclass" ) ) == jkx::weapon_t::WP_STUN_BATON ) {
		return;
	}
	if ( effect[ 0 ] != '\0' ) {
		gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, effect, false ), origin, axis );
	}
	const float radius = definition.GetFloat( "flashRadius", "0" );
	if ( radius <= 0.0f || !g_muzzleFlash.GetBool( ) ) {
		return;
	}
	idVec3 color;
	if ( !definition.GetVector( alternate ? "alt_flash_color" : "primary_flash_color", NULL, color ) ) {
		color = definition.GetVector( "flashColor", "1 1 1" );
	}
	muzzleLight				= renderLight_t{ };
	muzzleLight.origin		= origin;
	muzzleLight.axis		= mat3_identity;
	muzzleLight.pointLight	= true;
	muzzleLight.detailLevel = DEFAULT_LIGHT_DETAIL_LEVEL;
	muzzleLight.noShadows	= true;
	muzzleLight.lightRadius.Set( radius, radius, radius );
	muzzleLight.shader	= declManager->FindMaterial( definition.GetString( "mtr_flashShader", "muzzleflash" ), false );
	muzzleLight.lightId = 0x20000 + actor.entityNumber;
	muzzleLight.allowLightInViewID					 = viewID;
	muzzleLight.shaderParms[ SHADERPARM_RED ]		 = color.x;
	muzzleLight.shaderParms[ SHADERPARM_GREEN ]		 = color.y;
	muzzleLight.shaderParms[ SHADERPARM_BLUE ]		 = color.z;
	muzzleLight.shaderParms[ SHADERPARM_TIMESCALE ]	 = 1.0f;
	muzzleLight.shaderParms[ SHADERPARM_TIMEOFFSET ] = -MS2SEC( gameLocal.time );
	muzzleLight.shaderParms[ SHADERPARM_DIVERSITY ]	 = gameLocal.random.RandomFloat( );
	muzzleEnd = gameLocal.time + Max( 1, SEC2MS( definition.GetFloat( "flashTime", "0.03" ) ) );
	if ( muzzleLight.shader == NULL || muzzleLight.shader->TestMaterialFlag( MF_DEFAULTED ) ) {
		return;
	}
	if ( muzzleLightHandle == -1 ) {
		muzzleLightHandle = gameRenderWorld->AddLightDef( &muzzleLight );
	} else {
		gameRenderWorld->UpdateLightDef( muzzleLightHandle, &muzzleLight );
	}
}

void jkxWeaponPresentation::UpdateMuzzle( const idVec3 &origin ) {
	if ( muzzleLightHandle == -1 ) {
		return;
	}
	if ( gameLocal.time >= muzzleEnd || g_perfTest_weaponNoFX.GetBool( ) ) {
		gameRenderWorld->FreeLightDef( muzzleLightHandle );
		muzzleLightHandle = -1;
		return;
	}
	muzzleLight.origin = origin;
	gameRenderWorld->UpdateLightDef( muzzleLightHandle, &muzzleLight );
}
