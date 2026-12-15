// Raven bg_vehicleLoad.cpp looks up the first matching block, independently of its filename.
static bool VehicleFields( idLexer &lex, idDict &fields ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken key;
	while ( lex.ReadToken( &key ) ) {
		if ( key == "}" ) {
			return !lex.HadError( );
		}
		idToken part;
		idStr	value;
		while ( lex.ReadTokenOnLine( &part ) ) {
			if ( part == "}" ) {
				lex.UnreadToken( &part );
				break;
			}
			value += part;
		}
		if ( !idGameDirPolicy::IsPortableSegment( key ) || value.IsEmpty( ) || value.Find( '"' ) >= 0 ||
			 value.Find( '\n' ) >= 0 || value.Find( '\r' ) >= 0 ) {
			common->Warning( "jkxQ3Convert: invalid vehicle field %s at %d", key.c_str( ), lex.GetLineNum( ) );
			return false;
		}
		fields.Set( key, value );
	}
	return false;
}

static bool VehicleRecords( assetSet_t &assets, bool equipment, idDict &weapons, idStr &output, idStr &audit ) {
	idList<assetReference_t> sources;
	if ( !assets.List( equipment ? "ext_data/vehicles/weapons" : "ext_data/vehicles", equipment ? ".vwp" : ".veh",
					   sources ) ) {
		return false;
	}
	// FS_GetFileList visits higher priority archives first and entries in pack order.
	for ( int i = 1; i < sources.Num( ); ++i ) {
		const assetReference_t item = sources[ i ];
		int					   j	= i;
		while ( j > 0 && ( sources[ j - 1 ].archive < item.archive ||
						   ( sources[ j - 1 ].archive == item.archive && sources[ j - 1 ].entry > item.entry ) ) ) {
			sources[ j ] = sources[ j - 1 ];
			--j;
		}
		sources[ j ] = item;
	}
	idDict primary;
	idDict declarations;
	for ( int i = 0; i < sources.Num( ); ++i ) {
		const idStr	 source = sources[ i ].name;
		idList<byte> bytes;
		if ( !Source( assets, source, bytes ) ) {
			return false;
		}
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, source, lexerFlags | LEXFL_ONLYSTRINGS );
		idToken block;
		while ( lex.ReadToken( &block ) ) {
			idDict fields;
			if ( !idGameDirPolicy::IsPortableSegment( block ) || !VehicleFields( lex, fields ) ) {
				common->Warning( "jkxQ3Convert: invalid vehicle block %s in %s", block.c_str( ), source.c_str( ) );
				return false;
			}
			block.ToLower( );
			const idStr type = fields.GetString( "type" );
			if ( !equipment && type.Icmp( "VH_SPEEDER" ) && type.Icmp( "VH_WALKER" ) && block != "tauntaun" &&
				 block != "wildtauntaun" ) {
				audit += "deferred " + block + " " + source + "\n";
				continue;
			}
			idStr key = block;
			if ( primary.FindKey( block ) ) {
				source.ExtractFileBase( key );
				key.ToLower( );
				audit += "shadowed " + block + " " + source + " by " + primary.GetString( block ) + "\n";
			} else {
				primary.Set( block, source );
			}
			if ( declarations.FindKey( key ) || !idGameDirPolicy::IsPortableSegment( key ) ) {
				return false;
			}
			declarations.Set( key, source );
			if ( equipment ) {
				weapons.Set( key, source );
			} else {
				const char *const slots[] = { "weap1", "weap2" };
				for ( const char *slot : slots ) {
					if ( fields.FindKey( slot ) && !weapons.FindKey( fields.GetString( slot ) ) ) {
						common->Warning( "jkxQ3Convert: unresolved %s in %s", slot, source.c_str( ) );
						return false;
					}
				}
			}
			const idStr prefix = equipment ? "jk3_vehicle_weapon_" : "jk3_vehicle_profile_";
			output += "entityDef " + prefix + key + " {\n\t\"sourceBlock\" \"" + block + "\"\n";
			for ( int j = 0; j < fields.GetNumKeyVals( ); ++j ) {
				const idKeyValue *field = fields.GetKeyVal( j );
				output += "\t\"veh_" + field->GetKey( ) + "\" \"" + field->GetValue( ) + "\"\n";
			}
			output += "}\n\n";
			audit += prefix + key + " " + source + "\n";
		}
		if ( lex.HadError( ) ) {
			return false;
		}
	}
	return declarations.GetNumKeyVals( ) > 0;
}

static bool Vehicles( assetSet_t &assets ) {
	idStr  output;
	idStr  audit;
	idDict weapons;
	return VehicleRecords( assets, true, weapons, output, audit ) &&
		   VehicleRecords( assets, false, weapons, output, audit ) && WriteText( "jobs/vehicles.txt", audit ) &&
		   WriteText( "def/jk3_vehicle_data.def", output );
}
