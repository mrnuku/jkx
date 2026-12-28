// Copyright (C) 2026 JKX
#include "src/game/jkx/mp/PlayerDefinition.h"
#include "src/game/jkx/mp/PlayerEvent.h"
#include "src/game/jkx/mp/SaberInput.h"
#include "src/game/jkx/mp/JumpMove.h"

static_assert( jkx::SaberLaunchVoiceMP( jkx::LS_A_LUNGE, false, false ) );
static_assert( jkx::SaberLaunchVoiceMP( jkx::LS_A_FLIP_STAB, false, false ) );
static_assert( jkx::SaberLaunchVoiceMP( jkx::LS_A_JUMP_T__B_, true, false ) );
static_assert( !jkx::SaberLaunchVoiceMP( jkx::LS_A_BACKFLIP_ATK, true, false ) );
static_assert( !jkx::SaberLaunchVoiceMP( jkx::LS_BUTTERFLY_LEFT, true, false ) );
static_assert( !jkx::SaberLaunchVoiceMP( jkx::LS_JUMPATTACK_ARIAL_RIGHT, true, true ) );
static_assert( jkx::SaberLaunchVoiceMP( jkx::LS_JUMPATTACK_ARIAL_RIGHT, true, false ) );
static_assert( !jkx::JumpMoveVoiceMP( false, jkx::jumpMove_t::WallRunEnd, 16, 16 ) );
static_assert( !jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::WallRunUp, 16, 16 ) );
static_assert( !jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::ForceForward, 16, 16 ) );
static_assert( !jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::WallRunAlt, 16, 32 ) );
static_assert( jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::WallRunEnd, 16, 16 ) );
static_assert( jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::WallRunAlt, 16, 16 ) );
static_assert( jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::ReboundBack, 16, 16 ) );
static_assert( jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::AerialLeft, 16, 16 ) );

static constexpr bool CheckLaunchEchoMP( ) {
	jkx::jumpHistoryMP_t  accepted;
	jkx::jumpListenerMP_t listener;
	// Replaying a predicted wall launch at 16 cannot produce a voice.
	// The next accepted takeoff survives a lost snapshot at 32.
	return jkx::SnapshotJumpMP( listener, accepted, 1, 0, 0, true ) == 0 &&
		   jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::WallRunAlt, 16, 16 ) &&
		   jkx::SnapshotJumpMP( listener, accepted, 1, 0, 16, true ) == 0 &&
		   jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::ReboundLeft, 32, 32 ) && accepted.Accept( 32, 32 ) &&
		   !accepted.Accept( 32, 32 ) && jkx::SnapshotJumpMP( listener, accepted, 1, 0, 48, true ) == 1 &&
		   jkx::SnapshotJumpMP( listener, accepted, 1, 0, 48, true ) == 0 &&
		   jkx::SnapshotJumpMP( listener, accepted, 1, 0, 32, true ) == 0;
}

static_assert( CheckLaunchEchoMP( ) );

static_assert( jkx::DeferredDonorMP( false, false, true, false, false ) );
static_assert( !jkx::DeferredDonorMP( true, false, true, true, true ) );
static_assert( jkx::DeferredDonorMP( true, false, false, false, false ) );
static_assert( !jkx::DeferredDonorMP( false, true, true, true, true ) );
static_assert( !jkx::DeferredDonorMP( true, true, false, false, true ) );
static_assert( !jkx::DeferredDonorMP( true, true, false, true, false ) );
static_assert( jkx::DeferredDonorMP( true, true, false, true, true ) );

static constexpr bool CheckDeferredFlushMP( bool academy ) {
	jkx::deferredLoadMP_t request;
	for ( int i = 0; i < 10; ++i ) {
		request.Scoreboard( true );
	}
	if ( request.Consume( true ) ) {
		return false;
	}
	request.Scoreboard( true );
	request.Scoreboard( false );
	// Input can change both slots between the scoreboard and the next
	// forward frame. Never hand a pending or wrong-side body to a teammate.
	if ( request.Consume( false ) || !request.Consume( true ) || request.frames ) {
		return false;
	}
	return !jkx::DeferredDonorMP( academy, true, false, false, true ) &&
		   !jkx::DeferredDonorMP( academy, true, true, true, true ) &&
		   !jkx::DeferredDonorMP( academy, true, false, true, false ) &&
		   jkx::DeferredDonorMP( academy, true, false, true, true ) && !request.Consume( true );
}

static_assert( CheckDeferredFlushMP( false ) && CheckDeferredFlushMP( true ) );

constexpr bool CheckForcedModelMP( jkx::gameVariant_t variant, bool academy ) {
	return !jkx::ForcedModelMP( variant, true, true, true, true, "luke" )[ 0 ] &&
		   !jkx::ForcedModelMP( variant, false, true, true, false, "luke" )[ 0 ] &&
		   !jkx::ForcedModelMP( variant, true, false, false, false, "luke" )[ 0 ] &&
		   jkx::ForcedModelMP( variant, true, false, true, false, "luke" )[ 0 ] == 'l' &&
		   jkx::ForcedModelMP( variant, true, false, true, true, "luke" )[ 0 ] == ( academy ? 'l' : 'k' ) &&
		   jkx::ForcedModelMP( variant, true, false, true, false, "" )[ 0 ] == 'k';
}

static_assert( CheckForcedModelMP( jkx::gameVariant_t::JK2MP, false ) );
static_assert( CheckForcedModelMP( jkx::gameVariant_t::JK3MP, true ) );
static_assert( !jkx::ForcedModelMP( jkx::gameVariant_t::JK2SP, true, false, true, true, "luke" )[ 0 ] );
static_assert( !jkx::ForcedModelMP( jkx::gameVariant_t::JK3SP, true, false, true, true, "luke" )[ 0 ] );
