#include "../Game_local.h"
#include "PortableSentry.h"

CLASS_DECLARATION( idAnimatedEntity, jkxPortableSentry )
END_CLASS

bool jkxPortableSentry::Place( idPlayer &player ) {
	idVec3 origin = player.GetPhysics( )->GetOrigin( );
	origin.z += player.GetPhysics( )->GetBounds( )[ 0 ].z + 24.0f;
	const idVec3 forward = idAngles( 0, player.viewAngles.yaw, 0 ).ToForward( );
	trace_t		 ahead;
	gameLocal.TracePoint( &player, ahead, origin, origin + 30.0f * forward, MASK_SHOT_BOUNDINGBOX, &player );
	const idVec3   start = ahead.endpos + idVec3( 0, 0, 20 );
	const idBounds footprint( idVec3( -9, -9, 0 ), idVec3( 9, 9, 0 ) );
	trace_t		   floor;
	gameLocal.TraceBounds( &player, floor, start, start - idVec3( 0, 0, 64 ), footprint, MASK_SHOT_BOUNDINGBOX,
						   &player );
	if ( floor.fraction <= 0.0f || floor.fraction >= 1.0f || floor.c.normal.z <= 0.9f ||
		 floor.c.entityNum != ENTITYNUM_WORLD ) {
		return false;
	}
	idDict args;
	args.Set( "classname", "PAS" );
	args.SetVector( "origin", floor.endpos );
	idEntity *entity = NULL;
	if ( !gameLocal.SpawnEntityDef( args, &entity ) || !entity || !entity->IsType( jkxPortableSentry::Type ) ) {
		return false;
	}
	jkxPortableSentry &sentry = *static_cast<jkxPortableSentry *>( entity );
	sentry.owner			  = &player;
	sentry.GetPhysics( )->SetContents( sentry.GetPhysics( )->GetContents( ) | CONTENTS_PLAYERCLIP );
	player.StartSoundShader( declManager->FindSound( "sound/jk2/use_sentry.wav" ), SND_CHANNEL_ITEM, 0, false, NULL );
	return true;
}

void jkxPortableSentry::Spawn( ) {
	count = spawnArgs.GetInt( "count", "150" );
	if ( count == 0 ) {
		count = 150;
	}
	health		  = spawnArgs.GetInt( "health", "50" );
	fl.takedamage = true;
	GetPhysics( )->SetClipBox( idBounds( idVec3( -8, -8, 0 ), idVec3( 8, 8, 18 ) ), 1.0f );
	GetPhysics( )->SetContents( CONTENTS_BODY | CONTENTS_PROJECTILECLIP );
	animator.PlayAnim( ANIMCHANNEL_ALL, animator.GetAnim( "packed" ), gameLocal.time, 0 );
	deployAt	  = gameLocal.time + 1000;
	uprightOrigin = GetPhysics( )->GetOrigin( );
	uprightAngles = GetPhysics( )->GetAxis( ).ToAngles( );
	BecomeActive( TH_THINK );
}

void jkxPortableSentry::KnockDown( ) {
	if ( toppleAt >= 0 ) {
		return;
	}
	toppleAt = gameLocal.time;
	count	 = 0;
	deployAt = 0;
	StartSound( "snd_shutdown", SND_CHANNEL_BODY, 0, false, NULL );
	BecomeActive( TH_THINK );
}

void jkxPortableSentry::Think( ) {
	if ( toppleAt >= 0 ) {
		const float fraction = idMath::ClampFloat( 0.0f, 1.0f, ( gameLocal.time - toppleAt ) / 250.0f );
		SetOrigin( uprightOrigin + idVec3( 0, 0, 12.0f * fraction ) );
		SetAngles( uprightAngles + idAngles( 100.0f * fraction, 0, 0 ) );
		if ( fraction >= 1.0f ) {
			BecomeInactive( TH_THINK );
		}
	} else if ( deployAt && gameLocal.time >= deployAt ) {
		animator.PlayAnim( ANIMCHANNEL_ALL, animator.GetAnim( "deploy" ), gameLocal.time, 0 );
		deployAt = 0;
	}
	idAnimatedEntity::Think( );
}

void jkxPortableSentry::Save( idSaveGame *savefile ) const {
	owner.Save( savefile );
	savefile->WriteInt( count );
	savefile->WriteInt( deployAt );
	savefile->WriteInt( toppleAt );
	savefile->WriteVec3( uprightOrigin );
	savefile->WriteAngles( uprightAngles );
}

void jkxPortableSentry::Restore( idRestoreGame *savefile ) {
	owner.Restore( savefile );
	savefile->ReadInt( count );
	savefile->ReadInt( deployAt );
	savefile->ReadInt( toppleAt );
	savefile->ReadVec3( uprightOrigin );
	savefile->ReadAngles( uprightAngles );
}
