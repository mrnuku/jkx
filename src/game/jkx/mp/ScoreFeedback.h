// Copyright (C) 2026 JKX
#pragma once

namespace jkx {
constexpr float PlumHeightMP( float z, float previous ) {
	return z >= previous - 20 && z <= previous + 20 ? z - 20 : z;
}

constexpr int PlumColorMP( int score ) {
	return score < 0	 ? 0xff1111
		   : score >= 50 ? 0xff00ff
		   : score >= 20 ? 0x0000ff
		   : score >= 10 ? 0xffff00
		   : score >= 2	 ? 0x00ff00
						 : 0xffffff;
}

constexpr int PlaceSuffixMP( int rank ) {
	return rank >= 11 && rank <= 13 ? 0 : rank % 10 <= 3 ? rank % 10 : 0;
}

// Q4 reserves death methods above the weapon, world and telefrag IDs for
// other causes. Keep the original scoring method recoverable in the same
// byte, even when a caster changes weapons while holding someone in Grip.
enum class obituaryCause_t {
	Weapon,
	DarkForce,
	Sniper,
	RepeaterAlt,
	FlechetteMine,
	Sentry,
	Fall,
	HomingRocket,
	Vehicle
};

// Both WP_FireRocket paths set the direct and splash MOD from altFire,
// even without a lock. A guided vehicle missile has its own damage MOD.
constexpr obituaryCause_t ProjectileCauseMP( bool vehicle, bool rocket, bool guided ) {
	return vehicle			  ? obituaryCause_t::Vehicle
		   : rocket && guided ? obituaryCause_t::HomingRocket
							  : obituaryCause_t::Weapon;
}

// Vehicle guns launch outside rvWeapon. Their native method is world
// (16), so a single unused byte after the homing range suffices.
constexpr int vehicleObituaryMP = 241;

constexpr int ObituaryMethodMP( int method, obituaryCause_t cause ) {
	if ( cause == obituaryCause_t::Vehicle ) {
		return method == 16 ? vehicleObituaryMP : method;
	}
	return method >= 0 && method <= 16 ? method + 32 * int( cause ) : method;
}

constexpr obituaryCause_t ObituaryCauseMP( int notice ) {
	if ( notice == vehicleObituaryMP ) {
		return obituaryCause_t::Vehicle;
	}
	return notice >= 32 && notice / 32 <= int( obituaryCause_t::HomingRocket ) && notice % 32 <= 16
			   ? obituaryCause_t( notice / 32 )
			   : obituaryCause_t::Weapon;
}

constexpr int ScoringMethodMP( int notice ) {
	return notice == vehicleObituaryMP ? 16 : notice - 32 * int( ObituaryCauseMP( notice ) );
}

constexpr const char *ObituaryKeyMP( obituaryCause_t cause, bool self ) {
	switch ( cause ) {
		case obituaryCause_t::DarkForce:
			return self ? "SUICIDE_GENERICDEATH" : "KILLED_DARKFORCE";
		case obituaryCause_t::Sniper:
			return self ? "SUICIDE_SHOT" : "KILLED_DISRUPTORSNIPE";
		case obituaryCause_t::RepeaterAlt:
			return self ? "SUICIDE_EXPLOSIVES" : "KILLED_REPEATERALT";
		case obituaryCause_t::FlechetteMine:
			return self ? "SUICIDE_EXPLOSIVES" : "KILLED_FLECHETTE_MINE";
		case obituaryCause_t::Sentry:
			return self ? "SUICIDE_GENERICDEATH" : "KILLED_SENTRY";
		case obituaryCause_t::Fall:
			return self ? "SUICIDE_FALLDEATH" : "KILLED_FORCETOSS";
		case obituaryCause_t::HomingRocket:
			return self ? "SUICIDE_EXPLOSIVES" : "KILLED_ROCKET_HOMING";
		case obituaryCause_t::Vehicle:
			return self ? "SUICIDE_EXPLOSIVES" : "KILLED_GENERIC";
		default:
			return nullptr;
	}
}

constexpr const char *KillKeyMP( bool academy, int slot ) {
	switch ( slot ) {
		case 0:
			return "KILLED_BRYAR";
		case 1:
			return "KILLED_BLASTER";
		case 2:
			return "KILLED_SABER";
		case 3:
			return "KILLED_DISRUPTOR";
		case 4:
			return "KILLED_BOWCASTER";
		case 5:
			return "KILLED_REPEATER";
		case 6:
			return "KILLED_DEMP2";
		case 7:
			return "KILLED_FLECHETTE";
		case 8:
			return "KILLED_ROCKET";
		case 9:
			return "KILLED_THERMAL";
		case 10:
			// Even Outcast's timed alt calls laserTrapExplode with
			// MOD_TRIP_MINE_SPLASH. Neither arena emits the timed MOD.
			return "KILLED_TRIPMINE";
		case 11:
			return "KILLED_DETPACK";
		case 12:
			return academy ? "KILLED_MELEE" : "KILLED_STUN";
		case 13:
			return academy ? "KILLED_BRYAR" : "KILLED_GENERIC";
		case 15:
			return academy ? "KILLED_STUN" : "KILLED_GENERIC";
		default:
			return "KILLED_GENERIC";
	}
}

constexpr const char *SuicideKeyMP( bool academy, int slot ) {
	if ( slot == 0 || slot == 1 || ( slot >= 3 && slot <= 5 ) || slot == 7 || ( academy && slot == 13 ) ) {
		return "SUICIDE_SHOT";
	}
	if ( ( slot >= 8 && slot <= 11 ) || ( academy && slot == 14 ) ) {
		return "SUICIDE_EXPLOSIVES";
	}
	return slot == 6 ? "SUICIDE_ELECTROCUTED" : "SUICIDE_GENERICDEATH";
}
}
