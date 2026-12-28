// Copyright (C) 2026 JKX
#include "../../Game_local.h"
#include "ArenaModel.h"
#include "../../physics/StaticSnapshot.h"
#include "../script/Association.h"

CLASS_DECLARATION( idEntity, jkxArenaModel )
EVENT( EV_StartNamedRoff, jkxArenaModel::Event_StartPropRoff )
END_CLASS

void jkxArenaModel::Spawn( ) {
	if ( jkx::GameVariant( GetGameTitle( ), gameLocal.isMultiplayer ) != jkx::gameVariant_t::JK3MP ) {
		if ( !gameLocal.isClient ) {
			PostEventMS( &EV_Remove, 0 );
		}
		return;
	}
	// OpenJK d86457e3 registers misc_model_breakable in MP. Health makes
	// an otherwise non-solid model stop shots, but the MP initializer never
	// installs use, pain or death callbacks, even for PLAYER_USE.
	const int flags = spawnArgs.GetInt( "q3_spawnflags" );
	fl.usable		= ( flags & 128 ) != 0;
	fl.takedamage	= false;
	idBounds bounds;
	spawnArgs.GetVector( "mins", "0 0 0", bounds[ 0 ] );
	spawnArgs.GetVector( "maxs", "0 0 0", bounds[ 1 ] );
	if ( bounds[ 0 ] == vec3_origin ) {
		bounds[ 0 ].Set( -16, -16, -16 );
	}
	if ( bounds[ 1 ] == vec3_origin ) {
		bounds[ 1 ].Set( 16, 16, 16 );
	}
	for ( int i = 0; i < 3; ++i ) {
		if ( bounds[ 0 ][ i ] >= bounds[ 1 ][ i ] ) {
			gameLocal.Error( "Invalid arena model bounds on '%s'", GetName( ) );
			return;
		}
	}
	idPhysics *hull = GetPhysics( );
	// AFFECT can target a named prop even though SP_misc_model_breakable
	// does not install a use callback. Resolve the same keys on both peers.
	scriptPose = jkx::ScriptPoseJK3MP( *this );
	if ( scriptPose && jkx::RoffReceiverJK3MP( *this ) ) {
		spawnArgs.SetBool( "roff_named_mp", true );
	}
	modelAxis		= hull->GetAxis( );
	hull->SetAxis( mat3_identity );
	hull->SetClipBox( bounds, 1 );
	const int solid = CONTENTS_SOLID | CONTENTS_BODY | CONTENTS_MONSTERCLIP;
	const int shots = CONTENTS_PROJECTILECLIP | CONTENTS_RENDERMODEL;
	hull->SetContents( flags & 1 ? solid : health ? shots : 0 );
	if ( spawnArgs.GetFloat( "gravity" ) ) {
		hull->SetClipMask( MASK_MONSTERSOLID );
		spawnArgs.SetFloat( "mass", bounds[ 0 ].Length( ) + bounds[ 1 ].Length( ) );
		// The initial trajectory has no velocity. OpenJK drops the hull once
		// and chooses TR_STATIONARY until another operation moves the entity.
		idVec3 top	  = hull->GetOrigin( );
		idVec3 bottom = top;
		top.z += 1.0f;
		bottom.z = MIN_WORLD_COORD;
		trace_t trace;
		gameLocal.TraceBounds( this, trace, top, bottom, bounds, MASK_MONSTERSOLID, this );
		if ( trace.fraction > 0.0f && trace.fraction < 1.0f ) {
			hull->SetOrigin( trace.endpos );
		}
	}
	UpdateVisuals( );
}

void jkxArenaModel::Think( ) {
	if ( gameLocal.isServer && ( thinkFlags & TH_THINK ) && spawnArgs.GetBool( "roff_named_mp" ) ) {
		if ( spawnArgs.GetBool( "roff_active" ) ) {
			UpdateRoff( );
		}
		if ( !spawnArgs.GetBool( "roff_active" ) ) {
			BecomeInactive( TH_THINK );
		}
	}
	idEntity::Think( );
}

void jkxArenaModel::SetModelAngles( const idAngles &angles ) {
	modelAxis = angles.ToMat3( );
	UpdateVisuals( );
}

bool jkxArenaModel::GetPhysicsToVisualTransform( idVec3 &origin, idMat3 &axis ) {
	// The model can turn without rotating its Quake III axis-aligned box.
	origin = vec3_origin;
	axis   = modelAxis;
	return true;
}

void jkxArenaModel::WriteToSnapshot( idBitMsgDelta &msg ) const {
	if ( scriptPose ) {
		// ET_GENERAL sends currentAngles for the model. The unbound box
		// follows currentOrigin only, so never turn the physics object.
		idStaticPState pose;
		pose.localOrigin = pose.origin = GetPhysics( )->GetOrigin( );
		pose.localAxis = pose.axis = modelAxis;
		WriteStaticPoseSnapshot( msg, pose );
		return;
	}
	GetPhysics( )->WriteToSnapshot( msg );
}

void jkxArenaModel::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	if ( scriptPose ) {
		idStaticPState pose;
		if ( ReadStaticPoseSnapshot( msg, pose ) && msg.HasChanged( ) ) {
			modelAxis = pose.axis;
			SetOrigin( pose.origin );
			UpdateVisuals( );
		}
		return;
	}
	GetPhysics( )->ReadFromSnapshot( msg );
	if ( msg.HasChanged( ) ) {
		UpdateVisuals( );
	}
}
