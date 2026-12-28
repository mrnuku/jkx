// Copyright (C) 2026 JKX
#pragma once

#include "../script/ObjectiveState.h"

namespace jkx {
// Q3_SetObjective raises the main notice even without the separate
// cg_updatedDataPadObjective flag when changing an already visible entry.
constexpr bool ObjectiveNoticeSP( int action, int state ) {
	return action == OBJECTIVE_SHOW || action == OBJECTIVE_SUCCEED ||
		   ( ( state & OBJECTIVE_VISIBLE ) && ( action == OBJECTIVE_FAIL || action == OBJECTIVE_SUCCEED_SILENT ) );
}

constexpr int ObjectiveNoticeY( bool academy, bool power ) {
	return academy ? 30 : power ? 370 : 345;
}

constexpr bool MessageLitJK2SP( bool datapad, bool alive, bool pending, int time ) {
	return !datapad && alive && pending && ( time / 600 ) % 2 == 0;
}
}
