#include "../../Game_local.h"
#include "../../Projectile.h"
#include "Glass.h"
#include "GlassPolicy.h"

CLASS_DECLARATION( idEntity, jkxGlass )
EVENT( EV_Activate, jkxGlass::Event_Use )
END_CLASS

void jkxGlass::Spawn( ) {
	const int flags = spawnArgs.GetInt( "q3_spawnflags" );
	health			= jkx::GlassHealth( gameLocal.isMultiplayer, flags, spawnArgs.GetInt( "health" ) );
	fl.takedamage	= jkx::GlassTakesDamage( gameLocal.isMultiplayer, flags, health );
	fl.usable		= spawnArgs.GetBool( "player_use_brush" );
	GetPhysics( )->SetContents( CONTENTS_SOLID );
}

void jkxGlass::Event_Use( idEntity *activator ) {
	if ( gameLocal.isClient || spawnArgs.GetBool( "broken" ) || IsUseInactive( ) ) {
		return;
	}
	const char *callback = spawnArgs.GetString( "function" );
	if ( !gameLocal.isMultiplayer && callback[ 0 ] ) {
		const function_t *function = FindTargetScript( callback, *this );
		if ( function ) {
			RunTargetScript( function, this, callback, *this );
		}
	}
	const idVec3 center = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	Fracture( activator, activator ? center - activator->GetPhysics( )->GetAbsBounds( ).GetCenter( ) : vec3_origin );
}

void jkxGlass::Killed( idEntity *inflictor, idEntity *attacker, int damage, const idVec3 &dir, int location ) {
	Fracture( attacker, dir );
}

void jkxGlass::ClearPane( ) {
	fl.takedamage = false;
	fl.usable	  = false;
	GetPhysics( )->SetContents( 0 );
	GetPhysics( )->DisableClip( );
	Hide( );
}

void jkxGlass::Fracture( idEntity *attacker, const idVec3 &direction ) {
	if ( gameLocal.isClient || spawnArgs.GetBool( "broken" ) ) {
		return;
	}
	spawnArgs.SetBool( "broken", true );
	fl.takedamage				 = false;
	const idVec3		  center = GetPhysics( )->GetAbsBounds( ).GetCenter( );
	const idStr			  target = spawnArgs.GetString( "source_target" );
	idEntityPtr<jkxGlass> pane( this );
	if ( gameLocal.isMultiplayer ) {
		// GlassDie signals while the pane still exists. Latch before a
		// target can recursively use the same pane.
		if ( target[ 0 ] ) {
			ActivateNamedTargets( target, GetName( ), attacker );
			if ( !pane.GetEntity( ) ) {
				return;
			}
		}
	} else {
		// Both campaigns detonate sticky missiles instead of leaving them
		// suspended after the supporting surface disappears.
		for ( int i = 0; i < gameLocal.num_entities; ++i ) {
			idEntity *ent = gameLocal.entities[ i ];
			if ( ent && ent->GetBindMaster( ) == this && ent->IsType( idProjectile::Type ) ) {
				ent->CancelEvents( &EV_Explode );
				ent->ProcessEvent( &EV_Explode );
				if ( !pane.GetEntity( ) ) {
					return;
				}
			}
		}
	}
	idVec3 normal = direction;
	if ( normal.Normalize( ) == 0.0f ) {
		normal.Set( 0, 0, 1 );
	}
	if ( spawnArgs.GetString( "snd_break" )[ 0 ] ) {
		StartSound( "snd_break", SND_CHANNEL_ANY, 0, true, NULL );
	}
	gameLocal.PlayEffect( spawnArgs, "fx_break", center, normal.ToMat3( ), false, vec3_origin, true );
	if ( !gameLocal.isMultiplayer ) {
		// Academy opens the portal before clearing collision. The native
		// portal query must still see the full brush bounds.
		const qhandle_t portal = gameRenderWorld->FindPortal( GetPhysics( )->GetAbsBounds( ) );
		if ( portal ) {
			gameLocal.SetPortalState( portal, PS_BLOCK_NONE );
		}
	}
	ClearPane( );
	if ( !gameLocal.isMultiplayer && attacker && target[ 0 ] ) {
		ActivateNamedTargets( target, GetName( ), attacker );
	}
}

void jkxGlass::WriteToSnapshot( idBitMsgDelta &msg ) const {
	msg.WriteBits( IsHidden( ), 1 );
}

void jkxGlass::ReadFromSnapshot( const idBitMsgDelta &msg ) {
	if ( msg.ReadBits( 1 ) && !IsHidden( ) ) {
		ClearPane( );
	}
}
