// Copyright (C) 2026 JKX
#pragma once
#include "../../ai/AI_Manager.h"
#include "../force/Powers.h"
#include "../jk3mp/Refraction.h"
#include "../ai/ActorFeedback.h"
#include "DeployedCharge.h"
#include "ThermalProjectile.h"
#include "../sp/weapon/TripMine.h"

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

inline void EmitForceGlow( idList<forcePuff_t> &puffs, const idVec3 &origin, castGlow_t glow, const renderView_t &view,
						   int viewID = 0 ) {
	const float depth = ( origin - view.vieworg ) * view.viewaxis[ 0 ];
	if ( viewID && depth <= 1.0f ) {
		return;
	}
	// The native first-person hand can be only a few units in front of the camera.
	const float scale = viewID ? Min( 1.0f, depth / 100.0f ) : 1.0f;
	puffs.Append( { origin, view.viewaxis[ 1 ], gameLocal.time, glow, viewID, scale, 3 } );
}

inline void SubmitSight( const renderEntity_t &image, idList<qhandle_t> &handles, int &slot );

inline void EmitInvincibilityJK2SP( idActor &actor, idList<forcePuff_t> &puffs ) {
	// FxScheduler draws independent ellipsoid radii for each point, not
	// a single shell scaled once per burst. Keep these draws out of gameplay.
	idRandom	 random( gameLocal.framenum ^ ( actor.entityNumber << 8 ) ^ 0x5ca78 );
	const idVec3 center = actor.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 + 5 );
	for ( int i = 0; i < 10 && puffs.Num( ) < 1024; ++i ) {
		const float azimuth = random.RandomFloat( ) * idMath::TWO_PI;
		const float polar	= random.RandomFloat( ) * idMath::PI;
		const float radius	= ( 32 + 6 * random.RandomFloat( ) ) * idMath::Sin( polar );
		const float height	= ( 50 + 6 * random.RandomFloat( ) ) * idMath::Cos( polar );
		forcePuff_t point	= { };
		point.origin = center + idVec3( radius * idMath::Sin( azimuth ), radius * idMath::Cos( azimuth ), height );
		point.left.Zero( );
		point.start			= gameLocal.time;
		point.scale			= 3 + random.RandomFloat( );
		point.flareLife		= 300 + random.RandomInt( 101 );
		point.flareGravity	= 10 + 90 * random.RandomFloat( );
		point.flareRotation = 88 + 4 * random.RandomFloat( );
		point.flareSpin		= 4 * random.CRandomFloat( );
		puffs.Append( point );
	}
}

inline void DrawForceGlows( idActor &actor, idList<forcePuff_t> &puffs, idList<qhandle_t> &handles, int &slot,
							const renderView_t &view ) {
	if ( !gameLocal.isMultiplayer && actor.GetGameTitle( ) == GAME_JK2 &&
		 actor.spawnArgs.GetBool( "force_invincible" ) ) {
		EmitInvincibilityJK2SP( actor, puffs );
	}
	if ( !puffs.Num( ) ) {
		return;
	}
	renderEntity_t sprite  = { };
	sprite.entityNum	   = actor.entityNumber;
	sprite.hModel		   = renderModelManager->FindModel( "_sprite" );
	sprite.noShadow		   = true;
	sprite.bounds		   = idBounds( vec3_origin ).Expand( 10.0f );
	const idMaterial *push = declManager->FindMaterial( "jk2/force/puff" );
	int				  kept = 0;
	for ( int i = 0; i < puffs.Num( ); ++i ) {
		forcePuff_t &puff = puffs[ i ];
		const int	 age  = gameLocal.time - puff.start;
		if ( puff.flareLife ) {
			const float fraction = static_cast<float>( age ) / puff.flareLife;
			const float tint	 = InvincibleTintJK2SP( fraction );
			if ( tint > 0 ) {
				renderEntity_t flare = { };
				flare.hModel		 = sprite.hModel;
				flare.bounds		 = sprite.bounds;
				flare.entityNum		 = actor.entityNumber;
				flare.noShadow		 = true;
				flare.customShader	 = declManager->FindMaterial( "jk2/body/whiteFlareMult" );
				flare.origin		 = puff.origin;
				const float seconds	 = age * 0.001f;
				flare.origin.z += 0.5f * puff.flareGravity * seconds * seconds;
				flare.axis =
					idAngles( 0, 0, puff.flareRotation + age * 0.01f * puff.flareSpin ).ToMat3( ) * view.viewaxis;
				flare.shaderParms[ 0 ] = flare.shaderParms[ 1 ] = flare.shaderParms[ 2 ] = tint;
				flare.shaderParms[ 3 ]													 = 1;
				flare.shaderParms[ SHADERPARM_SPRITE_WIDTH ]							 = 2 * puff.scale * fraction;
				flare.shaderParms[ SHADERPARM_SPRITE_HEIGHT ]							 = 2 * puff.scale * fraction;
				SubmitSight( flare, handles, slot );
				puffs[ kept++ ] = puff;
			}
			continue;
		}
		const float life = ForcePuffLife( age );
		if ( !life ) {
			continue;
		}
		const bool	 grip			   = puff.glow == castGlow_t::Grip;
		const idVec3 color			   = puff.glow == castGlow_t::Dark ? idVec3( 60, 8, 8 ) : idVec3( 24, 32, 40 );
		sprite.weaponDepthHackInViewID = puff.viewID;
		sprite.allowSurfaceInViewID	   = puff.viewID;
		sprite.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = ( 20.0f - 4.0f * life ) * puff.scale;
		sprite.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = sprite.shaderParms[ SHADERPARM_SPRITE_WIDTH ];
		sprite.shaderParms[ SHADERPARM_ALPHA ]		   = 1.0f;
		for ( int side = 0; side < 2; ++side ) {
			if ( !( puff.sides & ( 1 << side ) ) ) {
				continue;
			}
			const int sign = side ? -1 : 1;
			sprite.origin  = puff.origin + puff.left * ( sign * ForcePuffOffset( age ) * puff.scale );
			if ( ( sprite.origin - view.vieworg ).LengthSqr( ) < 4.0f ) {
				// CG_AddPuff permanently retires a sprite when the eye enters it.
				puff.sides &= ~( 1 << side );
				continue;
			}
			sprite.axis = view.viewaxis;
			sprite.axis[ 1 ] *= sign;
			sprite.axis[ 2 ] *= sign;
			sprite.customShader = grip && side ? declManager->FindMaterial( "jkx/saber/red_glow" ) : push;
			idVec3 tint			= color;
			if ( grip ) {
				// CG_ForceGripEffect uses the red saber texture only on the mirrored side.
				const float wave = idMath::Sin( puff.start * 0.004f ) * 0.08f + 0.1f;
				tint			 = side ? idVec3( 255, 255, 255 ) : idVec3( 200 + wave * 255, 0, 0 );
			}
			for ( int channel = 0; channel < 3; ++channel ) {
				sprite.shaderParms[ SHADERPARM_RED + channel ] = int( tint[ channel ] * life ) / 255.0f;
			}
			if ( slot == handles.Num( ) ) {
				handles.Append( gameRenderWorld->AddEntityDef( &sprite ) );
			} else {
				gameRenderWorld->UpdateEntityDef( handles[ slot ], &sprite );
			}
			++slot;
		}
		if ( puff.sides ) {
			puffs[ kept++ ] = puff;
		}
	}
	puffs.SetNum( kept );
}

inline void SightImage( renderEntity_t &image, idEntity *ent, const renderView_t &view, int viewArea, int viewID,
						bool throughWalls ) {
	image = *ent->GetRenderEntity( );
	// A Sight projection spans the sensed object and the viewer. Q4 links deferred
	// render entities by their supplied local bounds, independently of the source.
	image.entityNum	   = ent->entityNumber;
	image.callbackData = NULL;
	image.callback	   = NULL;
	const int area	   = gameRenderWorld->PointInArea( image.origin );
	if ( throughWalls && viewArea >= 0 && area != viewArea ) {
		image.bounds = image.hModel->Bounds( &image );
		image.bounds.AddPoint( ( view.vieworg - image.origin ) * image.axis.Transpose( ) );
		image.callback = idEntity::ModelCallback;
	}
	image.noShadow				  = true;
	image.suppressSurfaceInViewID = 0;
	image.allowSurfaceInViewID	  = viewID;
	image.weaponDepthHackInViewID = throughWalls ? viewID : 0;
	image.customShader			  = declManager->FindMaterial( "jk3/force/sight" );
}

inline void SubmitSight( const renderEntity_t &image, idList<qhandle_t> &handles, int &slot ) {
	if ( slot == handles.Num( ) ) {
		handles.Append( gameRenderWorld->AddEntityDef( &image ) );
	} else {
		gameRenderWorld->UpdateEntityDef( handles[ slot ], &image );
	}
	++slot;
}

inline bool SightSubjectJK3SP( idActor &viewer, const renderView_t &view, idEntity &ent, int rank, bool &blue ) {
	if ( ent.IsType( idItem::Type ) && static_cast<idItem &>( ent ).UsingCampaignIcon( ) ) {
		return false;
	}
	if ( &ent == &viewer || ent.IsHidden( ) || !ent.GetRenderEntity( )->hModel ) {
		return false;
	}
	const bool actor = ent.IsType( idActor::Type );
	const bool hint	 = ent.spawnArgs.GetBool( "forcevisible" ) || ent.spawnArgs.GetBool( "force_visible" );
	blue			 = hint || ( actor && *ent.spawnArgs.GetString( "message" ) );
	if ( !blue && !( actor ? ent.health > 0
						   : ent.IsType( idItem::Type ) || ent.IsType( jkxDeployedCharge::Type ) ||
								 ent.IsType( jkxThermalProjectile::Type ) || ent.IsType( jkxTripMine::Type ) ||
								 ent.spawnArgs.GetBool( "floor_station" ) ) ) {
		return false;
	}
	idVec3		dir		 = ent.GetPhysics( )->GetOrigin( ) - view.vieworg;
	const float distance = dir.Normalize( );
	return SightVisible( rank, actor, hint, distance, dir * view.viewaxis[ 0 ] );
}

inline int SightSideJK3SP( idEntity &ent ) {
	idEntity *owner = ent.IsType( idProjectile::Type ) ? static_cast<idProjectile &>( ent ).GetOwner( ) : &ent;
	if ( !owner || !owner->IsType( idActor::Type ) ) {
		return AITEAM_NEUTRAL;
	}
	const idActor &actor = *static_cast<idActor *>( owner );
	// TEAM_FREE creatures can have a hostile SDK navigation team. Only
	// the four classes named by CG_AddForceSightShell get a red shell.
	const char *side = actor.spawnArgs.GetString( "npc_team" );
	if ( !idStr::Icmpn( side, "team_", 5 ) ) {
		side += 5;
	}
	if ( !actor.spawnArgs.FindKey( "charmUntil" ) ) {
		if ( !idStr::Icmp( side, "free" ) ) {
			const char *type = actor.spawnArgs.GetString( "npc_class" );
			return owner == &ent && ( !idStr::Icmp( type, "tusken" ) || !idStr::Icmp( type, "rancor" ) ||
									  !idStr::Icmp( type, "wampa" ) || !idStr::Icmp( type, "sand_creature" ) )
					   ? AITEAM_STROGG
					   : AITEAM_NEUTRAL;
		}
		if ( !idStr::Icmp( side, "neutral" ) ) {
			return AITEAM_NEUTRAL;
		}
	}
	return actor.team;
}

// Render the live pose only in the sensing player's view. Never change the target's materials.
inline void PresentSight( idActor &viewer, renderView_t &view, int rank, idList<qhandle_t> &handles, int &slot ) {
	const int viewArea = gameRenderWorld->PointInArea( view.vieworg );
	if ( !view.viewID ) {
		// Zero disables view-specific depth. Keep the third-person body visible.
		view.viewID = MAX_GENTITIES + 1;
	}
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		bool blue;
		if ( !SightSubjectJK3SP( viewer, view, *ent, rank, blue ) ) {
			continue;
		}
		renderEntity_t image;
		SightImage( image, ent, view, viewArea, view.viewID, true );
		const int side						  = SightSideJK3SP( *ent );
		image.shaderParms[ SHADERPARM_RED ]	  = !blue && side != AITEAM_MARINE ? 0.21f : 0.02f;
		image.shaderParms[ SHADERPARM_GREEN ] = !blue && side != AITEAM_STROGG ? 0.21f : 0.025f;
		image.shaderParms[ SHADERPARM_BLUE ]  = blue ? 0.21f : 0.025f;
		image.shaderParms[ SHADERPARM_ALPHA ] = 1.0f;
		SubmitSight( image, handles, slot );
	}
}

inline void DrawSightHealthJK3SP( idPlayer &viewer, const renderView_t *view, bool debug ) {
	const int rank = ActiveRank( viewer, campaignPower_t::Sight );
	if ( !view || &viewer != gameLocal.GetLocalPlayer( ) || gameLocal.inCinematic || g_perfTest_weaponNoFX.GetBool( ) ||
		 ( !debug && rank <= 2 ) ) {
		return;
	}
	const bool viewport = renderSystem->GetUseUIViewportFor2D( );
	renderSystem->SetUseUIViewportFor2D( false );
	const idMaterial *white = declManager->FindMaterial( "_white" );
	sightBarsJK3SP_t  bars;
	for ( idEntity *ent = gameLocal.spawnedEntities.Next( ); ent; ent = ent->spawnNode.Next( ) ) {
		if ( !ent->IsType( idActor::Type ) || ent->health <= 0 ) {
			continue;
		}
		idVec3 origin = ent->GetPhysics( )->GetOrigin( );
		origin.z += ent->GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
		const float distance = ( origin - viewer.GetEyePosition( ) ).LengthSqr( );
		const int maximum = ent->spawnArgs.GetInt( "max_health", ent->spawnArgs.GetString( "health" ) );
		if ( !SightHealthJK3SP( 3, false, ent->health, maximum, distance ) ) {
			continue;
		}
		// CG_Player submits debug bars independently, even on blue key
		// carriers. A subsequent Sight shell can submit the same actor again.
		if ( debug && !ent->IsHidden( ) && ent->GetRenderEntity( )->hModel &&
			 ( ent != &viewer || view->viewID != viewer.entityNumber + 1 ) ) {
			bars.Add( ent->entityNumber );
		}
		bool blue = false;
		if ( rank > 2 && SightSubjectJK3SP( viewer, *view, *ent, rank, blue ) && !blue ) {
			bars.Add( ent->entityNumber );
		}
	}
	for ( int i = 0; i < bars.count; ++i ) {
		const idEntity *ent		= gameLocal.entities[ bars.subjects[ i ] ];
		const int		maximum = ent->spawnArgs.GetInt( "max_health", ent->spawnArgs.GetString( "health" ) );
		idVec3			point	= ent->GetPhysics( )->GetOrigin( );
		point.z					= ent->GetPhysics( )->GetAbsBounds( )[ 1 ].z + 13.0f;
		const idVec3 local = ( point - view->vieworg ) * view->viewaxis.Transpose( );
		if ( local.x <= 0.001f ) {
			continue;
		}
		const float x	 = 295 - 320 * local.y / ( local.x * idMath::Tan( DEG2RAD( view->fov_x * 0.5f ) ) );
		const float y	 = 235 - 240 * local.z / ( local.x * idMath::Tan( DEG2RAD( view->fov_y * 0.5f ) ) );
		const float fill = Min( 50.0f, 50.0f * ent->health / maximum );
		renderSystem->SetColor( colorBlack );
		renderSystem->DrawStretchPic( x, y, 50, 1, 0, 0, 1, 1, white );
		renderSystem->DrawStretchPic( x, y + 4, 50, 1, 0, 0, 1, 1, white );
		renderSystem->DrawStretchPic( x, y, 1, 5, 0, 0, 1, 1, white );
		renderSystem->DrawStretchPic( x + 49, y, 1, 5, 0, 0, 1, 1, white );
		if ( fill > 1 ) {
			renderSystem->SetColor4( 1, 0, 0, 0.4f );
			renderSystem->DrawStretchPic( x + 1, y + 1, fill - 1, 4, 0, 0, 1, 1, white );
		}
		if ( fill < 49 ) {
			renderSystem->SetColor4( 0.5f, 0.5f, 0.5f, 0.4f );
			renderSystem->DrawStretchPic( x + fill, y + 1, 49 - fill, 4, 0, 0, 1, 1, white );
		}
	}
	renderSystem->SetColor( colorWhite );
	renderSystem->SetUseUIViewportFor2D( viewport );
}

inline void SubmitPowerBody( idActor &actor, idList<qhandle_t> &handles, int &count, const char *shader, float red,
							 float green, float blue, float alpha ) {
	const char		 *title	   = actor.GetGameTitle( ) == GAME_JK3 ? "jk3" : "jk2";
	const idMaterial *material = declManager->FindMaterial( va( "%s/body/%s", title, shader ), false );
	if ( !material ) {
		return;
	}
	// A second submission preserves the normal skin, view suppression and
	// any simultaneous overlay (notably shock). Never re-enter the actor callback.
	renderEntity_t image				  = *actor.GetRenderEntity( );
	image.customShader					  = material;
	image.overlayShader					  = NULL;
	image.callback						  = NULL;
	image.callbackData					  = NULL;
	image.noShadow						  = true;
	image.noDynamicInteractions			  = true;
	image.shaderParms[ SHADERPARM_RED ]	  = red;
	image.shaderParms[ SHADERPARM_GREEN ] = green;
	image.shaderParms[ SHADERPARM_BLUE ]  = blue;
	image.shaderParms[ SHADERPARM_ALPHA ] = alpha;
	SubmitSight( image, handles, count );
}

inline void PresentPowerBody( idActor &actor, const forceGlowSource_t &source, bool firstPerson,
							  idList<qhandle_t> &handles, int &count ) {
	if ( actor.health <= 0 || !actor.GetRenderEntity( )->hModel || actor.fl.networkStale ||
		 actor.GetInstance( ) != gameLocal.GetLocalPlayer( )->GetInstance( ) ) {
		return;
	}
	const bool academy = actor.GetGameTitle( ) == GAME_JK3;
	idRandom   flicker( gameLocal.framenum ^ ( actor.entityNumber << 8 ) );
	if ( source.rage && !firstPerson ) {
		SubmitPowerBody( actor, handles, count, flicker.RandomInt( 2 ) ? "electric" : "electric2", 1, 0, 0, 1 );
	}
	if ( gameLocal.isMultiplayer ) {
		// Academy uses its own dimmer Protect pass. Absorb remains independent.
		if ( source.protect ) {
			SubmitPowerBody( actor, handles, count, academy ? "protect" : "shield", 0, academy ? 128.f / 255 : 1, 0,
							 254.f / 255 );
		}
		if ( source.absorb ) {
			SubmitPowerBody( actor, handles, count, "shield", 0, 0, 1, 254.f / 255 );
		}
	} else if ( source.protect || source.absorb ) {
		// Academy combines both defenses into one cyan pass, using the
		// stronger shell when either active power is above rank one.
		const bool strong = StrongShellJK3SP( source.protect, source.absorb );
		SubmitPowerBody( actor, handles, count, strong ? "protect" : "shield", 0, source.protect ? 1 : 0,
						 source.absorb ? 1 : 0, 254.f / 255 );
	}
	if ( source.drain && !firstPerson ) {
		SubmitPowerBody( actor, handles, count, flicker.RandomInt( 2 ) ? "electric" : "electric2", 1, 0, 0, 1 );
	}
}

inline forceGlowSource_t CampaignForceGlow( idActor &actor ) {
	const int			  now	  = gameLocal.time;
	const bool			  thrown  = actor.spawnArgs.GetInt( "forcePushTime" ) > now;
	const bool			  gripped = actor.spawnArgs.GetInt( "force_grip_until" ) > now;
	const bool			  pushing = actor.spawnArgs.GetInt( "forcePushUntil" ) > now;
	idEntityPtr<idEntity> target;
	target.SetSpawnId(
		actor.spawnArgs.GetInt( "force_grip_target", actor.spawnArgs.GetString( "npc_force_target", "0" ) ) );
	const idEntity	 *victim   = target.GetEntity( );
	const bool		  gripping = victim != NULL && victim->spawnArgs.GetInt( "force_grip_until" ) > now &&
								 victim->spawnArgs.GetInt( "force_grip_owner" ) == gameLocal.GetSpawnId( &actor );
	const int		  sight = &actor == gameLocal.GetLocalPlayer( ) ? ActiveRank( actor, campaignPower_t::Sight ) : 0;
	const bool		  draining = ActiveRank( actor, campaignPower_t::Drain ) != 0;
	const bool		  drained  = actor.spawnArgs.GetInt( "force_drained_until" ) > now;
	const bool		  academy  = actor.GetGameTitle( ) == jkx::GAME_JK3;
	forceGlowSource_t source;
	source.sight = sight;
	source.rage	   = ActiveRank( actor, campaignPower_t::Rage ) != 0;
	source.protect = ActiveRank( actor, campaignPower_t::Protect );
	source.absorb  = ActiveRank( actor, campaignPower_t::Absorb );
	source.drain   = academy && ( drained || draining );
	source.hand	 = HandGlowSP( academy, pushing, gripping, draining );
	source.body	 = thrown;
	if ( gripped || drained ) {
		source.head = academy ? castGlow_t::Dark : castGlow_t::Push;
	}
	return source;
}

inline void DrawForceRefractionJK3MP( idActor &actor, const idVec3 &hand, const renderView_t &view,
									  const forceGlowSource_t &source, idList<qhandle_t> &handles, int &slot ) {
	forceRefraction_t &state = *source.refraction;
	if ( state.start < 0 || state.start > gameLocal.time ) {
		state.start = gameLocal.time;
	}
	const int age = gameLocal.time - state.start;
	// Follow the casting hand briefly, then leave the wave where it was.
	if ( age < 200 ) {
		state.origin = hand;
	}
	renderEntity_t wave = { };
	wave.origin			= state.origin;
	const idVec3 offset = wave.origin - view.vieworg;
	if ( !RefractionCropJK3MP( wave, view, RepeaterCaptureJK3MP( true, true, offset.Length( ) ) ) ) {
		return;
	}
	wave.hModel		  = renderModelManager->CheckModel( "models/jk3/repeater_orb.lwo" );
	wave.customShader = declManager->FindMaterial( "jk3/force/refraction", false );
	if ( !wave.hModel || !wave.customShader ) {
		return;
	}
	wave.entityNum	  = actor.entityNumber;
	wave.noShadow	  = true;
	wave.noSelfShadow = true;
	idAngles angles	  = offset.ToAngles( );
	angles.roll += 180;
	// The repeater conversion pre-scales testboom.md3 by (0.5, 0.5, -0.5).
	wave.axis = angles.ToMat3( ) * ( 2 * ForceRefractionScaleJK3MP( age, source.pull ) );
	wave.axis[ 2 ] *= -1;
	wave.bounds							 = wave.hModel->Bounds( &wave );
	wave.shaderParms[ SHADERPARM_ALPHA ] = ForceRefractionAlphaJK3MP( age ) / 255.0f;
	wave.shaderParms[ 8 ]				 = -age / 24000.0f;
	if ( slot == handles.Num( ) ) {
		handles.Append( gameRenderWorld->AddEntityDef( &wave ) );
	} else {
		gameRenderWorld->UpdateEntityDef( handles[ slot ], &wave );
	}
	++slot;
}

inline void PresentForceGlow( idActor &actor, idList<qhandle_t> &handles, idList<forcePuff_t> &puffs,
							  const forceGlowSource_t &source ) {
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	renderView_t	   *view   = viewer ? viewer->GetRenderView( ) : NULL;
	const bool visible = view && !actor.IsHidden( ) && !gameLocal.inCinematic && !g_perfTest_weaponNoFX.GetBool( );
	const bool refract = source.refraction && visible && actor.health > 0 && source.hand == castGlow_t::Push &&
						 cvarSystem->GetCVarBool( "cg_renderToTextureFX" );
	if ( source.refraction && !refract ) {
		source.refraction->start = -1;
	}
	if ( !visible ) {
		puffs.Clear( );
		ClearForceGlows( handles );
		return;
	}
	const bool firstPerson = FirstPersonForceView( actor );
	int		   count	   = 0;
	if ( source.rage || source.protect || source.absorb || source.drain ) {
		PresentPowerBody( actor, source, firstPerson, handles, count );
	}
	if ( source.sight ) {
		PresentSight( actor, *view, source.sight, handles, count );
	}
	if ( actor.health > 0 && source.hand != castGlow_t::None ) {
		idVec3 point;
		if ( ForceHandOrigin( actor, point ) ) {
			if ( refract ) {
				DrawForceRefractionJK3MP( actor, point, *view, source, handles, count );
			} else {
				EmitForceGlow( puffs, point, source.hand, *view, firstPerson ? actor.entityNumber + 1 : 0 );
			}
			if ( source.hand == castGlow_t::Grip ) {
				// Both MP CG_Player paths call CG_ForceGripEffect twice.
				EmitForceGlow( puffs, point, source.hand, *view );
			}
		}
	}
	// EF_BODYPUSH also applies to the local Academy MP victim.
	if ( source.academyBody || ( !firstPerson && ( source.body || source.head != castGlow_t::None ) ) ) {
		if ( !source.academyBody ) {
			EmitForceGlow( puffs, actor.GetEyePosition( ),
						   source.head == castGlow_t::None ? castGlow_t::Push : source.head, *view );
		}
		if ( source.body ) {
			const char *const joints[] = { source.academyBody ? "cranium" : NULL,
										   source.academyBody ? "lower_lumbar" : "thoracic",
										   "lhand",
										   "rhand",
										   "ltibia",
										   "rtibia",
										   "lradius",
										   "rradius" };
			for ( const char *name : joints ) {
				if ( !name ) {
					continue;
				}
				idVec3				point;
				idMat3				axis;
				const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( name );
				if ( joint != INVALID_JOINT && actor.GetJointWorldTransform( joint, gameLocal.time, point, axis ) ) {
					EmitForceGlow( puffs, point, castGlow_t::Push, *view );
				}
			}
		}
	}
	DrawForceGlows( actor, puffs, handles, count, *view );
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
