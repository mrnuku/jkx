// Copyright (C) 2026 JKX
#include "../../../src/game/jkx/jk3mp/Admission.h"

static_assert( !jkx::TooManyConnectionsJK3MP( 3, 3 ) );
static_assert( jkx::TooManyConnectionsJK3MP( 4, 3 ) );
static_assert( !jkx::TooManyConnectionsJK3MP( 0, 0 ) );

static bool CheckAdmissionMP( ) {
	mpModAddress_t incoming;
	mpModAddress_t held;
	int bits = 0;
	return MPModParseAddress( "192.0.2.3:1234", incoming, bits ) &&
		   MPModParseAddress( "192.0.2.3:4321", held, bits ) && jkx::CompareIPsJK3MP( incoming, held ) &&
		   MPModParseAddress( "192.0.2.30:1234", held, bits ) && !jkx::CompareIPsJK3MP( incoming, held ) &&
		   MPModParseAddress( "[2001:db8::1]:1234", incoming, bits ) &&
		   MPModParseAddress( "[2001:db8::2]:1234", held, bits ) && !jkx::CompareIPsJK3MP( incoming, held );
}
