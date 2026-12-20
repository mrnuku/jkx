#pragma once

namespace jkx {
// Call once for the completed sweep, before the object's own touch response.
void ObjectImpact( idEntity &object, const trace_t &trace, const idVec3 &velocity );
void DoObjectImpact( idEntity &object, idEntity &other, const idVec3 &trajectory, bool damageSelf );

// Raven pitch_roll_for_slope splits inclination between pitch and roll using the
// original facing. Preserve yaw, including on an oblique landing.
inline idAngles PitchRollForSlope( const idVec3 &normal, const idAngles &angles, bool keepPitch = false ) {
	if ( normal == vec3_origin ) {
		return angles;
	}
	idVec3 forward;
	idVec3 right;
	angles.ToVectors( &forward, &right );
	idAngles	slope	= normal.ToAngles( );
	const float pitch	= slope.pitch + 90.0f + ( keepPitch ? angles.pitch : 0.0f );
	slope.pitch			= 0.0f;
	slope.roll			= 0.0f;
	const idVec3 facing = slope.ToForward( );
	const float	 sign	= facing * right < 0.0f ? -1.0f : 1.0f;
	const float	 dot	= facing * forward;
	return idAngles( dot * pitch, angles.yaw, ( 1.0f - idMath::Fabs( dot ) ) * pitch * sign );
}
}
