// Copyright (C) 2026 JKX
#include "../../weapon/Ricochet.h"
#include "../../weapon/Blaster.h"
#include "../../weapon/ThermalProjectile.h"

namespace jkx {
static void RicochetSound( idProjectile &missile, const idVec3 &position, const char *name ) {
	const idSoundShader *shader = declManager->FindSound( name, false );
	if ( !shader || shader->IsImplicit( ) ) {
		return;
	}
	if ( gameLocal.isMultiplayer ) {
		missile.StartSoundShader( shader, SND_CHANNEL_BODY, 0, true, NULL );
		return;
	}
	// Campaign bounce events leave the sound at the impact while the bolt travels on.
	idSoundWorld *world = soundSystem->GetSoundWorldFromId( SOUNDWORLD_GAME );
	if ( world ) {
		idSoundEmitter			*emitter   = world->AllocSoundEmitter( );
		const soundShaderParms_t overrides = { };
		emitter->UpdateEmitter( position, 0, &overrides );
		emitter->StartSound( shader, SND_CHANNEL_ANY, gameLocal.random.RandomFloat( ) );
		emitter->Free( false );
	}
}

// True consumes the SDK ricochet sound, including deliberately silent arena contacts.
static bool PlayRicochet( idProjectile &missile, const trace_t &trace, const idVec3 &velocity, bool saber = false,
						  bool shield = false ) {
	const gameVariant_t variant = GameVariant( missile.GetGameTitle( ), gameLocal.isMultiplayer );
	if ( variant == gameVariant_t::NONE ) {
		return false;
	}
	weapon_t weapon = jk2::SaberMissileWeapon( missile.spawnArgs );
	if ( missile.IsType( jkxThermalProjectile::Type ) ) {
		weapon = weapon_t::WP_THERMAL;
	} else if ( missile.spawnArgs.GetBool( "flechette_grenade" ) ) {
		weapon = weapon_t::WP_FLECHETTE;
	} else if ( jk2::UsesBlasterImpact( &missile ) ) {
		weapon = weapon_t::WP_BLASTER;
	} else if ( weapon == weapon_t::WP_NONE && !missile.IsType( jkxBoltProjectile::Type ) ) {
		return false;
	}
	if ( gameLocal.isClient ) {
		return true;
	}

	const ricochet_t cue = Ricochet( variant, weapon, trace.c.entityNum == ENTITYNUM_WORLD, saber, shield );
	if ( cue == ricochet_t::SILENT ) {
		return true;
	}
	idVec3 normal = trace.c.normal;
	if ( saber && gameLocal.isMultiplayer && normal == vec3_origin ) {
		// Both arena clients use +Y when the block event carries no direction.
		normal.y = 1.0f;
	}
	const idVec3 &origin = trace.endpos;
	if ( cue == ricochet_t::THERMAL ) {
		if ( gameLocal.isMultiplayer ) {
			const int elapsed = static_cast<int>( ( gameLocal.time - gameLocal.GetPreviousTime( ) ) * trace.fraction );
			const idVec3 incoming = velocity + missile.GetPhysics( )->GetGravity( ) * MS2SEC( elapsed );
			if ( !ThermalBounceSoundMP( normal.z, incoming.Length( ) * MissileDamping( false, false, true ) ) ) {
				return true;
			}
		}
		RicochetSound( missile, origin, "thermal_bounce" );
		return true;
	}

	idPlayer		   *viewer			= gameLocal.isMultiplayer ? NULL : gameLocal.GetLocalPlayer( );
	const renderView_t *view			= viewer ? viewer->GetRenderView( ) : NULL;
	const float			distanceSquared = view ? ( view->vieworg - origin ).LengthSqr( ) : 0.0f;
	if ( cue == ricochet_t::FLECHETTE || cue == ricochet_t::BOWCASTER_WALL ) {
		const bool wall = cue == ricochet_t::BOWCASTER_WALL;
		if ( wall || distanceSquared <= 1000.0f * 1000.0f ) {
			// CG_ImpactMark takes a radius. The native decal uses the full diameter.
			const float diameter =
				wall ? 12.0f + 4.0f * gameLocal.random.RandomFloat( ) : 7.0f + 3.0f * gameLocal.random.RandomFloat( );
			gameLocal.ProjectDecal( origin, -normal, 20.0f, true, diameter, "jkx/impact/burn",
									wall ? 0.0f : idMath::TWO_PI );
		}
	}
	if ( distanceSquared <= 800.0f * 800.0f ) {
		if ( cue == ricochet_t::BLASTER ) {
			RicochetSound( missile, origin,
						   missile.GetGameTitle( ) == GAME_JK3 ? "jkx/jk3/blaster/deflect" : "jkx/blaster/deflect" );
		} else if ( cue == ricochet_t::BOWCASTER ) {
			RicochetSound( missile, origin, "bowcaster_ricochet" );
		} else if ( cue == ricochet_t::FLECHETTE ) {
			RicochetSound( missile, origin, "flechette_ricochet" );
		}
	}
	if ( cue != ricochet_t::FLECHETTE ) {
		const char	 *name	 = cue == ricochet_t::BLASTER	  ? "effects/blaster_deflect"
							   : cue == ricochet_t::BOWCASTER ? "effects/bowcaster_deflect"
															  : "effects/bowcaster_bounce_wall";
		const idDecl *effect = declManager->FindType( DECL_EFFECT, name, false );
		if ( effect ) {
			gameLocal.PlayEffect( effect, origin, normal.ToMat3( ), false, vec3_origin, gameLocal.isMultiplayer, false,
								  EC_IMPACT );
		}
	}
	return true;
}
}
