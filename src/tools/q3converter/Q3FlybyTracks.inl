// Copyright (C) 2026 JKX
// Flight clips are attached to the AFFECT receiver, not the ship model.
// Outcast can send a single ship down either of two distinct routes.
static bool ExportFlightTracks( const entityView_t &entities, const char *scene, assetSet_t &assets, uint64_t &work,
								uint64_t &output, idList<idStr> &owned ) {
	for ( int i = 1; i < entities.Count( ); ++i ) {
		const flybyKind_t kind = FlybyKind( entities, i, outputNamespace.academy );
		if ( kind == FLYBY_NONE ) {
			continue;
		}
		const idStr name = idStr( outputNamespace.assets ) + "_" + scene + va( "_flight_%d", i );
		idStr		def;
		for ( const flightBinding_t &flight : FLIGHT_BINDINGS ) {
			if ( !FlightReceiver( entities, i, outputNamespace.academy, kind, flight ) ) {
				continue;
			}
			const idStr		 member = idStr( "scripts/" ) + flight.literal + ".rof";
			assetReference_t source;
			idList<byte>	 bytes;
			flightClip_t	 clip;
			if ( !assets.Find( member, source ) ||
				 !assets.Read( source, bytes, 20 + ROFF_FLIGHT_LIMIT * 32 + ROFF_NOTE_BYTES ) ||
				 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ||
				 !ReadRoffClip( bytes.Ptr( ), bytes.Num( ), clip ) || clip.milliseconds != 50 ) {
				common->Warning( "jkxQ3Convert: missing or invalid flight track '%s' for '%s'", member.c_str( ),
								 flight.alias );
				return false;
			}
			work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
			if ( def.IsEmpty( ) ) {
				def = "entityDef " + name + "\n{\n\"roff_flight\" \"1\"\n";
				if ( kind == FLYBY_ESCORT ) {
					def += "\"spawnclass\" \"idMover\"\n\"roff_mover\" \"1\"\n\"scripted_mover\" \"1\"\n"
						   "\"nopush\" \"1\"\n\"solid\" \"0\"\n";
				}
			}
			def += va( "\"roff_%d_frames\" \"%d\"\n\"roff_%d_interval\" \"%d\"\n", flight.slot, clip.frameCount,
					   flight.slot, clip.milliseconds );

			struct declarationWriter_t {
				idStr &target;

				void Text( const char *text ) {
					target += text;
				}
			};

			declarationWriter_t writer = { def };
			AppendRoffNotes( writer, clip, flight.slot );
			for ( int frame = 0; frame < clip.frameCount; ++frame ) {
				const float *sample = clip.samples[ frame ];
				def += va( "\"roff_%d_%d_pos\" \"%.9g %.9g %.9g\"\n\"roff_%d_%d_ang\" \"%.9g %.9g %.9g\"\n",
						   flight.slot, frame, sample[ 0 ], sample[ 1 ], sample[ 2 ], flight.slot, frame, sample[ 3 ],
						   sample[ 4 ], sample[ 5 ] );
			}
		}
		if ( !def.IsEmpty( ) ) {
			def += "}\n";
			if ( !PublishSceneMedia( "def/" + name + ".def", def.c_str( ), def.Length( ), output, owned ) ) {
				return false;
			}
		}
	}
	return true;
}
