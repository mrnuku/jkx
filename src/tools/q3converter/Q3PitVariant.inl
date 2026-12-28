// Copyright (C) 2026 JKX
struct ruleEntity_t {
	idDict		fields;
	idList<int> values;
	int			start	 = 0;
	int			end		 = 0;
	bool		geometry = false;

	bool Read( idLexer &lexer, const idToken &opening ) {
		if ( opening.type != TT_PUNCTUATION || opening != "{" ) {
			return false;
		}
		start = lexer.GetLastWhiteSpaceEnd( );
		idToken key;
		while ( lexer.ReadToken( &key ) ) {
			if ( key.type == TT_PUNCTUATION && key == "}" ) {
				end = lexer.GetFileOffset( );
				return fields.GetNumKeyVals( ) > 0;
			}
			if ( key.type == TT_PUNCTUATION && key == "{" ) {
				geometry = true;
				if ( !lexer.SkipBracedSection( false ) ) {
					return false;
				}
				continue;
			}
			idToken value;
			if ( key.type != TT_STRING || key.IsEmpty( ) || fields.FindKey( key ) || !lexer.ReadToken( &value ) ||
				 value.type != TT_STRING ) {
				return false;
			}
			fields.Set( key, value );
			values.Append( lexer.GetLastWhiteSpaceEnd( ) );
		}
		return false;
	}
};

// Property tests run on the original records for this rule. The output buffer
// is published only after every guard and the total match count pass.
static bool EntityProperties( const ruleEntity_t &entity, const idDict &tests, const mapRule_t *guard = NULL ) {
	for ( int i = 0; i < tests.GetNumKeyVals( ); ++i ) {
		const idKeyValue &test	 = *tests.GetKeyVal( i );
		const char		 *actual = entity.fields.GetString( test.GetKey( ), NULL );
		if ( !test.GetKey( ).Icmp( "hasGeometry" ) ) {
			actual = entity.geometry ? "1" : "0";
		}
		if ( test.GetValue( ) == "<absent>" ? actual != NULL : !actual || test.GetValue( ) != actual ) {
			if ( guard ) {
				return guard->Error( va( "entity %s property %s expected '%s', got '%s'",
										 entity.fields.GetString( "name", entity.fields.GetString( "classname" ) ),
										 test.GetKey( ).c_str( ), test.GetValue( ).c_str( ),
										 actual ? actual : "<absent>" ) );
			}
			return false;
		}
	}
	return true;
}

static void AppendEntityField( idStr &output, const idStr &key, const idStr &value ) {
	output += "\"";
	output += key;
	output += "\" \"";
	output += value;
	output += "\"\n";
}

static bool ApplyEntityRule( const mapRule_t &rule, idStr &map ) {
	const bool	  create	  = rule.create.GetNumKeyVals( ) != 0;
	const idDict &edits		  = create ? rule.create : rule.set;
	const char	 *createdName = rule.create.GetString( "name" );
	if ( create && ( !*createdName || !*rule.create.GetString( "classname" ) ||
					 !idStr::Icmp( rule.create.GetString( "classname" ), "worldspawn" ) ) ) {
		return rule.Error( "create requires a unique name and a non-world classname" );
	}
	if ( edits.GetNumKeyVals( ) != rule.keys.Num( ) || rule.set.FindKey( "name" ) ||
		 ( rule.set.FindKey( "classname" ) && !*rule.set.GetString( "classname" ) ) ) {
		return rule.Error( "invalid entity edit or attempt to change its stable identity" );
	}
	for ( int i = 0; i < rule.keys.Num( ); ++i ) {
		const idStr &key = rule.keys[ i ];
		if ( key.IsEmpty( ) || strpbrk( key, "\"\r\n" ) || strpbrk( edits.GetKeyVal( i )->GetValue( ), "\"\r\n" ) ) {
			return rule.Error( "unsafe entity key or value" );
		}
	}
	idLexer lexer( LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
	if ( !lexer.LoadMemory( map, map.Length( ), rule.file ) || !lexer.ExpectTokenString( "Version" ) ||
		 !lexer.ExpectTokenString( "3" ) ) {
		return rule.Error( "expected a Version 3 map" );
	}
	idDict	seen;
	idStr	result;
	idToken token;
	int		offset	= 0;
	int		matches = 0;
	while ( lexer.ReadToken( &token ) ) {
		ruleEntity_t entity;
		if ( !entity.Read( lexer, token ) ) {
			return rule.Error( va( "malformed entity near map line %d", lexer.GetLineNum( ) ) );
		}
		const idDict &fields = entity.fields;
		const idStr	  type	 = fields.GetString( "classname" );
		const idStr	  name	 = fields.GetString( "name", type );
		if ( type.IsEmpty( ) || name.IsEmpty( ) || seen.FindKey( name ) || ( create && !name.Icmp( createdName ) ) ) {
			return rule.Error( va( "missing or ambiguous entity identity '%s'", name.c_str( ) ) );
		}
		seen.Set( name, type );
		if ( create || !EntityProperties( entity, rule.match ) ) {
			continue;
		}
		++matches;
		if ( !EntityProperties( entity, rule.require, &rule ) ) {
			return false;
		}
		if ( rule.set.FindKey( "classname" ) &&
			 ( !type.Icmp( "worldspawn" ) || !idStr::Icmp( rule.set.GetString( "classname" ), "worldspawn" ) ) ) {
			return rule.Error( "cannot replace or create worldspawn" );
		}
		if ( rule.remove ) {
			if ( !type.Icmp( "worldspawn" ) ) {
				return rule.Error( "cannot remove worldspawn" );
			}
			if ( rule.claims && !rule.replace ) {
				const idKeyValue *prior = rule.claims->MatchPrefix( idStr( "entity/" ) + name + "/" );
				if ( !prior ) {
					prior = rule.claims->MatchPrefix( idStr( "brush/" ) + name + "/" );
				}
				if ( prior ) {
					return rule.Error(
						va( "removing %s conflicts with %s", name.c_str( ), prior->GetValue( ).c_str( ) ) );
				}
			}
			if ( !rule.Claim( idStr( "entity/" ) + name ) ) {
				return false;
			}
			result.Append( map.c_str( ) + offset, entity.start - offset );
			offset = entity.end;
			if ( offset < map.Length( ) && map[ offset ] == '\r' ) {
				++offset;
			}
			if ( offset < map.Length( ) && map[ offset ] == '\n' ) {
				++offset;
			}
			continue;
		}

		// Replace values in source order so comments, brushes and other keys
		// retain their exact spelling and byte layout.
		for ( int i = 0; i < fields.GetNumKeyVals( ); ++i ) {
			const idKeyValue &field	 = *fields.GetKeyVal( i );
			const idKeyValue *change = edits.FindKey( field.GetKey( ) );
			if ( !change ) {
				continue;
			}
			if ( !rule.Claim( idStr( "entity/" ) + name + "/" + field.GetKey( ) ) ) {
				return false;
			}
			const int pos = entity.values[ i ] + 1;
			result.Append( map.c_str( ) + offset, pos - offset );
			result += change->GetValue( );
			offset = pos + field.GetValue( ).Length( );
		}
		for ( int i = 0; i < edits.GetNumKeyVals( ); ++i ) {
			const idStr &key = rule.keys[ i ];
			if ( fields.FindKey( key ) ) {
				continue;
			}
			if ( !rule.Claim( idStr( "entity/" ) + name + "/" + key ) ) {
				return false;
			}
			result.Append( map.c_str( ) + offset, entity.end - 1 - offset );
			offset = entity.end - 1;
			AppendEntityField( result, key, edits.GetKeyVal( i )->GetValue( ) );
		}
	}
	if ( lexer.HadError( ) ) {
		return rule.Error( "malformed map" );
	}
	if ( !create && matches != rule.expect && !( rule.optional && matches == 0 ) ) {
		return rule.Error( va( "expected %d matching entities, got %d", rule.expect, matches ) );
	}
	if ( !create && !offset ) {
		return true;
	}
	result.Append( map.c_str( ) + offset, map.Length( ) - offset );
	if ( create ) {
		if ( !rule.Claim( idStr( "entity/" ) + createdName ) ) {
			return false;
		}
		if ( result[ result.Length( ) - 1 ] != '\n' ) {
			result += "\n";
		}
		result += "{\n";
		for ( int i = 0; i < edits.GetNumKeyVals( ); ++i ) {
			// idDict pools key names case-insensitively. Use the spelling
			// from the rule file so unrelated conversions cannot alter it.
			if ( !rule.Claim( idStr( "entity/" ) + createdName + "/" + rule.keys[ i ] ) ) {
				return false;
			}
			AppendEntityField( result, rule.keys[ i ], edits.GetKeyVal( i )->GetValue( ) );
		}
		result += "}\n";
	}
	map = result;
	return true;
}

static bool BuildPitVariant( const char *pit, int length, idStr &pit2 ) {
	return ApplyMapRules( "jk2/pit2", pit, length, pit2 );
}

// The standalone developer helper uses the same native rules as setup.
// Restrict output to a scratch profile so a failed run cannot touch an edit.
static bool DispatchDerivedScene( const idCmdArgs &args ) {
	if ( idStr::Cmp( args.Argv( 1 ), "derive-scene" ) ) {
		return false;
	}
	const mapEntry_t *entry = args.Argc( ) == 4 ? FindMap( args.Argv( 2 ), "sp", true ) : NULL;
	if ( !entry || !entry->derived || !cvarSystem->GetCVarBool( "r_hiddenWindow" ) ) {
		common->Warning( "jkxQ3Convert: derive-scene requires a derived scene ID and a parent map in a hidden worker" );
		return true;
	}
	idFileLocal	 input( fileSystem->OpenExplicitFileRead( args.Argv( 3 ) ) );
	idList<char> bytes;
	idStr		 variant;
	const idStr	 output = idStr( "derived/" ) + entry->id + ".map";
	if ( static_cast<idFile *>( input ) && input->Length( ) > 0 && input->Length( ) <= 64 * 1024 * 1024 ) {
		bytes.SetNum( input->Length( ) );
		if ( input->Read( bytes.Ptr( ), bytes.Num( ) ) == bytes.Num( ) &&
			 ApplyMapRules( entry->id, bytes.Ptr( ), bytes.Num( ), variant ) &&
			 fileSystem->WriteFile( output, variant.c_str( ), variant.Length( ), "fs_savepath" ) ==
				 variant.Length( ) ) {
			char hash[ 65 ];
			HashSourceBytes( reinterpret_cast<const byte *>( variant.c_str( ) ), variant.Length( ), hash );
			common->Printf( "jkxQ3Convert: derived %s %d %s\n", entry->id, variant.Length( ), hash );
			return true;
		}
	}
	common->Warning( "jkxQ3Convert: failed to derive %s from %s", entry->id, args.Argv( 3 ) );
	return true;
}

static bool TestPitVariant( ) {
	idStr	  pit	   = "Version 3\n{\n\"classname\" \"worldspawn\"\n\"player\" \"player_kyle\"\n\"title\" \"jk2\"\n"
						 "// retained\n{\nbrushDef3\n{\n}\n}\n}\n"
						 "{\n\"classname\" \"tavion\"\n\"name\" \"tavion\"\n}\n"
						 "{\n\"classname\" \"info_player_start\"\n\"name\" \"q3_start_6\"\n}\n";
	const int lights[] = { 4, 7, 8, 9, 10, 11 };
	for ( int light : lights ) {
		pit += va( "{\n\"classname\" \"light\"\n\"name\" \"q3_light_%d\"\n\"q3_source_entity\" \"%d\"\n}\n", light,
				   light );
	}
	idStr result;
	if ( !BuildPitVariant( pit, pit.Length( ), result ) || result.Find( "\"player\" \"player_pit2\"" ) < 0 ||
		 result.Find( "// retained\n{\nbrushDef3\n{\n}\n}\n}\n" ) < 0 || result.Find( "q3_light_9" ) >= 0 ||
		 result.Find( "\"target2\" \"pit2_boss_meter\"" ) < 0 || result.Find( "\"item2\" \"shield_large\"" ) < 0 ) {
		return false;
	}
	idStr changed = pit;
	changed.Replace( "q3_light_7", "q3_light_8" );
	if ( BuildPitVariant( changed, changed.Length( ), result ) ) {
		return false;
	}
	changed = pit;
	changed.Replace( "\"name\" \"tavion\"", "\"name\" \"tavion\"\n\"name\" \"duplicate\"" );
	if ( BuildPitVariant( changed, changed.Length( ), result ) ) {
		return false;
	}
	changed = pit;
	changed.Replace( "\"name\" \"q3_start_6\"", "\"name\" \"q3_start_6\"\n\"target\" \"custom\"" );
	return !BuildPitVariant( changed, changed.Length( ), result );
}
