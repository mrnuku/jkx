// Copyright (C) 2026 JKX
namespace jkx {
// CG_Obituary distinguishes the projectile or power that landed the hit
// from the weapon an attacker happens to hold on the death frame.
static obituaryCause_t DamageCauseMP( const char *name, bool guidedProjectile, bool vehicle ) {
	if ( !idStr::Icmp( name, "damage_lightning_mp" ) || !idStr::Icmp( name, "damage_force_grip" ) ) {
		return obituaryCause_t::DarkForce;
	}
	if ( !idStr::Icmp( name, "disruptor_alt_damage" ) ) {
		return obituaryCause_t::Sniper;
	}
	if ( !idStr::Icmp( name, "repeater_alt_damage" ) ) {
		return obituaryCause_t::RepeaterAlt;
	}
	if ( !idStr::Icmp( name, "flechette_grenade_damage" ) ) {
		return obituaryCause_t::FlechetteMine;
	}
	if ( !idStr::Icmp( name, "sentry_damage_0" ) || !idStr::Icmp( name, "sentry_damage_1" ) ||
		 !idStr::Icmp( name, "sentry_damage_2" ) ) {
		return obituaryCause_t::Sentry;
	}
	if ( !idStr::Icmp( name, "damage_fall" ) || !idStr::Icmp( name, "damage_hardfall" ) ||
		 !idStr::Icmp( name, "damage_softfall" ) ) {
		return obituaryCause_t::Fall;
	}
	return ProjectileCauseMP( vehicle, !idStr::Icmp( name, "rocket_damage" ), guidedProjectile );
}
}
