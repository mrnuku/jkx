// Copyright (C) 2026 JKX
// Visual impulses only. Sample the post-physics pose and leave collision untouched.
namespace jkx {
static void SubmitVegetationMovement( idEntity *first ) {
	if ( gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET && !gameLocal.isMultiplayer && gameRenderWorld ) {
		for ( idEntity *moving = first; moving; moving = moving->activeNode.Next( ) ) {
			const bool vehicle = moving->IsType( rvVehicle::Type );
			if ( moving->IsHidden( ) || moving->health <= 0 ||
				 ( !vehicle &&
				   ( !moving->IsType( idActor::Type ) || static_cast<idActor *>( moving )->IsInVehicle( ) ) ) ) {
				continue;
			}
			const idPhysics *physics   = moving->GetPhysics( );
			idVec3			 direction = physics->GetLinearVelocity( );
			direction.z				   = 0;
			const float speed		   = direction.Normalize( );
			if ( speed < 24 ) {
				continue;
			}
			const idBounds &box	  = physics->GetAbsBounds( );
			idVec3			point = box.GetCenter( );
			point.z				  = box[ 0 ].z + 20;
			gameRenderWorld->AddWindImpulse( { point, direction, vehicle ? 148.0f : 62.0f,
											   Min( speed / 260.0f, vehicle ? 1.5f : 0.85f ), gameLocal.time,
											   moving->entityNumber, vehicle ? WIND_VEHICLE : WIND_ACTOR } );
		}
	}
}

static void SubmitVegetationBlast( const idVec3 &origin, const char *damageDefName, int damage, int radius,
								   float dmgPower ) {
	if ( !gameLocal.isMultiplayer && gameLocal.CampaignTitle( ) != jkx::TITLE_UNSET && gameRenderWorld && radius > 0 &&
		 damage > 0 && dmgPower > 0 && idStr::FindText( damageDefName, "gas", false ) < 0 &&
		 idStr::FindText( damageDefName, "demp", false ) < 0 ) {
		gameRenderWorld->AddWindImpulse( { origin, vec3_origin, idMath::ClampFloat( 100, 650, radius * 1.6f ), 1.6f,
										   gameLocal.time, -1, WIND_BLAST } );
	}
}
}
