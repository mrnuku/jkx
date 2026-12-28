// Copyright (C) 2026 JKX
#pragma once
#include "ActorFeedback.h"

namespace jkx {

// CG_ForceElectrocution. Try a random limb before walking the attachment
// list. MD5 joints supply the live pose even on rigs without Ghoul2 tags.
inline void ShockArc( idActor &actor, idRandom &random, bool drained ) {
	if ( !gameLocal.isNewFrame || actor.IsHidden( ) || !gameLocal.GetLocalPlayer( ) ||
		 g_perfTest_weaponNoFX.GetBool( ) ) {
		return;
	}
	static const char *const joints[] = { "rradius", "lhand", "rhand", "ltalus", "rtalus", "lower_lumbar", "lradius" };
	jointHandle_t			 joint	  = INVALID_JOINT;
	for ( int i = 0; i < 20 && joint == INVALID_JOINT; ++i ) {
		const int index = ShockJoint( i, i <= 5 ? random.RandomInt( 7 ) : 0 );
		joint			= actor.GetAnimator( )->GetJointHandle( joints[ index ] );
	}
	idVec3 start;
	idMat3 axis;
	idVec3 direction;
	if ( joint != INVALID_JOINT && actor.GetJointWorldTransform( joint, gameLocal.time, start, axis ) ) {
		direction = -axis[ random.RandomFloat( ) > 0.5f ? 0 : 1 ];
		for ( int i = 0; i < 3; ++i ) {
			direction[ i ] += random.CRandomFloat( ) * 0.4f;
		}
	} else {
		start = actor.GetPhysics( )->GetOrigin( );
		start.z += actor.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
		const char *type = actor.spawnArgs.GetString( "npc_class" );
		if ( !idStr::Icmp( type, "probe" ) || !idStr::Icmp( type, "mark1" ) ) {
			start.z += 50.0f;
		} else if ( !idStr::Icmp( type, "atst" ) ) {
			start.z += 120.0f;
		}
		for ( int i = 0; i < 3; ++i ) {
			direction[ i ] = random.CRandomFloat( );
		}
	}
	// The jitter deliberately changes the reach. Only normalize for the effect axis.
	trace_t hit;
	gameLocal.TracePoint( &actor, hit, start, start + direction * ( 40.0f + random.RandomFloat( ) * 40.0f ),
						  CONTENTS_SOLID, NULL );
	if ( ShockContact( hit.fraction, random.RandomFloat( ), drained ) && hit.endpos != start ) {
		// CG_ForceElectrocution submits chaos 5 in Academy MP. The
		// 5.5 in its explanatory example is the campaign value.
		const char	 *name	 = drained					 ? "effects/jk3/drain_arc"
							   : gameLocal.isMultiplayer ? "effects/jk3/shock_arc_mp"
														 : "effects/jk2/shock_arc";
		const idDecl *effect = declManager->FindType( DECL_EFFECT, name, false );
		if ( effect ) {
			gameLocal.PlayEffect( effect, start, ( hit.endpos - start ).ToNormal( ).ToMat3( ), false, hit.endpos );
		}
	}
}

// CG_Player uses the same animated overlay on humanoids and droids.
inline bool PresentActorShock( idActor &actor, int endTime, idRandom &random ) {
	const idMaterial *overlay  = NULL;
	const float		  brightness = ShockBrightness( endTime - gameLocal.time ) / 255.0f;
	if ( brightness > 0 && random.RandomFloat( ) > 0.4f ) {
		const char *material = random.RandomInt( 2 ) ? "jk2/electric" : "jk2/fullbodyelectric2";
		overlay				 = declManager->FindMaterial( material );
		if ( random.RandomFloat( ) > 0.9f ) {
			const char *sound = actor.spawnArgs.GetString(
				"snd_shocked", actor.GetGameTitle( ) == jkx::GAME_JK3 ? "sound/jk3/effects/energy_crackle.wav"
																	  : "sound/jk2/effects/energy_crackle.wav" );
			actor.StartSoundShader( declManager->FindSound( sound ), SND_CHANNEL_ANY, 0, false, NULL );
		}
	}
	if ( endTime > gameLocal.time && ShockArcs( gameLocal.isMultiplayer, actor.GetGameTitle( ) == GAME_JK3 ) ) {
		idRandom arc( gameLocal.framenum ^ ( actor.entityNumber << 8 ) ^ endTime );
		ShockArc( actor, arc, false );
	}
	renderEntity_t &render = *actor.GetRenderEntity( );
	if ( !overlay && render.overlayShader && idStr::Icmp( render.overlayShader->GetName( ), "jk2/electric" ) &&
		 idStr::Icmp( render.overlayShader->GetName( ), "jk2/fullbodyelectric2" ) ) {
		return false;
	}
	if ( render.overlayShader != overlay || render.shaderParms[ 11 ] != brightness ) {
		render.overlayShader	 = overlay;
		render.shaderParms[ 11 ] = brightness;
		actor.UpdateVisuals( );
	}
	return overlay != NULL;
}
}

namespace jk2 {
inline void PresentActorShock( idActor &actor ) {
	if ( !gameLocal.isMultiplayer && actor.GetGameTitle( ) == jkx::GAME_JK3 &&
		 actor.spawnArgs.GetInt( "force_drained_until" ) > gameLocal.time ) {
		idRandom arc( gameLocal.framenum ^ ( actor.entityNumber << 8 ) );
		jkx::ShockArc( actor, arc, true );
	}
	const int endTime = actor.spawnArgs.GetInt( "shockedUntil" );
	if ( !endTime || !gameLocal.isNewFrame ) {
		return;
	}
	if ( endTime <= gameLocal.time ) {
		actor.spawnArgs.Delete( "shockedUntil" );
	}
	idRandom random( gameLocal.framenum ^ ( actor.entityNumber << 8 ) ^ endTime );
	jkx::PresentActorShock( actor, endTime, random );
}
}
