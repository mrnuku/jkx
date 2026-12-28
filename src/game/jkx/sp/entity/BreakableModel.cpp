// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../ai/AlertEvents.h"
#include "BreakableModel.h"
#include "BreakablePolicy.h"
#include "../../common/entity/BrushChunk.h"

static const idEventDef EV_BarrelExplode( "<barrelExplode>", NULL );

CLASS_DECLARATION( idEntity, jkxBreakableModel )
EVENT( EV_StartNamedRoff, jkxBreakableModel::Event_StartPropRoff )
EVENT( EV_Activate, jkxBreakableModel::Event_Activate )
EVENT( EV_SetUseScript, jkxBreakableModel::Event_SetUseScript )
EVENT( EV_BarrelExplode, jkxBreakableModel::Event_ExplodeDeath )
END_CLASS

void jkxBreakableModel::Think( ) {
	ThinkRoffProp( );
}

namespace jkx {

static bool ModelClass( const idEntity &model, const char *name ) {
	const idDict &args = model.spawnArgs;
	return !idStr::Icmp( args.GetString( "source_classname", args.GetString( "source_class" ) ), name );
}

bool BreakableAttacker( const idEntity &model, const idEntity *attacker ) {
	// G_Damage checks the attacking entity's targetname, not its class,
	// team or script alias. Outcast does not apply the Academy filter.
	const char *name = model.spawnArgs.GetString( "NPC_targetname" );
	return model.GetGameTitle( ) != GAME_JK3 || !*name ||
		   ( attacker && !idStr::Icmp( name, attacker->spawnArgs.GetString( "source_targetname" ) ) );
}

void BreakableBehavior( idEntity &model, const char *key ) {
	const char *callback = model.spawnArgs.GetString( key );
	if ( *callback ) {
		const function_t *function = FindTargetScript( callback, model );
		if ( function ) {
			RunTargetScript( function, &model, callback, model );
		}
	}
}

void BreakableTarget( idEntity &model, const char *key, idEntity *activator ) {
	const char *target = model.spawnArgs.GetString( key );
	if ( *target ) {
		model.ActivateNamedTargets( target, model.GetName( ), activator );
	}
}

bool SetModelUseScript( idEntity &model, float selection ) {
	if ( gameLocal.isMultiplayer || model.GetGameTitle( ) == TITLE_UNSET ) {
		return false;
	}
	// Q3_SetBehaviorSet replaces the next BSET_USE, not the running
	// sequence. Keep it on the receiver so a save during a wait retains it.
	if ( selection == 0 ) {
		model.spawnArgs.Delete( "function" );
		return true;
	}
	// FormatUseScriptSwitch only translates these two non-null bindings.
	if ( model.GetGameTitle( ) != GAME_JK2 || ( selection != 1 && selection != 2 ) ) {
		return false;
	}
	const char *name = selection == 1 ? "icarus_base_crystals_up" : "icarus_post_jan_busy";
	if ( !FindTargetScript( name, model ) ) {
		return false;
	}
	model.spawnArgs.Set( "function", name );
	return true;
}

void UseModel( idEntity &model, idEntity *activator ) {
	idDict			&args = model.spawnArgs;
	const modelUse_t use  = ModelUse( args.GetInt( "source_spawnflags" ), args.GetBool( "broken" ) );
	if ( use == modelUse_t::TARGET3 ) {
		if ( args.GetInt( "health" ) > 0 ) {
			BreakableTarget( model, "source_target3", activator );
		}
		return;
	}
	if ( model.GetGameTitle( ) == GAME_JK3 && !args.GetInt( "count" ) ) {
		args.SetInt( "count", 1 );
		args.SetInt( "model_activator", activator ? gameLocal.GetSpawnId( activator ) : 0 );
		// Academy misc_model_use clears NODRAW but doesn't restore the
		// start-off hull. A hidden model may still have a use script.
		if ( model.IsHidden( ) ) {
			model.Show( );
			if ( args.GetInt( "source_spawnflags" ) & 4096 ) {
				model.GetPhysics( )->SetContents( 0 );
			}
		}
	}
	idEntityPtr<idEntity> self( &model );
	idEntityPtr<idEntity> source( activator );
	BreakableBehavior( model, "function" );
	if ( !self.GetEntity( ) || args.GetBool( "broken" ) ) {
		return;
	}
	if ( use == modelUse_t::TOGGLE && *args.GetString( "model_use" ) ) {
		const bool used = !args.GetBool( "model_used" );
		args.SetBool( "model_used", used );
		model.SetModel( args.GetString( used ? "model_use" : "model" ) );
	} else if ( use == modelUse_t::BREAK ) {
		ModelDie( model, source.GetEntity( ) );
	}
}

void BreakablePainBehavior( idEntity &model ) {
	// SET_PAINSCRIPT NULL writes an explicit empty callback even on a
	// non-actor. Do not recover the original map binding after a clear.
	const char *key = model.spawnArgs.FindKey( "actor_pain_function" ) ? "actor_pain_function" : "pain_function";
	BreakableBehavior( model, key );
}

bool ModelPain( idEntity &model ) {
	if ( model.health <= 0 ) {
		return false;
	}
	idEntityPtr<idEntity> self( &model );
	idEntityPtr<idEntity> activator;
	activator.SetSpawnId( model.spawnArgs.GetInt( "model_activator" ) );
	BreakableTarget( model, "paintarget", activator.GetEntity( ) );
	if ( self.GetEntity( ) && model.health > 0 ) {
		BreakablePainBehavior( model );
	}
	return true;
}

static void LaunchCargoItem( const char *name, gameTitle_t title, const idVec3 &origin, int slot ) {
	const idDict *definition = *name ? gameLocal.FindEntityDefDict( name, false ) : NULL;
	if ( !definition ) {
		gameLocal.Warning( "Missing cargo item %d (%s)", slot, name );
		return;
	}
	idVec3 point = origin;
	point.x += CargoDropOffset( slot, false, gameLocal.random.CRandomFloat( ) );
	point.y += CargoDropOffset( slot, true, gameLocal.random.CRandomFloat( ) );
	point.z += 16;
	idVec3 mins = definition->GetVector( "source_mins" );
	idVec3 maxs = definition->GetVector( "source_maxs" );
	if ( mins == vec3_origin && maxs == vec3_origin ) {
		mins.Set( -15, -15, -15 );
		maxs.Set( 15, 15, 15 );
	}
	idDict args;
	args.Set( "classname", name );
	args.Set( "spawnclass", "idMoveableItem" );
	args.Set( "title", GameTitleName( title ) );
	args.SetBool( "dropped", true );
	args.SetBool( "no_respawn", true );
	args.SetVector( "origin", point );
	args.SetVector( "mins", mins );
	args.SetVector( "maxs", maxs );
	idEntity *item = NULL;
	if ( gameLocal.SpawnEntityDef( args, &item ) && item ) {
		item->GetPhysics( )->SetLinearVelocity( vec3_origin );
		// Unlike TossClientItems, cargo retains LaunchItem's normal expiry.
		item->PostEventMS( &EV_Remove, 30000 );
	}
}

void BreakableAlerts( idEntity *attacker, const idVec3 &origin, bool splash ) {
	if ( attacker ) {
		AddAlertEvent( *attacker, origin, splash ? 256.0f : 128.0f, alertLevel_t::DISCOVERED, alertType_t::SIGHT, false,
					   splash ? 100.0f : 0.0f );
		AddAlertEvent( *attacker, origin, splash ? 128.0f : 64.0f,
					   splash ? alertLevel_t::DISCOVERED : alertLevel_t::SUSPICIOUS, alertType_t::SOUND );
	}
}

static void ModelExplosion( idEntity &model, idEntity *attacker, idVec3 origin ) {
	idEntityPtr<idEntity> self( &model );
	const bool			  splash =
		model.spawnArgs.GetFloat( "splashDamage" ) > 0 && model.spawnArgs.GetFloat( "splashRadius" ) > 0;
	BreakableAlerts( attacker, origin, splash );
	const idBounds &bounds = model.GetPhysics( )->GetBounds( );
	if ( splash ) {
		// Models whose origin is on the floor need the trace lifted inside
		// their bounds, otherwise the floor itself can block radius damage.
		origin.z += BreakableSplashHeight( bounds[ 0 ].z, bounds[ 1 ].z );
		gameLocal.ExplosionDamage( model, &model, &model, "damage_breakable_model", origin );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	if ( !CampaignBreakExplosion( model, true ) && *model.spawnArgs.GetString( "fx_break" ) ) {
		gameLocal.PlayEffect( model.spawnArgs, "fx_break", model.GetPhysics( )->GetAbsBounds( ).GetCenter( ),
							  idVec3( 0, 0, 1 ).ToMat3( ) );
	}
	if ( *model.spawnArgs.GetString( "snd_break" ) ) {
		model.StartSound( "snd_break", SND_CHANNEL_ANY, 0, false, NULL );
	}
}

void ModelDie( idEntity &model, idEntity *attacker ) {
	idDict &args = model.spawnArgs;
	if ( args.GetBool( "broken" ) ) {
		return;
	}
	const bool		  cargo		  = ModelClass( model, "misc_model_cargo_small" );
	const int		  sourceFlags = args.GetInt( "source_spawnflags" );
	const int		  flags		  = ModelDeathFlags( sourceFlags, cargo );
	const gameTitle_t title		  = model.GetGameTitle( );
	const idVec3	  origin	  = model.GetPhysics( )->GetOrigin( );
	idStr			  drops[ 4 ];
	if ( cargo ) {
		const char *keys[] = { "def_medpack", "def_shields", "def_bacta", "def_batteries" };
		for ( int i = 0; i < 4; ++i ) {
			drops[ i ] = args.GetString( keys[ i ] );
		}
	}
	// Disable damage and remove the hull before firing any cyclic target
	// chains. A newly launched pickup must not start inside the old crate.
	args.SetBool( "broken", true );
	if ( args.GetInt( "model_frames" ) > 0 ) {
		args.SetInt( "anim_start", 0 );
		args.SetInt( "anim_end", 0 );
		args.SetBool( "anim_pending", false );
		model.SetShaderParm( SHADERPARM_MD3_FRAME, 0 );
	}
	// Both games launch pieces from the intact model before clearing
	// its hull or firing targets. NO_EXPLOSION only suppresses the blast.
	if ( ModelClass( model, "misc_model_breakable" ) ) {
		BreakableModelChunks( model );
	}
	model.health		= 0;
	model.fl.takedamage = false;
	model.GetPhysics( )->PutToRest( );
	if ( !( flags & 4 ) ) {
		model.GetPhysics( )->SetContents( 0 );
		model.GetPhysics( )->SetClipMask( 0 );
	}
	idEntityPtr<idEntity> self( &model );
	idEntityPtr<idEntity> source( attacker );
	BreakableTarget( model, "source_target", attacker );
	if ( self.GetEntity( ) && !( flags & 2048 ) ) {
		ModelExplosion( model, source.GetEntity( ), origin );
	}
	if ( self.GetEntity( ) ) {
		const char *wreck = args.GetString( "model_broken", args.GetString( "broken_model" ) );
		if ( KeepBrokenModel( flags, *wreck != '\0' ) ) {
			model.SetModel( wreck );
			BreakableBehavior( model, "death_function" );
		} else {
			model.Hide( );
			model.PostEventMS( &EV_Remove, 0 );
		}
	}
	if ( cargo ) {
		for ( int i = 0; i < 4; ++i ) {
			if ( sourceFlags & ( 1 << i ) ) {
				LaunchCargoItem( drops[ i ], title, origin, i );
			}
		}
	}
}

} // namespace jkx

void jkxBreakableModel::Spawn( ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int  flags  = spawnArgs.GetInt( "source_spawnflags" );
	const bool cargo  = jkx::ModelClass( *this, "misc_model_cargo_small" );
	const bool barrel = jkx::ModelClass( *this, "object_cargo_barrel1" );
	if ( barrel ) {
		if ( !( flags & 10 ) && *spawnArgs.GetString( "model_barrel0" ) && *spawnArgs.GetString( "model_barrel1" ) &&
			 *spawnArgs.GetString( "model_barrel2" ) ) {
			SetModel( spawnArgs.GetString( va( "model_barrel%d", gameLocal.random.RandomInt( 3 ) ) ) );
		}
		if ( !health ) {
			health = 20;
		}
		if ( !spawnArgs.GetInt( "splashDamage" ) ) {
			spawnArgs.SetInt( "splashDamage", 100 );
		}
		if ( !spawnArgs.GetInt( "splashRadius" ) ) {
			spawnArgs.SetInt( "splashRadius", 200 );
		}
	} else if ( cargo ) {
		health = spawnArgs.GetInt( "health", "25" );
		spawnArgs.SetInt( "splashDamage", spawnArgs.GetInt( "splashDamage", "1" ) );
		spawnArgs.SetInt( "splashRadius", spawnArgs.GetInt( "splashRadius", "96" ) );
	} else if ( flags & 128 ) {
		fl.usable = true;
		spawnArgs.SetBool( "player_use_brush", true );
	}
	fl.takedamage	 = health > 0;
	const bool crystal = jkx::ModelClass( *this, "misc_crystal_crate" );
	const bool solid =
		crystal ? !( flags & 1 ) : cargo || barrel || jkx::ModelClass( *this, "misc_exploding_crate" ) || ( flags & 1 );
	GetPhysics( )->SetContents( solid		 ? CONTENTS_SOLID
								: health > 0 ? CONTENTS_PROJECTILECLIP | CONTENTS_RENDERMODEL
											 : 0 );
	if ( ( flags & 2 ) && jkx::ModelClass( *this, "misc_model_breakable" ) && spawnArgs.GetInt( "model_frames" ) > 1 ) {
		spawnArgs.SetBool( "autoanimate", true );
		Event_AdvanceModelFrame( );
	}
	if ( !cargo && !barrel && GetGameTitle( ) == jkx::GAME_JK3 && ( flags & 4096 ) ) {
		Hide( );
		GetPhysics( )->SetContents( 0 );
		GetPhysics( )->SetClipMask( 0 );
	}
}

void jkxBreakableModel::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
								float damageScale, int location ) {
	if ( jkx::ModelClass( *this, "misc_model_cargo_small" ) ) {
		const idDict *damage = gameLocal.FindEntityDefDict( damageDefName, false );
		if ( spawnArgs.GetBool( "heavy_weapon_only", "1" ) && ( !damage || !damage->GetBool( "filter_heavy" ) ) ) {
			return;
		}
	} else if ( !jkx::ModelClass( *this, "object_cargo_barrel1" ) && !jkx::BreakableAttacker( *this, attacker ) ) {
		return;
	}
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxBreakableModel::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( jkx::ModelClass( *this, "misc_crystal_crate" ) ) {
		// CrystalCratePain places the sparks at the opening and the damage
		// above it. A hit does not empty the crate or give the attacker ammo.
		idVec3 point = GetPhysics( )->GetOrigin( );
		point.z += 36;
		if ( *spawnArgs.GetString( "fx_pain" ) ) {
			gameLocal.PlayEffect( spawnArgs, "fx_pain", point, GetPhysics( )->GetAxis( ) );
		}
		point.z += 32;
		gameLocal.ExplosionDamage( *this, this, this, "damage_crystal_burst", point );
		return true;
	}
	return !jkx::ModelClass( *this, "object_cargo_barrel1" ) && jkx::ModelPain( *this );
}

void jkxBreakableModel::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( jkx::ModelClass( *this, "object_cargo_barrel1" ) ) {
		fl.takedamage = false;
		PostEventMS( &EV_BarrelExplode, 100 + gameLocal.random.RandomInt( 401 ) );
	} else {
		jkx::ModelDie( *this, attacker );
	}
}

void jkxBreakableModel::Event_SetUseScript( float selection ) {
	idThread::ReturnInt( jkx::SetModelUseScript( *this, selection ) );
}

void jkxBreakableModel::Event_Activate( idEntity *activator ) {
	if ( jkx::ModelClass( *this, "object_cargo_barrel1" ) ) {
		if ( *spawnArgs.GetString( "source_targetname" ) && !spawnArgs.GetBool( "broken" ) ) {
			idEntityPtr<idEntity> self( this );
			jkx::BreakableBehavior( *this, "function" );
			if ( !self.GetEntity( ) ) {
				return;
			}
			spawnArgs.Set( "source_targetname", "" );
			Event_ExplodeDeath( );
		}
	} else if ( !jkx::ModelClass( *this, "misc_model_cargo_small" ) ) {
		jkx::UseModel( *this, activator );
	}
}

void jkxBreakableModel::Event_ExplodeDeath( ) {
	if ( spawnArgs.GetBool( "broken" ) ) {
		return;
	}
	CancelEvents( &EV_BarrelExplode );
	spawnArgs.SetBool( "broken", true );
	fl.takedamage = false;
	idEntityPtr<idEntity> self( this );
	const idVec3		  origin = GetPhysics( )->GetOrigin( );
	if ( *spawnArgs.GetString( "fx_break" ) ) {
		gameLocal.PlayEffect( spawnArgs, "fx_break", origin, GetPhysics( )->GetAxis( ) );
	}
	gameLocal.ExplosionDamage( *this, this, this, "damage_breakable_model", origin );
	if ( self.GetEntity( ) ) {
		jkx::BreakableTarget( *this, "source_target", this );
	}
	if ( self.GetEntity( ) ) {
		PostEventMS( &EV_Remove, 0 );
	}
}
