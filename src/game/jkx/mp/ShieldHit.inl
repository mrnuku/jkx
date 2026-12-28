// Copyright (C) 2026 JKX
#include "ShieldHit.h"
#include "../common/entity/PortalAim.h"

void jkxMultiplayerPlayer::ShieldHitMP( const idVec3 &direction, int absorbed ) {
	static_assert( EVENT_SHIELD_HIT < 256 );
	shieldShell.SendMP( *this, EVENT_SHIELD_HIT, direction, absorbed, &predicted.life );
}

void jkxMultiplayerPlayer::ReceiveShieldHitMP( int index, int absorbed ) {
	shieldShell.ReceiveMP( index, absorbed );
}

void jkxMultiplayerPlayer::ClearShieldHitMP( ) {
	shieldShell.Clear( );
}

void jkxMultiplayerPlayer::PresentShieldHitMP( ) {
	shieldShell.PresentMP( *this, predicted.life, spectating );
}

void jkx::shieldShell_t::SendMP( idActor &actor, int event, const idVec3 &direction, int absorbed, const int *life ) {
	if ( !gameLocal.isServer || absorbed <= 0 ) {
		return;
	}
	// G_Damage sends DirToByte, with the same direction table as locateCamera.
	const int index = jkx::PortalDirToByte( direction.x, direction.y, direction.z );
	byte	  buffer[ 12 ];
	idBitMsg  msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( &actor ), 32 );
	msg.WriteByte( event );
	// Arena players can respawn in place. NPCs are identified by spawn ID alone.
	if ( life ) {
		msg.WriteLong( *life );
	}
	msg.WriteByte( index );
	msg.WriteByte( Min( 100, absorbed ) );

	// Outcast really sends this non-broadcast event at the world origin.
	// Academy moved the temporary entity to the injured player.
	const idVec3 origin = actor.GetGameTitle( ) == jkx::GAME_JK3 ? jkx::OutcastActorOrigin( actor ) : vec3_origin;
	const int	 area	= gameLocal.pvs.GetPVSArea( origin );
	gameLocal.SendUnreliableMessagePVS( msg, &actor, area );
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !gameLocal.isListenServer || !viewer || viewer->GetInstance( ) != actor.GetInstance( ) ) {
		return;
	}
	if ( area >= 0 ) {
		const pvsHandle_t pvs	  = gameLocal.GetClientPVS( viewer, PVS_NORMAL );
		const bool		  visible = gameLocal.pvs.InCurrentPVS( pvs, area );
		gameLocal.pvs.FreeCurrentPVS( pvs );
		if ( !visible ) {
			return;
		}
	}
	ReceiveMP( index, absorbed );
}

void jkx::shieldShell_t::ReceiveMP( int index, int absorbed ) {
	// A weaker hit must not turn a longer-lived shield toward the new attacker.
	if ( !ExtendShieldMP( index, absorbed, gameLocal.time, shieldUntil ) ) {
		return;
	}
	const jkx::portalDirection_t axis = jkx::PortalByteToDir( index );
	shieldAngles					  = idVec3( -axis.x, -axis.y, -axis.z ).ToAngles( );
	shieldUntil						  = gameLocal.time + ShieldDurationMP( absorbed );
}

void jkx::shieldShell_t::PresentMP( idActor &actor, int life, bool spectator ) {
	if ( !shieldUntil || !gameLocal.isNewFrame ) {
		return;
	}
	const int remaining = shieldUntil - gameLocal.time;
	if ( remaining <= 0 || actor.health <= 0 || spectator ) {
		Clear( );
		return;
	}
	const int			  handle = actor.GetModelDefHandle( );
	const renderEntity_t *body	 = handle >= 0 ? gameRenderWorld->GetRenderEntity( handle ) : NULL;
	if ( !body || !body->hModel || actor.IsHidden( ) || !gameLocal.GetLocalPlayer( ) ) {
		Free( );
		return;
	}

	renderEntity_t shell = { };
	const char	  *model = actor.GetGameTitle( ) == jkx::GAME_JK3 ? "models/jk3/deployables/testboom.md3"
																  : "models/jk2/deployables/testboom.md3";
	shell.hModel		 = renderModelManager->CheckModel( model );
	if ( !shell.hModel ) {
		return;
	}
	idRandom  random( gameLocal.framenum ^ ( actor.entityNumber << 8 ) ^ life );
	const int intensity = jkx::ShieldIntensityMP( remaining, random.RandomFloat( ) );
	shell.entityNum		= actor.entityNumber;
	shell.noShadow = shell.noSelfShadow = true;
	shell.suppressSurfaceInViewID		= body->suppressSurfaceInViewID;
	shell.origin						= body->origin;
	shell.origin.z += actor.GetPhysics( )->GetBounds( )[ 0 ].z + 24 + 10;
	shell.axis			   = shieldAngles.ToMat3( ) * jkx::ShieldScaleMP( intensity );
	shell.bounds		   = shell.hModel->Bounds( &shell );
	shell.shaderParms[ 0 ] = shell.shaderParms[ 1 ] = shell.shaderParms[ 2 ] = intensity / 255.0f;
	shell.shaderParms[ 3 ]													 = 1.0f;
	// Both mp.shader files use a 1.5 Hz, 1024-sample saw and its complement.
	shell.shaderParms[ 5 ] = float( int( gameLocal.time * 1.536 ) & 1023 ) / 1024.0f;
	if ( shieldHandle < 0 ) {
		shieldHandle = gameRenderWorld->AddEntityDef( &shell );
	} else {
		gameRenderWorld->UpdateEntityDef( shieldHandle, &shell );
	}
}
