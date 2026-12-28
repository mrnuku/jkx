// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "PlantedBomb.h"
#include "../../sp/entity/Hazards.h"
#include "../../sp/script/FramePolicy.h"

CLASS_DECLARATION( idEntity, jkxPlantedBomb )
EVENT( EV_Activate, jkxPlantedBomb::Event_Activate )
END_CLASS

void jkxPlantedBomb::Spawn( ) {
	if ( jkx::CampaignTitle( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::GAME_JK3 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	fl.takedamage = false;
	fl.usable	  = true;
	if ( spawnArgs.GetString( "source_targetname" )[ 0 ] ) {
		Hide( );
		GetPhysics( )->SetContents( 0 );
		spawnArgs.SetInt( "count", 2 );
	} else {
		Arm( );
	}
}

void jkxPlantedBomb::Arm( ) {
	spawnArgs.SetInt( "count", 1 );
	Show( );
	GetPhysics( )->SetContents( CONTENTS_SOLID );
	StartSound( "snd_run", SND_CHANNEL_AMBIENT, SSF_LOOPING, false, NULL );
}

void jkxPlantedBomb::Event_Activate( idEntity *activator ) {
	const int count = spawnArgs.GetInt( "count" );
	if ( IsUseInactive( ) || !count ) {
		return;
	}
	if ( jkx::PlantedBombUseJK3( count ) == 1 ) {
		Arm( );
		return;
	}
	// Raven bomb_planted_use disarms the device. Only this second use fires the target group.
	spawnArgs.SetInt( "count", 0 );
	StartSound( "snd_disarm", SND_CHANNEL_ANY, 0, false, NULL );
	StopSound( SND_CHANNEL_AMBIENT, false );
	SetShaderParm( jkx::SHADERPARM_DISABLE_SHADER_ANIM, 1 );
	SetShaderParm( SHADERPARM_MD3_FRAME, 0 );
	SetShaderParm( SHADERPARM_MD3_LASTFRAME, 0 );
	BecomeActive( TH_THINK );
	ActivateNamedTargets( spawnArgs.GetString( "source_target" ), GetName( ), activator );
}

void jkxPlantedBomb::Think( ) {
	if ( !spawnArgs.GetInt( "count" ) ) {
		// Academy G_RunFrame advances EF_ANIM_ONCE once per simulation frame with RF_CAP_FRAMES.
		const int last	= spawnArgs.GetInt( "model_frames", "1" ) - 1;
		const int frame = int( renderEntity.shaderParms[ SHADERPARM_MD3_FRAME ] );
		if ( frame < last ) {
			SetShaderParm( SHADERPARM_MD3_LASTFRAME, frame + 1 );
			SetShaderParm( SHADERPARM_MD3_FRAME, frame + 1 );
		} else {
			BecomeInactive( TH_THINK );
		}
	}
	idEntity::Think( );
}
