// Copyright (C) 2026 JKX
#include "Landing.h"
#include "../gamesys/Footstep.h"

namespace jkx {
static void PlayLandingCue( idPlayer &player, const idPhysics_Player &physics, gameVariant_t variant, landingCue_t cue,
							int rank ) {
	const bool academy = variant == gameVariant_t::JK3SP;
	if ( cue == landingCue_t::NONE || ( academy && player.IsHidden( ) ) ) {
		return;
	}
	if ( cue == landingCue_t::FOOT ) {
		if ( !cg_footsteps.GetInteger( ) || !FirstPersonKyle( player ) ) {
			return;
		}
		const idMaterial *material = physics.GetNumContacts( ) ? physics.GetContact( 0 ).material : NULL;
		if ( material && ( material->GetSurfaceFlags( ) & SURF_NOSTEPS ) ) {
			return;
		}
		const char *step = MetalSteps( material ) ? "jk2/steps/metal_step" : "jk2/steps/stone_step";
		player.StartSoundShader( declManager->FindSound( step, false ), SND_CHANNEL_BODY, 0, false, NULL );
		return;
	}
	// Both CG_EntityEvent implementations resolve medium falls against
	// health after damage. A far fall layers the character and floor samples.
	const landingAudioSP_t audio = LandingAudioSP( cue, player.health > 0 );
	if ( audio.voice ) {
		const bool saber = player.weapon && player.weapon->IsType( jkxWeaponSaber::Type );
		const bool land	 = cue == landingCue_t::FAR_FALL || LandingVoice( variant, saber, rank );
		if ( academy ) {
			player.StartSound( land ? "snd_land_hard" : "snd_pain_small", SND_CHANNEL_BODY, 0, false, NULL );
		} else {
			const char *voice = land ? "jk2/movement/kyle_land1" : "jk2/movement/kyle_pain100";
			player.StartSoundShader( declManager->FindSound( voice, false ), SND_CHANNEL_BODY, 0, false, NULL );
		}
	}
	if ( audio.floor ) {
		const char *floor = academy ? "jk3/anim/player/land1" : "jk2/movement/land1";
		player.StartSoundShader( declManager->FindSound( floor, false ), SND_CHANNEL_ANY, 0, false, NULL );
	}
	if ( audio.suppressPain ) {
		// EV_FALL_FAR stamps painTime even on a surface that prevented damage.
		// This silences the next pain voice, independently of animation and AI.
		player.spawnArgs.SetInt( "painVoiceUntil", gameLocal.time + 500 );
	}
}
}
