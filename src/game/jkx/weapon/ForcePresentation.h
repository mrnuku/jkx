#pragma once
#include "../force/Powers.h"
#include "DeployedCharge.h"
#include "ThermalProjectile.h"
#include "TripMine.h"

namespace jkx {

inline bool PlayForceCue( idEntity &caster, const char *key ) {
	if ( !gameLocal.isNewFrame ) {
		return false;
	}
	const idDict *assets = gameLocal.FindEntityDefDict( "force_assets", false );
	const char	 *name	 = assets != NULL ? assets->GetString( key ) : "";
	if ( *name != '\0' ) {
		const idSoundShader *shader = declManager->FindSound( name, false );
		if ( shader != NULL ) {
			return caster.StartSoundShader( shader, SND_CHANNEL_BODY3, 0, false, NULL );
		}
	}
	return false;
}

inline bool FirstPersonForceView( idActor &actor ) {
	return &actor == gameLocal.GetLocalPlayer( ) && !pm_thirdPerson.GetBool( ) && pm_modelView.GetInteger( ) != 1;
}

inline bool ForceHandOrigin( idActor &actor, idVec3 &point ) {
	const jointHandle_t hand = actor.GetAnimator( )->GetJointHandle( "lhand" );
	idMat3				axis;
	return hand != INVALID_JOINT && actor.GetJointWorldTransform( hand, gameLocal.time, point, axis );
}

inline void ClearForceGlows( idList<qhandle_t> &handles, int keep = 0 ) {
	while ( handles.Num( ) > keep ) {
		const int last = handles.Num( ) - 1;
		gameRenderWorld->FreeEntityDef( handles[ last ] );
		handles.RemoveIndex( last );
	}
}

// Outcast CG_ForcePushBlur emits mirrored puffs that drift at 55 units/s.
// CG_AddPuff fades their RGB and grows their radius from 8 to 10 over 120 ms.
inline void DrawForceGlow( idActor &actor, idList<qhandle_t> &handles, int &slot, const idVec3 &origin, bool red,
						   const renderView_t &view, int viewID ) {
	const float depth = ( origin - view.vieworg ) * view.viewaxis[ 0 ];
	if ( depth <= 1.0f ) {
		return;
	}
	// The first-person camera can sit only a few units behind the casting hand.
	const float	   scale		   = viewID ? Min( 1.0f, depth / 100.0f ) : 1.0f;
	const idVec3   color		   = red ? idVec3( 60, 8, 8 ) : idVec3( 24, 32, 40 );
	renderEntity_t sprite		   = { };
	sprite.entityNum			   = actor.entityNumber;
	sprite.hModel				   = renderModelManager->FindModel( "_sprite" );
	sprite.customShader			   = declManager->FindMaterial( "jk2/force/puff" );
	sprite.noShadow				   = true;
	sprite.weaponDepthHackInViewID = viewID;
	sprite.allowSurfaceInViewID	   = viewID;
	sprite.bounds				   = idBounds( vec3_origin ).Expand( 10.0f );
	for ( int phase = 0; phase < 4; ++phase ) {
		const int	age								   = ( gameLocal.time + phase * 30 ) % 120;
		const float life							   = age / 120.0f;
		const float brightness						   = ( 1.0f - life ) / 255.0f;
		sprite.shaderParms[ SHADERPARM_RED ]		   = color.x * brightness;
		sprite.shaderParms[ SHADERPARM_GREEN ]		   = color.y * brightness;
		sprite.shaderParms[ SHADERPARM_BLUE ]		   = color.z * brightness;
		sprite.shaderParms[ SHADERPARM_ALPHA ]		   = 1.0f;
		sprite.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = ( 16.0f + 4.0f * life ) * scale;
		sprite.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = sprite.shaderParms[ SHADERPARM_SPRITE_WIDTH ];
		for ( int sign = -1; sign <= 1; sign += 2 ) {
			sprite.axis = view.viewaxis;
			sprite.axis[ 1 ] *= sign;
			sprite.axis[ 2 ] *= sign;
			sprite.origin = origin + view.viewaxis[ 1 ] * ( sign * 55.0f * MS2SEC( age ) * scale );
			if ( slot == handles.Num( ) ) {
				handles.Append( gameRenderWorld->AddEntityDef( &sprite ) );
			} else {
				gameRenderWorld->UpdateEntityDef( handles[ slot ], &sprite );
			}
			++slot;
		}
	}
}

// Render the live pose only in the sensing player's view. Never change the target's materials.
inline void PresentSight( idActor &viewer, const renderView_t &view, int rank, idList<qhandle_t> &handles, int &slot ) {
	const int viewArea = gameRenderWorld->PointInArea( view.vieworg );
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( ent == &viewer || ent->IsHidden( ) || !ent->GetRenderEntity( )->hModel ) {
			continue;
		}
		const bool actor = ent->IsType( idActor::Type );
		const bool hint	  = ent->spawnArgs.GetBool( "forcevisible" ) || ent->spawnArgs.GetBool( "force_visible" );
		const bool object = ent->IsType( idItem::Type ) || ent->IsType( jkxDeployedCharge::Type ) ||
							ent->IsType( jkxThermalProjectile::Type ) || ent->IsType( jkxTripMine::Type ) ||
							ent->spawnArgs.GetBool( "floor_station" );
		if ( !hint && !( actor ? ent->health > 0 : object ) ) {
			continue;
		}
		idVec3		dir		 = ent->GetPhysics( )->GetOrigin( ) - view.vieworg;
		const float distance = dir.Normalize( );
		if ( !SightVisible( rank, actor, hint, distance, dir * view.viewaxis[ 0 ] ) ) {
			continue;
		}
		renderEntity_t image				  = *ent->GetRenderEntity( );
		// A Sight projection spans the sensed object and the viewer. Q4 links deferred
		// render entities by their supplied local bounds, independently of the source.
		image.entityNum	   = ent->entityNumber;
		image.callbackData = NULL;
		image.callback	   = NULL;
		const int area	   = gameRenderWorld->PointInArea( image.origin );
		if ( viewArea >= 0 && area != viewArea ) {
			image.bounds = image.hModel->Bounds( &image );
			image.bounds.AddPoint( ( view.vieworg - image.origin ) * image.axis.Transpose( ) );
			image.callback = idEntity::ModelCallback;
		}
		image.noShadow						  = true;
		image.suppressSurfaceInViewID		  = 0;
		image.allowSurfaceInViewID			  = viewer.entityNumber + 1;
		image.weaponDepthHackInViewID		  = image.allowSurfaceInViewID;
		image.customShader					  = declManager->FindMaterial( "jk3/force/sight" );
		// CG_AddForceSightShell. Authored hints override ordinary team colors.
		const bool blue						  = hint || ( actor && *ent->spawnArgs.GetString( "message" ) );
		const bool enemy					  = actor && static_cast<idActor *>( ent )->team != viewer.team;
		image.shaderParms[ SHADERPARM_RED ]	  = !blue && ( !actor || enemy ) ? 0.21f : 0.02f;
		image.shaderParms[ SHADERPARM_GREEN ] = !blue && !enemy ? 0.21f : 0.025f;
		image.shaderParms[ SHADERPARM_BLUE ]  = blue ? 0.21f : 0.025f;
		image.shaderParms[ SHADERPARM_ALPHA ] = 1.0f;
		if ( slot == handles.Num( ) ) {
			handles.Append( gameRenderWorld->AddEntityDef( &image ) );
		} else {
			gameRenderWorld->UpdateEntityDef( handles[ slot ], &image );
		}
		++slot;
	}
}

inline void PresentForceGlow( idActor &actor, idList<qhandle_t> &handles ) {
	const int			  now	  = gameLocal.time;
	const bool			  thrown  = actor.spawnArgs.GetInt( "forcePushTime" ) > now;
	const bool			  gripped = actor.spawnArgs.GetInt( "force_grip_until" ) > now;
	const bool			  pushing = actor.spawnArgs.GetInt( "forcePushUntil" ) > now;
	idEntityPtr<idEntity> target;
	target.SetSpawnId(
		actor.spawnArgs.GetInt( "force_grip_target", actor.spawnArgs.GetString( "npc_force_target", "0" ) ) );
	const idEntity *victim	 = target.GetEntity( );
	const bool		gripping = victim != NULL && victim->spawnArgs.GetInt( "force_grip_until" ) > now &&
							   victim->spawnArgs.GetInt( "force_grip_owner" ) == gameLocal.GetSpawnId( &actor );
	const int  sight	= &actor == gameLocal.GetLocalPlayer( ) ? ActiveRank( actor, campaignPower_t::Sight ) : 0;
	const bool draining = ActiveRank( actor, campaignPower_t::Drain ) != 0;
	const bool drained	= actor.spawnArgs.GetInt( "force_drained_until" ) > now;
	if ( !( sight || draining || drained || thrown || gripped || pushing || gripping ) || actor.IsHidden( ) ||
		 gameLocal.inCinematic || g_perfTest_weaponNoFX.GetBool( ) ) {
		ClearForceGlows( handles );
		return;
	}
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer ? viewer->GetRenderView( ) : NULL;
	if ( !view ) {
		ClearForceGlows( handles );
		return;
	}
	const bool firstPerson = FirstPersonForceView( actor );
	int		   count	   = 0;
	if ( sight ) {
		PresentSight( actor, *view, sight, handles, count );
	}
	if ( actor.health > 0 && ( draining || pushing || gripping ) ) {
		idVec3 point;
		if ( ForceHandOrigin( actor, point ) ) {
			DrawForceGlow( actor, handles, count, point, draining || gripping, *view,
						   firstPerson ? actor.entityNumber + 1 : 0 );
		}
	}
	if ( !firstPerson && ( drained || thrown || gripped ) ) {
		// Outcast puts Grip at the head and spreads a throw across the posed body.
		DrawForceGlow( actor, handles, count, actor.GetEyePosition( ), drained || gripped, *view, 0 );
		if ( thrown ) {
			static const char *const joints[] = { "thoracic", "lhand",	 "rhand",  "ltibia",
												  "rtibia",	  "lradius", "rradius" };
			for ( const char *name : joints ) {
				idVec3				point;
				idMat3				axis;
				const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( name );
				if ( joint != INVALID_JOINT && actor.GetJointWorldTransform( joint, now, point, axis ) ) {
					DrawForceGlow( actor, handles, count, point, false, *view, 0 );
				}
			}
		}
	}
	ClearForceGlows( handles, count );
}

inline void ClearForceArc( qhandle_t &lightHandle ) {
	if ( lightHandle != -1 ) {
		gameRenderWorld->FreeLightDef( lightHandle );
		lightHandle = -1;
	}
}

inline int PresentForceArc( qhandle_t &lightHandle, idActor &caster, const idVec3 &start, const idVec3 &end,
							int rank = -1 ) {
	idVec3		direction = end - start;
	const float distance  = direction.Normalize( );
	if ( distance < 1.0f || g_perfTest_weaponNoFX.GetBool( ) ) {
		ClearForceArc( lightHandle );
		return 0;
	}
	const bool wide		= ( rank < 0 ? caster.spawnArgs.GetInt( "force_lightning_level" ) : rank ) >= 3;
	int		   arcs		= 0;
	const int  interval = wide ? 55 : 75;
	const int  pulse	= gameLocal.time / interval;
	if ( gameLocal.isNewFrame && ( lightHandle == -1 || pulse != gameLocal.previousTime / interval ) ) {
		const idDecl *effect = declManager->FindType( DECL_EFFECT, "effects/jk2/force_arc", false );
		if ( effect ) {
			idRandom	 random( pulse + caster.entityNumber * 137 );
			const idMat3 axis  = direction.ToMat3( );
			const int	 count = wide ? 2 + random.RandomInt( 3 ) : 1;
			for ( int i = 0; i < count; ++i ) {
				idVec3 tip = end;
				if ( i > 0 ) {
					const float spread = Min( distance, 512.0f ) * 0.75f;
					tip += axis[ 1 ] * ( spread * random.CRandomFloat( ) );
					tip += axis[ 2 ] * ( spread * 0.12f * random.CRandomFloat( ) );
					trace_t hit;
					gameLocal.TracePoint( &caster, hit, start, tip, MASK_SHOT_BOUNDINGBOX, &caster );
					tip = hit.endpos;
				}
				++arcs;
				gameLocal.PlayEffect( effect, start, ( tip - start ).ToNormal( ).ToMat3( ), false, tip );
			}
		}
	}
	// The arc lights the hand and nearby surfaces, surging between a dim blue and a bright blue-white.
	const float	  t			 = MS2SEC( gameLocal.time ) + caster.entityNumber;
	const float	  surge		 = 0.5f + 0.5f * idMath::Sin( t * 32.0f + 1.6f * idMath::Sin( t * 17.0f ) );
	const float	  brightness = 0.09f + 1.25f * surge * surge;
	renderLight_t light		 = { };
	light.origin			 = start;
	light.axis				 = mat3_identity;
	light.pointLight		 = true;
	light.detailLevel		 = DEFAULT_LIGHT_DETAIL_LEVEL;
	light.lightRadius.Set( 300, 300, 300 );
	light.shader							  = declManager->FindMaterial( "lights/charge" );
	light.shaderParms[ SHADERPARM_RED ]		  = brightness * 0.28f;
	light.shaderParms[ SHADERPARM_GREEN ]	  = brightness * 0.48f;
	light.shaderParms[ SHADERPARM_BLUE ]	  = brightness;
	light.shaderParms[ SHADERPARM_TIMESCALE ] = 1.0f;
	if ( lightHandle == -1 ) {
		lightHandle = gameRenderWorld->AddLightDef( &light );
	} else {
		gameRenderWorld->UpdateLightDef( lightHandle, &light );
	}
	return arcs;
}

inline int PresentPlayerArc( qhandle_t &lightHandle, idPlayer &caster, int rank ) {
	const idVec3 eye	 = caster.GetEyePosition( );
	const idMat3 aimAxis = caster.viewAngles.ToMat3( );
	const float	 range	 = rank >= 3 ? 512.0f : 2048.0f;
	trace_t		 aim;
	gameLocal.TracePoint( &caster, aim, eye, eye + aimAxis[ 0 ] * range, MASK_SHOT_BOUNDINGBOX, &caster );

	idVec3 start = eye;
	jkx::ForceHandOrigin( caster, start );
	// The visual offset must not put the emitter or its arc through a wall.
	trace_t offset;
	gameLocal.TracePoint( &caster, offset, eye, start, MASK_SHOT_BOUNDINGBOX, &caster );
	start = offset.endpos;
	trace_t arc;
	gameLocal.TracePoint( &caster, arc, start, aim.endpos, MASK_SHOT_BOUNDINGBOX, &caster );
	return PresentForceArc( lightHandle, caster, start, arc.endpos, rank );
}

} // namespace jkx
