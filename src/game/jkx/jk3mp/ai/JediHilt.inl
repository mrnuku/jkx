#include "../../weapon/SaberPickup.h"

jkxNPC::arenaHilt_t::~arenaHilt_t( ) {
	if ( handle != -1 && gameRenderWorld ) {
		gameRenderWorld->FreeEntityDef( handle );
	}
}

bool jkxNPC::PoseHiltJK3MP( int slot, const idDict &def ) {
	const char		   *model = def.GetString( "hilt" );
	const jointHandle_t hand  = animator.GetJointHandle( slot ? "lhang_tag_bone" : "rhang_tag_bone" );
	if ( !*model || hand == INVALID_JOINT ) {
		return false;
	}
	if ( !arenaHilts[ slot ].get( ) ) {
		arenaHilts[ slot ].reset( new arenaHilt_t );
	}
	arenaHilt_t &hilt = *arenaHilts[ slot ];
	if ( !hilt.pose.ModelDef( ) || idStr::Icmp( hilt.pose.ModelDef( )->GetName( ), model ) ) {
		if ( !hilt.pose.SetModel( model ) ) {
			return false;
		}
	}
	return GetJointWorldTransform( hand, gameLocal.time, hilt.origin, hilt.axis );
}

static const idDict *ArenaHiltDefinition( const idDict &args, int slot ) {
	const char *name = args.GetString( slot ? "saber2" : "saber" );
	return *name ? gameLocal.FindEntityDefDict( va( "jk3_saber_%s", name ), false ) : NULL;
}

// Sample the same hand and hilt joints on the server and the replica. The
// server sweep must never depend on an interpolated view or a render handle.
bool jkxNPC::ArenaBladeJK3MP( int index, idVec3 &base, idVec3 &tip ) {
	if ( index < 0 || index >= 16 || !spawnArgs.GetBool( "saber_active" ) ) {
		return false;
	}
	const int	  slot	= index / 8;
	const int	  blade = index % 8 + 1;
	const idDict *def	= ArenaHiltDefinition( spawnArgs, slot );
	if ( !def || blade > def->GetInt( "numBlades", "1" ) || !PoseHiltJK3MP( slot, *def ) ) {
		return false;
	}
	arenaHilt_t &hilt = *arenaHilts[ slot ];
	idVec3		 offset;
	idMat3		 axis;
	if ( !jkx::SaberPoseSocket( hilt.pose, *def, offset, axis, blade ) ) {
		return false;
	}
	const float length = def->GetFloat( va( "saberLength%d", blade ), def->GetString( "saberLength", "32" ) );
	base			   = hilt.origin + offset * hilt.axis;
	tip				   = base - ( axis[ 0 ] * hilt.axis ) * length;
	return length > 0;
}

void jkxNPC::PresentHiltsJK3MP( ) {
	idPlayer *viewer = gameLocal.GetLocalPlayer( );
	if ( !viewer || !spawnArgs.FindKey( "saber" ) ) {
		return;
	}
	const bool visible = !aifl.dead && !IsHidden( ) && viewer->GetInstance( ) == GetInstance( );
	for ( int slot = 0; slot < 2; ++slot ) {
		const idDict *def = visible ? ArenaHiltDefinition( spawnArgs, slot ) : NULL;
		if ( !def || !PoseHiltJK3MP( slot, *def ) ) {
			arenaHilts[ slot ].reset( );
			continue;
		}
		arenaHilt_t	  &hilt					  = *arenaHilts[ slot ];
		renderEntity_t model				  = { };
		model.entityNum						  = entityNumber;
		model.hModel						  = hilt.pose.ModelDef( )->ModelHandle( );
		model.origin						  = hilt.origin;
		model.axis							  = hilt.axis;
		model.shaderParms[ SHADERPARM_RED ]	  = 1;
		model.shaderParms[ SHADERPARM_GREEN ] = 1;
		model.shaderParms[ SHADERPARM_BLUE ]  = 1;
		model.shaderParms[ SHADERPARM_ALPHA ] = 1;
		hilt.pose.GetJoints( &model.numJoints, &model.joints );
		model.bounds = model.hModel->Bounds( &model );
		if ( hilt.handle == -1 ) {
			hilt.handle = gameRenderWorld->AddEntityDef( &model );
		} else {
			gameRenderWorld->UpdateEntityDef( hilt.handle, &model );
		}
		const int count = idMath::ClampInt( 1, 8, def->GetInt( "numBlades", "1" ) );
		for ( int blade = 0; blade < count; ++blade ) {
			const int index = slot * 8 + blade;
			idVec3	  base;
			idVec3	  tip;
			if ( !ArenaBladeJK3MP( index, base, tip ) ) {
				hilt.blades[ blade ].reset( );
				continue;
			}
			trace_t solid;
			gameLocal.TracePoint( this, solid, base, tip, MASK_SOLID, this );
			if ( solid.fraction <= 0 ) {
				hilt.blades[ blade ].reset( );
				continue;
			}
			if ( !hilt.blades[ blade ].get( ) ) {
				hilt.blades[ blade ].reset( new jkxSaberPresentation );
			}
			const float radius =
				def->GetFloat( va( "saberRadius%d", blade + 1 ), def->GetString( "saberRadius", "3" ) );
			const idVec3 tint = jkx::SaberNameTint( spawnArgs.GetString( slot ? "saberColor2" : "saberColor", "red" ) );
			hilt.blades[ blade ]->Present(
				*this, base, solid.endpos, tint, 1.0f, 0, viewer->GetRenderView( ), solid.fraction >= 1.0f,
				arenaSaberMoves.get( ) && arenaSaberMoves->AttackingBlade( ), true, radius / 3.0f, index );
		}
	}
}
