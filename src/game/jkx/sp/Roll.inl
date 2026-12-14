#include "Roll.h"
static void TryRoll( idPlayer &player, idPhysics_Player &physics, idAnimator &animator, const usercmd_t &input,
					 const idAngles &angles, idDict &args, bool academy ) {
	if ( input.forwardmove == 0 && input.rightmove == 0 ) {
		return;
	}
	jkx::saberMoveName_t move = jkx::LS_READY;
	if ( player.weapon && player.weapon->IsType( jkxWeaponSaber::Type ) ) {
		move = static_cast<jkxWeaponSaber *>( player.weapon )->HeldMoves( ).Current( );
	}
	const char *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimName( );
	const char *legs  = animator.CurrentAnim( ANIMCHANNEL_LEGS )->AnimName( );
	if ( academy && move >= jkx::LS_JUMPATTACK_CART_LEFT && move <= jkx::LS_LEAP_ATTACK ) {
		return;
	}
	if ( !jkx::PlayerCanRoll( move, jkx::SaberInSpecialAttack( torso ), jkx::SpinningSaberAnim( legs ),
							  jkx::JumpCameraAllowsFlip( player ) ) ) {
		return;
	}
	const int direction = JK2MoveDirection( input );
	const int length	= animator.AnimLength( animator.GetAnim( jk2RollClips[ direction ] ) );
	if ( length <= 0 ) {
		return;
	}
	const idMat3 axis		  = idAngles( 0.0f, angles.yaw, 0.0f ).ToMat3( );
	const idVec3 directions[] = { axis[ 0 ], -axis[ 0 ], axis[ 1 ], -axis[ 1 ] };
	const idVec3 origin		  = physics.GetOrigin( );
	const idVec3 end		  = origin + directions[ direction ] * 192.0f;
	idBounds	 hull		  = physics.GetBounds( );
	hull[ 0 ].z += 18.0f;
	hull[ 1 ].z = hull[ 0 ].z - 18.0f + idPlayer::MovementHullHeight( true );
	trace_t trace;
	gameLocal.TraceBounds( &player, trace, origin, end, hull, CONTENTS_SOLID | CONTENTS_PLAYERCLIP, &player );
	const bool blocked = trace.fraction < 1.0f;
	idEntity  *hit	   = blocked ? gameLocal.entities[ trace.c.entityNum ] : NULL;
	if ( !blocked ) {
		gameLocal.TraceBounds( &player, trace, end, end + physics.GetGravityNormal( ) * 256.0f, hull, CONTENTS_SOLID,
							   &player );
	}
	const bool floor = !blocked && trace.fraction < 1.0f;
	const bool door	 = academy && hit && hit->IsType( idDoor::Type ) && !static_cast<idDoor *>( hit )->IsLocked( );
	if ( academy ? jkx::RollPathClear( blocked, door, hit && hit->spawnArgs.GetBool( "breakable_glass" ), floor )
				 : floor ) {
		args.SetInt( "roll_direction", direction );
		args.SetInt( "roll_until", gameLocal.time + length );
	}
}
