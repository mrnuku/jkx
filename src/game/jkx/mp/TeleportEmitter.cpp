// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "TeleportEmitter.h"
#include "TeleportEmitterPolicy.h"

CLASS_DECLARATION( rvClientEntity, jkxTeleportEmitter )
END_CLASS

void jkx::SpawnBeamEmitter( idEntity &source, const idVec3 &floorPos ) {
	if ( !gameLocal.world || !*gameLocal.world->spawnArgs.GetString( "fx_teleport_light" ) ) {
		return;
	}
	idDict args;
	args.Set( "classname", "teleport_emitter" );
	rvClientEntity *effect = NULL;
	if ( !gameLocal.SpawnClientEntityDef( args, &effect ) || !effect ) {
		return;
	}
	if ( !effect->IsType( jkxTeleportEmitter::Type ) ) {
		effect->PostEventMS( &EV_Remove, 0 );
		return;
	}
	effect->SetOrigin( floorPos );
	static_cast<jkxTeleportEmitter *>( effect )->Launch( source );
}

void jkxTeleportEmitter::Launch( idEntity &source ) {
	emitterSource  = &source;
	sourceInstance = source.GetInstance( );
	outcast		   = source.GetGameTitle( ) == jkx::GAME_JK2;
	startTime	   = gameLocal.time;
	lastTime	   = startTime;
	trailTime	   = startTime;
	random.SetSeed( startTime ^ ( entityNumber * 7919 ) );
}

void jkxTeleportEmitter::EmitLight( idEntity &source, const idVec3 &origin ) {
	const idMat3  axis( idVec3( 0, 0, 1 ), idVec3( 0, 1, 0 ), idVec3( -1, 0, 0 ) );
	const idDict &args = gameLocal.world->spawnArgs;
	gameLocal.PlayEffect( args, "fx_teleport_light", origin, axis );
	if ( !jkx::BeamChild( random.RandomFloat( ) ) ) {
		return;
	}
	for ( int i = 0; i < 2; ++i ) {
		if ( !jkx::BeamChild( random.RandomFloat( ) ) ) {
			continue;
		}
		// Offset the ray before tracing so the endpoint stays on the wall.
		const float	 side = ( 12000.0f + 6000.0f * random.RandomFloat( ) ) * ( i ? 1.0f : -1.0f );
		const float	 up	  = 12000.0f + 6000.0f * random.RandomFloat( );
		const idVec3 end  = origin + axis[ 0 ] * 16384.0f + axis[ 1 ] * side + axis[ 2 ] * up;
		trace_t		 trace;
		gameLocal.TracePoint( &source, trace, origin, end, MASK_SOLID, NULL );
		gameLocal.PlayEffect( args, i ? "fx_teleport_bolt2" : "fx_teleport_bolt1", origin, axis, false, trace.endpos );
	}
}

void jkxTeleportEmitter::DrawTrail( idEntity &source, idVec3 origin ) {
	float step	  = 100.0f + random.CRandomFloat( );
	int	  elapsed = 0;
	for ( int t = trailTime; t <= gameLocal.time; t += 12 ) {
		elapsed += 12;
		const float z = origin.z + jkx::BeamOffset( elapsed, true );
		if ( Square( z - origin.z ) >= step * step ) {
			step	 = 100.0f + random.CRandomFloat( );
			origin.z = z;
			EmitLight( source, origin );
			elapsed	  = 0;
			trailTime = t;
		}
	}
}

void jkxTeleportEmitter::Think( ) {
	idEntity *source = emitterSource.GetEntity( );
	if ( !source || source->GetInstance( ) != sourceInstance || !gameLocal.world || gameLocal.time < startTime ||
		 gameLocal.time > startTime + 8000 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	if ( gameLocal.time <= lastTime ) {
		return;
	}
	const idVec3 origin = GetOrigin( );
	idVec3		 end	= origin;
	end.z += jkx::BeamOffset( gameLocal.time - lastTime, outcast );
	lastTime = gameLocal.time;
	trace_t trace;
	// mp/spawn uses expensivePhysics and impactkills. A ceiling hit ends
	// emission before this frame's trail draw, even between density steps.
	if ( gameLocal.TracePoint( source, trace, origin, end, MASK_SOLID, NULL ) ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	SetOrigin( end );
	DrawTrail( *source, origin );
}
