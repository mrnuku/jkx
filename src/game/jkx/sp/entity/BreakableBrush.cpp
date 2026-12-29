// Copyright (C) 2026 JKX
#include "../../../Game_local.h"
#include "../../../Projectile.h"
#include "BreakableBrush.h"
#include "BreakableModel.h"
#include "BrushPolicy.h"
#include "../../common/entity/BreakableCallbacks.h"
#include "../../common/entity/BrushChunk.h"

static const idEventDef EV_BreakableBrushDie( "<breakableBrushDie>", "E" );

CLASS_DECLARATION( idMover, jkxBreakableBrush )
EVENT( EV_StartNamedRoff, jkxBreakableBrush::Event_StartPropRoff )
EVENT( EV_TeamBlocked, jkxBreakableBrush::Event_Blocked )
EVENT( EV_Activate, jkxBreakableBrush::Event_Use )
EVENT( EV_SetUseScript, jkxBreakableBrush::Event_SetUseScript )
EVENT( EV_BreakableBrushDie, jkxBreakableBrush::Event_DieGo )
END_CLASS

void jkxBreakableBrush::Show( ) {
	// Brush contents include shot-only and authored KeepContents masks.
	idEntity::Show( );
}

void jkxBreakableBrush::Hide( ) {
	idEntity::Hide( );
}

void jkxBreakableBrush::Think( ) {
	ThinkRoffProp( );
}

bool jkx::CrushStickyMissiles( idEntity &host ) {
	// funcBBrushDieGo crushes sticky missiles before unlinking their
	// support. Stick records the native bind master even on a static brush.
	idEntityPtr<idEntity> owner( &host );
	for ( int i = 0; i < gameLocal.num_entities; ++i ) {
		idEntity *missile = gameLocal.entities[ i ];
		if ( missile && missile->GetBindMaster( ) == &host && missile->IsType( idProjectile::Type ) &&
			 missile->fl.takedamage ) {
			missile->ApplyDamage( &host, &host, vec3_origin, 99999, INVALID_JOINT );
			if ( !owner.GetEntity( ) ) {
				return false;
			}
		}
	}
	return true;
}

void jkxBreakableBrush::Spawn( ) {
	if ( gameLocal.isMultiplayer || GetGameTitle( ) == jkx::TITLE_UNSET ) {
		PostEventMS( &EV_Remove, 0 );
		return;
	}
	const int flags = spawnArgs.GetInt( "q3_spawnflags" );
	health			= jkx::BreakableBrushHealth( health, flags );
	fl.takedamage	= health > 0 && !spawnArgs.GetBool( "unlock_damage_on_use" );
	if ( flags & 128 ) {
		fl.usable = true;
		spawnArgs.SetBool( "player_use_brush", true );
	}
	if ( spawnArgs.GetBool( "shot_switch" ) || spawnArgs.GetBool( "shot_only" ) ) {
		GetPhysics( )->SetContents( CONTENTS_PROJECTILECLIP | CONTENTS_RENDERMODEL );
	} else if ( !spawnArgs.GetBool( "KeepContents" ) ) {
		GetPhysics( )->SetContents( CONTENTS_SOLID );
	}
}

void jkxBreakableBrush::Impact( idEntity *obstacle, int amount ) {
	if ( !obstacle || obstacle == this || obstacle == gameLocal.world || amount <= 0 ||
		 !( spawnArgs.GetInt( "q3_spawnflags" ) & 2 ) || spawnArgs.GetBool( "broken" ) ) {
		return;
	}
	// G_MoverPush applies IMPACT even when the obstacle can move. Only
	// the reciprocal quarter damage respects the brush INVINCIBLE flag.
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> other( obstacle );
	obstacle->Damage( this, this, vec3_origin, "damage_mover_crush", amount, INVALID_JOINT );
	if ( self.GetEntity( ) && fl.takedamage && health >= 0 && !( spawnArgs.GetInt( "q3_spawnflags" ) & 1 ) &&
		 amount >= 4 ) {
		Damage( other.GetEntity( ), NULL, vec3_origin, "damage_mover_crush", amount / 4, INVALID_JOINT );
	}
}

void jkxBreakableBrush::Event_Blocked( idEntity *part, idEntity *obstacle ) {
	if ( part == this ) {
		Impact( obstacle, spawnArgs.GetInt( "dmg" ) );
	}
}

void jkxBreakableBrush::ApplyPushImpacts( ) {
	const int amount = spawnArgs.GetInt( "dmg" );
	if ( amount <= 0 || !( spawnArgs.GetInt( "q3_spawnflags" ) & 2 ) ) {
		return;
	}
	// A damage callback can start a nested physics evaluation.
	idEntityPtr<idEntity>		  self( this );
	idList<idEntityPtr<idEntity>> contacts;
	for ( int i = 0; i < gameLocal.push.GetNumPushedEntities( ); ++i ) {
		contacts.Alloc( ) = gameLocal.push.GetPushedEntity( i );
	}
	for ( int i = 0; i < contacts.Num( ) && self.GetEntity( ); ++i ) {
		Impact( contacts[ i ].GetEntity( ), amount );
	}
}

void jkxBreakableBrush::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
								float damageScale, int location ) {
	if ( !fl.takedamage || !jkx::BreakableAttacker( *this, attacker ) ) {
		return;
	}
	// The spawn bit initializes FL_DMG_BY_HEAVY_WEAP_ONLY. An ICARUS
	// override replaces that flag without changing the independent saber gate.
	const int flags = spawnArgs.GetInt( "q3_spawnflags" ) & ( spawnArgs.FindKey( "heavy_weapon_only" ) ? ~32 : ~0 );
	if ( flags & ( 16 | 32 ) ) {
		const idDict *definition = gameLocal.FindEntityDefDict( damageDefName, false );
		if ( !definition || !jkx::BreakableBrushDamage( flags, definition->GetBool( "filter_saber" ),
														definition->GetBool( "filter_heavy" ) ) ) {
			return;
		}
	}
	idEntity::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
}

bool jkxBreakableBrush::Pain( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	if ( !jkx::BreakableBrushPain( gameLocal.time, spawnArgs.GetInt( "painDebounceTime" ) ) ) {
		return false;
	}
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> source( attacker );
	// Raven passes the brush activator, never the damage source. Unlike a
	// model, a func_breakable does not assign that field in its use handler.
	jkx::BreakableTarget( *this, "paintarget", NULL );
	if ( !self.GetEntity( ) ) {
		return true;
	}
	jkx::BreakablePainBehavior( *this );
	if ( !self.GetEntity( ) ) {
		return true;
	}
	if ( jkx::StoneChips( spawnArgs.GetInt( "q3_material" ) ) ) {
		jkx::BrushChunks( *this, true );
	}
	if ( jkx::StoneChips( spawnArgs.GetInt( "q3_material" ) ) && *spawnArgs.GetString( "fx_pain" ) ) {
		const idVec3 center		   = GetPhysics( )->GetAbsBounds( ).GetCenter( );
		idVec3		 dirToAttacker = source.GetEntity( ) && source.GetEntity( )->IsType( idActor::Type )
										 ? source.GetEntity( )->GetPhysics( )->GetOrigin( ) - center
										 : vec3_origin;
		if ( !dirToAttacker.Normalize( ) ) {
			dirToAttacker.Set( 0, 0, 1 );
		}
		gameLocal.PlayEffect( spawnArgs, "fx_pain", center, dirToAttacker.ToMat3( ) );
	}
	spawnArgs.SetInt( "painDebounceTime", jkx::BreakableBrushDebounce( gameLocal.time, spawnArgs.GetFloat( "wait" ) ) );
	return true;
}

void jkxBreakableBrush::Event_SetUseScript( float selection ) {
	idThread::ReturnInt( jkx::SetModelUseScript( *this, selection ) );
}

void jkxBreakableBrush::Event_Use( idEntity *activator ) {
	if ( spawnArgs.GetBool( "broken" ) || IsUseInactive( ) || spawnArgs.GetBool( "shot_switch" ) ) {
		return;
	}
	if ( spawnArgs.GetBool( "unlock_damage_on_use" ) ) {
		fl.takedamage = health > 0;
		return;
	}
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> source( activator );
	jkx::BreakableBehavior( *this, "function" );
	if ( !self.GetEntity( ) ) {
		return;
	}
	if ( spawnArgs.GetInt( "q3_spawnflags" ) & 64 ) {
		jkx::BreakableTarget( *this, "source_target", source.GetEntity( ) );
	} else {
		Die( source.GetEntity( ) );
	}
}

void jkxBreakableBrush::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	Die( attacker );
}

void jkxBreakableBrush::Die( idEntity *attacker ) {
	// Disable damage immediately to stop chain reactions during the delay.
	// Another Use replaces the scheduled think and the saved enemy.
	fl.takedamage = false;
	CancelEvents( &EV_BreakableBrushDie );
	const int delay = jkx::BreakableBrushDelay( spawnArgs.GetFloat( "delay" ) );
	if ( delay ) {
		PostEventMS( &EV_BreakableBrushDie, Max( delay, 0 ), attacker );
	} else {
		Event_DieGo( attacker );
	}
}

void jkxBreakableBrush::Event_DieGo( idEntity *attacker ) {
	if ( spawnArgs.GetBool( "broken" ) ) {
		return;
	}
	spawnArgs.SetBool( "broken", true );
	idEntityPtr<idEntity> self( this );
	idEntityPtr<idEntity> source( attacker );
	if ( !jkx::CrushStickyMissiles( *this ) ) {
		return;
	}
	const bool		academy = GetGameTitle( ) == jkx::GAME_JK3;
	const idBounds	bounds	= GetPhysics( )->GetAbsBounds( );
	const idVec3	center	= bounds.GetCenter( );
	const qhandle_t portal	= gameRenderWorld->FindPortal( bounds );
	// Academy explicitly opens the portal before its contents disappear.
	// Outcast leaves the area closed until after the target and blast.
	if ( academy && portal ) {
		gameLocal.SetPortalState( portal, PS_BLOCK_NONE );
	}
	fl.usable = false;
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->SetClipMask( 0 );
	GetPhysics( )->DisableClip( );
	Hide( );
	if ( source.GetEntity( ) ) {
		jkx::BreakableTarget( *this, "source_target", source.GetEntity( ) );
		if ( !self.GetEntity( ) ) {
			return;
		}
	}
	// NO_EXPLOSION suppresses the visual only. The independently authored
	// brush splash and alerts still fire, unlike misc_model_breakable.
	if ( !( spawnArgs.GetInt( "q3_spawnflags" ) & 2048 ) && !jkx::CampaignBreakExplosion( *this, false ) &&
		 *spawnArgs.GetString( "fx_break" ) ) {
		gameLocal.PlayEffect( spawnArgs, "fx_break", center, idVec3( 0, 0, 1 ).ToMat3( ) );
	}
	const bool splash = spawnArgs.GetFloat( "splashRadius" ) > 0 && spawnArgs.GetFloat( "splashDamage" ) > 0;
	jkx::BreakableAlerts( source.GetEntity( ), center, splash );
	if ( splash ) {
		gameLocal.ExplosionDamage( *this, this, this, "damage_breakable_model", center );
		if ( !self.GetEntity( ) ) {
			return;
		}
		if ( *spawnArgs.GetString( "snd_explode" ) ) {
			StartSound( "snd_explode", SND_CHANNEL_BODY, 0, false, NULL );
		}
	}
	jkx::BrushChunks( *this, false );
	if ( *spawnArgs.GetString( "snd_break" ) ) {
		StartSound( "snd_break", SND_CHANNEL_ANY, 0, false, NULL );
	}
	if ( !academy && portal ) {
		gameLocal.SetPortalState( portal, PS_BLOCK_NONE );
	}
	PostEventMS( &EV_Remove, 50 );
}
