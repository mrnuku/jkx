// Copyright (C) 2026 JKX
#include "MissileDodge.h"
#include "../../weapon/HitLocation.h"
#include "../../weapon/SaberBlade.h"
#include "../../sp/Lean.h"

void idPlayer::DodgeMissileJK3( const idEntity &incoming ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) != jkx::GAME_JK3 || !CanUseJK2Force( this ) ||
		 !physicsObj.HasWalkableSupport( ) || physicsObj.GetKnockBack( ) > 0 || GetModelDefHandle( ) < 0 ) {
		return;
	}
	const int  now	 = gameLocal.time;
	const bool speed = jkx::SpeedActive( now, spawnArgs.GetInt( "force_speed_until" ) );
	const int  rank	 = spawnArgs.GetInt( "force_speed_level" );
	if ( rank <= 0 ||
		 ( !speed && ( !jkx::ForceAvailableSP( CampaignForcePower( *this ), JK2_FORCE_SPEED_COST ) ||
					   jkx::ForceStartBlockedSP( *this, jkx::forceActionSP_t::Speed ) ) ) ||
		 jk2::RandomInteger( gameLocal.random, 10 ) + 1 > rank ) {
		return;
	}

	// WP_SaberStartMissileBlockCheck projects the bolt to the player's
	// distance before tracing back toward the upper body on the posed mesh.
	const idPhysics &bolt	   = *incoming.GetPhysics( );
	const idVec3	 origin	   = jkx::OutcastActorOrigin( *this );
	idVec3			 direction = bolt.GetLinearVelocity( );
	direction.Normalize( );
	const idVec3 start = bolt.GetOrigin( ) + direction * ( bolt.GetOrigin( ) - origin ).Length( );
	idVec3		 end   = origin;
	end.z += ( physicsObj.GetAbsBounds( )[ 1 ].z - origin.z ) * 0.75f;
	modelTrace_t hit;
	if ( !gameRenderWorld->ModelTrace( hit, GetModelDefHandle( ), start, end, bolt.GetBounds( ).GetRadius( ) ) ) {
		return;
	}
	const jkx::hitLoc_t location = jkx::HumanoidHitWeight( *this, hit.surfaceName, hit.point, false ).location;
	const int			choices	 = jkx::DodgeChoicesJK3( location );
	const char		   *side =
		jkx::DodgeDirectionJK3( location, choices ? jk2::RandomInteger( gameLocal.random, choices ) : 0 );
	if ( !side ) {
		return;
	}

	const char *torso = animator.CurrentAnim( ANIMCHANNEL_TORSO )->AnimFullName( );
	const bool	hold =
		speed && !idStr::Icmpn( torso, "BOTH_DODGE_", 11 ) && idStr::Icmpn( torso, "BOTH_DODGE_HOLD_", 16 );
	const int anim	 = animator.GetAnim( va( "BOTH_DODGE_%s%s", hold ? "HOLD_" : "", side ) );
	const int length = jkx::NominalAnimLength( animator, anim );
	if ( length <= 0 ) {
		return;
	}
	const float rate = jkx::GetTimeScaleMod( *this );
	animator.PlayAnim( ANIMCHANNEL_TORSO, anim, now, 100 );
	jkx::SetBodyPlaybackRate( animator, ANIMCHANNEL_TORSO, anim, rate );
	animator.SyncAnimChannels( ANIMCHANNEL_LEGS, ANIMCHANNEL_TORSO, now, 100 );
	animator.CurrentAnim( ANIMCHANNEL_LEGS )->AllowFrameCommands( false );
	const int duration = jkx::LeanDodgeTimeJK3( jkx::CampaignAnimHold( length, rate ), false, hold );
	spawnArgs.SetInt( "leanDodgeUntil", now + duration );
	ForceSpeed( 500 );
	StopJK2ForceGrip( );
}
