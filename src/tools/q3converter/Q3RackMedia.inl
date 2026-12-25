// Both campaigns use the same items.dat meshes, with one difference in
// medpac bounds. Keep scene-specific declarations, but use the same
// identity-pose MD3 as loose pickups of that item.
static bool ExportRackGoods( const char *base, const char *scene, assetSet_t &assets, campaignRunners_t &campaign,
							 uint64_t memory, uint64_t &work, uint64_t &output, idList<idStr> &owned ) {
	struct rackMedia_t {
		const char *member;
		const char *name;
		const char *quantity;
		int			slot;
	};

	static const rackMedia_t media[] = {
		{ NULL, NULL, NULL, 0 },
		{ "models/weapons2/blaster_r/blaster_w.glm", "#str_107400", "inv_ammo_blaster", 1 },
		{ "models/weapons2/heavy_repeater/heavy_repeater_w.glm", "#str_981118", "count", 5 },
		{ "models/weapons2/merr_sonn/merr_sonn_w.glm", "#str_981120", "count", 8 },
		{ "models/items/energy_cell.md3", "#str_981150", "inv_ammo_blaster", 0 },
		{ "models/items/metallic_bolts.md3", "#str_989882", "inv_ammo_metal_bolts", 0 },
		{ "models/items/power_cell.md3", "#str_989881", "inv_ammo_powercell", 0 },
		{ "models/items/rockets.md3", "#str_989880", "count", 8 },
		{ "models/items/medpac.md3", "#str_981151", "inv_health", 0 } };
	constexpr int count = int( rackItem_t::MEDPAC ) + 1;
	static_assert( sizeof( media ) / sizeof( media[ 0 ] ) == count );
	bool needed[ count ] = { };
	for ( int i = 0; i < campaign.entries.Num( ); ++i ) {
		const mapScriptRunner_t &runner = campaign.entries[ i ];
		if ( runner.rackKind == MAP_RACK_NONE ) {
			continue;
		}
		const rackGoods_t goods = RackGoods( runner.rackKind == MAP_RACK_GUN, runner.rackFlags );
		for ( int slot = 0; slot < goods.count; ++slot ) {
			needed[ int( goods.slots[ slot ].item ) ] = true;
		}
	}

	idStr definition;
	for ( int index = 1; index < count; ++index ) {
		if ( !needed[ index ] ) {
			continue;
		}
		const rackItem_t   item	 = rackItem_t( index );
		const rackMedia_t &entry = media[ index ];
		const idStr		   stem	 = idStr( scene ) + va( "_rack_%d", index );
		idStr			   model;
		if ( RackWeapon( item ) ) {
			model = outputNamespace.Assets( "models" ) + stem + ".lwo";
			// A suspended weapon has no animated owner. Export the rigid default
			// skeleton in its bind pose just as for the original E-11 pickup.
			const int first = owned.Num( );
			ExportSkeletal( base, entry.member, "*default", stem, NULL, NULL, "-", 0.0f, false, &owned, NULL, NULL,
							NULL, 1, true );
			if ( owned.Num( ) == first || owned[ owned.Num( ) - 1 ] != model ) {
				return false;
			}
			for ( int file = first; file < owned.Num( ); ++file ) {
				const int bytes = fileSystem->ReadFile( owned[ file ], NULL );
				if ( bytes < 0 || uint64_t( bytes ) > output ) {
					return false;
				}
				output -= uint64_t( bytes );
			}
		} else {
			mapScriptRunner_t pose = { };
			for ( int axis = 0; axis < 3; ++axis ) {
				pose.placedScale[ axis ] = 1.0f;
			}
			const placedMd3Export_t placed = { pose, assets, memory + PathMemory( owned ), work, output };
			model						   = StaticModelPath( entry.member, idVec3( 1, 1, 1 ) );
			if ( !ExportStaticMd3( base, entry.member, NULL, &owned, NULL, &placed, true ) ) {
				return false;
			}
		}

		definition +=
			va( "entityDef %s_%s\n{\n\"model\" \"%s\"\n", outputNamespace.assets, stem.c_str( ), model.c_str( ) );
		if ( entry.slot > 1 ) {
			// Unlike the starting E-11, campaign slots 5 and 8 need to be
			// registered before Give. The same owner caps rocket-only pickups.
			definition +=
				va( "\"spawnclass\" \"jkxArsenalPickup\"\n\"arsenal_slot\" \"%d\"\n\"arsenal_ammo_only\" \"%d\"\n",
					entry.slot, int( item == rackItem_t::ROCKETS ) );
		} else {
			definition += "\"spawnclass\" \"idItem\"\n";
			if ( item == rackItem_t::BLASTER ) {
				definition += "\"inv_weapon\" \"weapon_e11\"\n";
			}
		}
		definition += va( "\"%s\" \"%d\"\n\"inv_name\" \"%s\"\n", entry.quantity, RackQuantity( item, 0 ), entry.name );
		definition += va( "\"rack_stat\" \"%s\"\n\"rack_amounts\" \"%d %d %d\"\n", entry.quantity,
						  RackQuantity( item, 0 ), RackQuantity( item, 1 ), RackQuantity( item, 2 ) );
		// FinishSpawningItem replaces GunRackAddItem's temporary small box
		// with the declared bounds. ITMSF_SUSPEND leaves it on the shelf.
		if ( RackWeapon( item ) ) {
			definition += "\"mins\" \"-10 -10 -2\"\n\"maxs\" \"10 10 12\"\n\"triggerbounds\" \"20 20 12\"\n";
		} else {
			const int bottom = item == rackItem_t::MEDPAC ? ( outputNamespace.academy ? -3 : -4 ) : 0;
			definition += va( "\"mins\" \"-8 -8 %d\"\n\"maxs\" \"8 8 16\"\n\"triggerbounds\" \"16 16 16\"\n", bottom );
		}
		definition +=
			"\"snd_acquire\" \"e11_player_pickup\"\n\"nodrop\" \"1\"\n\"spin\" \"0\"\n\"no_respawn\" \"1\"\n}\n";
	}
	if ( definition.IsEmpty( ) ) {
		return true;
	}
	const idStr path = va( "def/%s_%s_rack.def", outputNamespace.assets, scene );
	if ( uint64_t( definition.Length( ) ) > output || fileSystem->ReadFile( path, NULL ) >= 0 ||
		 fileSystem->ReadFile( path + ".pending", NULL ) >= 0 ||
		 !PublishGeneratedFile( path, definition.c_str( ), definition.Length( ) ) ) {
		return false;
	}
	output -= uint64_t( definition.Length( ) );
	owned.Append( path );
	return true;
}
