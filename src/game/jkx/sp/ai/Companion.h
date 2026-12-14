#pragma once

#include "../../GameVariant.h"

namespace jkx {
// NPC_BSDefault filters the last alert only in Outcast. Its follower
// remembers even a friendly alert before validating the owner.
enum class alertResponse_t {
	SKIP_REPEAT,
	INSPECT,
	REMEMBER
};

constexpr alertResponse_t CompanionAlert( gameVariant_t variant, bool following, bool repeated ) {
	if ( variant == gameVariant_t::JK3SP ) {
		return alertResponse_t::INSPECT;
	}
	if ( following ) {
		return alertResponse_t::REMEMBER;
	}
	return repeated ? alertResponse_t::SKIP_REPEAT : alertResponse_t::INSPECT;
}
} // namespace jkx
