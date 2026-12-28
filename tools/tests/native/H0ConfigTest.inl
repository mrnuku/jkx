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
	jkx::playerEventMP_t voice;
	return voice.Admit( 1, 1, 16, 0 ) && !voice.Admit( 1, 1, 16, 0 ) &&
		   jkx::SnapshotJumpMP( jkx::JumpMoveVoiceMP( true, jkx::jumpMove_t::ReboundLeft, 32, 32 ), true, 32, 32, 32,
								32 ) &&
		   voice.Admit( 1, 1, 32, 0 ) && !voice.Admit( 1, 1, 16, 0 );
}

static_assert( CheckLaunchEchoMP( ) );

static_assert( jkx::DeferredDonorMP( false, false, true, false, false ) );
static_assert( !jkx::DeferredDonorMP( true, false, true, true, true ) );
static_assert( jkx::DeferredDonorMP( true, false, false, false, false ) );
static_assert( !jkx::DeferredDonorMP( false, true, true, true, true ) );
static_assert( !jkx::DeferredDonorMP( true, true, false, false, true ) );
static_assert( !jkx::DeferredDonorMP( true, true, false, true, false ) );
static_assert( jkx::DeferredDonorMP( true, true, false, true, true ) );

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
