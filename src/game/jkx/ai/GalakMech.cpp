#include "../../Game_local.h"
#include "GalakMech.h"

CLASS_DECLARATION( jkxNPC, jkxGalakMech )
END_CLASS

// Outcast's playerState origin is 24 units above the bottom of the hull.
// Native actors stand at the foot of their hull.
static const idBounds shieldHull( idVec3( -60, -60, 0 ), idVec3( 60, 60, 104 ) );
static const idBounds exposedHull( idVec3( -20, -20, 0 ), idVec3( 20, 20, 88 ) );

bool jkxGalakMech::ShieldActive( ) const {
	return health > 0 && shield.armor > 0;
}

bool jkxGalakMech::PickupArmor( int quantity ) {
	return shield.PickupArmor( spawnArgs.GetInt( "health" ), quantity );
}

void jkxGalakMech::Spawn( ) {
	if ( !cinematic ) {
		shield.Raise( );
		ResizeHull( );
	}
}

void jkxGalakMech::ResizeHull( ) {
	idPhysics	*physics = GetPhysics( );
	idClipModel *clip	 = physics->GetClipModel( );
	clip->LoadModel( idTraceModel( ShieldActive( ) ? shieldHull : exposedHull ), NULL );
	physics->LinkClip( );
}

void jkxGalakMech::Think( ) {
	if ( health > 0 && !cinematic && shield.NeedsClearance( gameLocal.time, generatorDamage ) ) {
		const idVec3 &origin = GetPhysics( )->GetOrigin( );
		trace_t		  trace;
		if ( !gameLocal.TraceBounds( this, trace, origin, origin, shieldHull, GetPhysics( )->GetClipMask( ), this ) ) {
			shield.Raise( );
			ResizeHull( );
		}
	}
	jkxNPC::Think( );
}

void jkxGalakMech::Damage( idEntity *inflictor, idEntity *attacker, const idVec3 &dir, const char *damageDefName,
						   float damageScale, int location ) {
	if ( ShieldActive( ) &&
		 ( !idStr::Icmp( damageDefName, "damage_force_lightning" ) || !idStr::Icmp( damageDefName, "demp2_damage" ) ||
		   !idStr::Icmp( damageDefName, "demp2_pulse_damage" ) ) ) {
		return;
	}
	const bool	  wasQuarter   = quarterDamage;
	const bool	  wasGenerator = generatorHit;
	const idDict *def		   = gameLocal.FindEntityDefDict( damageDefName, false );
	quarterDamage =
		idStr::Icmpn( damageDefName, "damage_saber_", 13 ) == 0 || ( def != NULL && def->GetFloat( "radius" ) > 0 );
	generatorHit = location != INVALID_JOINT &&
				   !idStr::Icmp( animator.GetJointName( static_cast<jointHandle_t>( location ) ), "SG" );
	jkxNPC::Damage( inflictor, attacker, dir, damageDefName, damageScale, location );
	quarterDamage = wasQuarter;
	generatorHit  = wasGenerator;
}

void jkxGalakMech::AdjustHealthByDamage( int damage ) {
	if ( ShieldActive( ) ) {
		shield.SaberDamage( damage );
		if ( !ShieldActive( ) ) {
			ResizeHull( );
		}
		return;
	}
	if ( quarterDamage ) {
		damage = shield.SaberDamage( damage );
	}
	if ( generatorHit && damage > 0 ) {
		generatorDamage += damage;
		shield.BreakGenerator( generatorDamage );
	}
	jkxNPC::AdjustHealthByDamage( damage );
}

void jkxGalakMech::Save( idSaveGame *out ) const {
	out->WriteInt( shield.armor );
	out->WriteInt( shield.rechargeCount );
	out->WriteInt( shield.rechargeTime );
	out->WriteInt( generatorDamage );
}

void jkxGalakMech::Restore( idRestoreGame *in ) {
	in->ReadInt( shield.armor );
	in->ReadInt( shield.rechargeCount );
	in->ReadInt( shield.rechargeTime );
	in->ReadInt( generatorDamage );
}
