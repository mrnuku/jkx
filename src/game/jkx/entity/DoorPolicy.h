// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Converted brush triggers publish Raven's target2 under the exit callback key.
constexpr const char *DoorSecondaryTarget( bool brushTrigger, const char *target2, const char *exitTarget ) {
	return target2 ? target2 : ( brushTrigger ? exitTarget : "" );
}

// G_EntIsUnlockedDoor admits an Academy trigger_once only through its primary target.
constexpr bool DoorTriggerClassSP( bool academy, bool secondary, bool multiple, bool once ) {
	return multiple || ( academy && !secondary && once );
}
}
