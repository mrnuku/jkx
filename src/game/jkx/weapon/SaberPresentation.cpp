// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "SaberPresentation.h"
#include "SaberSweep.h"
#include "SaberMedia.h"
#include "SaberOffense.h"
#include "../jk3/weapon/SaberProfile.h"
#include "SaberVisual.h"
#include "SaberSuperBreak.h"
#include "WeaponSaber.h"
#include "../ai/Jedi.h"
#include "../hud/ClassicHud.h"
#include "../mp/Player.h"
#include "../entity/GlassPolygon.h"

static idCVar cg_saberTrail( "cg_saberTrail", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
							 "Multiplayer saber trails" );
static idCVar cg_speedTrail( "cg_speedTrail", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_BOOL,
							 "Force Speed body images and multiplayer saber trails" );

namespace jkx {

bool SaberWallEffects( idActor &actor, int index ) {
	const idDict *profile = SaberMediaProfile( actor, index );
	if ( !profile ) {
		return true;
	}
	const bool second =
		!gameLocal.isMultiplayer && SecondBladeStyleJK3( index % 8, profile->GetInt( "bladeStyle2Start" ) );
	if ( profile->GetBool( second ? "noWallMarks2" : "noWallMarks" ) ) {
		return false;
	}
	if ( gameLocal.isMultiplayer || !profile->GetBool( second ? "noIdleEffect2" : "noIdleEffect" ) ) {
		return true;
	}
	saberMoveName_t move = LS_NONE;
	if ( actor.IsType( jkxJedi::Type ) ) {
		jkxJedi &jedi = static_cast<jkxJedi &>( actor );
		if ( jedi.SaberInFlight( ) ) {
			return true;
		}
		move = jedi.HeldMoves( ).Current( );
	} else if ( actor.IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			jkxWeaponSaber &saber = *static_cast<jkxWeaponSaber *>( weapon );
			if ( !saber.HeldForLightning( ) ) {
				return true;
			}
			move = saber.HeldMoves( ).Current( );
		}
	}
	return ( move >= LS_A_TL2BR && move <= LS_A_FLIP_SLASH ) ||
		   ( move >= LS_JUMPATTACK_CART_LEFT && move <= LS_HILT_BASH ) || SaberInTransitionAny( move, true ) ||
		   SaberInSpecialAttack( actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( ) );
}

static int TrailDuration( idActor &actor, int index, int style, bool active, bool flying ) {
	const bool arena   = gameLocal.isMultiplayer;
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	if ( arena && !cg_saberTrail.GetInteger( ) ) {
		return 0;
	}
	saberMoveName_t move  = LS_NONE;
	bool			speed = false;
	if ( actor.IsType( jkxJedi::Type ) ) {
		jkxJedi &jedi = static_cast<jkxJedi &>( actor );
		move		  = jedi.HeldMoves( ).Current( );
		flying		  = flying || ( index < 8 && jedi.SaberInFlight( ) );
	} else if ( actor.IsType( idPlayer::Type ) ) {
		rvWeapon *weapon = static_cast<idPlayer &>( actor ).weapon;
		if ( weapon && weapon->IsType( jkxWeaponSaber::Type ) ) {
			move = static_cast<jkxWeaponSaber *>( weapon )->HeldMoves( ).Current( );
		}
		if ( arena && actor.IsType( jkxMultiplayerPlayer::Type ) ) {
			const jkxMultiplayerPlayer &player = static_cast<jkxMultiplayerPlayer &>( actor );
			speed							   = cg_speedTrail.GetBool( ) && player.ForceSpeedActive( gameLocal.time );
			flying							   = index < 8 && player.SaberFlight( ).rank;
		}
	}
	if ( flying && !arena && !active ) {
		return 0;
	}
	const char *pose = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	// Only the Wampa uses protected split channels. Other captors still
	// own a full-body blend and must not expose stale saber trails.
	if ( !arena && academy && actor.spawnArgs.FindKey( "monsterHolder" ) && idStr::Icmp( pose, "BOTH_HANG_ATTACK" ) ) {
		pose = actor.GetAnimator( )->CurrentAnim( ANIMCHANNEL_ALL )->AnimFullName( );
	}
	const bool	superBreak =
		academy && ( arena ? SaberSuperBreakWindowJK3( pose ) != NULL : SaberSuperBreakTrailJK3SP( pose ) );
	int duration = move > LS_NONE && move < LS_MOVE_MAX ? saberMoveData[ move ].trailLength : 0;
	if ( !arena && pose ) {
		if ( !idStr::Icmp( pose, "BOTH_FJSS_TR_BL" ) || !idStr::Icmp( pose, "BOTH_FJSS_TL_BR" ) ) {
			duration = 300;
		} else if ( academy && !idStr::Icmp( pose, "BOTH_HANG_ATTACK" ) ) {
			duration = 150;
		} else if ( active && !academy && !idStr::Icmp( pose, "BOTH_GESTURE1" ) ) {
			duration = 200;
		}
	}
	return SaberTrailLife( academy, arena, duration, style, speed, superBreak, flying );
}

static saberPulse_t SaberPulse( int entityNumber, float extension ) {
	const float time  = MS2SEC( gameLocal.time );
	const float phase = entityNumber * 2.37f;
	const float core  = 0.62f * idMath::Sin( time * 32.7f + phase ) + 0.38f * idMath::Sin( time * 59.3f - phase );
	const float glow  = 0.57f * idMath::Sin( time * 24.1f - phase ) + 0.43f * idMath::Sin( time * 46.7f + phase );
	// The widening during ignition follows the extended blade, never a wall-clipped tip.
	const float length	   = idMath::ClampFloat( 0.0f, 1.0f, extension ) * SABER_BLADE_LENGTH;
	const float radiusMult = 1.0f + 2.0f * ( 1.0f - length / SABER_BLADE_LENGTH ) / Max( 4.0f, length );
	return { radiusMult * ( 1.0f + 0.095f * core ), radiusMult * ( 1.0f + 0.045f * glow ),
			 0.36f * core + 0.24f * glow };
}

idCVar saberLightRadius( "saberLightRadius", "200", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
						 "saber light radius at full extension in world units, 0 disables lighting", 0.0f, 1024.0f );

} // namespace jkx

static idCVar saberHaloSize( "saberHaloSize", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
							 "scale the saber's optical halo: 0 off, 1 default", 0.0f, 2.5f );

static idCVar saberStreakSize( "saberStreakSize", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
							   "scale the saber's horizontal flare: 0 off, 1 default", 0.0f, 2.5f );

jkxSaberPresentation::~jkxSaberPresentation( ) {
	Clear( );
	if ( trailModel != NULL ) {
		renderModelManager->FreeModel( trailModel );
	}
	if ( haloModel != NULL ) {
		renderModelManager->FreeModel( haloModel );
	}
}

void jkxSaberPresentation::Clear( ) {
	bound		= false;
	combined	= false;
	scorchFrame = -1;
	ClearTrail( );
	ClearBladeHalo( );
	ClearBladeStreak( );
	ClearBladeLight( );
	jkx::ClearSaberBlade( bladeHandles );
}

void jkxSaberPresentation::Present( idActor &actor, const idVec3 &base, const idVec3 &worldTip, const idVec3 &tint,
									float extension, int viewID, const renderView_t *view, bool showTip,
									bool trailActive, bool extras, float radiusScale, int index, bool flying ) {
	const idMaterial *gradient = declManager->FindMaterial( "jkx/saber/blade_gradient", false );
	idVec3			  tip	   = worldTip;
	if ( actor.IsHidden( ) || actor.health <= 0 || gradient == NULL || gradient->TestMaterialFlag( MF_DEFAULTED ) ||
		 extension <= 0.0f || ( tip - base ).LengthSqr( ) < 0.0001f ) {
		Clear( );
		return;
	}
	// Use the posed mesh for the visible endpoint. A movement hull would stop the
	// blade in empty space around the shoulders or between the legs.
	idBounds bounds( base );
	bounds.AddPoint( worldTip );
	idEntity *nearby[ MAX_GENTITIES ];
	const int count = gameLocal.EntitiesTouchingBounds(
		&actor, bounds, CONTENTS_BODY | CONTENTS_CORPSE | CONTENTS_RENDERMODEL, nearby, MAX_GENTITIES );
	for ( int i = 0; i < count; ++i ) {
		idEntity *target = nearby[ i ];
		if ( target == &actor || !target->IsType( idActor::Type ) || target->IsHidden( ) ||
			 target->GetModelDefHandle( ) < 0 ) {
			continue;
		}
		modelTrace_t hit;
		if ( gameRenderWorld->ModelTrace( hit, target->GetModelDefHandle( ), base, tip, 0.0f ) ) {
			tip		= hit.point;
			showTip = false;
			if ( g_debugDamageDetails.GetBool( ) ) {
				gameLocal.Printf( "Saber blade contact %s -> %s: %.2f of %.2f units\n", actor.GetName( ),
								  target->GetName( ), ( tip - base ).Length( ), ( worldTip - base ).Length( ) );
			}
		}
	}
	if ( ( tip - base ).LengthSqr( ) < Square( 0.5f ) ) {
		Clear( );
		return;
	}
	const idDict *profile = jkx::SaberMediaProfile( actor, index );
	const bool	  second  = profile && jkx::SecondBladeStyleJK3( index % 8, profile->GetInt( "bladeStyle2Start" ) );
	// Academy MP consults the primary visibility flags even for group two.
	// Trail and effect selection, however, use both groups in OpenJK.
	const bool alternate		  = second && !gameLocal.isMultiplayer;
	drawBlade					  = !profile || !profile->GetBool( alternate ? "noBlade2" : "noBlade" );
	drawLight					  = !profile || !profile->GetBool( alternate ? "noDlight2" : "noDlight" );
	const jkx::saberPulse_t pulse = jkx::SaberPulse( actor.entityNumber, extension );
	if ( drawBlade ) {
		jkx::PresentSaberBlade( bladeHandles, actor.entityNumber, viewID, base, tip, tint, gradient,
								showTip ? view : NULL, pulse, radiusScale );
	} else {
		jkx::ClearSaberBlade( bladeHandles );
	}
	bound			 = false;
	localBase		 = base;
	localTip		 = tip;
	bladeTint		 = tint;
	bladeExtension	 = extension;
	bladeRadiusScale = radiusScale;
	freeTip			 = showTip;
	drawExtras		 = extras && !g_perfTest_weaponNoFX.GetBool( );
	if ( !drawExtras ) {
		ClearTrail( );
		ClearBladeHalo( );
		ClearBladeStreak( );
		ClearBladeLight( );
		return;
	}
	if ( gameLocal.isNewFrame ) {
		if ( profile ) {
			jkx::SaberProfileEffect( actor, index, "bladeEffect", base, ( tip - base ).ToNormal( ) );
		}
		int style = profile ? profile->GetInt( second ? "trailStyle2" : "trailStyle" ) : 0;
		if ( profile && !gameLocal.isMultiplayer && style < 2 &&
			 !idStr::Icmp( profile->GetString( "saberType" ), "SABER_SITH_SWORD" ) ) {
			style = 1;
		}
		const int	life = jkx::TrailDuration( actor, index, style, trailActive, flying );
		const char *name = style == 1 ? "jk3/saber/sword_trail" : "jkx/saber/hot_trail";
		PresentTrail( base, tip, declManager->FindMaterial( name, false ), tint, actor, viewID, life, style == 1 );
	}
	if ( drawBlade && view != NULL ) {
		PresentBladeHalo( base, tip, tint, *view, viewID != 0, actor, viewID );
		PresentBladeStreak( base, tip, tint, *view, viewID != 0, actor, viewID );
	} else {
		ClearBladeHalo( );
		ClearBladeStreak( );
	}
	combined = profile && profile->GetInt( "numBlades" ) >= 3;
	if ( combined ) {
		lightBase = base;
		lightTip  = tip;
	} else if ( drawLight ) {
		jkx::PresentSaberLight( bladeLightHandle, base, tip, extension, tint, pulse, viewID );
	} else {
		ClearBladeLight( );
	}
}

// Keep the clipped segment relative to its simulation socket. A render
// frame can repeat a tick, so never transform the previous draw's endpoints.
void jkxSaberPresentation::BindBlade( const idVec3 &origin, const idMat3 &axis ) {
	if ( ( !IsVisible( ) && bladeLightHandle == -1 ) || bound ) {
		return;
	}
	localBase = ( localBase - origin ) * axis.Transpose( );
	localTip  = ( localTip - origin ) * axis.Transpose( );
	bound	  = true;
}

void jkxSaberPresentation::UpdateBoundBlade( idActor &actor, const renderEntity_t &hilt, const renderView_t &view ) {
	if ( !bound ) {
		return;
	}
	const idVec3	  base	   = hilt.origin + localBase * hilt.axis;
	const idVec3	  tip	   = hilt.origin + localTip * hilt.axis;
	const idMaterial *gradient = declManager->FindMaterial( "jkx/saber/blade_gradient", false );
	const jkx::saberPulse_t pulse	 = jkx::SaberPulse( actor.entityNumber, bladeExtension );
	if ( drawBlade ) {
		jkx::PresentSaberBlade( bladeHandles, actor.entityNumber, 0, base, tip, bladeTint, gradient,
								freeTip ? &view : NULL, pulse, bladeRadiusScale );
	}
	if ( drawExtras && drawBlade ) {
		PresentBladeHalo( base, tip, bladeTint, view, false, actor, 0 );
		PresentBladeStreak( base, tip, bladeTint, view, false, actor, 0 );
	}
	if ( drawExtras && drawLight && !combined ) {
		jkx::PresentSaberLight( bladeLightHandle, base, tip, bladeExtension, bladeTint, pulse );
	}
}

// CG_DoSaberLight: multi-pronged hilts share one emitter. The longest
// blade and widest tip separation set its size. Longer blades contribute
// proportionately more color, but each tip contributes equally to position.
void jkxSaberPresentation::CombineLights( idActor &actor, int viewID, jkxSaberPresentation *const blades[ 8 ] ) {
	jkxSaberPresentation *first = NULL;
	idVec3				  tips[ 8 ];
	idVec3				  center	= vec3_origin;
	idVec3				  color		= vec3_origin;
	float				  total		= 0.0f;
	float				  diameter	= 0.0f;
	float				  extension = 0.0f;
	int					  count		= 0;
	for ( int i = 0; i < 8; ++i ) {
		jkxSaberPresentation *blade = blades[ i ];
		if ( !blade ) {
			continue;
		}
		if ( !blade->combined || !blade->drawExtras || !blade->drawLight ) {
			blade->ClearBladeLight( );
			continue;
		}
		if ( !first ) {
			first = blade;
		} else {
			blade->ClearBladeLight( );
		}
		const float length = ( blade->lightTip - blade->lightBase ).Length( );
		diameter		   = Max( diameter, length * 2.0f );
		for ( int j = 0; j < count; ++j ) {
			diameter = Max( diameter, ( blade->lightTip - tips[ j ] ).Length( ) );
		}
		tips[ count++ ] = blade->lightTip;
		center += blade->lightTip;
		color += blade->bladeTint * length;
		total += length;
		extension = Max( extension, blade->bladeExtension );
	}
	if ( first ) {
		center			  = count > 1 ? center / float( count ) : ( first->lightBase + first->lightTip ) * 0.5f;
		const idVec3 half = ( first->lightTip - first->lightBase ) * 0.5f;
		jkx::PresentSaberLight( first->bladeLightHandle, center - half, center + half, extension, color / total,
								jkx::SaberPulse( actor.entityNumber, extension ), viewID,
								diameter / ( 2.0f * jkx::SABER_BLADE_LENGTH ) );
	}
}

void jkxSaberPresentation::ClearTrail( ) {
	haveIdlePose = false;
	ReleaseTrailStrip( );
}

void jkxSaberPresentation::ReleaseTrailStrip( ) {
	trailCount = 0;
	if ( trailHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( trailHandle );
		trailHandle = -1;
	}
}

void jkxSaberPresentation::ClearBladeLight( ) {
	jkx::ClearSaberLight( bladeLightHandle );
}

void jkxSaberPresentation::ClearBladeHalo( ) {
	if ( haloHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( haloHandle );
		haloHandle = -1;
	}
}

void jkxSaberPresentation::PresentBladeHalo( const idVec3 &base, const idVec3 &tip, const idVec3 &tint,
											 const renderView_t &view, bool firstPerson, idActor &actor, int viewID ) {
	const float scale = saberHaloSize.GetFloat( );
	if ( scale <= 0.0f ) {
		ClearBladeHalo( );
		return;
	}
	const idMaterial *material = declManager->FindMaterial( "jkx/saber/blade_halo", false );
	if ( material == NULL || material->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearBladeHalo( );
		return;
	}
	const idVec3 origin	   = ( base + tip ) * 0.5f;
	const float	 viewDepth = ( origin - view.vieworg ) * view.viewaxis[ 0 ];
	if ( viewDepth <= 8.0f ) {
		ClearBladeHalo( );
		return;
	}
	if ( haloModel == NULL ) {
		haloModel = renderModelManager->AllocModel( );
	}
	if ( scale != haloModelScale ) {
		ClearBladeHalo( );
		haloModelScale = scale;
		haloModel->InitEmpty( "_saber_halo" );
		srfTriangles_t *quad = haloModel->AllocSurfaceTriangles( 4, 6 );
		quad->numVerts		 = 4;
		quad->numIndexes	 = 6;
		quad->bounds.Clear( );
		quad->tangentsCalculated  = true;
		const idVec3	points[]  = { idVec3( 0, -1.5f, -9 ), idVec3( 0, 1.5f, -9 ), idVec3( 0, 1.5f, 9 ),
									  idVec3( 0, -1.5f, 9 ) };
		const glIndex_t indices[] = { 0, 1, 2, 0, 2, 3 };
		for ( int i = 0; i < 4; ++i ) {
			quad->verts[ i ].Clear( );
			quad->verts[ i ].xyz = points[ i ] * scale;
			quad->bounds.AddPoint( quad->verts[ i ].xyz );
		}
		memcpy( quad->indexes, indices, sizeof( indices ) );
		modelSurface_t surface = { };
		surface.shader		   = material;
		surface.geometry	   = quad;
		haloModel->AddSurface( surface );
	}

	// Aim the flare quad at the view with its long edge along the blade.
	const idVec3 normal = view.viewaxis[ 0 ];
	const idVec3 blade	= tip - base;
	idVec3		 along	= blade - normal * ( blade * normal );
	if ( along.Normalize( ) < 0.01f ) {
		along = view.viewaxis[ 2 ];
	}
	idVec3 across;
	across.Cross( along, normal );
	float motion = 0.0f;
	if ( trailCount >= 2 ) {
		const float step = float( Max( 1, trail[ 0 ].time - trail[ 1 ].time ) );
		motion = idMath::ClampFloat( 0.0f, 1.0f, ( trail[ 0 ].tip - trail[ 1 ].tip ).Length( ) / ( 0.65f * step ) );
	}
	const float extension = idMath::ClampFloat( 0.0f, 1.0f, blade.Length( ) / jkx::SABER_BLADE_LENGTH );
	const float intensity =
		extension * ( 0.065f + 0.15f * motion ) * ( jkxWeaponPresentation::UseHDRBloom( ) ? 0.5f : 1.0f ) *
		( firstPerson ? 0.60f * idMath::ClampFloat( 0.0f, 1.0f, ( viewDepth - 8.0f ) / 28.0f ) : 1.0f );
	const float	   spread				 = ( 14.0f + 36.0f * extension ) * scale;
	const idVec3   color				 = tint * intensity;
	renderEntity_t halo					 = { };
	halo.entityNum						 = actor.entityNumber;
	halo.origin							 = origin;
	halo.axis							 = idMat3( normal, across, along );
	halo.hModel							 = haloModel;
	halo.bounds							 = haloModel->Bounds( &halo ).Expand( spread );
	halo.noShadow						 = true;
	halo.allowSurfaceInViewID			 = viewID;
	halo.shaderParms[ SHADERPARM_RED ]	 = color.x;
	halo.shaderParms[ SHADERPARM_GREEN ] = color.y;
	halo.shaderParms[ SHADERPARM_BLUE ]	 = color.z;
	halo.shaderParms[ SHADERPARM_ALPHA ] = spread;
	if ( haloHandle == -1 ) {
		haloHandle = gameRenderWorld->AddEntityDef( &halo );
		if ( jkx::LogEnabled( d_weapon, 3 ) ) {
			gameLocal.Printf( "SABER_HALO actor=%s handle=%d size=%.2f\n", actor.GetName( ), haloHandle,
							  double( scale ) );
		}
	} else {
		gameRenderWorld->UpdateEntityDef( haloHandle, &halo );
	}
}

void jkxSaberPresentation::ClearBladeStreak( ) {
	if ( streakHandle != -1 ) {
		gameRenderWorld->FreeEntityDef( streakHandle );
		streakHandle = -1;
	}
}

void jkxSaberPresentation::PresentBladeStreak( const idVec3 &base, const idVec3 &tip, const idVec3 &tint,
											   const renderView_t &view, bool firstPerson, idActor &actor,
											   int viewID ) {
	const float scale = saberStreakSize.GetFloat( );
	if ( scale <= 0.0f ) {
		ClearBladeStreak( );
		return;
	}
	idVec3 toEye = view.vieworg - tip;
	toEye.Normalize( );
	idVec3		direction = tip - base;
	const float extension = direction.Normalize( ) / jkx::SABER_BLADE_LENGTH;
	const float alignment = direction * toEye;
	const float depth	  = ( tip - view.vieworg ) * view.viewaxis[ 0 ];
	if ( alignment <= 0.87f || depth <= 12.0f || extension < 0.15f ) {
		ClearBladeStreak( );
		return;
	}
	trace_t sight;
	gameLocal.TracePoint( &actor, sight, view.vieworg, tip, MASK_SOLID, &actor );
	const idMaterial *material = declManager->FindMaterial( "jkx/saber/blade_streak", false );
	if ( sight.fraction < 1.0f || material == NULL || material->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearBladeStreak( );
		return;
	}

	const float	   cone		 = idMath::ClampFloat( 0.0f, 1.0f, ( alignment - 0.87f ) / 0.12f );
	const float	   strength	 = cone * ( 0.55f + 0.45f * cone ) * extension;
	const float	   baseWidth = Min( 52.0f + 72.0f * cone, depth * 1.25f );
	const float	   width	 = Min( baseWidth * scale, depth * 2.5f );
	const float	   height	 = width * 0.10f;
	const idVec3   white( 1.0f, 1.0f, 1.0f );
	const idVec3   color						   = ( tint + ( white - tint ) * 0.45f ) * strength;
	renderEntity_t streak						   = { };
	streak.entityNum							   = actor.entityNumber;
	streak.origin								   = tip;
	streak.axis									   = view.viewaxis;
	streak.hModel								   = renderModelManager->FindModel( "_sprite" );
	streak.customShader							   = material;
	streak.bounds								   = idBounds( vec3_origin ).Expand( width * 0.5f );
	streak.noShadow								   = true;
	streak.allowSurfaceInViewID					   = viewID;
	streak.shaderParms[ SHADERPARM_RED ]		   = color.x;
	streak.shaderParms[ SHADERPARM_GREEN ]		   = color.y;
	streak.shaderParms[ SHADERPARM_BLUE ]		   = color.z;
	streak.shaderParms[ SHADERPARM_ALPHA ]		   = 1.0f;
	streak.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = width;
	streak.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = height;
	if ( streakHandle == -1 ) {
		streakHandle = gameRenderWorld->AddEntityDef( &streak );
		if ( jkx::LogEnabled( d_weapon, 3 ) ) {
			gameLocal.Printf( "JKX_SABER_STREAK actor=%s camera=%s alignment=%.3f size=%.2f width=%.1f\n",
							  actor.GetName( ), firstPerson ? "first" : "third", double( alignment ), double( scale ),
							  double( width ) );
		}
	} else {
		gameRenderWorld->UpdateEntityDef( streakHandle, &streak );
	}
}

void jkxSaberPresentation::PresentTrail( const idVec3 &base, const idVec3 &tip, const idMaterial *material,
										 const idVec3 &tint, idActor &actor, int viewID, int life, bool sword ) {
	if ( material == NULL || material->TestMaterialFlag( MF_DEFAULTED ) ) {
		ClearTrail( );
		return;
	}
	const bool active = life > 0;
	const bool		  arena		   = gameLocal.isMultiplayer;
	const bool		  academyArena = arena && actor.GetGameTitle( ) == jkx::GAME_JK3;
	const int		  trailMode	   = cg_saberTrail.GetInteger( );
	const trailPose_t sample	   = { base, tip + ( tip - base ).ToNormal( ) * 3.0f, gameLocal.time };
	// Both MP clients track the blade between attacks so the first sweep starts
	// at the last idle pose. Keep this sample separate from still fading quads.
	const bool remember = arena && trailMode && !active;
	if ( haveIdlePose && ( sword != swordTrail || jkx::SaberTrailStale( arena, gameLocal.time - idlePose.time ) ||
						   ( base - idlePose.base ).LengthSqr( ) > Square( jkx::SABER_MAX_POSE_STEP ) ||
						   ( sample.tip - idlePose.tip ).LengthSqr( ) > Square( jkx::SABER_MAX_POSE_STEP ) ) ) {
		haveIdlePose = false;
	}
	const bool due =
		( haveIdlePose || trailCount )
			? jkx::SaberTrailSampleDue( academyArena,
										gameLocal.time - ( haveIdlePose ? idlePose.time : trail[ 0 ].time ), trailMode )
			: true;
	if ( remember && due ) {
		idlePose	 = sample;
		haveIdlePose = true;
	}
	if ( !active ) {
		// Deactivation stops new segments. Already emitted quads finish fading.
		if ( trailCount < 2 || gameLocal.time - trail[ 0 ].time >= trailLife ) {
			ReleaseTrailStrip( );
			swordTrail = sword;
			return;
		}
		life = trailLife;
	}
	if ( trailCount > 0 &&
		 ( sword != swordTrail ||
		   ( active && jkx::SaberTrailStale( gameLocal.isMultiplayer, gameLocal.time - trail[ 0 ].time ) ) ||
		   ( base - trail[ 0 ].base ).LengthSqr( ) > ( jkx::SABER_MAX_POSE_STEP * jkx::SABER_MAX_POSE_STEP ) ||
		   ( tip - trail[ 0 ].tip ).LengthSqr( ) > ( jkx::SABER_MAX_POSE_STEP * jkx::SABER_MAX_POSE_STEP ) ) ) {
		ReleaseTrailStrip( );
		if ( !active ) {
			return;
		}
	}
	swordTrail = sword;
	trailLife  = life;
	if ( active && due ) {
		const int added = haveIdlePose ? 2 : 1;
		trailCount		= Min( trailCount + added, TRAIL_SAMPLES );
		for ( int i = trailCount - 1; i >= added; --i ) {
			trail[ i ] = trail[ i - added ];
		}
		if ( haveIdlePose ) {
			trail[ 1 ]			  = idlePose;
			trail[ 1 ].breakAfter = true;
			haveIdlePose		  = false;
		}
		trail[ 0 ] = sample;
	}
	const int	  cutoff = gameLocal.time - life;
	// Keep the first older sample so the tail can end between simulation ticks.
	int numPoses = 1;
	while ( numPoses < trailCount && trail[ numPoses - 1 ].time > cutoff ) {
		++numPoses;
	}
	if ( numPoses < 2 ) {
		return;
	}
	if ( trailModel == NULL ) {
		trailModel = renderModelManager->AllocModel( );
	}
	trailModel->InitEmpty( "_saber_trail" );
	// Each pair of samples makes a tapered section of the swept blade. The
	// hilt end pulls inward faster, so quick turns read as a flat slash.
	static const float	 across[]	= { 0.0f, 0.07f, 0.94f, 1.0f };
	static const float	 feather[]	= { 0.0f, 0.94f, 1.0f, 0.18f };
	static constexpr int columns	= sizeof( across ) / sizeof( across[ 0 ] );
	const int			 numVerts	= numPoses * columns;
	const int			 numIndexes = ( numPoses - 1 ) * ( columns - 1 ) * 6;
	srfTriangles_t		*geometry	= trailModel->AllocSurfaceTriangles( numVerts, numIndexes );
	geometry->numVerts				= numVerts;
	geometry->numIndexes			= numIndexes;
	geometry->bounds.Clear( );
	geometry->tangentsCalculated = true;
	for ( int i = 0; i < numPoses; ++i ) {
		trailPose_t pose = trail[ i ];
		if ( pose.time < cutoff ) {
			const trailPose_t &newer	= trail[ i - 1 ];
			const float		   fraction = float( cutoff - pose.time ) / ( newer.time - pose.time );
			pose.base += ( newer.base - pose.base ) * fraction;
			pose.tip += ( newer.tip - pose.tip ) * fraction;
			pose.time = cutoff;
		}
		const float age	  = idMath::ClampFloat( 0.0f, 1.0f, float( gameLocal.time - pose.time ) / life );
		const float inner = 0.08f + 0.34f * age;
		const float outer = 1.0f - 0.06f * age;
		// Hold a bright sheet over the most recent part of the swing, then
		// quickly return it to its blade color as the older portion fades.
		const float	 decay		= idMath::ClampFloat( 0.0f, 1.0f, ( age - 0.32f ) / 0.68f );
		const float	 brightness = 1.0f - Square( decay ) * ( 3.0f - 2.0f * decay );
		const idVec3 center =
			tint + ( idVec3( 1.0f, 1.0f, 1.0f ) - tint ) * ( ( 1.0f - jkx::SABER_CORE_TINT ) * brightness );
		for ( int j = 0; j < columns; ++j ) {
			const float	 along	= inner + ( outer - inner ) * across[ j ];
			const idVec3 color	= ( j == 0 || j == columns - 1 ) ? tint : center;
			const idVec3 energy =
				sword ? idVec3( 32.0f, 32.0f, 32.0f ) * ( brightness / 255.0f ) : color * ( brightness * feather[ j ] );
			idDrawVert	&vertex = geometry->verts[ i * columns + j ];
			vertex.Clear( );
			vertex.st.Set( age, 0.99f * ( 1.0f - across[ j ] ) );
			vertex.xyz = pose.base + ( pose.tip - pose.base ) * along - base;
			vertex.SetColor( PackColor( idVec4( energy.x, energy.y, energy.z, 1.0f ) ) );
			geometry->bounds.AddPoint( vertex.xyz );
		}
	}
	glIndex_t *indices = geometry->indexes;
	for ( int i = 0; i < numPoses - 1; ++i ) {
		if ( trail[ i ].breakAfter ) {
			continue;
		}
		for ( int j = 0; j < columns - 1; ++j ) {
			const int first = i * columns + j;
			*indices++		= first;
			*indices++		= first + 1;
			*indices++		= first + columns + 1;
			*indices++		= first;
			*indices++		= first + columns + 1;
			*indices++		= first + columns;
		}
	}
	geometry->numIndexes   = int( indices - geometry->indexes );
	modelSurface_t surface = { };
	surface.shader		   = material;
	surface.geometry	   = geometry;
	trailModel->AddSurface( surface );
	renderEntity_t ribbon		   = { };
	ribbon.allowSurfaceInViewID	   = viewID;
	ribbon.weaponDepthHackInViewID = viewID;
	ribbon.entityNum			   = actor.entityNumber;
	ribbon.origin				   = base;
	ribbon.axis					   = mat3_identity;
	ribbon.bounds				   = geometry->bounds.Expand( 1.0f );
	ribbon.hModel				   = trailModel;
	ribbon.noShadow				   = true;
	ribbon.forceUpdate			   = true;
	if ( trailHandle == -1 ) {
		trailHandle = gameRenderWorld->AddEntityDef( &ribbon );
		if ( jkx::LogEnabled( d_weapon, 3 ) ) {
			gameLocal.Printf( "SABER_TRAIL actor=%s handle=%d\n", actor.GetName( ), trailHandle );
		}
	} else {
		gameRenderWorld->UpdateEntityDef( trailHandle, &ribbon );
	}
}

void jkxSaberPresentation::PresentScorch( idActor &actor, const trace_t &solid, bool bladeExposed, int index ) {
	if ( !gameLocal.isNewFrame || scorchFrame == gameLocal.framenum ) {
		return;
	}
	if ( !bladeExposed || solid.fraction >= 1.0f || !jkx::SaberWallEffects( actor, index ) ) {
		scorchFrame = -1;
		return;
	}
	const idMaterial *collision = solid.c.material;
	if ( collision != NULL && collision->IsDrawn( ) && ( collision->GetSurfaceFlags( ) & SURF_NOIMPACT ) != 0 ) {
		scorchFrame = -1;
		return;
	}
	const int  entityNumber = solid.c.entityNum;
	const bool world		= entityNumber == ENTITYNUM_WORLD;
	qhandle_t  handle		= -1;
	idVec3	   origin		= vec3_origin;
	idMat3	   axis			= mat3_identity;
	if ( !world ) {
		idEntity *entity = gameLocal.GetTraceEntity( solid );
		// Project onto architectural brush entities as well as the world.
		if ( entity == NULL || !( entity->IsType( idStaticEntity::Type ) || entity->IsType( idMover::Type ) ||
								  entity->IsType( idMover_Binary::Type ) ) ) {
			scorchFrame = -1;
			return;
		}
		const renderEntity_t *render = entity->GetRenderEntity( );
		handle						 = entity->GetModelDefHandle( );
		if ( handle < 0 || render == NULL || render->hModel == NULL ||
			 render->hModel->IsDynamicModel( ) != DM_STATIC ) {
			scorchFrame = -1;
			return;
		}
		origin = render->origin;
		axis   = render->axis;
	}

	const idMat3 local		 = axis.Transpose( );
	const idDict *profile	  = gameLocal.isMultiplayer ? NULL : jkx::SaberMediaProfile( actor, index );
	const int	  blades	  = profile ? idMath::ClampInt( 1, 8, profile->GetInt( "numBlades", "1" ) ) : 1;
	if ( blades == 1 || !jk2::RandomInteger( gameLocal.random, blades ) ) {
		const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/saber_contact", false );
		if ( effect ) {
			gameLocal.PlayEffect( effect, solid.endpos, solid.c.normal.ToMat3( ) );
		}
	}
	const idVec3 point		 = ( solid.endpos - origin ) * local;
	const idVec3 normal		 = solid.c.normal * local;
	idVec3		 along		 = point - scorchPoint;
	const float	 planeOffset = along * normal;
	along -= normal * planeOffset;
	const float distance   = along.Normalize( );
	const bool	continuous = scorchFrame == gameLocal.framenum - 1 && scorchEntity == entityNumber &&
							 normal * scorchNormal >= 0.97f && idMath::Fabs( planeOffset ) <= 0.9f && distance <= 48.0f;
	scorchFrame			   = gameLocal.framenum;
	scorchEntity		   = entityNumber;
	if ( continuous && ( blades == 1 || !jk2::RandomInteger( gameLocal.random, blades ) ) ) {
		jkx::SaberWallSound( actor, index, solid.endpos );
	}
	if ( continuous && distance < 0.45f ) {
		return;
	}
	scorchPoint	 = point;
	scorchNormal = normal;
	if ( !continuous || !g_decals.GetBool( ) ) {
		return;
	}

	const idVec3 outward   = normal * axis;
	const idVec3 direction = along * axis;
	const idVec3 across	   = direction.Cross( outward );
	const idVec3 current   = solid.endpos;
	if ( world && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP && actor.GetGameTitle( ) == jkx::GAME_JK3 &&
		 gameLocal.GetLocalPlayer( ) && gameLocal.GetLocalPlayer( )->GetInstance( ) == actor.GetInstance( ) &&
		 jkx::DynamicScorchJK3MP( current, direction, outward, distance ) ) {
		return;
	}
	// Include a shallow margin for imported visual surfaces behind clip brushes.
	constexpr float depth			 = 4.0f;
	const idVec3	end				 = current + direction * 0.18f - outward * depth;
	const idVec3	start			 = current - direction * ( distance + 0.18f ) - outward * depth;
	const idVec3	projectionOrigin = current + outward * depth;

	struct scorchLayer_t {
		const char *name;
		float		halfWidth;
	};

	// Raven's CG_CreateSaberMarks lays down the burn first and backdates the glow
	// so it fades sooner. Here each layer's decalInfo controls its lifetime.
	static const scorchLayer_t layers[] = { { "jkx/saber/scorch", 1.30f }, { "jkx/saber/scorch_heat", 4.55f } };
	for ( const scorchLayer_t &layer : layers ) {
		const idVec3   side = across * layer.halfWidth;
		idFixedWinding winding;
		winding += idVec5( start - side, idVec2( 0, 0 ) );
		winding += idVec5( end - side, idVec2( 0, 1 ) );
		winding += idVec5( end + side, idVec2( 1, 1 ) );
		winding += idVec5( start + side, idVec2( 1, 0 ) );
		const idMaterial *mark = declManager->FindMaterial( layer.name );
		if ( world ) {
			gameRenderWorld->ProjectDecalOntoWorld( winding, projectionOrigin, true, 1.0f, mark, gameLocal.time );
		} else {
			gameRenderWorld->ProjectDecal( handle, winding, projectionOrigin, true, 1.0f, mark, gameLocal.time );
		}
	}
	if ( jkx::LogEnabled( d_weapon, 3 ) ) {
		gameLocal.Printf( "JKX_SABER_SCORCH actor=%s entity=%d distance=%.2f point=%s material=%s\n", actor.GetName( ),
						  entityNumber, double( distance ), current.ToString( 2 ),
						  collision != NULL ? collision->GetName( ) : "<none>" );
	}
}

namespace jkx {

static int	  clashStarted = -1;
static idVec3 clashPoint;

void BladeClashEffect( const idVec3 &point ) {
	clashStarted = gameLocal.isClient ? gameLocal.realClientTime : gameLocal.time;
	clashPoint	 = point;
}

void ClearBladeClash( ) {
	clashStarted = -1;
}

// Snapshot replay may finish between simulation ticks. Sample the channels
// at the client view boundary without requesting a new animation update.
static void TraceSaberView( ) {
	if ( !gameLocal.isClient || !cvarSystem->GetCVarBool( "d_predictionLog" ) ||
		 !cvarSystem->GetCVarBool( "d_saberBattleLog" ) || gameLocal.GameVariant( ) != gameVariant_t::JK2MP ) {
		return;
	}
	for ( int slot = 0; slot < gameLocal.numClients; ++slot ) {
		idPlayer *player = gameLocal.GetClientByNum( slot );
		if ( !player || player->spectating || player->health <= 0 ) {
			continue;
		}
		const idAnimBlend *torso = player->GetAnimator( )->CurrentAnim( ANIMCHANNEL_TORSO );
		if ( !torso || !torso->AnimNum( ) || torso->GetEndTime( ) < 0 ) {
			continue;
		}
		gameLocal.Printf( "JKX_SABER_VIEW slot=%d time=%d torso=%s frame=%d start=%d end=%d\n", slot,
						  gameLocal.realClientTime, torso->AnimName( ),
						  torso->GetFrameNumber( gameLocal.realClientTime ), torso->GetStartTime( ),
						  torso->GetEndTime( ) );
	}
}

// Outcast CG_SaberClashFlare starts 50 ms into a 150 ms shrinking flash.
void DrawBladeClash( const renderView_t &view ) {
	TraceSaberView( );
	const int age = ( gameLocal.isClient ? gameLocal.realClientTime : gameLocal.time ) - clashStarted;
	if ( clashStarted < 0 || age < 0 || age >= 100 ) {
		return;
	}
	const idVec3 delta = clashPoint - view.vieworg;
	const float	 depth = delta * view.viewaxis[ 0 ];
	if ( depth < 0.2f ) {
		return;
	}
	trace_t trace;
	gameLocal.TracePoint( NULL, trace, view.vieworg, clashPoint, CONTENTS_SOLID, NULL );
	if ( trace.fraction < 1.0f ) {
		return;
	}
	const float x =
		320.0f * ( 1.0f - ( delta * view.viewaxis[ 1 ] ) / ( depth * idMath::Tan( DEG2RAD( view.fov_x * 0.5f ) ) ) );
	const float y =
		240.0f * ( 1.0f - ( delta * view.viewaxis[ 2 ] ) / ( depth * idMath::Tan( DEG2RAD( view.fov_y * 0.5f ) ) ) );
	const float size = SaberClashSize( gameLocal.GameVariant( ) == gameVariant_t::JK3MP, age, delta.Length( ) );
	if ( size <= 0 ) {
		return;
	}
	idUserInterface *gui = StatusDocument( STATUS_FLASH );
	if ( !gui ) {
		return;
	}
	gui->SetStateBool( "clash", true );
	gui->SetStateFloat( "x", x );
	gui->SetStateFloat( "y", y );
	gui->SetStateFloat( "size", size );
	const int now = gameLocal.isClient ? gameLocal.realClientTime : gameLocal.time;
	gui->StateChanged( now );
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	gui->Redraw( now );
	renderSystem->SetUseUIViewportFor2D( viewport );
	if ( gameLocal.isClient && cvarSystem->GetCVarBool( "d_predictionLog" ) ) {
		gameLocal.Printf( "JKX_CLASH_DRAW age=%d size=%.3f point=%s\n", age, size, clashPoint.ToString( 2 ) );
	}
}
}
