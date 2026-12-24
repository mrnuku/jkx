#include "ShieldHit.h"
#include "../entity/PortalAim.h"

void jkxMultiplayerPlayer::ShieldHitMP( const idVec3 &direction, int absorbed ) {
	static_assert( EVENT_SHIELD_HIT < 256 );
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
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_SHIELD_HIT );
	msg.WriteLong( predicted.life );
	msg.WriteByte( index );
	msg.WriteByte( Min( 100, absorbed ) );

	// Outcast really sends this non-broadcast event at the world origin.
	// Academy moved the temporary entity to the injured player.
	const idVec3 origin = GetGameTitle( ) == jkx::GAME_JK3 ? jkx::OutcastActorOrigin( *this ) : vec3_origin;
	const int	 area	= gameLocal.pvs.GetPVSArea( origin );
	gameLocal.SendUnreliableMessagePVS( msg, this, area );
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !gameLocal.isListenServer || !viewer || viewer->GetInstance( ) != GetInstance( ) ) {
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
	ReceiveShieldHitMP( index, absorbed );
}

void jkxMultiplayerPlayer::ReceiveShieldHitMP( int index, int absorbed ) {
	const int deadline = gameLocal.time + jkx::ShieldDurationMP( absorbed );
	// A weaker hit must not turn a longer-lived shield toward the new attacker.
	if ( index < 0 || index >= 162 || absorbed <= 0 || deadline <= shieldUntil ) {
		return;
	}
	const jkx::portalDirection_t axis = jkx::PortalByteToDir( index );
	shieldAngles					  = idVec3( -axis.x, -axis.y, -axis.z ).ToAngles( );
	shieldUntil						  = deadline;
}

void jkxMultiplayerPlayer::ClearShieldHitMP( ) {
	if ( shieldHandle >= 0 ) {
		gameRenderWorld->FreeEntityDef( shieldHandle );
		shieldHandle = -1;
	}
	shieldUntil = 0;
}

void jkxMultiplayerPlayer::PresentShieldHitMP( ) {
	if ( !shieldUntil || !gameLocal.isNewFrame ) {
		return;
	}
	const int remaining = shieldUntil - gameLocal.time;
	if ( remaining <= 0 || health <= 0 || spectating ) {
		ClearShieldHitMP( );
		return;
	}
	const int			  handle = GetModelDefHandle( );
	const renderEntity_t *body	 = handle >= 0 ? gameRenderWorld->GetRenderEntity( handle ) : NULL;
	if ( !body || !body->hModel || IsHidden( ) || !gameLocal.GetLocalPlayer( ) ) {
		if ( shieldHandle >= 0 ) {
			gameRenderWorld->FreeEntityDef( shieldHandle );
			shieldHandle = -1;
		}
		return;
	}

	renderEntity_t shell = { };
	const char	  *model = GetGameTitle( ) == jkx::GAME_JK3 ? "models/jk3/deployables/testboom.md3"
															: "models/jk2/deployables/testboom.md3";
	shell.hModel		 = renderModelManager->CheckModel( model );
	if ( !shell.hModel ) {
		return;
	}
	idRandom  random( gameLocal.framenum ^ ( entityNumber << 8 ) ^ predicted.life );
	const int intensity = jkx::ShieldIntensityMP( remaining, random.RandomFloat( ) );
	shell.entityNum		= entityNumber;
	shell.noShadow = shell.noSelfShadow = true;
	shell.suppressSurfaceInViewID		= body->suppressSurfaceInViewID;
	shell.origin						= body->origin;
	shell.origin.z += GetPhysics( )->GetBounds( )[ 0 ].z + 24 + 10;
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
