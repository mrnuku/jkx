// Copyright (C) 2026 JKX
#include "AcidRain.h"
#include "../../entity/Weather.h"
#include "../../gamesys/Timer.h"
#include "../../weapon/SaberBlade.h"

namespace jkx {
// P_WorldEffects checks the updated pain clock after drowning, lava and slime.
void CheckAcidRain( idActor &actor ) {
	if ( actor.health <= 0 || !AcademyForce( actor ) || actor.GetPainDebounceTime( ) >= gameLocal.time ||
		 !jkxWeather::AcidRainAt( OutcastActorOrigin( actor ) ) ||
		 !TimerDone( actor.spawnArgs, "AcidPainDebounce", gameLocal.time ) ) {
		return;
	}
	const campaignPower_t power = campaignPower_t::Protect;
	const int rank = idMath::ClampInt( 0, 3, actor.spawnArgs.GetInt( campaignPowers[ int( power ) ].level ) );
	switch ( AcidResponse( actor.IsType( jkxNPC::Type ), rank, ActiveRank( actor, power ) != 0 ) ) {
		case acidResponse_t::PROTECT:
			// Raven calls WP_ForcePowerStart directly. No gesture, toggle
			// lockout or usability test, and NPCs spend no Force energy.
			StartTimedPowerJK3( actor, power, rank );
			break;
		case acidResponse_t::PROTECTED:
			break;
		case acidResponse_t::DAMAGE:
			actor.Damage( NULL, NULL, vec3_origin, "damage_openq4_slime", 0.1f, INVALID_JOINT );
			break;
	}
}

// G_Damage applies this to all MOD_SLIME hits, including ordinary liquid
// exposure. Hazard troopers can sizzle without taking health damage.
void AcidDamage( idActor &actor ) {
	const idVec3 origin = OutcastActorOrigin( actor );
	idVec3		 start	= origin;
	start.x += 60.0f * jk2::RandomFloat( gameLocal.random, -0.25f, 0.25f );
	start.y += 60.0f * jk2::RandomFloat( gameLocal.random, -0.25f, 0.25f );
	start.z += 60.0f;
	idVec3 end = origin;
	end.x += jk2::RandomFloat( gameLocal.random, -4.0f, 4.0f );
	end.y += jk2::RandomFloat( gameLocal.random, -4.0f, 4.0f );
	end.z += jk2::RandomFloat( gameLocal.random, 0.0f, 8.0f );
	if ( actor.GetModelDefHandle( ) >= 0 && gameLocal.world->spawnArgs.FindKey( "fx_acid_fizz" ) ) {
		// Respect occluding solids, projectiles' clip surfaces and other actors.
		// Only contact with the victim's posed mesh can produce the puff.
		trace_t trace;
		gameLocal.TracePoint( &actor, trace, start, end, MASK_SHOT_BOUNDINGBOX | CONTENTS_PROJECTILECLIP, &actor );
		modelTrace_t hit;
		if ( trace.fraction > 0 &&
			 gameRenderWorld->ModelTrace( hit, actor.GetModelDefHandle( ), start, trace.endpos, 0 ) &&
			 hit.fraction > 0 ) {
			gameLocal.PlayEffect( gameLocal.world->spawnArgs, "fx_acid_fizz", hit.point, idVec3( 0, 0, 1 ).ToMat3( ) );
		}
	}
	const float chance	 = jkxWeather::WaterFizzChance( );
	const int	duration = AcidPainDelay( jk2::RandomFloat( gameLocal.random, 0, 1 ), chance );
	actor.spawnArgs.SetInt( "AcidPainDebounce", gameLocal.time + duration );
}
}
