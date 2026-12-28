// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
void ClearSaberPulse( qhandle_t ( &handles )[ 16 ] );
void PresentSaberPulse( qhandle_t ( &handles )[ 16 ], const renderEntity_t &model, idPlayer &viewer, bool pulse,
						const idVec3 *hand, const idMaterial *bubble );
}
