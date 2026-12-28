#include "src/game/jkx/mp/PlayerDefinition.h"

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
