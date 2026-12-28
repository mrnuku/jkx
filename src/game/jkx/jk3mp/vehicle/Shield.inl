// Copyright (C) 2026 JKX
#include "../../mp/ShieldHit.h"

void jkxMount::ShieldHitJK3MP( int absorbed ) {
	static_assert( EVENT_HULL_SHIELD < 256 );
	if ( !gameLocal.isServer || absorbed <= 0 || gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP ||
		 GetGameTitle( ) != jkx::GAME_JK3 ) {
		return;
	}
	// The vehicle and its attached droid use a form-fitting shader. Unlike
	// infantry, neither reads damageAngles, so only the absorbed amount travels.
	byte	 buffer[ 7 ];
	idBitMsg msg;
	msg.Init( buffer, sizeof( buffer ) );
	msg.BeginWriting( );
	msg.WriteByte( GAME_UNRELIABLE_MESSAGE_EVENT );
	msg.WriteBits( gameLocal.GetSpawnId( this ), 32 );
	msg.WriteByte( EVENT_HULL_SHIELD );
	msg.WriteByte( Min( 100, absorbed ) );
	const int area = gameLocal.pvs.GetPVSArea( GetPhysics( )->GetOrigin( ) );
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
	shieldDeadline = Max( shieldDeadline, gameLocal.time + jkx::ShieldDurationMP( absorbed ) );
}

bool jkxMount::ClientReceiveEvent( int event, int time, const idBitMsg &msg ) {
	if ( event == EVENT_HULL_WATERJUMP ) {
		if ( gameLocal.isClient && ArenaGroundMount( ) && msg.GetRemainingReadBits( ) == 32 ) {
			const int deadline = msg.ReadLong( );
			if ( !deadline || ( deadline > 0 && jkx::WaterJumpActiveJK3MP( time, deadline ) ) ) {
				serverWaterJumpUntil = deadline;
				waterJumpUntil		 = jkx::WaterJumpActiveJK3MP( gameLocal.time, deadline ) ? deadline : 0;
			}
		}
		return true;
	}
	if ( event == EVENT_HULL_RETICLE ) {
		if ( gameLocal.isClient && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
			 GetGameTitle( ) == jkx::GAME_JK3 && msg.GetRemainingReadBits( ) == 16 ) {
			const int side = msg.ReadByte( );
			const int show = msg.ReadByte( );
			if ( show <= 1 ) {
				spawnArgs.SetInt( "teamowner", side );
				spawnArgs.SetBool( "showhealth", show != 0 );
			}
		}
		return true;
	}
	if ( event == EVENT_RIDER_STRIKE ) {
		if ( gameLocal.isClient && ArenaGroundMount( ) && msg.GetRemainingReadBits( ) == 17 * 8 ) {
			// A reliable event can arrive before its matching seat snapshot.
			const jkx::riderStrikeMP_t next{ msg.ReadLong( ), msg.ReadLong( ), msg.ReadLong( ), msg.ReadLong( ),
											 msg.ReadByte( ) };
			if ( next.Valid( ) ) {
				riderStrike = next;
			}
		}
		return true;
	}
	if ( event == EVENT_HULL_LOCK ) {
		if ( gameLocal.isClient && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
			 msg.GetRemainingReadBits( ) == 18 * 8 ) {
			pilotLock.pilot	 = msg.ReadLong( );
			pilotLock.life	 = msg.ReadLong( );
			pilotLock.target = msg.ReadLong( );
			pilotLock.start	 = msg.ReadLong( );
			pilotLock.bank	 = msg.ReadByte( );
			pilotLock.frozen = msg.ReadByte( ) != 0;
		}
		return true;
	}
	if ( event == EVENT_HULL_GAUGES ) {
		if ( gameLocal.isClient && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
			 msg.GetRemainingReadBits( ) == 6 * 32 + 8 ) {
			gauges.pilot		= msg.ReadLong( );
			gauges.life			= msg.ReadLong( );
			gauges.primary		= msg.ReadLong( );
			gauges.secondary	= msg.ReadLong( );
			gauges.lock			= msg.ReadLong( );
			const int flags		= msg.ReadByte( );
			gauges.links		= flags & 3;
			gauges.warning		= flags >> 2;
			gauges.warningUntil = msg.ReadLong( );
			ApplyGaugesJK3MP( );
		}
		return true;
	}
	if ( event == EVENT_HULL_DISINTEGRATE && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
		 !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" ) ) {
		jkx::ReceiveDisintegrationJK3MP( *this, time, msg );
		return true;
	}
	if ( event != EVENT_HULL_SHIELD ) {
		return rvVehicleAnimated::ClientReceiveEvent( event, time, msg );
	}
	if ( gameLocal.isClient && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP &&
		 GetGameTitle( ) == jkx::GAME_JK3 && msg.GetRemainingReadBits( ) == 8 ) {
		const int duration = jkx::ShieldDurationMP( msg.ReadByte( ) );
		if ( duration > 0 ) {
			shieldDeadline = Max( shieldDeadline, gameLocal.time + duration );
		}
	}
	return true;
}

const idMaterial *jkxMount::ShieldMaterialJK3MP( ) const {
	if ( shieldDeadline <= gameLocal.time || !shieldDeadline || fl.networkStale || IsHidden( ) ) {
		return NULL;
	}
	const bool blue = !idStr::Icmp( spawnArgs.GetString( "veh_shieldShader" ), "gfx/misc/shields_blue" );
	return declManager->FindMaterial( blue ? "jk3/ships/shields_blue" : "jk3/ships/personalshield", false );
}

float jkxMount::ShieldAlphaJK3MP( ) const {
	// CG_Player truncates integer milliseconds before the sine and assigns
	// to an unsigned byte, wrapping the negative part of the pulse.
	return ( int( 10.0 + sin( float( gameLocal.time / 4 ) ) * 128.0 ) & 255 ) / 255.0f;
}

void jkxMount::Present( ) {
	// CG_Player reads the shared vehicle electrify deadline for rendering,
	// even on animal mounts exempt from the speeder movement penalty.
	if ( gameLocal.isNewFrame && gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3MP ) {
		const int until = spawnArgs.GetInt( "electrifyTime" );
		if ( until > gameLocal.time ) {
			spawnArgs.SetInt( "shockedUntil", until );
		}
	}
	if ( shieldDeadline && gameLocal.isNewFrame ) {
		renderEntity.overlayShader	   = ShieldMaterialJK3MP( );
		renderEntity.shaderParms[ 11 ] = renderEntity.overlayShader ? ShieldAlphaJK3MP( ) : 0;
		if ( shieldDeadline <= gameLocal.time ) {
			shieldDeadline = 0;
		}
		UpdateVisuals( );
	}
	rvVehicleAnimated::Present( );
}
