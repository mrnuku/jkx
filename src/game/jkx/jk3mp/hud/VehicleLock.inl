// Copyright (C) 2026 JKX

static const idEntity *VehicleLockJK3MP( idPlayer &view, rvVehicle &ride, int &count ) {
	if ( gameLocal.GameVariant( ) != jkx::gameVariant_t::JK3MP || !ride.IsType( jkxMount::Type ) ||
		 !static_cast<jkxMount &>( ride ).OwnsSeatMP( view ) ) {
		return NULL;
	}
	const idDict		 &args = ride.spawnArgs;
	int					  bank, start;
	bool				  frozen;
	idEntityPtr<idEntity> lock;
	if ( !static_cast<jkxMount &>( ride ).DisplayLockJK3MP( bank, start, frozen ) ||
		 !lock.SetSpawnId( args.GetInt( "rocketTarget", "-1" ) ) ) {
		return NULL;
	}
	const idEntity *target = lock.GetEntity( );
	if ( !target || target->fl.networkStale || target->GetInstance( ) != view.GetInstance( ) ) {
		return NULL;
	}
	const idStr	  weapon = args.GetString( va( "veh_weap%d", bank ) );
	const idDict *info	 = gameLocal.FindEntityDefDict( va( "jk3_vehicle_weapon_%s", weapon.c_str( ) ), false );
	if ( !info ) {
		return NULL;
	}
	if ( !jkx::DrawLockMP( gameLocal.time - start, frozen ) ) {
		return NULL;
	}
	const int acquired = jkx::rocketLock_t::VehicleWedges( gameLocal.time - start, info->GetInt( "veh_lockOnTime" ) );
	count			   = jkx::LockSampleJK3MP( start, frozen, acquired, view.spawnArgs.GetInt( "rocketLastValid" ) );
	return count < 0 ? NULL : target;
}
