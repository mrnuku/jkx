// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

constexpr float EmplacedDamageScale( bool npc ) {
	return npc ? 0.1f : 1.0f;
}

// FX_ATSTMainProjectileThink and FX_EmplacedProjectileThink shorten the
// entire shot just after launch or reflection to keep it clear of the wall.
constexpr float MountedTailScale( int age, int duration ) {
	return age <= 0 ? 0.05f : age >= duration ? 1.0f : 0.05f + 0.95f * ( float( age ) / duration );
}

constexpr bool EmplacedUseReady( int now, int delay ) {
	return delay + 500 < now;
}

constexpr bool EmplacedFacing( bool eweb, bool player, bool crouched, int flags, float dot ) {
	// eweb_can_be_used flattens both view vectors without normalizing them.
	// Only the chair makes the facing test optional.
	return eweb ? !crouched && ( !player || dot >= 0.75f ) : !( flags & 2 ) || dot >= 0.0f;
}

constexpr bool EmplacedVulnerable( bool eweb, int flags ) {
	// Bit 4 means VULNERABLE on a chair but INVULNERABLE on the E-Web.
	return eweb != ( ( flags & 4 ) != 0 );
}

constexpr bool EmplacedUseScript( bool academy, bool player, int flags ) {
	return academy && ( player || !( flags & 8 ) );
}

constexpr int EmplacedAmmo( int current, int count, int maximum = 999 ) {
	return count >= maximum - current ? maximum : count <= -current ? 0 : current + count;
}

constexpr int EmplacedBlastDelay( bool eweb ) {
	return eweb ? 0 : 3000;
}

constexpr int EmplacedBarrel( bool eweb, int index ) {
	return eweb ? 0 : index & 1;
}

} // namespace jkx
