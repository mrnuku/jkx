// Copyright (C) 2026 JKX
#pragma once

// Native static snapshot layout. A receiver may keep its visual orientation
// separate from its collision hull, without introducing another wire format.
inline void WriteStaticPoseSnapshot( idBitMsgDelta &msg, const idStaticPState &current ) {
	idCQuat quat, localQuat;

	quat	  = current.axis.ToCQuat( );
	localQuat = current.localAxis.ToCQuat( );

	msg.WriteFloat( current.origin[ 0 ] );
	msg.WriteFloat( current.origin[ 1 ] );
	msg.WriteFloat( current.origin[ 2 ] );
	msg.WriteFloat( quat.x );
	msg.WriteFloat( quat.y );
	msg.WriteFloat( quat.z );
	msg.WriteDeltaFloat( current.origin[ 0 ], current.localOrigin[ 0 ] );
	msg.WriteDeltaFloat( current.origin[ 1 ], current.localOrigin[ 1 ] );
	msg.WriteDeltaFloat( current.origin[ 2 ], current.localOrigin[ 2 ] );
	msg.WriteDeltaFloat( quat.x, localQuat.x );
	msg.WriteDeltaFloat( quat.y, localQuat.y );
	msg.WriteDeltaFloat( quat.z, localQuat.z );
}

inline bool ReadStaticPoseSnapshot( const idBitMsgDelta &msg, idStaticPState &decoded ) {
	idCQuat quat, localQuat;

	decoded.origin[ 0 ]		 = msg.ReadFloat( );
	decoded.origin[ 1 ]		 = msg.ReadFloat( );
	decoded.origin[ 2 ]		 = msg.ReadFloat( );
	quat.x					 = msg.ReadFloat( );
	quat.y					 = msg.ReadFloat( );
	quat.z					 = msg.ReadFloat( );
	decoded.localOrigin[ 0 ] = msg.ReadDeltaFloat( decoded.origin[ 0 ] );
	decoded.localOrigin[ 1 ] = msg.ReadDeltaFloat( decoded.origin[ 1 ] );
	decoded.localOrigin[ 2 ] = msg.ReadDeltaFloat( decoded.origin[ 2 ] );
	localQuat.x				 = msg.ReadDeltaFloat( quat.x );
	localQuat.y				 = msg.ReadDeltaFloat( quat.y );
	localQuat.z				 = msg.ReadDeltaFloat( quat.z );

	if ( msg.IsReadOverflowed( ) ) {
		return false;
	}
	if ( !std::isfinite( decoded.origin[ 0 ] ) || !std::isfinite( decoded.origin[ 1 ] ) ||
		 !std::isfinite( decoded.origin[ 2 ] ) || !std::isfinite( decoded.localOrigin[ 0 ] ) ||
		 !std::isfinite( decoded.localOrigin[ 1 ] ) || !std::isfinite( decoded.localOrigin[ 2 ] ) ||
		 !std::isfinite( quat.x ) || !std::isfinite( quat.y ) || !std::isfinite( quat.z ) ||
		 !std::isfinite( localQuat.x ) || !std::isfinite( localQuat.y ) || !std::isfinite( localQuat.z ) ) {
		return false;
	}

	idQuat fullQuat = quat.ToQuat( );
	if ( fullQuat.Length( ) > 0.0f ) {
		fullQuat.Normalize( );
	} else {
		fullQuat.Set( 0.0f, 0.0f, 0.0f, 1.0f );
	}
	idQuat fullLocalQuat = localQuat.ToQuat( );
	if ( fullLocalQuat.Length( ) > 0.0f ) {
		fullLocalQuat.Normalize( );
	} else {
		fullLocalQuat.Set( 0.0f, 0.0f, 0.0f, 1.0f );
	}
	decoded.axis	  = fullQuat.ToMat3( );
	decoded.localAxis = fullLocalQuat.ToMat3( );
	return true;
}
