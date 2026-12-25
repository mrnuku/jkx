#pragma once

#include "BrushPolicy.h"
#include "ai/NPCSpawn.h"
#include "../entity/BrushPain.h"
#include "../sp/entity/BreakableModel.h"
#include "../mp/vehicle/ArenaEmplaced.h"
#include "Siege.h"
#include "entity/BrushChunk.h"
#include "../mp/BrushExplosion.h"

namespace jkx {
inline void AttachBrushModel( idEntity &brush ) {
	const char *model = brush.spawnArgs.GetString( "model2" );
	if ( !*model || ( !gameLocal.isClient && !gameLocal.isListenServer ) || !renderModelManager->CheckModel( model ) ) {
		return;
	}
	// CG_Mover draws model2 in addition to the brush. Only the imported
	// mesh has model2scale baked in. Bind to the interpolated brush so
	// it shares the visual pose and lifetime without changing collision.
	idDict args;
	args.Set( "classname", "brush_attachment" );
	args.Set( "model", model );
	rvClientEntity *attachment = NULL;
	if ( gameLocal.SpawnClientEntityDef( args, &attachment ) && attachment && attachment->entityNumber >= 0 ) {
		attachment->Bind( &brush, INVALID_JOINT, true );
	}
}

inline bool ProtectedBrush( const idEntity &brush, const idEntity *attacker ) {
	const int protectedTeam = brush.spawnArgs.GetInt( "teamnodmg" );
	if ( !attacker || !protectedTeam ) {
		return false;
	}
	const bool academy	= brush.GetGameTitle( ) == GAME_JK3;
	int		   side		= 0;
	int		   userSide = 0;
	if ( attacker->IsType( idPlayer::Type ) ) {
		side = static_cast<const idPlayer *>( attacker )->team == TEAM_MARINE ? 1 : 2;
	} else if ( academy && attacker->IsType( idActor::Type ) ) {
		// Academy NPCs and vehicles carry a client session team, independent of the pilot.
		const idDict &args = attacker->spawnArgs;
		side = NPCTeamJK3MP( *args.GetString( "npc_map_team" ) != 0, args.GetInt( "npc_map_team" ),
							 args.GetInt( "teamowner" ), args.GetInt( "teamuser", args.GetString( "alliedTeam", "0" ) ),
							 args.GetInt( "teamnodmg" ) );
	} else if ( academy ) {
		// G_Damage permits a hostile player operating a protected emplacement
		// to hit that side's objectives. A stray shot after dismount loses the exception.
		side = attacker->spawnArgs.GetInt( "teamnodmg" );
		if ( attacker->IsType( jkxArenaEmplaced::Type ) ) {
			const idPlayer *user = static_cast<const jkxArenaEmplaced *>( attacker )->OperatorJK3MP( );
			if ( user ) {
				userSide = user->team == TEAM_MARINE ? 1 : 2;
			}
		}
	}
	// Outcast checks an authored teamnodmg on every player hit, even outside Saga.
	return BrushTeamProtected( !academy || SiegeJK3MP( ), cvarSystem->GetCVarBool( "g_ff_objectives" ), protectedTeam,
							   side, userSide );
}

inline bool BrushDamageAllowed( const char *name, bool heavy, const idEntity *attacker = NULL ) {
	// G_Damage allows heavy melee through both the heavy-weapon filter
	// and the normal breakable brush exclusion. Team and saber gates stand.
	if ( !idStr::Icmp( name, "damage_arena_punch" ) ) {
		return HeavyMeleeJK3MP( attacker );
	}
	const char *const excluded[] = { "damage_bryar_player", "damage_bryar_imperial", "demp2_damage",
									 "demp2_pulse_damage" };
	for ( const char *damage : excluded ) {
		if ( !idStr::Icmp( name, damage ) ) {
			return false;
		}
	}
	if ( !heavy ) {
		return true;
	}
	const char *const allowed[] = { "damage_saber_brush",
									"damage_saber_1",
									"damage_saber_2",
									"damage_saber_3",
									"rocket_damage",
									"concussion_damage",
									"concussion_arena_damage",
									"concussion_arena_splash",
									"concussion_arena_alt_damage",
									"concussion_alt_damage",
									"repeater_alt_damage",
									"flechette_grenade_damage",
									"thermal_direct",
									"thermal_damage",
									"damage_arena_thermal",
									"tripmine_damage",
									"detpack_damage",
									"damage_crush",
									"damage_hazard",
									"damage_hazard_unprotected",
									"damage_fall",
									"damage_fall_unprotected",
									"damage_moverCrush",
									"damage_telefrag",
									"damage_mover_crush",
									"damage_target_telefrag",
									"damage_arena_emplaced_heavy",
									"damage_eweb",
									"damage_eweb_splash",
									"damage_arena_turret_turbo",
									"damage_arena_turret_turbo_splash" };
	for ( const char *damage : allowed ) {
		if ( !idStr::Icmp( name, damage ) ) {
			return true;
		}
	}
	// MOD_VEHICLE covers both direct and radius damage, even for
	// blaster-like bolts. Campaign filter_heavy is a separate decision.
	const idDict *definition = gameLocal.FindEntityDefDict( name, false );
	return definition && definition->GetBool( "mod_vehicle" );
}

inline void BrushDeathEffects( idEntity &brush, const idVec3 &origin, int flags ) {
	// NO_EXPLOSION suppresses the initial burst, not the debris or splash.
	BrushChunks( brush, false, ( flags & 2048 ) != 0 );
	if ( *brush.spawnArgs.GetString( "fx_break" ) ) {
		gameLocal.PlayEffect( brush.spawnArgs, "fx_break", origin, idAngles( 0, 1, 0 ).ToMat3( ), false, vec3_origin,
							  true );
	}
	if ( brush.spawnArgs.GetFloat( "splashRadius" ) > 0 && brush.spawnArgs.GetFloat( "splashDamage" ) > 0 ) {
		BrushSplash( brush, origin );
		// The debris event carries the positional cargo sound after the
		// owner vanishes. Older maps only have the bound explosion cue.
		if ( !*brush.spawnArgs.GetString( "def_chunks" ) ) {
			brush.StartSound( "snd_explode", SND_CHANNEL_BODY, 0, true, NULL );
		}
	}
}

inline bool BrushPain( idEntity &brush, idEntity *attacker, int &painDebounceTime ) {
	if ( !BreakableBrushPain( gameLocal.time, painDebounceTime ) ) {
		return false;
	}
	idEntityPtr<idEntity> self( &brush );
	// funcBBrushUse never stores an activator. The fallback is a client
	// attacker, which in Academy also includes NPCs and vehicles.
	if ( attacker && attacker->IsType( idActor::Type ) ) {
		BreakableTarget( brush, "paintarget", attacker );
		if ( !self.GetEntity( ) ) {
			return true;
		}
	}
	BreakablePainBehavior( brush );
	if ( !self.GetEntity( ) ) {
		return true;
	}
	// Stone brushes shed chips on every admitted hit even without a pain target.
	BrushChunks( brush, true );
	painDebounceTime = BreakableBrushDebounce( gameLocal.time, brush.spawnArgs.GetFloat( "wait" ) );
	return true;
}
}
