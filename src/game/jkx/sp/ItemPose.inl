// Copyright (C) 2026 JKX
#include "ItemPose.h"

static idCVar cg_simpleItems( "cg_simpleItems", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							  "Draw Jedi Knight campaign pickups as icons" );

// Render-only state, recreated from the item definition on restore. Do not
// change the pickup model, trigger or saved physics when switching to icons.
class jkxItemPose {
public:
	explicit jkxItemPose( idItem &item ) {
		const idDict			&args	 = item.spawnArgs;
		const jkx::gameVariant_t variant = jkx::GameVariant( item.GetGameTitle( ), false );
		const char				*source	 = args.GetString( "source_classname", args.GetString( "source_class" ) );
		const idDict			*record	 = jkx::FindItemSP( variant, source );
		if ( !record ) {
			const arsenalPickupPolicy_t *policy = ArsenalPickupPolicy( args.GetInt( "arsenal_slot", "-1" ) );
			if ( policy && args.GetBool( "arsenal_ammo_only" ) ) {
				record = jkx::FindItemForAmmoSP( variant, policy->slot == 8 ? "ammo_rocketlauncher" : policy->ammoKey );
			} else {
				const char *weapon = policy ? policy->weapon : args.GetString( "inv_weapon" );
				if ( *weapon ) {
					record = jkx::FindItemForWeaponSP( variant, jkxWeaponFire::FromDefinition( weapon ) );
				}
			}
		}
		const bool academy = variant == jkx::gameVariant_t::JK3SP;
		const int  flags   = args.GetInt( "spawnflags", args.GetString( "source_spawnflags", "0" ) );
		holocron		   = args.FindKey( "holocron_power" ) ||
							 ( record && !idStr::Icmp( record->GetString( "source_type" ), "IT_HOLOCRON" ) );
		pitch			   = jkx::LockerPitchSP( flags, args.FindKey( "rack_parent" ) != NULL, holocron );
		const bool	saber  = !idStr::Icmp( source, "weapon_saber" ) ||
							 ( record && !idStr::Icmp( record->GetString( "source_tag" ), "WP_SABER" ) );
		const char *prefix = academy ? "jk3/items/" : "jk2/items/";
		if ( jkx::SaberPickupGlowSP( academy, flags, saber, false ) ) {
			shell = declManager->FindMaterial( va( "%ssolidWhite_cull", prefix ), false );
			glow  = declManager->FindMaterial( va( "%syellow_glow", prefix ), false );
		}
		if ( record ) {
			idStr name;
			idStr( record->GetString( "source_icon" ) ).ExtractFileBase( name );
			if ( name.Length( ) ) {
				icon = declManager->FindMaterial( va( "%s%s", prefix, name.c_str( ) ), false );
				// CG_Item and CG_DrawPickupItem share the registered item icon.
				// The pickup HUD reads inv_icon even with simple items disabled.
				if ( icon && !*args.GetString( "inv_icon" ) ) {
					item.spawnArgs.Set( "inv_icon", icon->GetName( ) );
				}
			}
		}
		for ( qhandle_t &handle : handles ) {
			handle = -1;
		}
	}

	~jkxItemPose( ) {
		Clear( );
	}

	bool Icon( ) const {
		return icon && cg_simpleItems.GetBool( );
	}

	void Clear( ) {
		for ( qhandle_t &handle : handles ) {
			if ( handle >= 0 ) {
				gameRenderWorld->FreeEntityDef( handle );
				handle = -1;
			}
		}
		if ( light >= 0 ) {
			gameRenderWorld->FreeLightDef( light );
			light = -1;
		}
	}

	bool Transform( const idItem &item, idVec3 &origin, idMat3 &axis ) const {
		const idMat3 &body = item.GetPhysics( )->GetAxis( );
		origin.Zero( );
		if ( holocron ) {
			// idEntity composes this transform with the physics axis. Cancel
			// that rotation so all holocrons face the same way at a given time.
			axis = idAngles( 0, jkx::HolocronYawSP( gameLocal.time ), 0 ).ToMat3( ) * body.Transpose( );
			origin.z =
				jkx::HolocronHeightSP( idMath::Cos( jkx::HolocronPhaseSP( gameLocal.time, item.entityNumber ) ) );
			return true;
		}
		if ( pitch ) {
			idAngles angles = body.ToAngles( );
			angles.pitch += pitch;
			axis = angles.ToMat3( ) * body.Transpose( );
			return true;
		}
		return false;
	}

	void Sprite( renderEntity_t &image, const idVec3 &point, const idMaterial *shader, float diameter ) const {
		idPlayer *player   = gameLocal.GetLocalPlayer( );
		image.origin	   = point;
		image.axis		   = player && player->GetRenderView( ) ? player->GetRenderView( )->viewaxis : mat3_identity;
		image.customShader = shader;
		image.hModel	   = renderModelManager->FindModel( "_sprite" );
		image.noShadow	   = true;
		image.shaderParms[ SHADERPARM_RED ]			  = 1;
		image.shaderParms[ SHADERPARM_GREEN ]		  = 1;
		image.shaderParms[ SHADERPARM_BLUE ]		  = 1;
		image.shaderParms[ SHADERPARM_ALPHA ]		  = 1;
		image.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = diameter;
		image.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = diameter;
		image.bounds								  = image.hModel->Bounds( &image );
	}

	void Saber( const renderEntity_t &model ) {
		if ( !shell || !glow || g_perfTest_weaponNoFX.GetBool( ) || !model.hModel ) {
			Clear( );
			return;
		}
		const float	   pulse				 = jkx::SaberPickupPulseSP( idMath::Sin( gameLocal.time * 0.002f ) );
		renderEntity_t tint					 = model;
		tint.noShadow						 = true;
		tint.customShader					 = shell;
		tint.shaderParms[ SHADERPARM_RED ]	 = pulse;
		tint.shaderParms[ SHADERPARM_GREEN ] = pulse;
		tint.shaderParms[ SHADERPARM_BLUE ]	 = 0;
		Submit( handles[ 0 ], tint );
		renderEntity_t sprite = { };
		// FX_AddSprite uses a radius and FX_USE_ALPHA leaves its RGB white.
		Sprite( sprite, model.origin, glow, 20.0f );
		sprite.shaderParms[ SHADERPARM_ALPHA ] = pulse * .5f;
		for ( int i = -4; i < 10; ++i ) {
			sprite.origin = model.origin - model.axis[ 2 ] * float( i );
			Submit( handles[ i + 5 ], sprite );
		}
		renderLight_t source = { };
		source.origin		 = model.origin;
		source.axis			 = mat3_identity;
		source.pointLight	 = true;
		source.noShadows	 = true;
		source.detailLevel	 = DEFAULT_LIGHT_DETAIL_LEVEL;
		source.shader		 = declManager->FindMaterial( "lights/saber", false );
		const float radius	 = jkx::SaberPickupRadiusSP( pulse );
		source.lightRadius.Set( radius, radius, radius );
		source.shaderParms[ SHADERPARM_RED ]	   = 1;
		source.shaderParms[ SHADERPARM_GREEN ]	   = 1;
		source.shaderParms[ SHADERPARM_TIMESCALE ] = 1;
		if ( light < 0 ) {
			light = gameRenderWorld->AddLightDef( &source );
		} else {
			gameRenderWorld->UpdateLightDef( light, &source );
		}
	}

	const idMaterial *icon	   = NULL;
	const idMaterial *shell	   = NULL;
	bool			  holocron = false;
	float			  pitch	   = 0;

private:
	static void Submit( qhandle_t &handle, const renderEntity_t &image ) {
		if ( handle < 0 ) {
			handle = gameRenderWorld->AddEntityDef( &image );
		} else {
			gameRenderWorld->UpdateEntityDef( handle, &image );
		}
	}

	const idMaterial *glow = NULL;
	qhandle_t		  handles[ 15 ];
	qhandle_t		  light = -1;
};
