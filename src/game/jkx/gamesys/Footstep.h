// Copyright (C) 2026 JKX
#pragma once

#include "../jk3/movement/Landing.h"

namespace jkx {
extern idCVar cg_footsteps;

// CG_EntityEvent checks the listener's setting. Only filter the local
// playback of a broadcast, never the send or JK2MP's animated CG_FootStep.
inline bool MuteFootstepEventMP( const idEntity &actor, const idSoundShader *shader, s_channelType channel ) {
	if ( channel != SND_CHANNEL_BODY || !shader || cg_footsteps.GetInteger( ) || !actor.IsType( idPlayer::Type ) ) {
		return false;
	}
	const char *cue = shader->GetName( );
	switch ( GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) ) {
		case gameVariant_t::JK2MP:
			return !idStr::Icmp( cue, "footstep_splash" ) ||
				   !idStr::Icmp( cue, actor.spawnArgs.GetString( "snd_footstep" ) ) ||
				   !idStr::Icmp( cue, actor.spawnArgs.GetString( "snd_footstep_metal" ) );
		case gameVariant_t::JK3MP:
			return !idStr::Icmpn( cue, "jk3/steps/", 10 );
		default:
			return false;
	}
}

// Landing events and animated foot contacts choose the same samples,
// but the first uses the supporting face and the second traces the rig.
inline bool MetalSteps( const idMaterial *material ) {
	if ( !material ) {
		return false;
	}
	const char *description = material->GetDescription( );
	if ( material->GetSurfaceType( ) == SURFTYPE_METAL ) {
		return idStr::FindText( description, "jkx_plainsteps" ) < 0;
	}
	return idStr::FindText( description, "jkx_metalsteps" ) >= 0;
}

inline const char *BootStepJK2MP( const idDict &args, const idMaterial *material ) {
	const char *boot = args.GetString( "snd_footstep" );
	return MetalSteps( material ) ? args.GetString( "snd_footstep_metal", boot ) : boot;
}

struct terrainStep_t {
	const char *description;
	const char *walk;
	const char *run;
	const char *landing;
	const char *contact;
	bool		soft;
};

inline const terrainStep_t *TerrainStep( const idMaterial *material ) {
	if ( !material || idStr::Cmpn( material->GetDescription( ), "jkx_step_", 9 ) != 0 ) {
		return NULL;
	}
	static const terrainStep_t steps[] = {
		{ "jkx_step_pipe", "pipe_step", "pipe_run", NULL, NULL, false },
		{ "jkx_step_grass", "grass_step", "grass_run", NULL, NULL, false },
		{ "jkx_step_dirt", "dirt_step", "dirt_run", "effects/jk3/movement/dirt_large", "effects/jk3/movement/sand",
		  true },
		{ "jkx_step_sand", "sand_walk", "sand_run", "effects/jk3/movement/sand_large", "effects/jk3/movement/sand",
		  true },
		{ "jkx_step_gravel", "gravel_walk", "gravel_run", "effects/jk3/movement/gravel_large",
		  "effects/jk3/movement/gravel", false },
		{ "jkx_step_snow", "snow_step", "snow_run", "effects/jk3/movement/snow_large", "effects/jk3/movement/snow",
		  true },
		{ "jkx_step_mud", "mud_walk", "mud_run", "effects/jk3/movement/mud_large", "effects/jk3/movement/mud", true },
		{ "jkx_step_rug", "rug_step", "rug_run", NULL, NULL, false },
		{ "jkx_step_stone", "stone_step", "stone_run", NULL, NULL, false } };
	for ( const terrainStep_t &step : steps ) {
		const int	length = idStr::Length( step.description );
		const char *name   = material->GetDescription( );
		if ( !idStr::Cmpn( name, step.description, length ) && ( !name[ length ] || name[ length ] == ' ' ) ) {
			return &step;
		}
	}
	return NULL;
}

inline void PlayCrashLandEffect( const idPhysics_Player &physics ) {
	if ( !physics.GetNumContacts( ) ) {
		return;
	}
	const contactInfo_t &ground = physics.GetContact( 0 );
	const terrainStep_t *step	= TerrainStep( ground.material );
	if ( step && step->landing ) {
		const idVec3 bottom =
			physics.GetOrigin( ) - physics.GetGravityNormal( ) * ( physics.GetBounds( )[ 0 ].z + 1.0f );
		gameLocal.PlayEffect( declManager->FindType( DECL_EFFECT, step->landing, false ), bottom,
							  ground.normal.ToMat3( ), false, vec3_origin, true );
	}
}

inline const char *GroundStepJK3( const idMaterial *material, bool heavy ) {
	const terrainStep_t *step = TerrainStep( material );
	if ( step ) {
		return heavy ? step->run : step->walk;
	}
	switch ( material ? material->GetSurfaceType( ) : SURFTYPE_NONE ) {
		case SURFTYPE_METAL:
			return heavy ? "metal_run" : "metal_step";
		case SURFTYPE_WOOD:
			return heavy ? "wood_run" : "wood_walk";
		case SURFTYPE_PLASTIC:
			return heavy ? "rug_run" : "rug_step";
		default:
			return heavy ? "stone_run" : "stone_step";
	}
}

inline bool FirstPersonKyle( const idActor &actor ) {
	return GameVariant( actor.GetGameTitle( ), gameLocal.isMultiplayer ) == gameVariant_t::JK2SP &&
		   actor.IsType( idPlayer::Type ) &&
		   ( !pm_thirdPerson.GetBool( ) || actor.spawnArgs.GetBool( "goggles_active" ) ||
			 actor.spawnArgs.GetBool( "binoculars_active" ) || actor.spawnArgs.GetBool( "disruptor_zoom" ) );
}
} // namespace jkx
