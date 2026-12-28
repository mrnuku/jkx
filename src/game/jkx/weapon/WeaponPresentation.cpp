// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "WeaponPresentation.h"
#include "WeaponMedia.h"
#include "ViewWeapon.h"
#include "../mp/Player.h"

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
	const char *materialName   = jkx::ChargeMaterial( weapon );
	int			fullChargeTime = 1000;
	idVec3		fallbackColor( 0.85f, 0.65f, 0.10f );
	if ( weapon == jkx::weapon_t::WP_DEMP2 ) {
		fallbackColor.Set( 0.60f, 0.60f, 1.0f );
	} else if ( weapon == jkx::weapon_t::WP_BOWCASTER ) {
		fullChargeTime = 800;
		fallbackColor.Set( 0.10f, 0.80f, 0.10f );
	}
	if ( !materialName || start < 0 || actor.health <= 0 || actor.IsHidden( ) || g_perfTest_weaponNoFX.GetBool( ) ) {
		ClearChargePresentation( );
		return;
	}
	idVec4 flashColor;
	if ( definition.GetVec4( "flashColor", "0 0 0 0", flashColor ) && flashColor.ToVec3( ).LengthSqr( ) > 0.0f ) {
		fallbackColor = flashColor.ToVec3( );
	}
	PresentChargeLight( actor, origin, viewID, start, fullChargeTime, fallbackColor );
	const float progress = idMath::ClampFloat( 0.0f, 1.0f, MS2SEC( gameLocal.time - start ) );
	idRandom	   random( gameLocal.time ^ actor.entityNumber );
	const float	   size	  = jkx::ChargeDiameter( progress, random.RandomFloat( ), weapon == jkx::weapon_t::WP_DEMP2 );
	renderEntity_t sprite = { };
	sprite.entityNum	  = actor.entityNumber;
	sprite.origin		  = origin;
	sprite.axis =
		idAngles( 0.0f, 0.0f, 360.0f * random.RandomFloat( ) ).ToMat3( ) * ( view ? view->viewaxis : actor.viewAxis );

	// Campaign CG_Player also shakes the third-person camera. An arena
	// world muzzle can belong to a remote shooter and never shakes us.
	if ( gameLocal.GetLocalPlayer( ) == &actor && ( viewID || !gameLocal.isMultiplayer ) &&
		 g_viewKick.GetFloat( ) > 0.0f ) {
		idPlayer &player = static_cast<idPlayer &>( actor );
		if ( !player.IsVRHandAiming( ) && gameLocal.time >= start ) {
			const float shake = jkx::ChargeShake( gameLocal.isMultiplayer, gameLocal.time - start );
			player.playerView.StartCameraShake( shake * g_viewKick.GetFloat( ), 100 );
		}
	}
	sprite.hModel		= renderModelManager->FindModel( "_sprite" );
	sprite.customShader = declManager->FindMaterial( materialName, false );
	if ( !sprite.customShader || sprite.customShader->TestMaterialFlag( MF_DEFAULTED ) ) {
		if ( chargeSprite != -1 ) {
			gameRenderWorld->FreeEntityDef( chargeSprite );
			chargeSprite = -1;
		}
		return;
	}
	sprite.noShadow				   = true;
	sprite.weaponDepthHackInViewID = viewID;
	sprite.bounds				   = idBounds( vec3_origin ).Expand( size );
	// FX_USE_ALPHA leaves the additive front flash white. Only alpha is 0.7.
	sprite.shaderParms[ SHADERPARM_RED ]		   = 1.0f;
	sprite.shaderParms[ SHADERPARM_GREEN ]		   = 1.0f;
	sprite.shaderParms[ SHADERPARM_BLUE ]		   = 1.0f;
	sprite.shaderParms[ SHADERPARM_ALPHA ]		   = 0.7f;
	sprite.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = size;
	sprite.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = size;
	if ( chargeSprite == -1 ) {
		chargeSprite = gameRenderWorld->AddEntityDef( &sprite );
		if ( jkx::LogEnabled( d_weapon, 2 ) ) {
			gameLocal.Printf( "WEAPON_CHARGE actor=%s weapon=%s origin=%s\n", actor.GetName( ),
							  jkxWeaponFire::DefinitionName( weapon ), origin.ToString( ) );
		}

	} else {
		gameRenderWorld->UpdateEntityDef( chargeSprite, &sprite );
	}
}

// The native converter slices the hand MD3 into idle 0, fire 1..6,
// putaway 6..10 and raise 11..14. Only change the rendered frame. The
// command and rvWeapon::AnimDone still own when the weapon becomes ready.
void jkxWeaponPresentation::PresentHand( idPlayer &actor, idAnimator &hand, bool ready, int raiseEnd ) {
	if ( !ready && raiseEnd < 0 ) {
		holster = { };
		return;
	}
	// Exact clip lookup avoids consuming combat RNG on presentation frames.
	const idDeclModelDef *model = hand.ModelDef( );
	if ( !model ) {
		return;
	}
	const int idle	= model->GetSpecificAnim( "idle" );
	const int fire	= model->GetSpecificAnim( "fire" );
	const int drop	= model->GetSpecificAnim( "putaway" );
	const int raise = model->GetSpecificAnim( "raise" );
	if ( !fire || !drop || !raise || hand.NumFrames( fire ) != 6 || hand.NumFrames( drop ) != 5 ||
		 hand.NumFrames( raise ) != 4 ) {
		return;
	}
	const bool			 arena = gameLocal.isMultiplayer;
	const int			 now   = gameLocal.time;
	jkx::handFramePair_t pose  = { };
	frameBlend_t		 frame = { };
	frame.frontlerp			   = 1.0f;
	if ( arena && actor.IsType( jkxMultiplayerPlayer::Type ) ) {
		const bool busy	   = static_cast<jkxMultiplayerPlayer &>( actor ).WeaponHandBusyMP( );
		const int  lowered = holster.Update( now, busy );
		if ( lowered ) {
			pose = { drop, lowered - 6, drop, lowered - 6 };
		} else if ( raiseEnd >= 0 ) {
			// MP starts one frame earlier, at the end of putaway.
			const int elapsed = Max( 0, now - ( raiseEnd - hand.AnimLength( raise ) ) );
			hand.GetAnim( raise )->MD5Anim( 0 )->ConvertTimeToFrame( elapsed, 1, frame );
			pose = jkx::RaiseHandPair( drop, raise, frame.frame1, frame.frame2 );
		}
	}
	const int shot = actor.spawnArgs.GetInt( "body_shot_time", "-1" );
	if ( !pose.firstClip && ready && shot >= 0 && shot == actor.spawnArgs.GetInt( "body_pose_shot", "-1" ) &&
		 actor.GetCurrentWeapon( ) == actor.spawnArgs.GetInt( "body_shot_weapon", "-1" ) ) {
		const idAnimBlend *torso = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( torso && torso->Anim( ) && torso->GetCycleCount( ) > 0 ) {
			const char *name	= torso->AnimFullName( );
			const int	attack	= !idStr::Icmpn( name, "BOTH_ATTACK", 11 ) ? atoi( name + 11 ) : 0;
			const bool	thermal = !idStr::Icmp( name, "BOTH_THERMAL_THROW" );
			if ( jkx::HandAttack( arena, actor.GetGameTitle( ) == jkx::GAME_JK3, attack, thermal ) ) {
				torso->Anim( )->MD5Anim( 0 )->ConvertTimeToFrame( torso->AnimTime( now ), 1, frame );
				// ConvertTimeToFrame includes the next index even at an
				// exact sample, where Raven's ceil and floor are identical.
				const int second = frame.backlerp > 0.0f ? frame.frame2 : frame.frame1;
				if ( frame.frame1 < 6 || second < 6 ) {
					pose = jkx::AttackHandPair( arena, idle, fire, frame.frame1, second );
				}
			}
		}
	}
	if ( pose.firstClip && pose.secondClip ) {
		frame.frame1 = pose.firstFrame;
		frame.frame2 = pose.secondFrame;
		hand.SetFramePair( ANIMCHANNEL_ALL, pose.firstClip, pose.secondClip, frame );
	} else if ( ready ) {
		const idAnimBlend *current = hand.CurrentAnim( ANIMCHANNEL_ALL );
		// A saved fixed frame can outlive the transient hand state.
		const int held = current->AnimNum( );
		if ( idle && ( held == fire || held == drop || held == raise ) && current->GetEndTime( ) < 0 ) {
			hand.CycleAnim( ANIMCHANNEL_ALL, idle, now, 0 );
		}
	}
}

static void PlayMuzzleSoundSP( const idSoundShader *sound, const idVec3 &origin ) {
	if ( !sound || !gameLocal.isNewFrame ) {
		return;
	}
	idSoundWorld   *world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	idSoundEmitter *pulse = world ? world->AllocSoundEmitter( ) : NULL;
	if ( pulse ) {
		// CFxScheduler::CreateEffect plays CHAN_AUTO at the selected
		// muzzle. A follow-up shot must not drag or interrupt this one.
		soundShaderParms_t parms = { };
		parms.minDistance		 = 256.0f;
		parms.maxDistance		 = 1506.0f;
		pulse->UpdateEmitter( origin, 0, &parms );
		pulse->StartSound( sound, SND_CHANNEL_ANY, gameLocal.random.RandomFloat( ) );
		pulse->Free( false );
	}
}

void jkxWeaponPresentation::Fired( idActor &actor, const idDict &definition, bool alternate, const idVec3 &origin,
								   const idMat3 &axis, int viewID ) {
	if ( gameLocal.isNewFrame && gameLocal.isMultiplayer && actor.GetGameTitle( ) == jkx::GAME_JK2 &&
		 gameLocal.GetLocalPlayer( ) == &actor && g_viewKick.GetFloat( ) > 0.0f ) {
		idPlayer				   &player = static_cast<idPlayer &>( actor );
		const jkx::weapon_t			weapon = jkxWeaponFire::FromClass( definition.GetString( "weaponclass" ) );
		const int					held   = chargeStart >= 0 ? gameLocal.time - chargeStart : 0;
		idRandom					random( gameLocal.time ^ actor.entityNumber );
		const jkx::dischargeShake_t shake =
			jkx::DischargeShakeJK2MP( weapon, alternate, held, random.RandomInt( 2 ) != 0 );
		if ( shake.duration && !player.IsVRHandAiming( ) ) {
			player.playerView.StartCameraShake( shake.amplitude * g_viewKick.GetFloat( ), shake.duration );
		}
	}
	ClearChargePresentation( );
	// Arena replicas consume the torso clip but do not execute the
	// NPC's fire command. Send sound in its instance and flash in PVS.
	const bool arenaNPC =
		gameLocal.isServer && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && actor.IsType( idAI::Type );
	const char *sound = definition.GetString( alternate ? "snd_alt_fire" : "snd_fire" );
	if ( sound[ 0 ] == '\0' ) {
		sound = definition.GetString( "snd_fire" );
	}
	if ( sound[ 0 ] != '\0' ) {
		const idSoundShader *shader = declManager->FindSound( sound, false );
		if ( jkx::WorldMuzzleSound( gameLocal.isMultiplayer, actor.IsType( idAI::Type ) ) ) {
			PlayMuzzleSoundSP( shader, origin );
		} else {
			actor.StartSoundShader( shader, SND_CHANNEL_WEAPON, 0, arenaNPC, NULL );
		}
	}
	const char *effect = definition.GetString( alternate ? "fx_altmuzzleflash" : "fx_muzzleflash" );
	if ( effect[ 0 ] == '\0' ) {
		effect = definition.GetString( "fx_muzzleflash" );
	}
	if ( jkx::LogEnabled( d_weapon, 2 ) ) {
		gameLocal.Printf( "WEAPON_CUE actor=%s weapon=%s alt=%d sound=%s effect=%s\n", actor.GetName( ),
						  definition.GetString( "classname" ), int( alternate ), sound, effect );
	}
	if ( g_perfTest_weaponNoFX.GetBool( ) ||
		 jkxWeaponFire::FromClass( definition.GetString( "weaponclass" ) ) == jkx::weapon_t::WP_STUN_BATON ) {
		return;
	}
	if ( effect[ 0 ] != '\0' ) {
		gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, effect, false ), origin, axis, false, vec3_origin,
							  arenaNPC );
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
