// Copyright (C) 2026 JKX
#pragma once

namespace q3converter {
enum class ambientBank_t {
	GENERAL,
	LOCAL,
	BMODEL
};

// AS_ParseFile reads each bank in a separate pass. AddSet replaces the
// previous entry even if the two names appear in reverse order in the file.
constexpr bool ReplaceAmbientSet( ambientBank_t previous, ambientBank_t candidate ) {
	return candidate >= previous;
}
}
