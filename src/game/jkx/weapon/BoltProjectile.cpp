#include "../../Game_local.h"
#include "Blaster.h"
#include "../../ai/AI_Manager.h"
#include "../../Projectile.h"
#include "../../spawner.h"
#include "BoltProjectile.h"
#include "../ai/AlertEvents.h"
#include "../OutcastRandom.h"

CLASS_DECLARATION( idProjectile, jkxBoltProjectile )
END_CLASS

jkxBoltProjectile::~jkxBoltProjectile( ) {
	FreeLayers( );
}

void jkxBoltProjectile::Think( ) {
	idProjectile::Think( );
	if ( !gameLocal.isNewFrame || gameLocal.isClient || gameLocal.isMultiplayer || state != LAUNCHED || !owner ) {
		return;
	}
	FlightAlerts( GetPhysics( )->GetOrigin( ) );
}

void jkxBoltProjectile::FlightAlerts( const idVec3 &position ) {
	// Outcast G_RunMissile submits a visible shot regardless of who fired it.
	jk2::AddAlertEvent( *owner.GetEntity( ), position, 512.0f, jk2::alertLevel_t::DISCOVERED, jk2::alertType_t::SIGHT );
	if ( !spawnArgs.GetString( "def_splash_damage" )[ 0 ] && jk2::RandomInteger( gameLocal.random, 11 ) == 0 ) {
		jk2::AddAlertEvent( *owner.GetEntity( ), position, 48.0f, jk2::alertLevel_t::DANGER, jk2::alertType_t::SIGHT );
	}
}

void jkxBoltProjectile::Explode( const trace_t *collision, bool showExplodeFX, idEntity *ignore,
								 const char *sndExplode ) {
	if ( state == LAUNCHED && owner && !gameLocal.isClient && !gameLocal.isMultiplayer ) {
		const idVec3 position = collision ? collision->endpos : GetPhysics( )->GetOrigin( );
		if ( collision ) {
			// G_RunMissile checks the last segment before G_MissileImpacted reports the hit.
			FlightAlerts( position );
		}
		const jk2::alertLevel_t sound = collision ? jk2::alertLevel_t::SUSPICIOUS : jk2::alertLevel_t::DISCOVERED;
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "JK2_BOLT_IMPACT t=%d owner=%s collision=%d position=%s\n", gameLocal.time,
							  owner->GetName( ), int( collision != NULL ), position.ToString( 1 ) );
		}
		jk2::AddAlertEvent( *owner.GetEntity( ), position, 256.0f, sound, jk2::alertType_t::SOUND );
		jk2::AddAlertEvent( *owner.GetEntity( ), position, 512.0f, jk2::alertLevel_t::DISCOVERED,
							jk2::alertType_t::SIGHT );
	}
	idProjectile::Explode( collision, showExplodeFX, ignore, sndExplode );
}

void jkxBoltProjectile::FreeLayers( ) {
	for ( int index = 0; index < layerCount; ++index ) {
		boltLayer_t &layer = layers[ index ];
		if ( layer.handle != -1 ) {
			gameRenderWorld->FreeEntityDef( layer.handle );
			layer.handle = -1;
		}
	}
}

void jkxBoltProjectile::ReadLayers( ) {
	layerCount				 = 0;
	const char	 *profileKey = spawnArgs.GetBool( "bolt_charged" ) ? "def_bolt_charged" : "def_bolt";
	const idDict *profile	 = gameLocal.FindEntityDefDict( spawnArgs.GetString( profileKey ), false );
	const int	  count		 = profile == NULL ? 0 : profile->GetInt( "layers" );
	if ( count < 1 || count > MAX_BOLT_LAYERS ) {
		gameLocal.Warning( "Invalid JKX bolt profile for '%s'", GetName( ) );
		return;
	}
	for ( int index = 0; index < count; ++index ) {
		boltLayer_t &layer = layers[ index ];
		layer.extent	   = profile->GetVector( va( "layer%d_extent", index ) );
		layer.color		   = profile->GetVec4( va( "layer%d_color", index ) );
		layer.sprite	   = profile->GetBool( va( "layer%d_sprite", index ) );
		layer.material	   = declManager->FindMaterial( profile->GetString( va( "layer%d_material", index ) ), false );
		if ( layer.material == NULL || !( layer.extent.z > 0 && layer.extent.z <= 256 ) ||
			 !( idMath::Fabs( layer.extent.x ) <= 4096 && idMath::Fabs( layer.extent.y ) <= 4096 ) ||
			 ( !layer.sprite && layer.extent.x <= layer.extent.y ) ) {
			gameLocal.Warning( "Invalid JKX bolt layer %d for '%s'", index, GetName( ) );
			return;
		}
	}
	layerCount = count;
	// FX_BryarAltProjectileThink repeats the powerup effect for each extra unit.
	// The charged profile already supplies its first two additive layers.
	const int charge = spawnArgs.GetInt( "bolt_charge" );
	if ( count == 5 && jk2::IsBryarBolt( this ) ) {
		for ( int unit = 2; unit < charge; ++unit ) {
			layers[ layerCount++ ] = layers[ 3 ];
			layers[ layerCount++ ] = layers[ 4 ];
		}
	}
}

void jkxBoltProjectile::Hide( ) {
	idProjectile::Hide( );
	FreeLayers( );
}

void jkxBoltProjectile::Launch( const idVec3 &start, const idVec3 &direction, const idVec3 &pushVelocity,
								float timeSinceFire, float damagePower ) {
	spawnArgs.SetInt( "bolt_birth", gameLocal.time - SEC2MS( timeSinceFire ) );
	spawnArgs.SetBool( "bolt_charged", damagePower > 1.0f && spawnArgs.GetString( "def_bolt_charged" )[ 0 ] != '\0' );
	const bool rifle = jk2::IsBlasterBolt( this );
	if ( rifle || jk2::IsBryarBolt( this ) ) {
		spawnArgs.SetBool( "clipmask_rendermodel", true );
		spawnArgs.SetBool( "detonate_on_fuse", false );
		const bool npc	  = owner && !owner->IsType( idPlayer::Type );
		const int  skill  = g_skill.GetInteger( );
		int		   damage = 14;
		float	   speed  = 1800.0f;
		if ( rifle ) {
			spawnArgs.Set( "def_bolt", npc ? "bolt_e11_npc" : "bolt_e11" );
			damage			   = npc ? ( skill <= 0 ? 6 : skill == 1 ? 12 : 16 ) : 20;
			const idDict *base = gameLocal.FindEntityDefDict( spawnArgs.GetString( "def_damage" ), false );
			if ( base && base->GetInt( "damage" ) > 0 ) {
				damagePower *= float( damage ) / base->GetInt( "damage" );
			}
			speed = npc ? ( skill < 2 ? 1150.0f : 1610.0f ) : 2300.0f;
		} else {
			if ( npc ) {
				spawnArgs.Set( "def_damage", "damage_bryar_imperial" );
			}
			spawnArgs.SetBool( "shield_reflectable", true );
			const bool alternate = spawnArgs.GetString( "def_bolt_charged" )[ 0 ] != '\0';
			spawnArgs.Set( "def_bolt", npc && !alternate ? "bolt_bryar_npc" : "bolt_bryar" );
			spawnArgs.SetInt( "bolt_charge", idMath::ClampInt( 1, 5, int( damagePower ) ) );
			damage *= spawnArgs.GetInt( "bolt_charge" );
		}
		spawnArgs.SetFloat( "speed", speed );
		idVec3 muzzle = start;
		if ( owner ) {
			// WP_TraceSetStart checks from the shooter's center at muzzle height.
			idVec3 center = owner->GetPhysics( )->GetOrigin( );
			center.z	  = muzzle.z;
			idBounds hull;
			hull.Zero( );
			hull.ExpandSelf( 5.0f );
			trace_t clearance;
			gameLocal.TraceBounds( this, clearance, center, muzzle, hull, CONTENTS_SOLID | CONTENTS_PROJECTILECLIP,
								   owner );
			if ( clearance.fraction > 0.0f && clearance.fraction < 1.0f ) {
				muzzle = clearance.endpos;
			}
		}
		idProjectile::Launch( muzzle, direction, vec3_origin, timeSinceFire, damagePower );
		if ( g_debugWeapon.GetBool( ) ) {
			gameLocal.Printf( "%s_LAUNCH time=%d shooter=%s speed=%.0f damage=%d\n", rifle ? "E11" : "BRYAR",
							  gameLocal.time, owner ? owner->GetName( ) : "",
							  GetPhysics( )->GetLinearVelocity( ).Length( ), damage );
		}
		return;
	}
	idProjectile::Launch( start, direction, pushVelocity, timeSinceFire, damagePower );
}

// Retail G_GetHitLocFromSurfName uses surface names, with distance checks at limb ends.
static bool NearBlasterJoint( idActor &actor, const char *name, const idVec3 &point, float radius ) {
	const jointHandle_t joint = actor.GetAnimator( )->GetJointHandle( name );
	idVec3				origin;
	idMat3				axis;
	return joint != INVALID_JOINT && actor.GetJointWorldTransform( joint, gameLocal.time, origin, axis ) &&
		   ( origin - point ).LengthSqr( ) < radius * radius;
}

void jkxBoltProjectile::LocateBlasterImpact( idActor &actor, const trace_t &collision, const idVec3 &direction ) {
	impactQuarters = -1;
	if ( actor.GetModelDefHandle( ) < 0 || actor.GetAnimator( )->GetJointHandle( "cranium" ) == INVALID_JOINT ||
		 collision.c.id >= 0 ) {
		return;
	}
	const float	 radius = GetPhysics( )->GetBounds( ).GetRadius( );
	const idVec3 span	= direction * ( radius + CM_CLIP_EPSILON );
	modelTrace_t hit;
	if ( !gameRenderWorld->ModelTrace( hit, actor.GetModelDefHandle( ), collision.endpos - span,
									   collision.endpos + span, radius ) ||
		 !hit.surfaceName ) {
		return;
	}
	const char *name = hit.surfaceName;
	impactQuarters	 = 4;
	if ( !idStr::Icmpn( name, "head", 4 ) ) {
		impactQuarters = 8;
	} else if ( !idStr::Icmpn( name, "l_hand", 6 ) || !idStr::Icmpn( name, "r_hand", 6 ) ||
				!idStr::Icmpn( name, "w_", 2 ) ) {
		impactQuarters = 1;
	} else if ( !idStr::Icmpn( name, "r_leg", 5 ) || !idStr::Icmpn( name, "l_leg", 5 ) ) {
		impactQuarters = NearBlasterJoint( actor, name[ 0 ] == 'r' ? "rtalus" : "ltalus", hit.point, 10.0f ) ? 1 : 3;
	} else if ( !idStr::Icmpn( name, "r_arm", 5 ) || !idStr::Icmpn( name, "l_arm", 5 ) ) {
		impactQuarters = NearBlasterJoint( actor, name[ 0 ] == 'r' ? "rhand" : "lhand", hit.point, 16.0f ) ? 1 : 2;
	} else if ( !idStr::Icmpn( name, "hips", 4 ) ) {
		if ( NearBlasterJoint( actor, "ltibia", hit.point, 10.0f ) ||
			 NearBlasterJoint( actor, "rtibia", hit.point, 10.0f ) ) {
			impactQuarters = 3;
		}
	} else if ( !idStr::Icmpn( name, "torso", 5 ) ) {
		idVec3				origin;
		idMat3				axis;
		const jointHandle_t chest = actor.GetAnimator( )->GetJointHandle( "thoracic" );
		if ( chest != INVALID_JOINT && actor.GetJointWorldTransform( chest, gameLocal.time, origin, axis ) ) {
			const idMat3 facing = ( -axis[ 2 ] ).ToAngles( ).ToMat3( );
			const idVec3 offset = hit.point - origin;
			if ( offset * facing[ 2 ] >= -10.0f && idMath::Fabs( offset * facing[ 1 ] ) > 4.0f ) {
				impactQuarters = 2;
			}
		}
	}
}

int jkxBoltProjectile::BlasterDamage( int damage, const idAnimator &animator, int joint ) const {
	if ( impactQuarters >= 0 ) {
		return ( damage * impactQuarters + 3 ) / 4;
	}
	// Older converted meshes retain joint weights but have no authored surface names.
	const idDeclModelDef *model = animator.ModelDef( );
	if ( !model || animator.GetJointHandle( "cranium" ) == INVALID_JOINT ) {
		return damage;
	}
	const int *parents = model->JointParents( );
	while ( joint >= 0 && joint < model->NumJoints( ) ) {
		const char *name = model->GetJointName( joint );
		if ( !idStr::Icmp( name, "cranium" ) || !idStr::Icmp( name, "cervical" ) ) {
			return damage * 2;
		}
		if ( name[ 0 ] == 'r' || name[ 0 ] == 'l' ) {
			const char *part = name + 1;
			if ( !idStr::Icmp( part, "hand" ) || !idStr::Icmpn( part, "_d", 2 ) ||
				 !idStr::Icmp( part, "hang_tag_bone" ) || !idStr::Icmp( part, "talus" ) ||
				 !idStr::Icmp( part, "tarsal" ) ) {
				return ( damage + 3 ) / 4;
			}
			if ( !idStr::Icmpn( part, "femur", 5 ) || !idStr::Icmp( part, "tibia" ) ) {
				return ( damage * 3 + 3 ) / 4;
			}
			if ( !idStr::Icmpn( part, "humerus", 7 ) || !idStr::Icmpn( part, "radius", 6 ) ) {
				return ( damage + 1 ) / 2;
			}
		}
		joint = parents[ joint ];
	}
	return damage;
}

void jkxBoltProjectile::RestartBlasterTrail( ) {
	if ( !jk2::UsesBlasterImpact( this ) ) {
		return;
	}
	spawnArgs.SetInt( "bolt_birth", gameLocal.time );
	const bool npc = owner && !owner->IsType( idPlayer::Type );
	if ( jk2::IsBlasterBolt( this ) ) {
		spawnArgs.Set( "def_bolt", npc ? "bolt_e11_npc" : "bolt_e11" );
	} else {
		const bool primary = !spawnArgs.GetString( "def_bolt_charged" )[ 0 ];
		spawnArgs.Set( "def_bolt", npc && primary ? "bolt_bryar_npc" : "bolt_bryar" );
	}
	FreeLayers( );
	layerCount = -1;
}

void jkxBoltProjectile::Present( ) {
	idProjectile::Present( );
	if ( state != LAUNCHED || IsHidden( ) ) {
		FreeLayers( );
		return;
	}
	if ( layerCount < 0 ) {
		ReadLayers( );
	}
	idVec3 direction = GetPhysics( )->GetLinearVelocity( );
	if ( direction.Normalize( ) == 0 ) {
		FreeLayers( );
		return;
	}
	const int	 age	= gameLocal.time - spawnArgs.GetInt( "bolt_birth" );
	const float	 scale	= jk2::UsesBlasterImpact( this ) ? 0.05f + 0.95f * idMath::ClampFloat( 0.0f, 1.0f, age / 75.0f )
														 : idMath::ClampFloat( 0.05f, 1.0f, age / 75.0f );
	const idVec3 origin = GetPhysics( )->GetOrigin( );
	for ( int index = 0; index < layerCount; ++index ) {
		boltLayer_t	  &layer  = layers[ index ];
		renderEntity_t entity = { };
		entity.entityNum	  = entityNumber;
		entity.axis			  = mat3_identity;
		entity.origin		  = origin + direction * ( layer.extent.x * scale );
		entity.hModel		  = renderModelManager->FindModel( layer.sprite ? "_sprite" : "_beam" );
		entity.customShader	  = layer.material;
		entity.noShadow = entity.noSelfShadow = true;
		for ( int channel = 0; channel < 4; ++channel ) {
			entity.shaderParms[ channel ] = layer.color[ channel ];
		}
		entity.bounds.Zero( );
		if ( layer.sprite ) {
			entity.shaderParms[ SHADERPARM_SPRITE_WIDTH ]  = layer.extent.z;
			entity.shaderParms[ SHADERPARM_SPRITE_HEIGHT ] = layer.extent.z;
		} else {
			const idVec3 end = origin + direction * ( layer.extent.y * scale );
			entity.bounds.AddPoint( end - entity.origin );
			entity.shaderParms[ SHADERPARM_BEAM_WIDTH ] = layer.extent.z;
			for ( int axis = 0; axis < 3; ++axis ) {
				entity.shaderParms[ SHADERPARM_BEAM_END_X + axis ] = end[ axis ];
			}
		}
		entity.bounds.ExpandSelf( layer.extent.z );
		if ( layer.handle == -1 ) {
			layer.handle = gameRenderWorld->AddEntityDef( &entity );
		} else {
			gameRenderWorld->UpdateEntityDef( layer.handle, &entity );
		}
	}
}
