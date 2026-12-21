// Raven JK2MP g_items.c PlaceShield / CreateShield / ShieldThink.
#include "../../Game_local.h"
#include "PortableShield.h"
#include "../mp/Holdable.h"

CLASS_DECLARATION( idEntity, jkxPortableShield )
END_CLASS

jkxPortableShield::~jkxPortableShield( ) {
	if ( field ) {
		FreeModelDef( );
		renderEntity.hModel = NULL;
		renderModelManager->FreeModel( field );
	}
}

void jkxPortableShield::Spawn( ) {
	health = 250;
	GetPhysics( )->SetContents( 0 );
	Hide( );
	BecomeActive( TH_THINK );
}

bool jkxPortableShield::Place( idPlayer &player ) {
	const idVec3 org	 = player.GetPhysics( )->GetOrigin( ) + idVec3( 0, 0, 24 );
	idVec3		 forward = player.viewAngles.ToForward( );
	forward.z			 = 0;
	const float	   size	 = jkx::ShieldHullMP( false );
	const idBounds hull( idVec3( -size, -size, 0 ), idVec3( size, size, size ) );
	trace_t		   tr;
	gameLocal.TraceBounds( &player, tr, org, org + forward * 64, hull, MASK_SHOT_BOUNDINGBOX, &player );
	if ( tr.fraction <= 0.9f ) {
		return false;
	}
	const idVec3 start = tr.endpos;
	const idTraceModel shape( hull );
	const idClipModel  clip( shape );
	if ( gameLocal.Contents( &player, start, &clip, mat3_identity, MASK_SOLID, &player ) ) {
		return false;
	}
	gameLocal.TraceBounds( &player, tr, start, start - idVec3( 0, 0, 4096 ), hull, MASK_SOLID, &player );
	idDict args;
	args.SetVector( "origin", tr.endpos );
	idEntity *entity = gameLocal.SpawnEntityDef( "portable_shield_mp", &args );
	if ( !entity || !entity->IsType( Type ) ) {
		return false;
	}
	jkxPortableShield *shield = static_cast<jkxPortableShield *>( entity );
	shield->SetInstance( player.GetInstance( ) );
	shield->owner	  = &player;
	shield->alongX	  = idMath::Fabs( forward.x ) <= idMath::Fabs( forward.y );
	shield->nextThink = gameLocal.time + 500;
	return true;
}

void jkxPortableShield::CreateShield( ) {
	const idVec3 base = GetPhysics( )->GetOrigin( );
	trace_t		 tr;
	gameLocal.TracePoint( this, tr, base, base + idVec3( 0, 0, 254 ), MASK_SHOT_BOUNDINGBOX, this );
	const int	 height = int( 254 * tr.fraction );
	const idVec3 center = base + idVec3( 0, 0, height / 2 );
	const idVec3 side	= alongX ? idVec3( 1, 0, 0 ) : idVec3( 0, 1, 0 );
	gameLocal.TracePoint( this, tr, center, base + side * 255, MASK_SHOT_BOUNDINGBOX, this );
	const int positive = int( 255 * tr.fraction );
	gameLocal.TracePoint( this, tr, center, base - side * 255, MASK_SHOT_BOUNDINGBOX, this );
	const int negative = int( 255 * tr.fraction );
	halfWidth		   = ( positive + negative ) / 2;
	halfHeight		   = height / 2;
	if ( halfHeight <= 0 || halfWidth <= 0 ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	SetOrigin( center + side * ( halfWidth - negative ) );
	BuildField( );
	if ( bot_debug.GetInteger( ) ) {
		gameLocal.Printf( "JKX_SHIELD_FIELD width=%d height=%d time=%d\n", 2 * halfWidth, 2 * halfHeight,
						  gameLocal.time );
	}
}

void jkxPortableShield::BuildField( ) {
	const idVec3   edge = alongX ? idVec3( halfWidth, 0, 0 ) : idVec3( 0, halfWidth, 0 );
	const idVec3   up( 0, 0, halfHeight );
	const idVec3   extent = edge + up + ( alongX ? idVec3( 0, 4, 0 ) : idVec3( 4, 0, 0 ) );
	const idBounds bounds( -extent, extent );
	GetPhysics( )->SetClipModel( new idClipModel( idTraceModel( bounds ) ), 1.0f );
	GetPhysics( )->SetContents( 0 );
	if ( !gameLocal.isServer || gameLocal.isListenServer ) {
		field = renderModelManager->AllocModel( );
		field->InitEmpty( "_portable_shield" );
		srfTriangles_t *quad	  = field->AllocSurfaceTriangles( 4, 6 );
		quad->numVerts			  = 4;
		quad->numIndexes		  = 6;
		quad->bounds			  = bounds;
		quad->tangentsCalculated  = true;
		const idVec3	points[]  = { -edge - up, edge - up, edge + up, -edge + up };
		const glIndex_t indices[] = { 0, 1, 2, 0, 2, 3 };
		for ( int i = 0; i < 4; i++ ) {
			quad->verts[ i ].Clear( );
			quad->verts[ i ].xyz = points[ i ];
			quad->verts[ i ].st.Set( i == 1 || i == 2 ? 1.0f : 0.0f, i >= 2 ? 1.0f : 0.0f );
		}
		memcpy( quad->indexes, indices, sizeof( indices ) );
		modelSurface_t surface = { };
		surface.shader		   = declManager->FindMaterial( "jk2mp/portable_shield" );
		surface.geometry	   = quad;
		field->AddSurface( surface );
		renderEntity.hModel	  = field;
		renderEntity.bounds	  = bounds;
		renderEntity.noShadow = true;
	}
}

void jkxPortableShield::ClientPredictionThink( ) {
	Present( );
}

void jkxPortableShield::SetSolid( bool solid ) {
	fl.takedamage = solid;
	GetPhysics( )->SetContents( solid ? CONTENTS_SOLID : 0 );
	if ( solid ) {
		Show( );
	} else {
		Hide( );
	}
	UpdateVisuals( );
}

void jkxPortableShield::Think( ) {
	if ( gameLocal.isClient ) {
		Present( );
		return;
	}
	if ( health <= 0 ) {
		return;
	}
	const int now = gameLocal.time;
	if ( !halfWidth ) {
		if ( now < nextThink ) {
			return;
		}
		CreateShield( );
		if ( !halfWidth || !halfHeight ) {
			return;
		}
	}
	idPlayer *player = owner.GetEntity( );
	if ( !IsHidden( ) && player &&
		 player->GetPhysics( )->GetAbsBounds( ).IntersectsBounds( GetPhysics( )->GetAbsBounds( ).Expand( 2 ) ) ) {
		SetSolid( false );
		nextThink = now + 200;
		return;
	}
	if ( now >= nextThink ) {
		if ( IsHidden( ) ) {
			health--;
			nextThink = now + 200;
			trace_t		 tr;
			const idVec3 center = GetPhysics( )->GetOrigin( );
			gameLocal.TraceBounds( this, tr, center, center, GetPhysics( )->GetBounds( ), CONTENTS_BODY, this );
			if ( tr.fraction == 1 && health > 0 ) {
				SetSolid( true );
				nextThink = now + 1000;
			}
		} else {
			health -= 10;
			nextThink = now + 1000;
		}
		if ( health <= 0 ) {
			Killed( NULL, NULL, 0, vec3_origin, -1 );
			return;
		}
	}
	Present( );
}

void jkxPortableShield::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	SetSolid( false );
	PostEventMS( &EV_Remove, 100 );
}

void jkxPortableShield::WriteToSnapshot( idBitMsgDelta &msg ) const {
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	for ( int i = 0; i < 3; i++ ) {
		msg.WriteFloat( origin[ i ] );
	}
	msg.WriteBits( alongX, 1 );
	msg.WriteBits( halfWidth, 8 );
	msg.WriteBits( halfHeight, 7 );
	msg.WriteBits( !IsHidden( ), 1 );
}

void jkxPortableShield::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	idVec3 origin;
	for ( int i = 0; i < 3; i++ ) {
		origin[ i ] = msg.ReadFloat( );
	}
	alongX			 = msg.ReadBits( 1 ) != 0;
	halfWidth		 = msg.ReadBits( 8 );
	halfHeight		 = msg.ReadBits( 7 );
	const bool solid = msg.ReadBits( 1 ) != 0;
	if ( msg.IsReadOverflowed( ) || !halfWidth || !halfHeight ) {
		return;
	}
	SetOrigin( origin );
	if ( !field ) {
		BuildField( );
	}
	if ( IsHidden( ) == solid ) {
		SetSolid( solid );
	}
}
