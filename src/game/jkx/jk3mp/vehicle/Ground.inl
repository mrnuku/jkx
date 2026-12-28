#include "Ground.h"
#include "../../vehicle/Movement.h"

namespace jkx {
// codemp PM_SetVehicleAngles applies bounded steps in pitch and roll. The
// lateral component is measured before the pilot changes this tick's yaw.
static void BankSpeederJK3MP( idAngles &angles, const idDict &args, const idVec3 &normal, bool flying, int waterContact,
							  const idVec3 &velocity, float seconds ) {
	float		step	   = args.GetFloat( "veh_bankingSpeed" ) * 32.0f * seconds;
	const float pitchLimit = args.GetFloat( "veh_pitchLimit" );
	const float rollLimit  = args.GetFloat( "veh_rollLimit" );
	if ( step <= 0.0f || ( pitchLimit == 0.0f && rollLimit == 0.0f ) ) {
		return;
	}
	const idMat3 level = idAngles( 0, angles.yaw, 0 ).ToMat3( );
	float		 pitch = 0.0f;
	float		 roll  = 0.0f;
	if ( flying && waterContact != 2 ) {
		step *= 0.125f * seconds;
	} else if ( waterContact != 2 ) {
		const idVec3 local = normal * level.Transpose( );
		idVec2		 slope( local.x, local.y );
		if ( slope.LengthSqr( ) > 0.0f ) {
			slope.Normalize( );
			const float angle = RAD2DEG( idMath::ACos( idMath::ClampFloat( -1, 1, local.z ) ) );
			pitch			  = slope.x * angle;
			roll			  = ( 1.0f - idMath::Fabs( slope.x ) ) * angle * ( slope.y > 0 ? -1 : 1 );
		}
	}
	pitch = SpeederPitchJK3MP( angles.pitch, pitch, args.GetVector( "veh_centerOfGravity" ).x, flying,
							   waterContact == 2, waterContact == 1 );
	idVec3		horizontal( velocity.x, velocity.y, 0 );
	const float magnitude = horizontal.Normalize( );
	if ( rollLimit > 0.0f && magnitude > 32.0f ) {
		const float bank = Min( 60.0f, magnitude * idMath::Sin( ( 150.0f + seconds ) * 0.003f ) );
		roll += bank * ( horizontal * level[ 1 ] );
	}
	if ( pitchLimit != -1.0f ) {
		pitch = idMath::ClampFloat( -pitchLimit, pitchLimit, pitch );
	}
	angles.pitch = BankTowardJK3MP( angles.pitch, pitch, step );
	angles.roll	 = BankTowardJK3MP( angles.roll, idMath::ClampFloat( -rollLimit, rollLimit, roll ), step );
}
} // namespace jkx

bool jkxMount::LandedWaterJumpJK3MP( const idVec3 &velocity ) const {
	trace_t		  trace;
	const idVec3 &start = physicsObj.GetOrigin( );
	gameLocal.TraceBounds( this, trace, start, start - idVec3( 0, 0, 0.25f ), physicsObj.GetBounds( ),
						   physicsObj.GetClipMask( ), this );
	return trace.fraction < 1 && jkx::WaterJumpLandJK3MP( velocity.z, velocity * trace.c.normal, trace.c.normal.z,
														  spawnArgs.GetFloat( "veh_maxSlope" ) );
}

bool jkxMount::WaterJumpJK3MP( int waterLevel, float lift, const idVec3 &forward ) {
	const int now	   = gameLocal.time;
	idVec3	  velocity = physicsObj.GetLinearVelocity( );
	if ( jkx::WaterJumpActiveJK3MP( now, waterJumpUntil ) && !LandedWaterJumpJK3MP( velocity ) ) {
		velocity.z += lift;
	} else {
		waterJumpUntil = 0;
		// PM_CheckWaterJump probes from Raven's origin, 24 above the
		// converted hull bottom. The release rejects any contents above
		// the lip. OpenJK later narrowed this to player-solid contents.
		const bool timed = now < spawnArgs.GetInt( "vehKnockbackUntil" );
		if ( !jkx::WaterJumpLedgeJK3MP( waterLevel, timed, [ & ]( int height ) {
				 idVec3 flat( forward.x, forward.y, 0 );
				 flat.Normalize( );
				 idVec3 point = physicsObj.GetOrigin( ) + flat * 30;
				 point.z += physicsObj.GetBounds( )[ 0 ].z + 24 + height;
				 const int mask = height == 4 ? CONTENTS_SOLID : MASK_ALL;
				 return ( gameLocal.Contents( this, point, NULL, mat3_identity, mask, this ) & mask ) != 0;
			 } ) ) {
			return false;
		}
		velocity	   = forward * 200;
		velocity.z	   = 350;
		waterJumpUntil = mpMatchAddMillisecondsClamped( now, jkx::waterJumpDurationJK3MP );
	}
	// PM_SlideMove uses midpoint velocity for displacement and restores
	// its gravity-adjusted input under pm_time. PM_WaterJumpMove then
	// subtracts gravity once more, before the next support trace.
	const float fall  = physicsObj.GetGravity( ).z * MS2SEC( gameLocal.GetMSec( ) );
	waterJumpVelocity = velocity;
	waterJumpVelocity.z += 2 * fall;
	velocity.z += 0.5f * fall;
	approachVelocity = velocity;
	physicsObj.UseFlyMove( true );
	physicsObj.SetLinearVelocity( velocity );
	return true;
}

void jkxMount::ProcessGroundJK3MP( const rvVehiclePosition &seat ) {
	const idVec3 commandForward = viewAxis[ 0 ];
	const bool	animal		 = !idStr::Icmp( spawnArgs.GetString( "veh_type" ), "VH_ANIMAL" );
	const bool	occupied	 = seat.IsOccupied( );
	const int	forward		 = occupied ? seat.mInputCmd.forwardmove : 0;
	const int	buttons		 = occupied ? seat.mInputCmd.buttons : 0;
	const int	now			 = gameLocal.time;
	const bool	shocked		 = !animal && jkx::GroundShockJK3MP( now, spawnArgs.GetInt( "electrifyTime" ) );
	const float seconds		 = MS2SEC( gameLocal.GetMSec( ) );
	const float modifier	 = seconds * 60.0f;
	const float maximum		 = spawnArgs.GetFloat( "veh_speedMax" );
	const float height		 = spawnArgs.GetFloat( "veh_hoverHeight" );
	const bool	hover		 = !animal && height > 0.0f;
	idVec3		normal		 = vec3_origin;
	float		lift		 = 0.0f;
	int			waterContact = 0;
	int			waterLevel	 = -1;
	const bool	flying		 = hover && !HoverSupport( height, lift, &normal, &waterContact, &waterLevel );
	if ( hover ) {
		jkx::BankSpeederJK3MP( viewAngles, spawnArgs, normal, flying, waterContact, physicsObj.GetLinearVelocity( ),
							   seconds );
	}
	if ( occupied ) {
		const float arc	  = seat.mInputAngles.yaw - viewAngles.yaw;
		const float limit = spawnArgs.GetFloat( "veh_turningSpeed" ) * 4.0f;
		viewAngles.yaw = idMath::AngleNormalize180( viewAngles.yaw +
													jkx::GroundYawStepJK3MP( arc, speed, maximum, limit, modifier ) );
	}
	// SpeederNPC perturbs the heading after steering using the previous
	// speed, including when a moving speeder has just lost its pilot.
	if ( shocked ) {
		viewAngles.yaw += jkx::SpeederShockYawJK3MP( speed, modifier, shocked, idMath::Sin( now / 1000.0f ) );
	}
	viewAxis = viewAngles.ToMat3( );

	const float turbo	= spawnArgs.GetFloat( "veh_turboSpeed" );
	bool		allowed = animal;
	if ( !animal && occupied && seat.GetDriver( )->IsType( idPlayer::Type ) ) {
		const idPlayer &pilot = *static_cast<const idPlayer *>( seat.GetDriver( ) );
		allowed				  = jkx::SpeederBoostWeaponJK3MP( pilot.GetCurrentWeapon( ), pilot.inventory.weapons,
															  pilot.spawnArgs.GetBool( "saber_active", "1" ) );
	}
	if ( jkx::GroundBoostJK3MP( now, turboTime, spawnArgs.GetInt( "veh_turboRecharge" ), turbo,
								( buttons & BUTTON_ZOOM ) != 0, allowed, shocked ) ) {
		turboTime = now + spawnArgs.GetInt( "veh_turboDuration" );
		speed	  = turbo;
		if ( gameLocal.isServer && !animal && spawnArgs.FindKey( "fx_turboStart" ) ) {
			const idMat3 axis = idAngles( 0, viewAngles.yaw, 0 ).ToMat3( );
			// Raven emits one server effect per exhaust at the turbo edge.
			for ( int i = 1; i <= 12; ++i ) {
				idVec3 port;
				if ( !TagPoint( va( "exhaust%d", i ), port ) ) {
					break;
				}
				PlayEffect( "fx_turboStart", physicsObj.GetOrigin( ) + port * axis, axis, false, vec3_origin, true );
			}
		}
	}
	if ( !animal ) {
		// SpeederNPC sets the flag on entry. Only subsequent commands zero
		// the speed, including the release command, before normal throttle.
		const bool braking = spawnArgs.GetBool( "slideBraking" );
		const bool next	   = jkx::SlideBrakeJK3MP( braking, now, turboTime, forward, flying, viewAngles.roll );
		if ( braking != next ) {
			spawnArgs.SetBool( "slideBraking", next );
		}
		if ( braking ) {
			speed = 0.0f;
		}
	}
	const bool	walking		 = animal && !( buttons & BUTTON_RUN );
	const float limit		 = jkx::GroundLimitJK3MP( maximum, turbo, now, turboTime, walking );
	const float acceleration = spawnArgs.GetFloat( "veh_acceleration" ) * modifier * ( flying ? 0.4f : 1.0f );
	if ( animal && !occupied ) {
		speed = 0.0f;
	} else {
		speed =
			jkx::VehicleSpeedJK3( speed, forward, acceleration, spawnArgs.GetFloat( "veh_decelIdle" ) * modifier,
								  spawnArgs.GetFloat( "veh_speedIdle" ), spawnArgs.GetFloat( "veh_speedMin" ), limit );
	}
	// Apply the ion slowdown after both forward and reverse limits.
	speed			  = jkx::SpeederSpeedJK3MP( speed, modifier, shocked );
	TraceGroundCommandJK3MP( *this, seat, speed, viewAngles.yaw );
	const idVec3 wish = idAngles( 0, viewAngles.yaw, 0 ).ToForward( ) * speed;
	if ( hover ) {
		if ( !WaterJumpJK3MP( waterLevel, lift, commandForward ) ) {
			MoveSpeeder( flying, lift, wish, waterLevel );
		}
		postHoverLevel = waterLevel;
	} else {
		physicsObj.UseFlyMove( false );
		physicsObj.SetDelta( wish * seconds );
	}
	if ( animal && health > 0 ) {
		jkx::AnimalGaitJK3( animator, speed, maximum, walking, now < turboTime );
	}
}

// PMove repeats the support trace after the step. Apply the lift for
// the next command without a second throttle update or physics step.
void jkxMount::FinishHoverJK3MP( ) {
	if ( postHoverLevel < 0 ) {
		return;
	}
	int waterLevel = postHoverLevel;
	postHoverLevel = -1;
	if ( health <= 0 ) {
		return;
	}
	if ( waterJumpUntil ) {
		physicsObj.SetLinearVelocity( waterJumpVelocity );
		if ( waterJumpVelocity.z < 0 || LandedWaterJumpJK3MP( waterJumpVelocity ) ) {
			waterJumpUntil = 0;
		}
	}
	float	   lift		= 0.0f;
	idVec3	   normal	= vec3_origin;
	int		   contact	= 0;
	const bool flying = !HoverSupport( spawnArgs.GetFloat( "veh_hoverHeight" ), lift, &normal, &contact, &waterLevel );
	idVec3	   velocity = physicsObj.GetLinearVelocity( );
	velocity.z += lift;
	physicsObj.SetLinearVelocity( velocity );
	jkx::BankSpeederJK3MP( viewAngles, spawnArgs, normal, flying, contact, velocity, MS2SEC( gameLocal.GetMSec( ) ) );
	viewAxis = viewAngles.ToMat3( );
}
