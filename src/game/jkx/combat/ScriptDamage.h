// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
// Both campaign G_Damage implementations reserve a shielded object's
// vulnerability for sabers. Clients instead reflect shots in G_MissileImpact.
// The heavy weapon restriction is independent of the shield.
constexpr bool ScriptWeaponDamageSP( bool client, bool shielded, bool heavyOnly, bool saber, bool heavy ) {
	return ( client || !shielded || saber ) && ( !heavyOnly || heavy );
}

// Q3_SetDismemberable writes the same latch as a previous sever. In the
// unrestricted modes WP_SaberApplyDamage clears it on a qualifying cut.
constexpr bool ClearDismemberedSP( bool academy, int level, bool realistic, bool severable ) {
	return severable && ( realistic || ( academy ? level >= 11381138 : level > 3 ) );
}
}
