// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// PM_Weapon returns after the command clock finishes raising. A fresh
// equip has no command deadline, so it follows the SDK animation instead.
constexpr int WeaponRaiseStage( bool raising ) {
	return raising ? 2 : 1;
}

enum class weaponPoseStep_t {
	Wait,
	Raise,
	Lower,
	PutAway,
	CheckCommand,
	CheckAnimation
};

// Called after the initial raise. A new selection interrupts either wait.
constexpr weaponPoseStep_t WeaponRaiseStep( int stage, bool lower ) {
	if ( lower ) {
		return weaponPoseStep_t::Lower;
	}
	return stage == WeaponRaiseStage( true ) ? weaponPoseStep_t::CheckCommand : weaponPoseStep_t::CheckAnimation;
}

// PM_FinishWeaponChange samples the latest slot. A reversal can precede
// even the first putaway frame. The SDK raise flag alone must wait for holster.
constexpr weaponPoseStep_t WeaponLowerStep( int stage, bool raising, bool dropping, bool raiseRequested ) {
	if ( raising ) {
		return weaponPoseStep_t::Raise;
	}
	if ( stage == 0 ) {
		return weaponPoseStep_t::PutAway;
	}
	if ( stage == 1 ) {
		return dropping ? weaponPoseStep_t::Wait : weaponPoseStep_t::CheckAnimation;
	}
	return raiseRequested ? weaponPoseStep_t::Raise : weaponPoseStep_t::Wait;
}

} // namespace jkx
