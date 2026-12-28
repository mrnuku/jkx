// Copyright (C) 2026 JKX
#pragma once

namespace jkx {

// WP_SaberApplyDamage chooses the effect tier from the accumulated
// damage before armor. Thrown hits set eventParm directly.
constexpr int SaberHitTierMP( bool academy, bool person, bool thrown, bool mover, int amount ) {
	if ( thrown ) {
		return academy ? !mover : 1;
	}
	if ( !person ) {
		return 0;
	}
	return !academy ? 1 : amount < 5 ? 3 : amount < 20 ? 2 : 1;
}

// CG_EntityEvent distinguishes the light and medium Academy hits from
// the full blood spark effect. The 25 and 50 names describe effect size.
constexpr const char *SaberContactEffectMP( bool academy, int tier ) {
	if ( tier == -1 ) {
		return academy ? "effects/jk3/saber/saber_block" : "effects/jk2/saber/saber_block";
	}
	if ( !academy ) {
		return tier ? "effects/jk2/saber/blood_sparks" : "effects/jk2/saber/spark";
	}
	return !tier	   ? "effects/jk3/saber/saber_cut"
		   : tier == 3 ? "effects/jk3/saber/blood_sparks_25_mp"
		   : tier == 2 ? "effects/jk3/saber/blood_sparks_50_mp"
					   : "effects/jk3/saber/blood_sparks_mp";
}

// CG_EntityEvent uses a single Outcast impact sample even on scenery.
// Academy lets its non-person effect supply the sound on tier zero.
constexpr int SaberContactSamplesMP( bool academy, int tier ) {
	return tier == -1 ? 9 : !academy ? 1 : tier ? 3 : 0;
}

constexpr int SaberHitBurstsMP( bool academy, int tier ) {
	return academy && tier == 16 ? 6 : academy && tier == 1 ? 3 : 1;
}

constexpr bool SaberHitFlareMP( bool academy, int tier, int amount, bool disabled ) {
	return academy && !tier && amount > 1 && !disabled;
}

constexpr bool SaberCompensateMP( int age, int victimSpawn, int contactSpawn ) {
	return age > 0 && age <= 400 && victimSpawn != 0 && victimSpawn == contactSpawn;
}

constexpr bool SaberFeedbackFreshMP( int age ) {
	return age >= 0 && age <= 400;
}

constexpr bool SaberFeedbackCurrentMP( int eventLife, int life, int age ) {
	return eventLife == life && life > 0 && SaberFeedbackFreshMP( age );
}

// CG_CheckEvents compares the full event identity. Our clash is unique per
// attacker tick, while a swing can hit several victims in that same tick.
constexpr bool SameSaberEventMP( int life, int sequence, int time, int otherLife, int otherSequence, int otherTime ) {
	return life == otherLife && sequence == otherSequence && ( sequence > 0 || time == otherTime );
}

constexpr bool SaberClashDueMP( int time, int last, int opposing, bool reciprocal ) {
	return time > last && !( opposing == time && reciprocal );
}
}
