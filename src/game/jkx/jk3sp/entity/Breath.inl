// Copyright (C) 2026 JKX
#include "Breath.h"
#include "../../gamesys/Face.h"

namespace jkx {
static idCVar cg_drawBreath( "cg_drawBreath", "0", CVAR_GAME | CVAR_ARCHIVE | CVAR_INTEGER,
							 "Academy breath: 0 off, 1 both, 2 cold only, 3 bubbles only" );

void InitBreath( const idDict &args ) {
	if ( gameLocal.GameVariant( ) == gameVariant_t::JK3SP ) {
		cg_drawBreath.SetInteger( args.GetInt( "breath" ) );
	}
}

static bool VoiceActive( const idActor &actor ) {
	const int		index	= actor.GetSoundEmitter( );
	idSoundEmitter *emitter = index > 0 ? soundSystem->EmitterForIndex( SOUNDWORLD_GAME, index ) : NULL;
	if ( !emitter || !emitter->CurrentlyPlaying( SND_CHANNEL_VOICE ) ) {
		return false;
	}
	float peak = 0;
	emitter->AmplitudeHistory( SND_CHANNEL_VOICE, &peak, 1 );
	return FaceTalkLevel( peak ) > 0;
}

// Aurelio Reis's CG_BreathPuffs runs from the third-person head update.
// The view gate applies even to NPCs. Do not invent a mouth position on
// models lacking either the original eye bolt or the separate front tag.
static void BreathPuffs( idActor &actor ) {
	const int mode = cg_drawBreath.GetInteger( );
	if ( !mode || !gameLocal.isNewFrame || !gameLocal.world || gameLocal.GameVariant( ) != gameVariant_t::JK3SP ||
		 actor.GetGameTitle( ) != GAME_JK3 || actor.IsHidden( ) || actor.GetModelDefHandle( ) < 0 ) {
		return;
	}
	idPlayer		   *viewer = gameLocal.GetLocalPlayer( );
	const renderView_t *view   = viewer ? viewer->GetRenderView( ) : NULL;
	if ( !BreathDue( mode, view && !view->viewID && !viewer->IsZoomed( ), actor.health <= 0, gameLocal.time,
					 actor.spawnArgs.GetInt( "breathPuffTime" ) ) ||
		 !gameLocal.InPlayerPVS( &actor ) ) {
		return;
	}
	idAnimator			*animator = actor.GetAnimator( );
	const idRenderModel *model	  = animator ? animator->ModelHandle( ) : NULL;
	const idDict *binding = model ? gameLocal.FindEntityDefDict( va( "sight/%s", model->Name( ) ), false ) : NULL;
	if ( !binding || !binding->FindKey( "breath_joint" ) || !binding->FindKey( "joint" ) ||
		 animator->GetJointHandle( binding->GetString( "joint" ) ) == INVALID_JOINT ) {
		return;
	}
	const jointHandle_t joint = animator->GetJointHandle( binding->GetString( "breath_joint" ) );
	idVec3				origin;
	idMat3				axis;
	idVec3				offset;
	if ( joint == INVALID_JOINT || !binding->GetVector( "breath_offset", NULL, offset ) ||
		 !actor.GetJointWorldTransform( joint, gameLocal.time, origin, axis ) ) {
		return;
	}
	origin += offset * axis;
	const int contents = gameLocal.LiquidContentsAtPoint( origin, &actor );
	if ( contents & ( CONTENTS_SLIME | CONTENTS_LAVA ) ) {
		return;
	}
	const breathPuff_t puff = BreathPuff( mode, ( contents & CONTENTS_WATER ) != 0 );
	// Both misc/breath and misc/waterbreath cull at 400. Their cheapOrgCalc,
	// absoluteVel and absoluteAccel leave particle axes in world space even
	// though the emission point follows the head joint.
	if ( puff != breathPuff_t::NONE && ( origin - view->vieworg ).LengthSqr( ) <= 400 * 400 ) {
		const char *key	   = puff == breathPuff_t::BUBBLES ? "fx_waterbreath" : "fx_breath";
		const char *effect = gameLocal.world->spawnArgs.GetString( key );
		if ( *effect ) {
			actor.PlayEffect( declManager->FindType( DECL_EFFECT, effect, false ), joint, offset, axis.Transpose( ) );
		}
	}
	// The bubbles-only setting still advances the saved deadline on dry land.
	actor.spawnArgs.SetInt( "breathPuffTime", gameLocal.time + BreathDelay( VoiceActive( actor ) ) );
}
} // namespace jkx
