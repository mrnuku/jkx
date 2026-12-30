// RAVEN BEGIN
// bdube: note that this file is no longer merged with Doom3 updates
//
// MERGE_DATE 07/07/2004

#include "../idlib/precompiled.h"
#pragma hdrstop

#include "Game_local.h"
#include "jkx/weapon/SaberClash.h"
#include "jkx/entity/Weather.h"
#include "jkx/entity/PortalPolicy.h"
#include "../renderer/RangedFog.h"
#include "jkx/jk3sp/script/Campaign.h"
#include "jkx/hud/ClassicHud.h"
#include "jkx/hud/MenuCursor.h"
#include "jkx/sp/hud/Overlay.h"
#include "jkx/mp/hud/ClassicHud.h"
#include "jkx/mp/hud/Overlay.h"
#include "jkx/sp/camera/PanelTurret.h"
#include "jkx/sp/camera/SecurityViewCamera.h"
#include "jkx/sp/camera/Motion.h"
#include "jkx/sp/camera/Display.inl"
#include "jkx/weapon/ForcePresentation.h"
#include "jkx/force/Speed.h"
#include "jkx/force/Powers.h"
#include "jkx/gamesys/ViewOverlay.h"
#include "jkx/mp/Player.h"
#include "jkx/jk3mp/entity/ShakePolicy.h"
#include "jkx/gamesys/ViewFeedback.h"
#include "jkx/gamesys/DamageView.h"
#include "jkx/common/gamesys/EffectFlash.inl"
#include "gamesys/ScriptedDepthOfField.h"
#include "gamesys/CinematicDepthOfField.h"
#include "VRWristDisplay.h"
#include "gamesys/RetainedViewEffects.inl"
#include "gamesys/CinematicDepthOfField.inl"
#include "gamesys/Subtitles.inl"
#include "jkx/weapon/Weapon.h"
#include "jkx/gamesys/Optics.h"
#include "jkx/gamesys/LightAmpGoggles.inl"
#include "gamesys/CinematicSkipView.inl"
#include "awakening/M01Feedback.inl"

#if defined(_XENON) && (defined(_PROFILE) || defined(_DEBUG))
#include "../sys/xenon/ProfilingSupport.h"
#endif

static idCVar cg_debugHealthBars( "cg_debugHealthBars", "0", CVAR_GAME | CVAR_CHEAT | CVAR_INTEGER,
								  "Show health bars on nearby Academy campaign actors" );

void idPlayerView::ShowSecretNotice( ) {
	if ( jkx::CenterPrintSP( "#str_981153" ) ) {
		return;
	}
	targetNotice.Clear( );
	checkpointNotice	= false;
	campaignNoticeUntil = gameLocal.time + 3000;
}

void idPlayerView::ShowCheckpointNotice( ) {
	if ( jkx::CenterPrintSP( "#str_107656" ) ) {
		return;
	}
	targetNotice.Clear( );
	checkpointNotice	= true;
	campaignNoticeUntil = gameLocal.time + 3000;
}

void idPlayerView::ShowTargetNotice( const char *text ) {
	targetNotice		= text;
	campaignNoticeUntil = gameLocal.time + 3000;
}

void idPlayerView::DrawCampaignNotice( ) const {
	if ( campaignNoticeUntil <= gameLocal.time ) {
		return;
	}
	const char		 *text		  = targetNotice.IsEmpty( )
										? common->GetLocalizedString( checkpointNotice ? "#str_107656" : "#str_981153" )
										: targetNotice.c_str( );
	const idMaterial *font		  = declManager->FindMaterial( "fonts/english/bigchars" );
	const int		  width		  = int( strlen( text ) ) * BIGCHAR_WIDTH;
	const bool		  useViewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( true );
	// CG_CenterPrint centers the secret line on the quarter-screen mark.
	const bool secret = targetNotice.IsEmpty( ) && !checkpointNotice;
	const int  y	  = SCREEN_HEIGHT / 4 - ( secret ? BIGCHAR_HEIGHT / 2 : 0 );
	idVec4	   color  = colorWhite;
	if ( gameLocal.isMultiplayer && gameLocal.gameTitle != jkx::TITLE_UNSET ) {
		color.w = jkx::FadeColor( campaignNoticeUntil, gameLocal.time );
	}
	renderSystem->DrawBigStringExt( ( SCREEN_WIDTH - width ) / 2, y, text, color, true, font );
	renderSystem->SetUseUIViewportFor2D( useViewport );
}

const int IMPULSE_DELAY = 150;
static idCVar ui_retainedPauseCache( "ui_retainedPauseCache", "1", CVAR_GUI | CVAR_BOOL | CVAR_NOCHEAT,
	"reuse the paused single-player scene while keeping HUD and menu presentation live" );

/*
======================
GetAspectCorrectScreenRect
======================
*/
static void GetAspectCorrectScreenRect( float &x, float &y, float &w, float &h ) {
	const float baseAspect = ( float )SCREEN_WIDTH / ( float )SCREEN_HEIGHT;
	const float currentAspect = idMath::ClampFloat( 0.1f, 10.0f, gameLocal.GetScreenAspectRatio() );

	if ( currentAspect >= baseAspect ) {
		w = SCREEN_HEIGHT * currentAspect;
		h = SCREEN_HEIGHT;
		x = ( SCREEN_WIDTH - w ) * 0.5f;
		y = 0.0f;
	} else {
		w = SCREEN_WIDTH;
		h = SCREEN_WIDTH / currentAspect;
		x = 0.0f;
		y = ( SCREEN_HEIGHT - h ) * 0.5f;
	}
}

/*
======================
DrawAspectCorrectFullscreenMaterial
======================
*/
static void DrawAspectCorrectFullscreenMaterial( const idMaterial *material ) {
	float x;
	float y;
	float w;
	float h;

	if ( material == NULL ) {
		return;
	}

	GetAspectCorrectScreenRect( x, y, w, h );
	renderSystem->DrawStretchPic( x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, material );
}
/*
==============
idPlayerView::idPlayerView
==============
*/
idPlayerView::idPlayerView() {
	memset( screenBlobs, 0, sizeof( screenBlobs ) );
	memset( &view, 0, sizeof( view ) );
	player = NULL;
	dvMaterial = NULL;
	dvMaterialBlend = NULL;
	tunnelMaterial = NULL;
	armorMaterial = NULL;
	bloodSprayMaterial = NULL;
	bfgVision = false;
	dvFinishTime = 0;
	tvFinishTime = 0;
	tvStartTime = 0;
	kickFinishTime = 0;
	kickAngles.Zero();
	lastDamageTime = 0.0f;
	fadeTime = 0;
	fadeRate = 0.0;
	fadeFromColor.Zero();
	fadeToColor.Zero();
	fadeColor.Zero();

	ClearEffects();

	dvScale = 1.0f;
	shakeScale = 1.0f;
	tvScale = 1.0f;

// openQ4 BEGIN
	liquidViewAmount = 0.0f;
	liquidWashAmount = 0.0f;
	liquidViewContents = 0;
	liquidViewLastTime = -1;
	vrComfort = 0.0f;
	vrComfortYaw = 0.0f;
	vrComfortTime = 0;
// openQ4 END
}

/*
==============
idPlayerView::Save
==============
*/
void idPlayerView::Save( idSaveGame *savefile ) const {
	int i;
	const screenBlob_t *blob;

	blob = &screenBlobs[ 0 ];
	for( i = 0; i < MAX_SCREEN_BLOBS; i++, blob++ ) {
		savefile->WriteMaterial( blob->material );
		savefile->WriteFloat( blob->x );
		savefile->WriteFloat( blob->y );
		savefile->WriteFloat( blob->w );
		savefile->WriteFloat( blob->h );
		savefile->WriteFloat( blob->s1 );
		savefile->WriteFloat( blob->t1 );
		savefile->WriteFloat( blob->s2 );
		savefile->WriteFloat( blob->t2 );
		savefile->WriteInt( blob->finishTime );
		savefile->WriteInt( blob->startFadeTime );
		savefile->WriteFloat( blob->driftAmount );
	}

	savefile->WriteInt( dvFinishTime );
	savefile->WriteMaterial( dvMaterial );

	savefile->WriteMaterial( dvMaterialBlend );	// cnicholson: Added unsaved var

	savefile->WriteFloat ( dvScale );

	savefile->WriteInt( kickFinishTime );
	savefile->WriteAngles( kickAngles );

	savefile->WriteBool( bfgVision );

	savefile->WriteMaterial( tunnelMaterial );
	savefile->WriteMaterial( armorMaterial );

	savefile->WriteMaterial( bloodSprayMaterial );

	savefile->WriteFloat( lastDamageTime );

	savefile->WriteFloat( shakeFinishTime );
	savefile->WriteFloat( shakeScale );
	savefile->WriteFloat( tvScale );
	savefile->WriteInt( tvFinishTime );
	savefile->WriteInt( tvStartTime );

	savefile->WriteVec4( fadeColor );
	savefile->WriteVec4( fadeToColor );
	savefile->WriteVec4( fadeFromColor );
	savefile->WriteFloat( fadeRate );
	savefile->WriteInt( fadeTime );

	savefile->WriteObject( player );
	savefile->WriteRenderView( view );
}

/*
==============
idPlayerView::Restore
==============
*/
void idPlayerView::Restore( idRestoreGame *savefile ) {
	dissolve = { };
	effectFlashes.Clear( );
	jkx::ClearBladeClash( );
	ClearShieldHits( );
	pauseSceneValid = false;
	ResetRetainedViewEffects();
	CinematicDepthOfField::Reset();
	int i;
	screenBlob_t *blob;

	blob = &screenBlobs[ 0 ];
	for( i = 0; i < MAX_SCREEN_BLOBS; i++, blob++ ) {
		savefile->ReadMaterial( blob->material );
		savefile->ReadFloat( blob->x );
		savefile->ReadFloat( blob->y );
		savefile->ReadFloat( blob->w );
		savefile->ReadFloat( blob->h );
		savefile->ReadFloat( blob->s1 );
		savefile->ReadFloat( blob->t1 );
		savefile->ReadFloat( blob->s2 );
		savefile->ReadFloat( blob->t2 );
		savefile->ReadInt( blob->finishTime );
		savefile->ReadInt( blob->startFadeTime );
		savefile->ReadFloat( blob->driftAmount );
	}

	savefile->ReadInt( dvFinishTime );
	savefile->ReadMaterial( dvMaterial );

	savefile->ReadMaterial( dvMaterialBlend );	// cnicholson: Added unrestored var

	savefile->ReadFloat( dvScale );

	damageKickStart = -1;
	damageBlobStart = -1;
	savefile->ReadInt( kickFinishTime );
	savefile->ReadAngles( kickAngles );			

	savefile->ReadBool( bfgVision );

	savefile->ReadMaterial( tunnelMaterial );
	savefile->ReadMaterial( armorMaterial );

	savefile->ReadMaterial( bloodSprayMaterial );

	savefile->ReadFloat( lastDamageTime );

	savefile->ReadFloat( shakeFinishTime );
	savefile->ReadFloat( shakeScale );
	savefile->ReadFloat( tvScale );
	savefile->ReadInt( tvFinishTime );
	savefile->ReadInt ( tvStartTime );

	savefile->ReadVec4( fadeColor );
	savefile->ReadVec4( fadeToColor );
	savefile->ReadVec4( fadeFromColor );
	savefile->ReadFloat( fadeRate );
	savefile->ReadInt( fadeTime );

	savefile->ReadObject( player );
	savefile->ReadRenderView( view );
}

/*
==============
idPlayerView::SetPlayerEntity
==============
*/
void idPlayerView::SetPlayerEntity( idPlayer *playerEnt ) {
	dissolve		= { };
	pauseSceneValid = false;
	player = playerEnt;

	const idDict* dict = NULL;
	if( !playerEnt ) {
		return;
	}

	const char *playerViewDef = playerEnt->spawnArgs.GetString( "def_playerView" );
	dict = gameLocal.FindEntityDefDict( playerViewDef, false );
	if ( !dict ) {
		dict = gameLocal.FindEntityDefDict( "playerView_marine", false );
	}

	if( dict ) {
		dvMaterial = declManager->FindMaterial( dict->GetString("mtr_doubleVision") );
		dvMaterialBlend = declManager->FindMaterial( dict->GetString("mtr_doubleVisionBlend") );
		tunnelMaterial = declManager->FindMaterial( dict->GetString("mtr_tunnel") );
		armorMaterial = declManager->FindMaterial( dict->GetString("mtr_armourEffect") );
		bloodSprayMaterial = declManager->FindMaterial( dict->GetString("mtr_bloodspray") );
	}
}

/*
==============
idPlayerView::ClearEffects
==============
*/
void idPlayerView::ClearEffects() {
	dissolve	 = { };
	campaignTint = { };
	effectFlashes.Clear( );
	jkx::ClearBladeClash( );
	ClearShieldHits( );
	campaignNoticeUntil	 = 0;
	pauseSceneValid = false;
	ResetRetainedViewEffects();
	CinematicDepthOfField::Reset();
	lastDamageTime = MS2SEC( gameLocal.time - 99999 );

	dvFinishTime = ( gameLocal.time - 99999 );
	tvFinishTime = ( gameLocal.time - 99999 );
	tvStartTime = ( gameLocal.time - 99999 );
	damageKickStart = -1;
	damageBlobStart = -1;
	kickFinishTime = ( gameLocal.time - 99999 );
	shakeFinishTime = gameLocal.time;
	if ( player != NULL ) {
		player->spawnArgs.Delete( "camera_shake_duration" );
	}

	for ( int i = 0 ; i < MAX_SCREEN_BLOBS ; i++ ) {
		screenBlobs[i].finishTime = gameLocal.time;
	}

	fadeTime = 0;
	bfgVision = false;
	liquidViewLastTime = -1;
}

/*
==============
idPlayerView::GetScreenBlob
==============
*/
screenBlob_t *idPlayerView::GetScreenBlob() {
	screenBlob_t	*oldest = &screenBlobs[0];

	for ( int i = 1 ; i < MAX_SCREEN_BLOBS ; i++ ) {
		if ( screenBlobs[i].finishTime < oldest->finishTime ) {
			oldest = &screenBlobs[i];
		}
	}
	return oldest;
}

#include "jkx/common/gamesys/DamageView.inl"

/*
==============
idPlayerView::DamageImpulse

LocalKickDir is the direction of force in the player's coordinate system,
which will determine the head kick direction
==============
*/
// RAVEN BEGIN
// jnewquist: Controller rumble
void idPlayerView::DamageImpulse( idVec3 localKickDir, const idDict *damageDef, int damage, const char *damageDefName ) {
	//
	// double vision effect
	//
	float tvTime = damageDef->GetFloat( "tv_time" );
	if ( tvTime ) {
		tvStartTime = gameLocal.time;
		tvFinishTime = gameLocal.time + tvTime;		
		damageDef->GetFloat ( "tv_scale", "1", tvScale );
	}

	const bool jediHit = player && player->GetGameTitle( ) != jkx::TITLE_UNSET;
	if ( lastDamageTime > 0.0f && SEC2MS( lastDamageTime ) + IMPULSE_DELAY > gameLocal.time ) {
		// keep shotgun from obliterating the view
		return;
	}

	//
	// double vision effect
	//
	float dvTime = damageDef->GetFloat( "dv_time" );
	if ( dvTime ) {
		dvFinishTime = gameLocal.time + (g_dvTime.GetFloat() * dvTime);
		damageDef->GetFloat ( "dv_scale", "1", dvScale );
	}

	//
	// head angle kick
	//
	const float	modifierScale = 0.25f;
	const float inverseModifier = ( 1.0f - modifierScale );

	float		modifier = idMath::ClampFloat( 0.0f, inverseModifier, damage / 100.0f * inverseModifier ) + modifierScale;
	float	kickTime = damageDef->GetFloat( "kick_time" );

	if ( !jediHit && kickTime ) {
		kickFinishTime = gameLocal.time + g_kickTime.GetFloat() * kickTime;

		// forward / back kick will pitch view
		kickAngles[0] = localKickDir[0];

		// side kick will yaw view
		kickAngles[1] = localKickDir[1]*0.5f;

		// up / down kick will pitch view
		kickAngles[0] += localKickDir[2];

		// roll will come from  side
		kickAngles[2] = localKickDir[1];

		float kickAmplitude = damageDef->GetFloat( "kick_amplitude" );
		if ( kickAmplitude ) {
			kickAngles *= kickAmplitude;
		}

		if ( modifier < kickAmplitude ) {
			modifier = kickAmplitude;
		}
	} else {
		kickTime = 500;
	}

	//
	// screen blob
	//
	bool meleeDamageDef = ( damageDef->FindKey( "snd_hit" ) != NULL ) || ( damageDef->FindKey( "snd_miss" ) != NULL );
	if ( !meleeDamageDef && damageDefName != NULL ) {
		meleeDamageDef = idStr::Icmpn( damageDefName, "melee_", 6 ) == 0;
	}

	const char *configuredBlobMaterial = damageDef->GetString( "mtr_blob" );
	if ( !configuredBlobMaterial[0] ) {
		configuredBlobMaterial = damageDef->GetString( "blob_material" );
	}
	const float configuredBlobX = damageDef->GetFloat( "blob_x" );
	const float configuredBlobY = damageDef->GetFloat( "blob_y" );
	const float configuredBlobOffsetX = damageDef->GetFloat( "blob_offset_x" );
	const float configuredBlobOffsetY = damageDef->GetFloat( "blob_offset_y" );
	const float configuredBlobWidth = damageDef->GetFloat( "blob_width" );
	const float configuredBlobHeight = damageDef->GetFloat( "blob_height" );
	const float configuredBlobSize = damageDef->GetFloat( "blob_size" );
	const bool hasBlobConfig = configuredBlobMaterial[0] ||
		( configuredBlobX != 0.0f ) || ( configuredBlobY != 0.0f ) ||
		( configuredBlobOffsetX != 0.0f ) || ( configuredBlobOffsetY != 0.0f ) ||
		( configuredBlobWidth > 0.0f ) || ( configuredBlobHeight > 0.0f ) ||
		( configuredBlobSize > 0.0f );

	float blobTime = damageDef->GetFloat( "blob_time" );
	bool synthesizedMeleeBlob = false;
	if ( blobTime <= 0.0f && meleeDamageDef && !hasBlobConfig ) {
		// Compatibility fallback for melee defs that never configured blob visuals.
		blobTime = 500.0f;
		synthesizedMeleeBlob = true;
	}

	if ( blobTime > 0.0f ) {
		screenBlob_t	*blob = GetScreenBlob();
		blob->startFadeTime = gameLocal.time;
		blob->finishTime = gameLocal.time + blobTime * g_blobTime.GetFloat();

		const char *materialName = configuredBlobMaterial;

		const idMaterial *blobMaterial = NULL;
		if ( materialName[0] ) {
			blobMaterial = declManager->FindMaterial( materialName, false );
			if ( blobMaterial == NULL && strchr( materialName, '/' ) == NULL && strchr( materialName, '\\' ) == NULL ) {
				const idStr materialPath = va( "textures/decals/%s", materialName );
				blobMaterial = declManager->FindMaterial( materialPath, false );
			}
		}
		if ( blobMaterial == NULL ) {
			if ( synthesizedMeleeBlob && bloodSprayMaterial != NULL ) {
				blobMaterial = bloodSprayMaterial;
			} else {
				blobMaterial = declManager->FindMaterial( "textures/decals/genericdamage" );
			}
		}
		blob->material = blobMaterial;

		float blobX = configuredBlobX;
		if ( blobX == 0.0f ) {
			blobX = configuredBlobOffsetX;
		}
		blob->x = blobX;
		blob->x += ( gameLocal.random.RandomInt()&63 ) - 32;
		float blobY = configuredBlobY;
		if ( blobY == 0.0f ) {
			blobY = configuredBlobOffsetY;
		}
		blob->y = blobY;
		blob->y += ( gameLocal.random.RandomInt()&63 ) - 32;

		float blobWidth = configuredBlobWidth;
		float blobHeight = configuredBlobHeight;
		if ( blobWidth <= 0.0f || blobHeight <= 0.0f ) {
			if ( configuredBlobSize > 0.0f ) {
				if ( blobWidth <= 0.0f ) {
					blobWidth = configuredBlobSize;
				}
				if ( blobHeight <= 0.0f ) {
					blobHeight = configuredBlobSize;
				}
			}
		}
		if ( blobWidth <= 0.0f || blobHeight <= 0.0f ) {
			if ( synthesizedMeleeBlob && bloodSprayMaterial != NULL ) {
				blobWidth = 600.0f;
				blobHeight = 480.0f;
			} else {
				blobWidth = 400.0f;
				blobHeight = 400.0f;
			}
		}
		
		float scale = ( 256 + ( ( gameLocal.random.RandomInt()&63 ) - 32 ) ) / 256.0f;
		blob->w = blobWidth * g_blobSize.GetFloat() * scale;
		blob->h = blobHeight * g_blobSize.GetFloat() * scale;
		blob->s1 = 0;
		blob->t1 = 0;
		blob->s2 = 1;
		blob->t2 = 1;
	}

	//
	// save lastDamageTime for tunnel vision accentuation
	//
	lastDamageTime = MS2SEC( gameLocal.time );
}
// RAVEN END

/*
==================
idPlayerView::AddBloodSpray

If we need a more generic way to add blobs then we can do that
but having it localized here lets the material be pre-looked up etc.
==================
*/
void idPlayerView::AddBloodSpray( float duration ) {
	// openQ4: single player draws no blood spray
	if ( !gameLocal.isMultiplayer ) {
		return;
	}
	if ( duration <= 0 || bloodSprayMaterial == NULL || g_skipViewEffects.GetBool() ) {
		return;
	}
	// visit this for chainsaw
	screenBlob_t *blob = GetScreenBlob();
	blob->startFadeTime = gameLocal.time;
	blob->finishTime = gameLocal.time + ( duration * 1000 );
	blob->material = bloodSprayMaterial;
	blob->x = ( gameLocal.random.RandomInt() & 63 ) - 32;
	blob->y = ( gameLocal.random.RandomInt() & 63 ) - 32;
	blob->driftAmount = 0.5f + gameLocal.random.CRandomFloat() * 0.5;
	float scale = ( 256 + ( ( gameLocal.random.RandomInt()&63 ) - 32 ) ) / 256.0f;
	blob->w = 600 * g_blobSize.GetFloat() * scale;
	blob->h = 480 * g_blobSize.GetFloat() * scale;
	float s1 = 0.0f;
	float t1 = 0.0f;
	float s2 = 1.0f;
	float t2 = 1.0f;
	if ( blob->driftAmount < 0.6 ) {
		s1 = 1.0f;
		s2 = 0.0f;
	} else if ( blob->driftAmount < 0.75 ) {
		t1 = 1.0f;
		t2 = 0.0f;
	} else if ( blob->driftAmount < 0.85 ) {
		s1 = 1.0f;
		s2 = 0.0f;
		t1 = 1.0f;
		t2 = 0.0f;
	}
	blob->s1 = s1;
	blob->t1 = t1;
	blob->s2 = s2;
	blob->t2 = t2;
}

/*
==================
FiringFeedbackScale

openQ4 (#234): g_viewKick scales the kick and shake a shot gives the camera.
Weapons fire along the camera, so shots still go where the crosshair points.
A multiplayer server keeps the full kick for its remote players; each client
chooses what its own view shows.
==================
*/
static float FiringFeedbackScale( const idPlayer *player ) {
	if ( gameLocal.isMultiplayer && player != gameLocal.GetLocalPlayer() ) {
		return 1.0f;
	}
	return idMath::ClampFloat( 0.0f, 1.0f, g_viewKick.GetFloat() );
}

/*
==================
ScreenShakeScale

openQ4 (#234): g_screenShake scales the shake from explosions, machinery,
sounds and vehicles, which the firing kick setting leaves alone.
==================
*/
static float ScreenShakeScale( void ) {
	return idMath::ClampFloat( 0.0f, 1.0f, g_screenShake.GetFloat() );
}

/*
==================
idPlayerView::SetShakeParms
==================
*/
void idPlayerView::SetShakeParms( float time, float scale, bool fromFiring ) {
	const float playerScale = fromFiring ? FiringFeedbackScale( player ) : ScreenShakeScale();
	// turned off, the request is dropped so it cannot cut short a shake already running
	if ( playerScale <= 0.0f ) {
		return;
	}
	shakeFinishTime = SEC2MS( time );
	shakeScale = scale * playerScale;
}

/*
==================
idPlayerView::WeaponFireFeedback

Called when a weapon fires, generates head twitches, etc
==================
*/
void idPlayerView::WeaponFireFeedback( const idDict *weaponDef ) {
	int		recoilTime;

	if ( gameLocal.isMultiplayer && player && player->GetGameTitle( ) == jkx::GAME_JK3 &&
		 player->IsType( jkxMultiplayerPlayer::Type ) ) {
		const char *type = weaponDef->GetString( "weaponclass" );
		if ( !idStr::Icmp( type, "jkxWeaponRocket" ) || !idStr::Icmp( type, "jkxWeaponConcussion" ) ) {
			// Raven's first-person kick covers both fire modes. Use a cosmetic
			// draw so a prediction correction never advances the combat RNG.
			if ( gameLocal.isNewFrame && player->IsLocalClient( ) && !pm_thirdPerson.GetBool( ) ) {
				idRandom random( gameLocal.time ^ player->entityNumber );
				static_cast<jkxMultiplayerPlayer *>( player )->viewRecoil.Fire(
					gameLocal.time, ( -10.0f - 5.0f * random.RandomFloat( ) ) * FiringFeedbackScale( player ) );
			}
			return;
		}
	}

	recoilTime = weaponDef->GetInt( "recoilTime" );
	const float kickScale = FiringFeedbackScale( player );
	// don't shorten a damage kick in progress; with the kick off a shot leaves it alone
	if ( recoilTime && kickScale > 0.0f && recoilTime > (kickFinishTime - gameLocal.time) ) {
		idAngles angles;
		weaponDef->GetAngles( "recoilAngles", "5 0 0", angles );
		kickAngles = angles * kickScale;
		int	finish = gameLocal.time + g_kickTime.GetFloat() * recoilTime;
		kickFinishTime = finish;
	}	

}

/*
===================
idPlayerView::CalculateShake
===================
*/
// RAVEN BEGIN
// jnewquist: Controller rumble
float idPlayerView::CalculateShake( idAngles &shakeAngleOffset ) const {
	idVec3	origin, matrix;

	float shakeVolume = soundSystem->CurrentShakeAmplitudeForPosition( SOUNDWORLD_GAME, gameLocal.time, player->firstPersonViewOrigin );
	//
	// shakeVolume should somehow be molded into an angle here
	// it should be thought of as being in the range 0.0 -> 1.0, although
	// since CurrentShakeAmplitudeForPosition() returns all the shake sounds
	// the player can hear, it can go over 1.0 too.
	//
	shakeAngleOffset[0] = gameLocal.random.CRandomFloat() * shakeVolume;
	shakeAngleOffset[1] = gameLocal.random.CRandomFloat() * shakeVolume;
	shakeAngleOffset[2] = gameLocal.random.CRandomFloat() * shakeVolume;
	// scaled after the draws, so the setting never moves the game's random sequence
	shakeAngleOffset *= ScreenShakeScale();

	return shakeVolume;
}
// RAVEN END

/*
===================
idPlayerView::AngleOffset

  kickVector, a world space direction that the attack should 
===================
*/
idAngles idPlayerView::AngleOffset() const {
	idAngles	ang;

	ang.Zero();

	if ( gameLocal.time < kickFinishTime ) {
		float offset = kickFinishTime - gameLocal.time;

		ang = kickAngles * offset * offset * g_kickAmplitude.GetFloat();

		for ( int i = 0 ; i < 3 ; i++ ) {
			if ( ang[i] > 70.0f ) {
				ang[i] = 70.0f;
			} else if ( ang[i] < -70.0f ) {
				ang[i] = -70.0f;
			}
		}
	}
	if ( damageKickStart >= 0 && !pm_thirdPerson.GetBool( ) ) {
		const float ratio = jkx::DamageDeflection( gameLocal.time - damageKickStart );
		ang.pitch += ratio * damagePitch;
		ang.roll += ratio * damageRoll;
	}
	if ( gameLocal.isMultiplayer && player && player->GetGameTitle( ) == jkx::GAME_JK3 &&
		 player->IsType( jkxMultiplayerPlayer::Type ) && player->IsLocalClient( ) && !pm_thirdPerson.GetBool( ) ) {
		ang.pitch += static_cast<const jkxMultiplayerPlayer *>( player )->viewRecoil.Pitch( gameLocal.time );
	}
	return ang;
}

/*
===================
idPlayerView::ShakeOffsets
===================
*/
// RAVEN BEGIN
// jnewquist: Controller rumble
void idPlayerView::ShakeOffsets( idVec3 &shakeOffset, idAngles &shakeAngleOffset, const idBounds bounds ) const {
	float shakeVolume = 0.0f;
	shakeOffset.Zero();
	shakeAngleOffset.Zero();

	if( gameLocal.isMultiplayer ) {
		return;
	}

	shakeVolume = CalculateShake( shakeAngleOffset );

	if( gameLocal.time < shakeFinishTime ) {
		float offset = ( shakeFinishTime - gameLocal.time ) * shakeScale * 0.001f;

		shakeOffset[0] = idMath::ClampFloat( bounds[0][0] - 1.0f, bounds[1][0] + 1.0f, rvRandom::flrand( -offset, offset ) );
		shakeOffset[1] = idMath::ClampFloat( bounds[0][1] - 1.0f, bounds[1][1] + 1.0f, rvRandom::flrand( -offset, offset ) );
		shakeOffset[2] = idMath::ClampFloat( bounds[0][2] - 1.0f, bounds[1][2] + 1.0f, rvRandom::flrand( -offset, offset ) );

		shakeAngleOffset[0] = idMath::ClampFloat( -70.0f, 70.0f, rvRandom::flrand( -offset, offset ) );
		shakeAngleOffset[1] = idMath::ClampFloat( -70.0f, 70.0f, rvRandom::flrand( -offset, offset ) );
		shakeAngleOffset[2] = idMath::ClampFloat( -70.0f, 70.0f, rvRandom::flrand( -offset, offset ) );
	}
}
// RAVEN END

#include "jkx/gamesys/ShieldImpact.inl"

/*
==================
idPlayerView::SingleView
==================
*/

static idCVar cg_viewsize( "cg_viewsize", "100", CVAR_GAME | CVAR_INTEGER | CVAR_ARCHIVE,
						   "Multiplayer scene size in percent", 30, 100 );

static void TileClearMP( const renderView_t &view ) {
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idMaterial *tile = declManager->FindMaterial( gameLocal.gameTitle == jkx::GAME_JK3 ? "jk3/classic/backtile"
																							 : "jk2/classic/backtile" );
	const float		  s	   = renderSystem->GetScreenWidth( ) / ( 64.0f * SCREEN_WIDTH );
	const float		  t	   = renderSystem->GetScreenHeight( ) / ( 64.0f * SCREEN_HEIGHT );
	// Keep the texture anchored at the screen origin across all four strips.
	const int right	 = view.x + view.width;
	const int bottom = view.y + view.height;
	renderSystem->SetColor( colorWhite );
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, view.y, 0, 0, SCREEN_WIDTH * s, view.y * t, tile );
	renderSystem->DrawStretchPic( 0, bottom, SCREEN_WIDTH, SCREEN_HEIGHT - bottom, 0, bottom * t, SCREEN_WIDTH * s,
								  SCREEN_HEIGHT * t, tile );
	renderSystem->DrawStretchPic( 0, view.y, view.x, view.height, 0, view.y * t, view.x * s, bottom * t, tile );
	renderSystem->DrawStretchPic( right, view.y, SCREEN_WIDTH - right, view.height, right * s, view.y * t,
								  SCREEN_WIDTH * s, bottom * t, tile );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void idPlayerView::SingleView( idUserInterface *hud, const renderView_t *view, int renderFlags ) {
	// normal rendering
	if ( !view ) {
		return;
	}

	const bool previousUIViewportMode = renderSystem->GetUseUIViewportFor2D();
	rvGameState *match					= gameLocal.isMultiplayer ? gameLocal.mpGame.GetGameState( ) : NULL;
	const bool	 intermission =
		match && ( match->GetMPGameState( ) == GAMEREVIEW || match->GetMPGameState( ) == NEXTGAME );
	const bool	 inset = match && !intermission && gameLocal.gameTitle != jkx::TITLE_UNSET &&
						 cg_viewsize.GetInteger( ) < 100 && !gameCameraRig.IsActive( );
	renderView_t sized;
	if ( inset ) {
		sized		 = *view;
		sized.width	 = jkx::ViewExtentMP( SCREEN_WIDTH, cg_viewsize.GetInteger( ) );
		sized.height = jkx::ViewExtentMP( SCREEN_HEIGHT, cg_viewsize.GetInteger( ) );
		sized.x		 = ( SCREEN_WIDTH - sized.width ) / 2;
		sized.y		 = ( SCREEN_HEIGHT - sized.height ) / 2;
		view		 = &sized;
	}

	if ( !( RF_GUI_ONLY & renderFlags ) && gameLocal.isClient && player &&
		 player->IsType( jkxMultiplayerPlayer::Type ) &&
		 static_cast<jkxMultiplayerPlayer *>( player )->HyperspaceMP( ) ) {
		// Both Raven renderers clear the world to RB_Hyperspace's timed
		// grey during predicted contact. Keep the normal HUD pass.
		const float shade = jkx::HyperspaceShadeMP( view->time );
		if ( cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
			gameLocal.Printf( "JKX_HYPERSPACE frame=%d origin=%s\n", gameLocal.framenum,
							  player->GetPhysics( )->GetOrigin( ).ToString( ) );
		}
		renderSystem->SetUseUIViewportFor2D( false );
		renderSystem->SetColor4( shade, shade, shade, 1 );
		renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
		renderSystem->SetColor4( 1, 1, 1, 1 );
		renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
	} else if ( !( RF_GUI_ONLY & renderFlags ) ) {
		idPresentationRendererScope rendererScope;
		// The wheel's scene focus is part of how this view renders. The scene
		// pass is often RF_NO_GUI, with the wheel drawn by a later GUI-only pass.
		renderViewDepthOfField_t sceneDof = ScriptedDepthOfField::Evaluate( view->vieworg, view->viewaxis );
		if ( sceneDof.amount > 0.001f ) {
			CinematicDepthOfField::NoteScriptedOverride();
		} else {
			sceneDof = CinematicDepthOfField::Evaluate( *view );
		}
		RequestViewDepthOfField( !pm_thirdPerson.GetBool() && !g_skipViewEffects.GetBool() && !gameCameraRig.IsActive(),
			*view, sceneDof );
		// jscott: portal sky rendering with KRABS
		jkxWeather::Present( *view );
		PresentShieldShell( );
		PresentGoggles( *view );
		idCamera		   *portalSky = gameLocal.GetPortalSky( );
		const renderView_t *sceneView = view;
		renderView_t		mainView;
		if ( portalSky && gameLocal.gameTitle == jkx::GAME_JK3 &&
			 !idStr::Icmp( portalSky->spawnArgs.GetString( "source_classname" ), "misc_skyportal" ) ) {
			// Raven sets RDF_DRAWSKYBOX only for the secondary view. Keep the
			// unmodified cube stage if the native PVS skipped the portal pass.
			mainView									 = *view;
			mainView.shaderParms[ jkx::SKY_PORTAL_PARM ] = -1.0f;
			sceneView									 = &mainView;
		}
		if ( gameLocal.gameTitle == jkx::GAME_JK3 ) {
			// Raven's RDF_ForceSightOn gates SURF_FORCESIGHT in the viewer's
			// scene, independently of the HUD lens and optional actor glows.
			if ( sceneView == view ) {
				mainView = *view;
			}
			bool sight = false;
			bool zoom  = false;
			if ( !gameLocal.isMultiplayer ) {
				zoom  = player->IsZoomed( ) || player->spawnArgs.GetBool( "binoculars_active" ) ||
						player->spawnArgs.GetBool( "goggles_active" );
				sight = jkx::ActiveRank( *player, jkx::campaignPower_t::Sight ) > 0;
			} else if ( player->IsType( jkxMultiplayerPlayer::Type ) ) {
				const jkxMultiplayerPlayer &viewer = static_cast<const jkxMultiplayerPlayer &>( *player );
				zoom = viewer.ScopeActive( ) || viewer.ForceGlowStateMP( ).usingBinoculars;
				const int					until  = viewer.ForceGlowStateMP( ).seeingUntil;
				sight							   = until && until >= viewer.ForceGlowTimeMP( );
			}
			// CG_DrawActiveFrame preserves the arena designer override during
			// zoom. The campaign restores linFogStart only when leaving zoom.
			if ( gameLocal.world ) {
				const idDict &args	= gameLocal.world->spawnArgs;
				const bool	  arena = gameLocal.isMultiplayer;
				const float	  start = args.GetFloat( arena ? "fogstart" : "linFogStart" );
				const float	  range = zoom && ( !arena || !start ) ? view->fov_x * 64.0f : -start;
				mainView.shaderParms[ openq4::FOG_RANGE_PARM ] = range;
				mainView.shaderParms[ openq4::FOG_END_PARM ] =
					!arena && range < 0.0f ? 0.0f : args.GetFloat( "distanceCull", arena ? "6000" : "12000" );
			}
			mainView.shaderParms[ 6 ] = sight ? 1.0f : 0.0f;
			sceneView				  = &mainView;
		}
		if ( gameLocal.isMultiplayer ) {
			if ( portalSky ) {
				renderView_t portalSkyView = *view;
				portalSkyView.shaderParms[ openq4::FOG_RANGE_PARM ] = sceneView->shaderParms[ openq4::FOG_RANGE_PARM ];
				portalSkyView.shaderParms[ openq4::FOG_END_PARM ]	= sceneView->shaderParms[ openq4::FOG_END_PARM ];
				portalSky->GetViewParms( &portalSkyView );
				gameRenderWorld->RenderScene( &portalSkyView, ( renderFlags & ( ~RF_PRIMARY_VIEW ) ) | RF_DEFER_COMMAND_SUBMIT | RF_PORTAL_SKY );
			}
			gameRenderWorld->RenderScene( sceneView, renderFlags | RF_PENUMBRA_MAP );
		} else {
			// single player renders through the game's scene targets and post-process chain
			gameLocal.RenderScene( sceneView, gameRenderWorld, portalSky, renderFlags );
		}
	}

	if ( RF_NO_GUI & renderFlags ) {
		renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
		return;
	}

	if ( !intermission && player && !g_skipViewEffects.GetBool( ) && view->viewID == player->entityNumber + 1 &&
		 ( !gameCameraRig.IsActive( ) || gameCameraRig.ShowsPlayerView( ) ) ) {
		DrawDamageBlob( *view );
	}
	if ( inset ) {
		TileClearMP( *view );
	}
	// CG_Draw2D leaves the returning HUD and zoom mask above the closing bars.
	const bool hide2D = jkxClassicHud::Hide2D( );
	if ( !hide2D ) {
		DrawCameraBarsSP( );
	}

	// draw screen blobs (a camera rig films the world without them). A rig's
	// stretch through a player's own eyes is that player's view, so with the
	// HUD on it keeps their HUD, as following them without a rig does.
	const bool rigHidesOverlay = gameCameraRig.IsActive() &&
		!( gameCameraRig.ShowsPlayerView() && g_showHud.GetBool() );
	// Hidden overlays still consume scheduled pulses and echoes. A camera
	// switch after the burst must not change its direction or restart it.
	for ( int i = effectFlashes.Num( ) - 1; i >= 0; --i ) {
		effectFlash_t &flash = effectFlashes[ i ];
		if ( flash.scale < 0.0f && jkx::StartScheduledFlash( gameLocal.time, flash.start, flash.end ) ) {
			flash.scale = EffectFlashScale( flash.point, *view );
		} else if ( gameLocal.time > flash.end ) {
			effectFlashes.RemoveIndex( i );
		}
	}
	if ( !hide2D && !g_skipViewEffects.GetBool( ) && !rigHidesOverlay ) {
		DrawEffectFlashes( *view );
		if ( !jkxClassicHud::ClassicHudActive( ) ) {
			jkx::DrawBladeClash( *view );
		}
	}

	const bool firstPersonEffects = !pm_thirdPerson.GetBool( ) && !g_skipViewEffects.GetBool( ) && !rigHidesOverlay;
	const bool thirdPersonHud =
		pm_thirdPerson.GetBool( ) && !g_skipViewEffects.GetBool( ) && !rigHidesOverlay && hud != NULL &&
		!gameLocal.inCinematic && gameLocal.GetCamera( ) == NULL && player->GetPrivateCameraView( ) == NULL &&
		gameLocal.world != NULL &&
		( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET || jkxClassicHud::MultiplayerActive( ) );

	// draw screen blobs
	if ( firstPersonEffects && !hide2D ) {
		// Soften the scene before damage indicators, HUD and wheel artwork.
		DrawRetainedViewEffects( true );
		if ( !gameLocal.isMultiplayer ) {
			renderSystem->SetUseUIViewportFor2D( false );

		}
		for ( int i = 0 ; i < MAX_SCREEN_BLOBS ; i++ ) {
			screenBlob_t	*blob = &screenBlobs[i];
			if ( blob->finishTime <= gameLocal.time ) {
				continue;
			}
			
			blob->y += blob->driftAmount;

			float	fade = (float)( blob->finishTime - gameLocal.time ) / ( blob->finishTime - blob->startFadeTime );
			if ( fade > 1.0f ) {
				fade = 1.0f;
			}
			if ( fade ) {
				renderSystem->SetColor4( 1,1,1,fade );
				renderSystem->DrawStretchPic( blob->x, blob->y, blob->w, blob->h,blob->s1, blob->t1, blob->s2, blob->t2, blob->material );
			}
		}

		// Render tunnel vision
		if ( gameLocal.time < tvFinishTime ) {
			renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, tvScale * ((float)(tvFinishTime - gameLocal.time) / (float)(tvFinishTime - tvStartTime)) );
			if ( gameLocal.isMultiplayer ) {
				DrawAspectCorrectFullscreenMaterial( tunnelMaterial );
			} else {
				renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, tunnelMaterial );
			}
		}

		// openQ4: damage numbers project against the view that was just
		// submitted, so they have to be drawn after the scene and before the
		// HUD proper takes the foreground
		if ( gameLocal.isMultiplayer ) {
			gameLocal.mpGame.damageNumbers.Draw( view );
			gameLocal.mpGame.scorePlums.Draw( view );
		}

/*
		// tunnel vision
		float	health = 0.0f;
		if ( g_testHealthVision.GetFloat() != 0.0f ) {
			health = g_testHealthVision.GetFloat();
		} else {
			health = player->health;
		}
		float alpha = health / 100.0f;
		if ( alpha < 0.0f ) {
			alpha = 0.0f;
		}
		if ( alpha > 1.0f ) {
			alpha = 1.0f;
		}

		if ( alpha < 1.0f  ) {
			renderSystem->SetColor4( ( player->health <= 0.0f ) ? MS2SEC( gameLocal.time ) : lastDamageTime, 1.0f, 1.0f, ( player->health <= 0.0f ) ? 0.0f : alpha );
			renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, tunnelMaterial );
		}
*/
	}

	idCamera *panel = player->GetPrivateCameraView( );
	// CG_RenderingFromMiscCamera only ends the 2D pass for misc_camera.
	// Panel turrets and remote droids continue past their view overlays.
	const bool campaignCamera = gameLocal.inCinematic || ( panel && panel->IsType( jkxSecurityViewCamera::Type ) );
	if ( !hide2D && panel && panel->IsType( jkxPanelTurret::Type ) && !jkx::HideCampaignStatus( ) &&
		 !gameLocal.inCinematic && !rigHidesOverlay && !g_skipViewEffects.GetBool( ) && g_showHud.GetBool( ) &&
		 jkxClassicHud::ClassicHudActive( ) ) {
		jkxClassicHud::DrawPanelTurret( *panel );
	}

	if ( !hide2D && !intermission && !g_skipViewEffects.GetBool( ) && !rigHidesOverlay && g_showHud.GetBool( ) &&
		 !gameLocal.inCinematic && !gameLocal.GetCamera( ) && !player->GetPrivateCameraView( ) ) {
		const bool thirdPerson = view->viewID != player->entityNumber + 1;
		if ( gameLocal.isMultiplayer && player->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( player )->DrawScreenTintsMP( thirdPerson );
		} else if ( jkx::AcademyForce( *player ) ) {
			campaignTint.Draw( gameLocal.time, thirdPerson, jkx::ActiveRank( *player, jkx::campaignPower_t::Rage ) > 0,
							   jkx::RageRecoveryActive( *player ),
							   jkx::ActiveRank( *player, jkx::campaignPower_t::Absorb ) > 0,
							   jkx::ActiveRank( *player, jkx::campaignPower_t::Protect ) > 0 );
		}
	}
	const bool classic	= jkxClassicHud::ClassicHudActive( );
	const bool campaign = classic && !gameLocal.isMultiplayer;
	// Datapad and result pages own their full presentation pass. DrawHUD
	// still supplies their artwork before the objective document and cursor.
	const bool campaignPanel =
		campaign && !campaignCamera &&
		( player->objectiveSystemOpen || player->health <= 0 || player->spawnArgs.GetBool( "missionStatusShow" ) );
	// CG_Draw2D draws the zoom mask before selectors. Scrolling text and
	// captions survive a camera cut, while only misc_camera keeps center text.
	if ( classic && !hide2D && !intermission && !campaignPanel ) {
		if ( !campaign && ( firstPersonEffects || thirdPersonHud ) && hud && g_showHud.GetBool( ) && !campaignCamera &&
			 !gameLocal.GetCamera( ) && !player->GetPrivateCameraView( ) ) {
			jkxClassicMatchHud::DrawBeforeZoomMP( *player );
		}
		if ( campaign ) {
			jkxClassicHud::BeginCampaignHud( *player, g_showHud.GetBool( ) && !rigHidesOverlay &&
														  !g_skipViewEffects.GetBool( ) &&
														  !player->objectiveSystemOpen );
		}
		if ( !campaign || !gameLocal.inCinematic ) {
			DrawGoggles( );
		}
		if ( campaign ) {
			DrawCampaignInterfaceSP( false );
			if ( !player->objectiveSystemOpen ) {
				DrawSubtitles( );
			}
		}
	}
	if ( ( firstPersonEffects || thirdPersonHud ) && !( classic && intermission ) ) {
		if ( !gameLocal.isMultiplayer ) {
			renderSystem->SetUseUIViewportFor2D( true );
		}
		if ( gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP && !intermission && !hide2D && !campaignCamera &&
			 !campaignPanel && g_showHud.GetBool( ) ) {
			// CG_Draw2D marks Sight at every rank. Debug health bars alone
			// never enable the lens, even when they reveal the same actors.
			if ( jkxClassicHud::ClassicHudActive( ) && jkx::ActiveRank( *player, jkx::campaignPower_t::Sight ) > 0 ) {
				const idMaterial *lens = declManager->FindMaterial( "jk3/classic/jsense", false );
				if ( lens ) {
					const bool viewport = renderSystem->GetUseUIViewportFor2D( );
					renderSystem->SetUseUIViewportFor2D( false );
					renderSystem->SetColor( colorWhite );
					renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, lens );
					renderSystem->SetUseUIViewportFor2D( viewport );
				}
			}
			jkx::DrawSightHealthJK3SP( *player, view, cg_debugHealthBars.GetInteger( ) != 0 );
		}
		if ( classic && gameLocal.isMultiplayer && !hide2D && hud && !campaignCamera && g_showHud.GetBool( ) ) {
			const idPlayer *local = gameLocal.GetLocalPlayer( );
			if ( jkx::ArenaSightMP( player->spectating, player->health, local && local->scoreBoardOpen ) ) {
				if ( player->spectating ) {
					jkxClassicMatchHud::DrawFreeSpectatorMP( );
				}
				player->DrawReticle( *view );
				if ( player->spectating && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
					jkx::DrawBladeClash( *view );
				}
			}
		}
		player->DrawHUD( hud );

		// Render the object system
		// RAVEN BEGIN
		// twhitaker: always draw objective system
		// openQ4 VR: with the status on the wrists its notices go there too,
		// and only the open objectives or a failure draw in front (VR-09)
		if ( player->objectiveSystem && ( !VRWrist_HudOnWrists() || player->VRObjectivesInFront() ) ) {
			player->objectiveSystem->Redraw( gameLocal.time );
			// UI_Refresh paints the pointer after the last menu, including
			// the retained datapad labels and item descriptions.
			if ( campaign && player->objectiveSystemOpen && player->health > 0 &&
				 !player->spawnArgs.GetBool( "missionStatusShow" ) ) {
				const bool viewport = renderSystem->GetUseUIViewportFor2D( );
				renderSystem->SetUseUIViewportFor2D( false );
				jkx::DrawMenuCursor( gameLocal.CampaignTitle( ) == jkx::GAME_JK3, false,
									 player->objectiveSystem->GetStateInt( "datapad_x", "320" ),
									 player->objectiveSystem->GetStateInt( "datapad_y", "380" ), true );
				renderSystem->SetUseUIViewportFor2D( viewport );
			}
		}		
		// RAVEN END
	}

	const idPlayer *viewer = gameLocal.GetLocalPlayer( );
	const bool		scores = classic && gameLocal.isMultiplayer && viewer && viewer->scoreBoardOpen;
	if ( !hide2D && !campaignPanel && hud != NULL &&
		 !( classic && ( gameLocal.isMultiplayer || intermission || campaignCamera || scores ) ) ) {
		player->DrawReticle( *view );
	}

	if ( !hide2D && !campaignPanel && !( classic && intermission ) ) {
		if ( !classic ) {
			DrawGoggles( );
		} else if ( campaign ) {
			if ( !campaignCamera ) {
				jkxClassicHud::DrawCampaignItems( *player );
			}
			if ( !g_skipViewEffects.GetBool( ) && !rigHidesOverlay && !player->objectiveSystemOpen &&
				 jkx::CampaignClashSP( gameLocal.CampaignTitle( ) == jkx::GAME_JK3, gameLocal.inCinematic,
									   campaignCamera, player->health > 0 ) ) {
				jkx::DrawBladeClash( *view );
			}
		}
		// Scroll and captions survive a cinematic. Center prints remain above
		// normal HUD text and misc cameras but are suppressed in cinematics.
		// CG_DrawTimer survives zoom, after the camera early returns.
		if ( !intermission && !campaignCamera && g_showHud.GetBool( ) ) {
			jkxClassicHud::DrawCampaignClock( );
		}
		if ( !campaign ) {
			DrawCampaignInterfaceSP( false );
			DrawSubtitles( );
		}
		DrawCampaignInterfaceSP( true );
		if ( campaign && !campaignCamera ) {
			jkxClassicHud::DrawCampaignMessages( *player );
		}
		if ( !classic || ( !campaignCamera && !scores ) ) {
			DrawCampaignNotice( );
		}
	}

	// test a single material drawn over everything
	if ( g_testPostProcess.GetString()[0] ) {
		if ( !gameLocal.isMultiplayer ) {
			renderSystem->SetUseUIViewportFor2D( false );
		}
		const idMaterial *mtr = declManager->FindMaterial( g_testPostProcess.GetString(), false );
		if ( !mtr ) {
			common->Printf( "Material not found.\n" );
			g_testPostProcess.SetString( "" );
		} else {
			renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, 1.0f );
			if ( gameLocal.isMultiplayer ) {
				DrawAspectCorrectFullscreenMaterial( mtr );
			} else {
				renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, mtr );
			}
		}
	}

	renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
}

/*
===================
idPlayerView::DoubleVision
===================
*/
void idPlayerView::DoubleVision( idUserInterface *hud, const renderView_t *view, int offset ) {
	const bool previousUIViewportMode = renderSystem->GetUseUIViewportFor2D();

	if ( !g_doubleVision.GetBool() ) {
		SingleView( hud, view, RF_NO_GUI );
		renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
		return;
	}

	if ( dvMaterial == NULL || dvMaterialBlend == NULL ) {
		SingleView( hud, view, RF_NO_GUI );
		renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
		return;
	}

	float	scale = offset * g_dvAmplitude.GetFloat() * dvScale;
	if( scale < 0.0f ) {
		renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
		return;
	}

	if ( scale > 0.5f ) {
		scale = 0.5f;
	}
	float shift = scale * idMath::Sin( idMath::Sqrt ( offset ) * g_dvFrequency.GetFloat() );
	shift = fabs( shift );

	// Capture from the active framebuffer extents.
	// A forced 640x480 crop only updates a sub-rect in the RT postprocess path.
	SingleView( hud, view, RF_NO_GUI );
	renderSystem->CaptureRenderToImage( "_scratch" );

	// carry red tint if in berserk mode
	idVec4 color(1, 1, 1, 1);

	if ( !gameLocal.isMultiplayer ) {
		renderSystem->SetUseUIViewportFor2D( false );
	}
	renderSystem->SetColor4( color.x, color.y, color.z, 1.0f );
// RAVEN BEGIN
// jnewquist: Call DrawStretchCopy, which will flip the texcoords for D3D
// jmarshall - DrawStretchCopy was removed from the engine interface; DrawStretchPic matches the GL path.
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, shift, 1, 1, 0, dvMaterial );
	renderSystem->DrawStretchPic( 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 1, 1-shift, 0, dvMaterialBlend );
	renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
// jmarshall end
// RAVEN END
}

/*
=================
idPlayerView::Flash

flashes the player view with the given color
=================
*/
void idPlayerView::Flash(idVec4 color, int time ) {
	Fade(idVec4(0, 0, 0, 0), time);
	fadeFromColor = colorWhite;
// openQ4 BEGIN
	// Reduced flashing (ui_reducedFlashing) starts the white-out at 0.40.
	if ( cvarSystem->GetCVarBool( "ui_reducedFlashing" ) ) {
		fadeFromColor[ 3 ] = 0.4f;
	}
// openQ4 END
}

/*
=================
idPlayerView::Fade

used for level transition fades
assumes: color.w is 0 or 1
=================
*/
void idPlayerView::Fade( idVec4 color, int time ) {
	RetainedRecoveryFade( color, time );

	if ( !fadeTime ) {
		fadeFromColor.Set( 0.0f, 0.0f, 0.0f, 1.0f - color[ 3 ] );
	} else {
		fadeFromColor = fadeColor;
	}
	fadeToColor = color;

	if ( time <= 0 ) {
		fadeRate = 0;
		time = 0;
		fadeColor = fadeToColor;
	} else {
		fadeRate = 1.0f / ( float )time;
	}

	if ( gameLocal.realClientTime == 0 && time == 0 ) {
		fadeTime = 1;
	} else {
		fadeTime = gameLocal.realClientTime + time;
	}
}

/*
=================
idPlayerView::ScreenFade
=================
*/
// openQ4 BEGIN
// openQ4 BEGIN
/*
===================
OpenQ4_SoundPointInLiquid

Handed to the sound world so it can tell which side of a liquid surface an emitter is on. Kept as a
plain function rather than a member because the sound system holds it as a function pointer, and it
is deliberately a bare contents query: it runs once per audible emitter per frame.
===================
*/
static bool OpenQ4_SoundPointInLiquid( const idVec3 &point ) {
	// No map, no liquid. A render demo played right after a map updated
	// emitters with no clip world, and the contents query read clip[0] of an
	// empty list (found by openQ4-ios). MapShutdown also takes the pointer back.
	if ( gameLocal.GameState() != GAMESTATE_ACTIVE ) {
		return false;
	}
	return gameLocal.LiquidContentsAtPoint( point, NULL ) != 0;
}
// openQ4 END

/*
===================
idPlayerView::LiquidAtEye

Which liquid the camera itself is inside, and the point where the underwater audio muffle is
decided. Deliberately not idPhysics_Player::GetWaterLevel(): WATERLEVEL_HEAD needs the whole
bounding box submerged, and the eye is 8 units below the top of that box standing and 16 crouched,
so keying off it would leave the screen clear and the audio dry while the view was already under.
===================
*/
int idPlayerView::LiquidAtEye( const renderView_t *view ) const {
	int liquidContents = 0;

	if ( view ) {
		liquidContents = gameLocal.LiquidContentsAtPoint( view->vieworg, player );
	}

	idSoundWorld *gameSoundWorld = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( gameSoundWorld ) {
		gameSoundWorld->SetUnderwater( liquidContents != 0 );
		// Lets the sound world work out which emitters have to shout through the surface to be
		// heard. Liquid lives in the collision world, which only the game can reach.
		gameSoundWorld->SetLiquidTest( OpenQ4_SoundPointInLiquid );
	}

	return liquidContents;
}

/*
===================
idPlayerView::LiquidOverlay

A full screen tint in the colour of whatever the player is swimming in, the way the older Quake
games shade the view underwater. Drawn over the world but under the HUD.
===================
*/
void idPlayerView::LiquidOverlay( int liquidContents, bool drawWash ) {
	// Ease in and out rather than snapping. Breaking the surface is fast in life but a hard cut
	// between two very different images reads as a glitch, so give it about a sixth of a second.
	const int now = gameLocal.realClientTime;
	int deltaMsec = gameLocal.msec;
	if ( liquidViewLastTime >= 0 && now >= liquidViewLastTime ) {
		deltaMsec = idMath::ClampInt( 0, 100, now - liquidViewLastTime );
	}
	liquidViewLastTime = now;

	const float target = liquidContents ? 1.0f : 0.0f;
	const float step = MS2SEC( deltaMsec ) * 6.0f;
	if ( liquidViewAmount < target ) {
		liquidViewAmount = Min( target, liquidViewAmount + step );
	} else if ( liquidViewAmount > target ) {
		liquidViewAmount = Max( target, liquidViewAmount - step );
	}

	// which liquid to colour it as: while fading out, keep the one we were in
	if ( liquidContents ) {
		liquidViewContents = liquidContents;
	} else if ( liquidViewAmount <= 0.0f ) {
		liquidViewContents = 0;
	}

	const float scale = idMath::ClampFloat( 0.0f, 1.0f, g_liquidScreenTint.GetFloat() );
	const float amount = liquidViewAmount * scale;

	// The post-process filter multiplies the scene, so these are absorption colours - what the
	// liquid lets through - not a wash laid over the top. Water takes red out first, which is most
	// of why underwater looks the way it does.
	// The tint is what the liquid still lets through after fogDistance units of it, so the two
	// numbers together describe the water rather than just colouring it: clear water carries a
	// long way and loses red, lava carries almost nothing.
	idVec3 filterTint( 0.72f, 0.90f, 1.0f );
	float fogDistance = 2200.0f;
	if ( liquidViewContents & CONTENTS_LAVA ) {
		filterTint.Set( 1.0f, 0.42f, 0.18f );
		fogDistance = 110.0f;
	} else if ( liquidViewContents & CONTENTS_SLIME ) {
		filterTint.Set( 0.42f, 0.76f, 0.32f );
		fogDistance = 420.0f;
	}

	// Hand the state to the renderer. It answers false when it cannot draw the effect - the Vulkan
	// module has no arbitrary GLSL, and the pass can be switched off with r_underwater - in which
	// case fall back to a flat wash so the player still knows they are under something.
	liquidWashAmount = 0.0f;
	if ( renderSystem->SetUnderwaterView( amount, filterTint, fogDistance ) ) {
		return;
	}
	liquidWashAmount = amount;
	if ( drawWash ) {
		LiquidWash();
	}
}

/*
===================
idPlayerView::LiquidWash

The flat wash that stands in for the underwater pass, over whatever is being
drawn: the window, or each of a headset's eyes in turn.
===================
*/
void idPlayerView::LiquidWash( void ) {
	const float amount = liquidWashAmount;
	if ( amount <= 0.0f ) {
		return;
	}

	idVec4 wash;
	if ( player && player->GetGameTitle( ) == jkx::GAME_JK3 ) {
		// CG_Draw2DScreenTints uses the same wave in both Academy modes.
		// Only the flat fallback needs this wash. The native underwater
		// pass already accounts for the depth of the liquid.
		const float wave = idMath::Sin( MS2SEC( gameLocal.time ) * 0.4f * idMath::TWO_PI );
		if ( liquidViewContents & CONTENTS_LAVA ) {
			wash.Set( 0.7f, 0, 0, 0.5f + 0.15f * wave );
		} else if ( liquidViewContents & CONTENTS_SLIME ) {
			wash.Set( 0, 0.7f, 0, 0.4f + 0.1f * wave );
		} else {
			wash.Set( 0, 0.2f, 0.8f, 0.3f + 0.05f * wave );
		}
	} else if ( liquidViewContents & CONTENTS_LAVA ) {
		wash.Set( 0.65f, 0.14f, 0.02f, 0.65f );
	} else if ( liquidViewContents & CONTENTS_SLIME ) {
		wash.Set( 0.16f, 0.36f, 0.06f, 0.55f );
	} else {
		wash.Set( 0.08f, 0.34f, 0.52f, 0.22f );
	}
	wash[3] *= amount;

	const bool previousUIViewportMode = renderSystem->GetUseUIViewportFor2D();
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor4( wash[0], wash[1], wash[2], wash[3] );
	renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
	renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
}
// openQ4 END

void idPlayerView::ScreenFade() {
	int		msec;
	float	t;
	const bool previousUIViewportMode = renderSystem->GetUseUIViewportFor2D();

	if ( gameLocal.isMultiplayer && player && player->IsType( jkxMultiplayerPlayer::Type ) ) {
		const float alpha = static_cast<jkxMultiplayerPlayer *>( player )->FallFade( );
		if ( alpha > 0 ) {
			renderSystem->SetColor4( 0, 0, 0, alpha );
			DrawAspectCorrectFullscreenMaterial( declManager->FindMaterial( "_white" ) );
		}
	}
	if ( !fadeTime ) {
		return;
	}

	msec = fadeTime - gameLocal.realClientTime;

	if ( msec <= 0 ) {
		fadeColor = fadeToColor;
		if ( fadeColor[ 3 ] == 0.0f ) {
			fadeTime = 0;
		}
	} else {
		t = ( float )msec * fadeRate;
		fadeColor = fadeFromColor * t + fadeToColor * ( 1.0f - t );
	}

	if ( fadeColor[ 3 ] != 0.0f ) {
		const bool vrActive = vrSystem != NULL && vrSystem->IsActive();
		if ( !gameLocal.isMultiplayer || vrActive ) {
			renderSystem->SetUseUIViewportFor2D( false );
		}
		renderSystem->SetColor4( fadeColor[ 0 ], fadeColor[ 1 ], fadeColor[ 2 ], fadeColor[ 3 ] );
		if ( gameLocal.isMultiplayer && !vrActive ) {
			DrawAspectCorrectFullscreenMaterial( declManager->FindMaterial( "_white" ) );
		} else {
			renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 0, 1, 1, declManager->FindMaterial( "_white" ) );
		}
	}

	renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
}

/*
===================
idPlayerView::InfluenceVision
===================
*/
void idPlayerView::InfluenceVision( idUserInterface *hud, const renderView_t *view ) {
	const bool previousUIViewportMode = renderSystem->GetUseUIViewportFor2D();

	float distance = 0.0f;
	float pct = 1.0f;
	if ( player->GetInfluenceEntity() ) {
		distance = ( player->GetInfluenceEntity()->GetPhysics()->GetOrigin() - player->GetPhysics()->GetOrigin() ).Length();
		if ( player->GetInfluenceRadius() != 0.0f && distance < player->GetInfluenceRadius() ) {
			pct = distance / player->GetInfluenceRadius();
			pct = 1.0f - idMath::ClampFloat( 0.0f, 1.0f, pct );
		}
	}
	if ( player->GetInfluenceMaterial() ) {
		SingleView( hud, view );
		if ( !gameLocal.isMultiplayer ) {
			renderSystem->SetUseUIViewportFor2D( false );
		}
		renderSystem->SetColor4( 1.0f, 1.0f, 1.0f, pct );
		if ( gameLocal.isMultiplayer ) {
			DrawAspectCorrectFullscreenMaterial( player->GetInfluenceMaterial() );
		} else {
			renderSystem->DrawStretchPic( 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 0.0f, 1.0f, 1.0f, player->GetInfluenceMaterial() );
		}
	} else if ( player->GetInfluenceEntity() == NULL ) {
		SingleView( hud, view, RF_NO_GUI );
		renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
		return;
	} else {
		int offset =  25 + idMath::Sin ( gameLocal.time );
		DoubleVision( hud, view, pct * offset );
	}

	renderSystem->SetUseUIViewportFor2D( previousUIViewportMode );
}

/*
===================
idPlayerView::VRView

The world once per headset eye, each from its tracked pose with its own
off-axis frustum; full-screen effects that tint the world (fades, the liquid
wash) go into the eyes, while the HUD, screen blobs, objectives and damage
numbers go to the virtual screen, which the headset composites as a layer in
front of them. Double vision and influence effects are flat-screen effects
and stand down.
===================
*/
void idPlayerView::VRView( idUserInterface *hud, const renderView_t *view, const vrFrameState_t &vrFrame, float trackingYaw ) {
	// a vehicle's turret follows the head, so its HUD sights hang on the line
	// of sight, as in head aim, wherever the weapon hand points; multiplayer
	// has no vehicle in stereo, and a single player seat must not leave it there
	cvarSystem->SetCVarBool( "vr_hudOnSight", !gameLocal.isMultiplayer && player->IsInVehicle() );
	cvarSystem->SetCVarBool( "vr_weaponPistolGrip", player->IsVRPistolGrip() );

	idVec3 eyeOrigin;
	idMat3 eyeAxis;
	player->GetPresentationViewPos( eyeOrigin, eyeAxis );
	eyeOrigin.z += player->VRCrouchLift( vrFrame );

	// the listener follows the tracked head
	idVec3 headOrigin = eyeOrigin;
	// the comfort vignette centres on where the head looks, in both eyes
	idVec3 headForward = eyeAxis[0];
	if ( vrFrame.head.valid ) {
		idMat3 headAxis;
		vrPose_t head = vrFrame.head;
		head.origin += VR_HeadOffsetCorrection( vrFrame );
		VR_PoseToWorld( head, eyeOrigin, trackingYaw, headOrigin, headAxis );
		soundSystem->PlaceListener( headOrigin, headAxis, player->entityNumber + 1, gameLocal.time, "Undefined" );
		headForward = headAxis[0];
	}

	// where the shot lands, marked in each eye over its 3D pass
	vrAimMarker_t aimMarker;
	// with a menu up the weapon hand is its pointer: its beam runs to the menu
	// instead of the gun's laser (VR-09)
	const bool drawAimMarker = !vrFrame.menuPointer && vrFrame.aimLaser != VR_AIM_LASER_OFF && player->GetVRAimMarker( aimMarker );
	const int pointing = vrFrame.weaponHand == VR_HAND_LEFT ? VR_HAND_LEFT : VR_HAND_RIGHT;
	const bool pointerValid = vrFrame.menuPointer && vrFrame.aim[pointing].valid;
	idVec3 pointerHand( vec3_origin ), pointerForward( vec3_origin ), pointerEnd( vec3_origin );
	if ( pointerValid ) {
		const idVec3 headCorrection = VR_HeadOffsetCorrection( vrFrame );
		vrPose_t handPose = vrFrame.aim[pointing];
		handPose.origin += headCorrection;
		idMat3 handAxis, endAxis;
		VR_PoseToWorld( handPose, eyeOrigin, trackingYaw, pointerHand, handAxis );
		pointerForward = handAxis[0];
		vrPose_t end = handPose;
		end.origin = vrFrame.menuPointerEnd + headCorrection;
		VR_PoseToWorld( end, eyeOrigin, trackingYaw, pointerEnd, endAxis );
	}
	// a weapon's zoom magnifies each eye by its own ratio, eased like the flat
	// screen's field of view; the headset's own field of view cannot narrow
	const float zoomScale = player->VRZoomScale();
	// zoomed, the dot alone marks the shot: a beam from the hidden gun would
	// cut across the magnified view
	const int aimLaser = ( zoomScale < 1.0f && vrFrame.aimLaser == VR_AIM_LASER_BEAM ) ? VR_AIM_LASER_DOT : vrFrame.aimLaser;
	// the edges of each eye darken while the stick moves or turns the player
	// (multiplayer measures the turn on the body yaw)
	const float vignette = VRComfortVignette( vrFrame, gameLocal.isMultiplayer ? vrFrame.bodyYaw : trackingYaw );
	// the status on the wrists (vr_hudMode 1, VR-09): health and armor on the
	// off hand, ammunition on the weapon hand, and the damage direction round
	// the line of sight, drawn in each eye; a menu takes the hands and the view
	const bool wrists = VRWrist_Selected();
	vrWristStatus_t wristStatus;
	wristStatus.valid = false;
	if ( wrists ) {
		player->GetVRWristStatus( wristStatus );
	}
	VRWrist_Prepare( wristStatus, vrFrame, eyeOrigin, trackingYaw, wrists && !vrFrame.menuUp, wrists && !vrFrame.menuUp );
	vrInteractBrackets_t interactBrackets;
	interactBrackets.valid = false;
	if ( !vrFrame.menuUp ) {
		player->GetVRInteractBrackets( interactBrackets );
	}
	VRWrist_PrepareBrackets( interactBrackets, zoomScale );
	const idMaterial *whiteMaterial = ( drawAimMarker || pointerValid || vignette > 0.01f ) ? declManager->FindMaterial( "_white" ) : NULL;
	const idMaterial *aimMaterial = ( drawAimMarker || pointerValid ) ? whiteMaterial : NULL;
	const idMaterial *vignetteMaterial = vignette > 0.01f ? whiteMaterial : NULL;
	// vr_debug 2 logs every frame: where the drawn head stands in the world,
	// which a room-scale walk must not move, and the vignette over it
	if ( vrFrame.head.valid && cvarSystem->GetCVarInteger( "vr_debug" ) >= 2 ) {
		common->Printf( "VR drawn head %d (%s) vignette %.3f\n", vrFrame.frameNumber, headOrigin.ToString( 2 ), vignette );
	}

	for ( int eye = 0; eye < VR_NUM_EYES; eye++ ) {
		if ( !renderSystem->SetVRRenderTarget( eye ) ) {
			// Tiled screenshots deliberately render to the desktop. The XR
			// pose can still be valid, but no eye target belongs to this draw.
			if ( eye == 0 ) {
				SingleView( hud, view, RF_NO_GUI | RF_PRIMARY_VIEW );
			}
			break;
		}
		renderView_t eyeView = *view;
		VR_BuildEyeView( vrFrame, eye, eyeOrigin, trackingYaw, eyeView );
		// the eye as the lens shows it, whatever a weapon's zoom magnifies
		const renderView_t lensView = eyeView;
		if ( zoomScale < 1.0f ) {
			eyeView.fovTanLeft *= zoomScale;
			eyeView.fovTanRight *= zoomScale;
			eyeView.fovTanUp *= zoomScale;
			eyeView.fovTanDown *= zoomScale;
			eyeView.fov_x = RAD2DEG( 2.0f * idMath::ATan( idMath::Tan( DEG2RAD( eyeView.fov_x * 0.5f ) ) * zoomScale ) );
			eyeView.fov_y = RAD2DEG( 2.0f * idMath::ATan( idMath::Tan( DEG2RAD( eyeView.fov_y * 0.5f ) ) * zoomScale ) );
		}
		// each eye's scene chain reprojects from its own temporal history (VR-05)
		gameLocal.SelectTemporalHistorySlot( eye );
		SingleView( hud, &eyeView, RF_NO_GUI | RF_PRIMARY_VIEW );
		gameLocal.SelectTemporalHistorySlot( 0 );
		// the flat wash that stands in for the underwater pass belongs in the eyes
		LiquidWash();
		// the wrists stand where the lens shows them, whatever a zoom magnifies
		VRWrist_DrawEye( lensView );
		VR_DrawComfortVignette( lensView, headForward, vignette, vignetteMaterial );
		if ( drawAimMarker ) {
			VR_DrawAimMarker( eyeView, aimMarker, aimLaser, aimMaterial );
		}
		if ( vrFrame.menuPointer ) {
			VR_DrawPointerBeam( eyeView, pointerHand, pointerForward, pointerEnd, vrFrame.menuPointerHit, aimMaterial );
		}
		ScreenFade();
	}
	renderSystem->SetVRRenderTarget( -1 );

	// the HUD shares the screen image with a menu, which shows the world round
	// its buttons in VR: with a menu up only the menu draws there (VR-09)
	if ( !vrFrame.menuUp ) {
		VRWrist_SetGuiPass( wrists );
		SingleView( hud, view, RF_GUI_ONLY );
		VRWrist_SetGuiPass( false );
	}
}

/*
===================
idPlayerView::StereoView

openQ4: desktop stereoscopic 3D (r_stereo3D, VRSystem.h). The renderer opens
the frame as a stereo frame; each eye gets the scene chain on its own target
and temporal history, the way a headset's eyes do, and the 2D that follows
lands on the frame's screen layer, which the renderer lays over both eyes at
the screen's depth. The view effects that capture the finished scene to draw
it again (double vision, influence, the paused-menu snapshot) would capture
that layer instead, so they stand down as they do in a headset.
===================
*/
bool idPlayerView::StereoView( idUserInterface *hud, const renderView_t *view, int eyeLiquidContents ) {
	const bool wantStereo = cvarSystem->GetCVarInteger( "r_stereo3D" ) > 0
		|| cvarSystem->GetCVarBool( "r_stereoExternalPanel" );
	if ( !wantStereo || !renderSystem->SetVRRenderTarget( 0 ) ) {
		return false;
	}
	const float separation = cvarSystem->GetCVarFloat( "r_stereoSeparation" );
	const float convergence = cvarSystem->GetCVarFloat( "r_stereoConvergence" );
	LiquidOverlay( eyeLiquidContents, false );
	for ( int eye = 0; eye < 2; eye++ ) {
		if ( eye > 0 && !renderSystem->SetVRRenderTarget( eye ) ) {
			break;
		}
		renderView_t eyeView = *view;
		Stereo_BuildEyeView( eye, separation, convergence, eyeView );
		gameLocal.SelectTemporalHistorySlot( eye );
		SingleView( hud, &eyeView, RF_NO_GUI | RF_PRIMARY_VIEW );
		gameLocal.SelectTemporalHistorySlot( 0 );
		// the flat wash that stands in for the underwater pass belongs in the eyes
		LiquidWash();
	}
	renderSystem->SetVRRenderTarget( -1 );

	DrawRetainedViewEffects();
	SingleView( hud, view, RF_GUI_ONLY );
	ScreenFade();
	return true;
}

/*
===================
idPlayerView::VRComfortVignette

openQ4 VR: how strongly to vignette this frame (vr_comfortVignette). It
follows artificial motion only: the stick's walking and running (the
player's velocity, which a room-scale step leaves alone), a vehicle's speed,
and turning the head did not do (the rate of the tracking yaw: smooth turning,
and the turns of a vehicle that carries the view). A change of more than 15
degrees in one frame is a snap turn or a recentre, a cut rather than motion,
and is ignored. Multiplayer passes the body yaw as the tracking yaw and walks
the body after a room-scale step through the usercmd, which gives it the
stick's velocity: while the tracking space takes such a step its horizontal
speed is the player's own walk and leaves the edges open; a fall still counts.
===================
*/
float idPlayerView::VRComfortVignette( const vrFrameState_t &vrFrame, float trackingYaw ) {
	const float setting = idMath::ClampFloat( 0.0f, 1.0f, cvarSystem->GetCVarFloat( "vr_comfortVignette" ) );
	const int now = Sys_Milliseconds();
	const float seconds = vrComfortTime > 0 ? idMath::ClampFloat( 0.0f, 0.25f, ( now - vrComfortTime ) * 0.001f ) : 0.0f;
	float turnRate = 0.0f;
	if ( seconds > 0.0f ) {
		const float delta = idMath::AngleNormalize180( trackingYaw - vrComfortYaw );
		if ( idMath::Fabs( delta ) < 15.0f ) {
			turnRate = delta / seconds;
		}
	}
	vrComfortYaw = trackingYaw;
	vrComfortTime = now;
	float speed;
	if ( gameLocal.isMultiplayer ) {
		const idPhysics *physics = player->GetPhysics();
		const idVec3 &velocity = physics->GetLinearVelocity();
		speed = player->VRRoomScaleStepping() ? idMath::Fabs( velocity * physics->GetGravityNormal() ) : velocity.Length();
	} else {
		const rvVehicle *vehicle = player->IsInVehicle() ? player->GetVehicleController().GetVehicle() : NULL;
		const idPhysics *motion = vehicle != NULL ? vehicle->GetPhysics() : player->GetPhysics();
		speed = motion->GetLinearVelocity().Length();
	}
	// a paused game moves nobody: the speed it stopped at would hold the edges dark
	const float target = ( setting > 0.0f && ( gameLocal.isMultiplayer || !gameLocal.IsPresentationMenuPaused() ) ) ? VR_ComfortMotion( speed, turnRate ) : 0.0f;
	vrComfort = VR_ComfortEase( vrComfort, target, seconds );
	return vrComfort * setting;
}

/*
===================
idPlayerView::DrawPausedScene
===================
*/
bool idPlayerView::CanReusePausedScene( const renderView_t *view ) const {
	if ( !pauseSceneValid || !ui_retainedPauseCache.GetBool() || view == NULL ) return false;
	renderPresentationState_t presentation;
	renderSystem->GetPresentationState( presentation );
	return ( presentation.frameNumber == pauseSceneFrame || presentation.frameNumber == pauseSceneFrame + 1 ) &&
		pauseSceneWidth == renderSystem->GetScreenWidth() && pauseSceneHeight == renderSystem->GetScreenHeight() &&
		pauseSceneGeneration == renderSystem->GetVideoRestartCount() && pauseSceneTime == gameLocal.time &&
		pauseSceneView.vieworg == view->vieworg && pauseSceneView.viewaxis == view->viewaxis &&
		pauseSceneView.fov_x == view->fov_x && pauseSceneView.fov_y == view->fov_y &&
		pauseSceneView.x == view->x && pauseSceneView.y == view->y && pauseSceneView.width == view->width && pauseSceneView.height == view->height;
}
void idPlayerView::DrawPausedScene( idUserInterface *hud, const renderView_t *view, bool menuPaused ) {
	if ( !menuPaused || !ui_retainedPauseCache.GetBool() ) {
		pauseSceneValid = false;
		SingleView( hud, view, RF_NO_GUI | RF_PRIMARY_VIEW );
		return;
	}
	const int width = renderSystem->GetScreenWidth(), height = renderSystem->GetScreenHeight();
	const int generation = renderSystem->GetVideoRestartCount();
	renderPresentationState_t presentation;
	renderSystem->GetPresentationState( presentation );
	const bool newFrame = presentation.frameNumber != pauseSceneFrame;
	const bool consecutive = presentation.frameNumber == pauseSceneFrame || presentation.frameNumber == pauseSceneFrame + 1;
	pauseSceneFrame = presentation.frameNumber;
	const bool cache = width > 0 && height > 0;
	const bool sameView = pauseSceneGeneration >= 0 && pauseSceneView.vieworg == view->vieworg && pauseSceneView.viewaxis == view->viewaxis &&
		pauseSceneView.fov_x == view->fov_x && pauseSceneView.fov_y == view->fov_y &&
		pauseSceneView.x == view->x && pauseSceneView.y == view->y && pauseSceneView.width == view->width && pauseSceneView.height == view->height;
	const bool stable = cache && consecutive && width == pauseSceneWidth && height == pauseSceneHeight && generation == pauseSceneGeneration &&
		gameLocal.time == pauseSceneTime && sameView;
	if ( !stable ) pauseSceneValid = false;
	if ( pauseSceneValid ) {
		const bool uiViewport = renderSystem->GetUseUIViewportFor2D();
		renderSystem->SetUseUIViewportFor2D( false );
		renderSystem->SetColor4( 1, 1, 1, 1 );
		renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 1, 1, 0, declManager->FindMaterial( "_retainedPauseScene" ) );
		renderSystem->SetUseUIViewportFor2D( uiViewport );
		return;
	}
	bool capture = false;
	if ( cache ) {
		idImageOpts options;
		options.width = width; options.height = height; options.format = FMT_RGBA8;
		options.numLevels = 1; options.isPersistant = true;
		// Resolve resources before submitting the scene. Backend allocation can
		// synchronize queued work; the capture must follow the actual scene.
		capture = renderSystem->CreateImage( "_retainedPauseSceneImage", &options, TF_NEAREST ) != NULL;
		if ( capture ) declManager->FindMaterial( "_retainedPauseScene" );
	}
	SingleView( hud, view, RF_NO_GUI | RF_PRIMARY_VIEW );
	if ( capture ) {
		// The transition frame can still contain renderer resource setup. Admit
		// only a view observed unchanged in two consecutive presentation frames,
		// rather than freezing that first frame (black on a cold Vulkan path).
		pauseSceneValid = stable && newFrame;
		if ( pauseSceneValid ) renderSystem->CaptureRenderToImage( "_retainedPauseSceneImage" );
		pauseSceneWidth = width; pauseSceneHeight = height; pauseSceneGeneration = generation;
		pauseSceneTime = gameLocal.time; pauseSceneView = *view;
	}
}

// A zero-duration camera cut and SET_END_SCREENDISSOLVE can execute on the
// same tic. Retain the last presented frame while the outgoing shot is armed.
bool idPlayerView::PrepareCampaignDissolve( ) {
	if ( !gameLocal.world || gameLocal.isMultiplayer || gameLocal.CampaignTitle( ) == jkx::TITLE_UNSET ) {
		dissolve = { };
		return false;
	}
	idDict	  &state = gameLocal.world->spawnArgs;
	const bool armed = state.GetBool( "icarusDissolveArmed" );
	const int  start = state.GetInt( "icarusDissolveStart", "-1" );
	if ( !armed && start < 0 ) {
		dissolve = { };
		return false;
	}
	if ( !gameLocal.inCinematic || gameLocal.skipCinematic ) {
		state.Delete( "icarusDissolveArmed" );
		state.Delete( "icarusDissolveStart" );
		dissolve = { };
		return false;
	}
	const int width		 = renderSystem->GetScreenWidth( );
	const int height	 = renderSystem->GetScreenHeight( );
	const int generation = renderSystem->GetVideoRestartCount( );
	if ( dissolve.generation != generation || dissolve.width != width || dissolve.height != height ) {
		dissolve = { };
	}
	if ( start >= 0 ) {
		// RE_ProcessDissolve starts its clock on the first presented frame
		// so loading the score cannot consume the transition.
		if ( dissolve.generation < 0 ) {
			state.Delete( "icarusDissolveStart" );
		} else if ( dissolve.start != start ) {
			dissolve.start		= start;
			dissolve.firstFrame = Sys_Milliseconds( );
		}
		return false;
	}
	if ( dissolve.generation < 0 && width > 0 && height > 0 ) {
		idImageOpts options;
		options.width		 = width;
		options.height		 = height;
		options.format		 = FMT_RGBA8;
		options.numLevels	 = 1;
		options.isPersistant = true;
		if ( !renderSystem->CreateImage( "_jkxDissolveImage", &options, TF_NEAREST ) ) {
			return false;
		}
		declManager->FindMaterial( "jkx/dissolveMask" );
		declManager->FindMaterial( "jkx/dissolveScene" );
		dissolve.width		= width;
		dissolve.height		= height;
		dissolve.generation = generation;
	}
	dissolve.start = -1;
	return dissolve.generation >= 0;
}

void idPlayerView::DrawCampaignDissolve( bool capture ) {
	if ( capture ) {
		renderSystem->CaptureRenderToImage( "_jkxDissolveImage" );
		return;
	}
	if ( dissolve.start < 0 ) {
		return;
	}
	const int percent = ( Sys_Milliseconds( ) - dissolve.firstFrame ) * 100 / 750;
	if ( percent >= 100 ) {
		gameLocal.world->spawnArgs.Delete( "icarusDissolveStart" );
		dissolve = { };
		return;
	}
	// Raven's eDISSOLVE_CIRCULAR_IN iris is square in physical pixels.
	const float radius	 = dissolve.width * 0.8f * ( 100 - percent ) / 100.0f;
	const float s		 = dissolve.width / ( 4.0f * radius );
	const float t		 = dissolve.height / ( 4.0f * radius );
	const bool	viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	renderSystem->SetColor4( 1, 1, 1, 1 );
	renderSystem->DrawStretchPic( 0, 0, 640, 480, 0.5f - s, 0.5f - t, 0.5f + s, 0.5f + t,
								  declManager->FindMaterial( "jkx/dissolveMask" ) );
	renderSystem->DrawStretchPic( 0, 0, 640, 480, 0, 1, 1, 0, declManager->FindMaterial( "jkx/dissolveScene" ) );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

void idPlayerView::ExplosionEffects( float time, float scale, bool relative ) {
	if ( jkx::ExplosionShake( gameLocal.GameVariant( ) ) ) {
		// Raven submits a full duration, native SEG_SHAKE an absolute deadline.
		const int milliseconds = relative ? int( time * 1000.0f + 0.5f ) : SEC2MS( time ) - gameLocal.time;
		if ( relative || scale > 0.0f ) {
			ShakeLocalView( player->GetInstance( ), scale, milliseconds );
		}
	} else if ( !relative && !gameLocal.isMultiplayer ) {
		SetShakeParms( time, scale );
	}
}

idPlayer *idPlayerView::ShakeView( ) {
	idPlayer *view = gameLocal.GetLocalPlayer( );
	// Follow the owner of the actual rendered view, including spectators.
	if ( view && gameLocal.isMultiplayer && view->spectating && view->spectator != view->entityNumber ) {
		idEntity *follow =
			view->spectator >= 0 && view->spectator < MAX_CLIENTS ? gameLocal.entities[ view->spectator ] : NULL;
		if ( !follow || !follow->IsType( idPlayer::Type ) || follow->GetInstance( ) != view->GetInstance( ) ) {
			return NULL;
		}
		view = static_cast<idPlayer *>( follow );
	}
	return view;
}

void idPlayerView::ShakeLocalView( int instance, float amplitude, int milliseconds ) {
	idPlayer *view = ShakeView( );
	if ( view && view->GetInstance( ) == instance && milliseconds > 0 && amplitude >= 0.0f &&
		 ScreenShakeScale( ) > 0.0f ) {
		view->playerView.StartCameraShake( jkx::ShakeAmplitude( amplitude ) * ScreenShakeScale( ), milliseconds );
	}
}

void idPlayerView::StartCameraShake( float amplitude, int milliseconds ) {
	player->spawnArgs.SetFloat( "camera_shake_amplitude", jkx::ShakeAmplitude( amplitude ) );
	player->spawnArgs.SetInt( "camera_shake_start", gameLocal.time );
	player->spawnArgs.SetInt( "camera_shake_duration", milliseconds );
}

bool idPlayerView::ApplyCameraShake( const renderView_t &source, renderView_t &destination ) const {
	const int duration = player->spawnArgs.GetInt( "camera_shake_duration" );
	const int start	   = player->spawnArgs.GetInt( "camera_shake_start" );
	const int elapsed  = gameLocal.time - start;
	if ( duration <= 0 || elapsed < 0 || elapsed > duration ) {
		return false;
	}
	const float amplitude = player->spawnArgs.GetFloat( "camera_shake_amplitude" );
	float		fov		  = jkx::ShakeFov( gameLocal.GameVariant( ), source.fov_x );
	if ( !gameLocal.isMultiplayer && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET ) {
		idCamera *camera = gameLocal.GetCamera( );
		fov				 = camera && camera->IsType( idCameraView::Type ) && camera->spawnArgs.GetBool( "ref_tag" )
							   ? static_cast<idCameraView *>( camera )->ShakeFov( )
							   : 90.0f;
	}
	const float strength = jkx::ShakeStrength( amplitude, elapsed, duration, fov );
	// A local sample keeps render-rate jitter out of the gameplay random stream.
	idRandom2 random( static_cast<unsigned int>( source.time ) ^ static_cast<unsigned int>( start ) * 16777619u );
	idVec3	  offset;
	offset.x		= random.CRandomFloat( ) * strength;
	offset.y		= random.CRandomFloat( ) * strength;
	offset.z		= random.CRandomFloat( ) * strength;
	idAngles angles = source.viewaxis.ToAngles( );
	angles.pitch += random.CRandomFloat( ) * strength;
	angles.yaw += random.CRandomFloat( ) * strength;
	// Raven reuses the vertical displacement sample for roll.
	angles.roll += offset.z;
	destination = source;
	destination.vieworg += offset;
	destination.viewaxis = angles.ToMat3( );
	return true;
}

// CGCam_UpdateSmooth runs in the normal campaign view, before shake.
// The scripted cinematic view deliberately omits it.
static bool SmoothSpeedViewSP( idPlayer &player, const renderView_t &view, renderView_t &smoothed ) {
	idDict	  &args	  = player.spawnArgs;
	const int  now	  = gameLocal.time;
	const bool active = jkx::SpeedActive( now, args.GetInt( "force_speed_until" ) );
	if ( active != args.GetBool( "camera_speed_active" ) ) {
		args.SetBool( "camera_speed_active", active );
		if ( active ) {
			args.SetInt( "camera_smooth_start", now );
			args.Delete( "camera_smooth_time" );
		}
	}
	if ( !args.FindKey( "camera_smooth_start" ) ) {
		return false;
	}
	const float factor = jkx::SpeedCameraFactor( now - args.GetInt( "camera_smooth_start" ) );
	if ( factor >= 1.0f ) {
		args.Delete( "camera_smooth_start" );
		args.Delete( "camera_smooth_time" );
		args.Delete( "camera_smooth_origin" );
		return false;
	}
	if ( gameLocal.inCinematic || player.GetPrivateCameraView( ) || player.health <= 0 ) {
		return false;
	}
	smoothed = view;
	if ( args.FindKey( "camera_smooth_time" ) ) {
		const idVec3 previous = args.GetVector( "camera_smooth_origin" );
		if ( now == args.GetInt( "camera_smooth_time" ) ) {
			smoothed.vieworg = previous;
			return true;
		}
		smoothed.vieworg.Lerp( previous, view.vieworg, factor );
	}
	args.SetVector( "camera_smooth_origin", smoothed.vieworg );
	args.SetInt( "camera_smooth_time", now );
	return true;
}

void idPlayerView::RenderPlayerView( idUserInterface *hud, bool menuPaused ) {
	// A resumed frame invalidates the snapshot before any special view path.
	if ( !menuPaused ) pauseSceneValid = false;
	if ( !player ) {
		return;
	}

	const renderView_t *view = player->GetRenderView();
	if ( !view ) {
		return;
	}

	// a playing camera rig has already made the whole view, lens included
	// (idCameraRig::Apply); neither a cinematic camera nor the player's fov replaces it
	if ( !gameLocal.isMultiplayer && !( gameCameraRig.IsActive() && !gameCameraRig.ShowsPlayerView() ) ) {
		renderView_t *mutableView = player->GetRenderView();
		if ( mutableView ) {
			idCamera *camera = player->GetPrivateCameraView();
			if ( !camera ) {
				camera = gameLocal.GetCamera();
			}

			if ( camera ) {
				camera->GetViewParms( mutableView );
				Awakening_M01CameraFeedback( mutableView );
			} else {
				gameLocal.CalcFov( player->CalcFov( true ), mutableView->fov_x, mutableView->fov_y );
			}
			view = mutableView;
		}
	
	}
	renderView_t fallView;
	if ( gameLocal.isMultiplayer && player->IsType( jkxMultiplayerPlayer::Type ) &&
		 static_cast<jkxMultiplayerPlayer *>( player )->FallingToDeath( ) ) {
		fallView = *view;
		static_cast<jkxMultiplayerPlayer *>( player )->FallView( fallView );
		view = &fallView;
	} else if ( !gameLocal.isMultiplayer && player->health <= 0 && !gameLocal.GetCamera( ) &&
				!player->GetPrivateCameraView( ) && player->spawnArgs.FindKey( "hurt_camera" ) ) {
		fallView		 = *view;
		fallView.vieworg = player->spawnArgs.GetVector( "hurt_camera" );
		view			 = &fallView;
	}
	bool guiRendered = false;

// openQ4 BEGIN
	// a headset presents first-person gameplay in stereo (and places the listener at the tracked head)
	vrFrameState_t vrFrame;
	float vrTrackingYaw = 0.0f;
	const bool vrStereo = player->GetVRView( vrFrame, vrTrackingYaw ) && vrFrame.stereo;
	if ( !vrStereo || !vrFrame.head.valid ) {
		// place the sound origin for the player
		soundSystem->PlaceListener( view->vieworg, view->viewaxis, player->entityNumber + 1, gameLocal.time, "Undefined" );
	}
	// the eye that is under water is the tracked head, wherever the body's own eye is
	renderView_t liquidView = *view;
	if ( vrStereo ) {
		player->GetVRHeadOrigin( liquidView.vieworg );
	}
	const int eyeLiquidContents = LiquidAtEye( &liquidView );

	// One global ambient mix per listener, including stereo and remote cameras.
	idWorldspawn *world = gameLocal.world;
	if ( world &&
		 ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET || gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) ) {
		const idDict &args = world->spawnArgs;
		world->ambientSet.Update( *world,
								  args.GetString( "ambient_current", args.GetString( "ambient_default", "default" ) ) );
	}

	if ( vrStereo ) {
		pauseSceneValid = false;
		LiquidOverlay( eyeLiquidContents, false );
		VRView( hud, view, vrFrame, vrTrackingYaw );
		if ( net_clientLagOMeter.GetBool() && gameLocal.isClient && !( gameLocal.GetDemoState() == DEMO_PLAYING && ( gameLocal.IsServerDemoPlaying() || gameLocal.IsTimeDemo() ) ) ) {
			gameLocal.lagometer.Draw();
		}
		return;
	}

	// a stereoscopic display: one 3D pass per eye, the 2D over both
	if ( StereoView( hud, view, eyeLiquidContents ) ) {
		pauseSceneValid = false;
		if ( net_clientLagOMeter.GetBool() && gameLocal.isClient && !( gameLocal.GetDemoState() == DEMO_PLAYING && ( gameLocal.IsServerDemoPlaying() || gameLocal.IsTimeDemo() ) ) ) {
			gameLocal.lagometer.Draw();
		}
		return;
	}
// openQ4 END

	renderView_t speedView;
	if ( !menuPaused && !g_skipViewEffects.GetBool( ) && !gameLocal.isMultiplayer &&
		 gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET && SmoothSpeedViewSP( *player, *view, speedView ) ) {
		view = &speedView;
	}
	renderView_t shakenView;
	if ( !menuPaused && !g_skipViewEffects.GetBool( ) && ApplyCameraShake( *view, shakenView ) ) {
		view = &shakenView;
	}
	if ( !menuPaused && gameLocal.isMultiplayer ) {
		idPlayer *local = gameLocal.GetLocalPlayer( );
		if ( local && local->IsType( jkxMultiplayerPlayer::Type ) ) {
			static_cast<jkxMultiplayerPlayer *>( local )->UpdateMasterMusicMP( );
		}
	}

	const bool captureDissolve = !menuPaused && PrepareCampaignDissolve( );
	if ( g_skipViewEffects.GetBool() ) {
		if ( menuPaused ) {
			DrawPausedScene( hud, view, true );
			SingleView( hud, view, RF_GUI_ONLY );
		} else SingleView( hud, view );
	} else {
// openQ4 BEGIN
		// the 3D pass latches the underwater state, so hand it over first
		LiquidOverlay( eyeLiquidContents, false );
// openQ4 END
		if ( player->GetInfluenceMaterial() || player->GetInfluenceEntity() ) {
			pauseSceneValid = false;
			InfluenceVision( hud, view );
			guiRendered = true;
		} else if ( g_doubleVision.GetBool() && gameLocal.time < dvFinishTime ) {
			pauseSceneValid = false;
			DoubleVision( hud, view, dvFinishTime - gameLocal.time );
			guiRendered = false;
		} else {
			DrawPausedScene( hud, view, menuPaused );
		}

// openQ4 BEGIN
		// the flat wash that stands in for the underwater pass, over the world and under the HUD
		LiquidWash();
// openQ4 END

		DrawRetainedViewEffects();

		// Now draw GUI's.
		if ( !guiRendered ) {
			SingleView( hud, view, RF_GUI_ONLY );
		}

		ScreenFade();
	}

	jkxCampaign::Draw( *player );
	if ( !menuPaused && ( captureDissolve || dissolve.start >= 0 ) ) {
		DrawCampaignDissolve( captureDissolve );
	}

	if ( net_clientLagOMeter.GetBool() && gameLocal.isClient && !( gameLocal.GetDemoState() == DEMO_PLAYING && ( gameLocal.IsServerDemoPlaying() || gameLocal.IsTimeDemo() ) ) ) {
		gameLocal.lagometer.Draw();
	}
}

// RAVEN END
