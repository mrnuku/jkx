// Copyright (C) 2026 JKX
#include "ShipPart.h"

CLASS_DECLARATION( rvClientModel, jkxShipPart )
END_CLASS

static idVec3 PartVector( const idDict &args, const char *key, const char *field, idRandom &random ) {
	idVec3		 low  = args.GetVector( va( "%s_%s0", key, field ) );
	const idVec3 high = args.GetVector( va( "%s_%s1", key, field ) );
	for ( int i = 0; i < 3; ++i ) {
		low[ i ] += random.RandomFloat( ) * ( high[ i ] - low[ i ] );
	}
	return low;
}

void jkxShipPart::Launch( const idEntity &ship, const char *key, const idVec3 &position, const idVec3 &forward,
						  int bit ) {
	const idDict   &args	= ship.spawnArgs;
	const int		count	= args.GetInt( va( "%sCount", key ) );
	const idVec2	life	= args.GetVec2( va( "%sLife", key ) );
	const idVec2	spacing = args.GetVec2( va( "%sDensity", key ) );
	const idPlayer *viewer	= gameLocal.GetLocalPlayer( );
	if ( !viewer || viewer->GetInstance( ) != ship.GetInstance( ) || count < 1 || life.x <= 0 || life.y < life.x ||
		 spacing.x <= 0 ) {
		return;
	}
	idRandom	random( gameLocal.time + ship.entityNumber + bit );
	const char *model = args.GetString( va( "%sModel%d", key, random.RandomInt( count ) ) );
	if ( !*model || !renderModelManager->CheckModel( model ) ) {
		return;
	}
	idDict config;
	config.Set( "classname", "ship_part" );
	config.Set( "fx_vehPartTrail", args.GetString( "fx_vehPartTrail" ) );
	rvClientEntity *client = NULL;
	if ( !gameLocal.SpawnClientEntityDef( config, &client ) || !client ) {
		return;
	}
	if ( client->entityNumber < 0 || !client->IsType( Type ) ) {
		client->PostEventMS( &EV_Remove, 0 );
		return;
	}
	jkxShipPart &part = *static_cast<jkxShipPart *>( client );
	part.SetModel( model );
	part.renderEntity.noShadow = true;
	part.arena				   = ship.GetInstance( );
	part.startTime			   = gameLocal.time;
	part.duration			   = int( life.x + random.RandomFloat( ) * ( life.y - life.x ) );
	part.density			   = spacing.x + random.RandomFloat( ) * ( spacing.y - spacing.x );
	// FxScheduler uses MakeNormalVectors for the emitter offset and
	// velocity. Its second vector points right, unlike Q4's model basis.
	idVec3 right( forward.z, -forward.x, forward.y );
	right -= ( right * forward ) * forward;
	right.Normalize( );
	const idMat3 axis( forward, right, right.Cross( forward ) );
	part.origin		   = position + PartVector( args, key, "origin", random ) * axis;
	part.trail		   = part.origin;
	part.worldVelocity = PartVector( args, key, "velocity", random ) * axis;
	part.angles		   = forward.ToAngles( );
	const idVec3 delta = PartVector( args, key, "angleDelta", random );
	part.spin.Set( delta.x, delta.y, delta.z );
	part.Think( );
}

void jkxShipPart::Think( ) {
	const int		elapsed = gameLocal.time - startTime;
	const idPlayer *viewer	= gameLocal.GetLocalPlayer( );
	if ( !viewer || viewer->GetInstance( ) != arena || elapsed < 0 || elapsed >= duration ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	worldOrigin = origin + worldVelocity * MS2SEC( elapsed );
	// CEmitter::Update deliberately scales the angle delta by 0.01 per ms.
	worldAxis = ( angles + spin * ( 0.01f * elapsed ) ).ToMat3( );
	// CEmitter samples every 12 ms and gates by travelled distance. Its
	// second-order trail term also uses velocity, even with no acceleration.
	int dif = 0;
	for ( int t = trailTime; t <= elapsed; t += 12 ) {
		dif += 12;
		const float	 seconds = MS2SEC( dif );
		const idVec3 offset	 = worldVelocity * ( seconds + 0.5f * seconds * seconds );
		if ( offset.LengthSqr( ) >= density * density ) {
			trail += offset;
			trailTime = t;
			dif		  = 0;
			gameLocal.PlayEffect( spawnArgs, "fx_vehPartTrail", trail, worldAxis );
		}
	}
	Present( );
}
