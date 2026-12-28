// Copyright (C) 2026 JKX
// The installer checks the same inputs before mounting generated packs.
bool mapRule_t::Error( const char *reason ) const {
	common->Warning( "%s:%d rule '%s': %s", file.c_str( ), line, name.c_str( ), reason );
	return false;
}

bool mapRule_t::Claim( const char *identity ) const {
	if ( !claims ) {
		return true;
	}
	const idKeyValue *prior = claims->FindKey( identity );
	if ( prior && !replace ) {
		return Error( va( "conflicting write to %s by %s", identity, prior->GetValue( ).c_str( ) ) );
	}
	claims->Set( identity, name );
	return true;
}

static bool SafeRulePath( const idStr &key ) {
	if ( key.IsEmpty( ) || key.Length( ) > 160 || key[ 0 ] == '/' || key[ key.Length( ) - 1 ] == '/' ||
		 key.Find( "//" ) >= 0 ) {
		return false;
	}
	for ( int i = 0; i < key.Length( ); ++i ) {
		const char c = key[ i ];
		if ( !( ( c >= 'a' && c <= 'z' ) || ( c >= '0' && c <= '9' ) || c == '_' || c == '-' || c == '/' ) ) {
			return false;
		}
	}
	return true;
}

static bool RuleFields( idLexer &lex, idDict &dict, idStrList *keys = NULL, bool allowEmpty = false ) {
	if ( dict.GetNumKeyVals( ) || !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	while ( !lex.CheckTokenString( "}" ) ) {
		idToken key;
		idToken value;
		if ( !lex.ReadToken( &key ) || ( key.type != TT_NAME && key.type != TT_STRING ) || key.IsEmpty( ) ||
			 dict.FindKey( key ) || !lex.ReadToken( &value ) || value.type != TT_STRING ||
			 dict.GetNumKeyVals( ) >= 128 ) {
			return false;
		}
		dict.Set( key, value );
		if ( keys ) {
			keys->Append( key );
		}
	}
	return allowEmpty || dict.GetNumKeyVals( ) > 0;
}

static bool FinalRule( const idStr &kind ) {
	return kind == "entity" || kind == "brush" || kind == "face";
}

static bool ParseRuleBody( idLexer &lex, mapRule_t &rule ) {
	idToken phase;
	if ( !lex.ReadToken( &phase ) || ( phase != "final" && phase != "bind" ) || !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	bool count = false;
	while ( !lex.CheckTokenString( "}" ) ) {
		idToken op;
		if ( !lex.ReadToken( &op ) ) {
			return false;
		}
		if ( op == "match" && rule.kind.IsEmpty( ) ) {
			idToken kind;
			if ( !lex.ReadToken( &kind ) || !RuleFields( lex, rule.match, NULL, kind == "lighting" ) ) {
				return false;
			}
			rule.kind = kind;
		} else if ( op == "require" ) {
			if ( !RuleFields( lex, rule.require ) ) {
				return false;
			}
		} else if ( op == "create" && rule.kind.IsEmpty( ) && !rule.set.GetNumKeyVals( ) ) {
			rule.kind = "entity";
			if ( !RuleFields( lex, rule.create, &rule.keys ) ) {
				return false;
			}
		} else if ( op == "set" && !rule.create.GetNumKeyVals( ) ) {
			if ( !RuleFields( lex, rule.set, &rule.keys ) ) {
				return false;
			}
		} else if ( op == "remove" && !rule.remove ) {
			rule.remove = true;
		} else if ( op == "optional" && !rule.optional ) {
			rule.optional = true;
		} else if ( op == "override" && !rule.replace ) {
			rule.replace = true;
		} else if ( op == "expect" && !count ) {
			idToken n;
			if ( !lex.ReadToken( &n ) || n.type != TT_NUMBER || !( n.subtype & TT_INTEGER ) || n.Length( ) > 6 ||
				 n.GetIntValue( ) < 1 ) {
				return false;
			}
			rule.expect = n.GetIntValue( );
			count		= true;
		} else {
			return false;
		}
	}
	if ( rule.create.GetNumKeyVals( ) ) {
		return phase == "final" && !rule.optional && !rule.remove && !rule.require.GetNumKeyVals( ) && !count;
	}
	if ( rule.remove && rule.set.GetNumKeyVals( ) ) {
		return false;
	}
	if ( phase == "final" ) {
		return FinalRule( rule.kind );
	}
	if ( rule.remove || !rule.set.GetNumKeyVals( ) ) {
		return false;
	}
	return ValidateSceneBinding( rule );
}

static bool ReadRuleCRC( idLexer &lex, mapRules_t &rules ) {
	idToken token;
	if ( !rules.parent.IsEmpty( ) || !rules.sourceCrc.IsEmpty( ) || !lex.ReadToken( &token ) ||
		 token.type != TT_STRING || token.Length( ) != 8 || strspn( token, "0123456789abcdefABCDEF" ) != 8 ) {
		return false;
	}
	rules.sourceCrc = token;
	return true;
}

struct ruleReader_t {
	idDict files;
	idDict names;
	idStr  manifest;
	int	   total = 0;

	bool Read( const idStr &key, mapRules_t &rules, int depth, bool fragment ) {
		if ( !SafeRulePath( key ) || depth > 12 || files.FindKey( key ) || files.GetNumKeyVals( ) >= 64 ) {
			common->Warning( "Invalid or repeated map rule dependency '%s'", key.c_str( ) );
			return false;
		}
		files.Set( key, "1" );
		idStr path = Sys_EXEPath( );
		path.StripFilename( );
		path.AppendPath( "jkx/maprules" );
		path.AppendPath( key + ".rules" );
		SDL_PathInfo info;
		if ( !SDL_GetPathInfo( path, &info ) ) {
			const mapEntry_t *entry = MapById( mapList, MapCount( ), key );
			// Vanilla source maps do not require a ruleset. An explicit include
			// or derived variant must still provide its authored edits.
			if ( !fragment && ( !entry || !entry->derived ) && ( !depth || entry ) ) {
				return true;
			}
			common->Warning( "Missing required map rules %s", path.c_str( ) );
			return false;
		}
		if ( info.type != SDL_PATHTYPE_FILE || info.size == 0 || info.size > 4194304 ||
			 ( total += int( info.size ) ) > 8388608 ) {
			return false;
		}
		size_t size = 0;
		char  *data = static_cast<char *>( SDL_LoadFile( path, &size ) );
		if ( !data || size != info.size || memchr( data, 0, size ) ) {
			SDL_free( data );
			return false;
		}
		idStr source = data;
		SDL_free( data );
		char hash[ 65 ];
		HashSourceBytes( reinterpret_cast<const byte *>( source.c_str( ) ), size, hash );
		manifest += key + " " + hash + "\n";
		idLexer lex( LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
		if ( !lex.LoadMemory( source, source.Length( ), path ) || !lex.ExpectTokenString( "version" ) ||
			 !lex.ExpectTokenString( "1" ) ) {
			return false;
		}
		if ( !fragment ) {
			if ( !lex.ExpectTokenString( "map" ) || !lex.ExpectTokenString( key ) ) {
				return false;
			}
			if ( lex.CheckTokenString( "extends" ) ) {
				idToken parent;
				if ( !lex.ReadToken( &parent ) || parent.type != TT_STRING || parent.Cmpn( key, 4 ) ) {
					return false;
				}
				rules.parent = parent;
				mapRules_t inherited;
				if ( !Read( parent, inherited, depth + 1, false ) ) {
					return false;
				}
				names.Clear( );
			}
		} else if ( !lex.ExpectTokenString( "fragment" ) ) {
			return false;
		}
		if ( !lex.ExpectTokenString( "{" ) ) {
			return false;
		}
		while ( !lex.CheckTokenString( "}" ) ) {
			idToken token;
			if ( lex.CheckTokenString( "include" ) ) {
				if ( !lex.ReadToken( &token ) || token.type != TT_STRING || !Read( token, rules, depth + 1, true ) ) {
					return false;
				}
				continue;
			}
			if ( !fragment && lex.CheckTokenString( "crc32" ) ) {
				if ( !ReadRuleCRC( lex, rules ) ) {
					common->Warning( "%s:%d expected one quoted eight-digit BSP CRC32 on a source map", path.c_str( ),
									 lex.GetLineNum( ) );
					return false;
				}
				continue;
			}
			if ( !lex.ExpectTokenString( "rule" ) || !lex.ReadToken( &token ) || token.type != TT_STRING ||
				 token.IsEmpty( ) || rules.entries.Num( ) >= 8192 ) {
				return false;
			}
			mapRule_t &entry = rules.entries.Alloc( );
			entry.file		 = path;
			entry.line		 = lex.GetLineNum( );
			entry.name		 = token;
			if ( names.FindKey( token ) ) {
				return entry.Error( "duplicate name" );
			}
			names.Set( token, "1" );
			if ( !ParseRuleBody( lex, entry ) ) {
				return entry.Error( va( "invalid operation or arguments near line %d", lex.GetLineNum( ) ) );
			}
			rules.finalEdits |= FinalRule( entry.kind );
		}
		idToken extra;
		return !lex.ReadToken( &extra ) && !lex.HadError( );
	}
};

bool ReadMapRules( const char *key, mapRules_t &rules ) {
	ruleReader_t reader;
	reader.manifest = "jkx.maprules.1\n";
	if ( !key || ( idStr::Cmpn( key, "jk2/", 4 ) && idStr::Cmpn( key, "jk3/", 4 ) ) ||
		 !reader.Read( key, rules, 0, false ) ) {
		return false;
	}
	for ( int i = 0; i < rules.entries.Num( ); ++i ) {
		const mapRule_t &entry = rules.entries[ i ];
		if ( entry.kind == "scene" ) {
			if ( rules.scene.GetNumKeyVals( ) || idStr::Icmp( entry.match.GetString( "name" ), key + 4 ) ) {
				return entry.Error( "duplicate or mismatched scene declaration" );
			}
			rules.scene = entry.set;
		}
	}
	const mapEntry_t *map = MapById( mapList, MapCount( ), key );
	if ( ( map && map->derived ) ? rules.parent != map->source : !rules.parent.IsEmpty( ) ) {
		return false;
	}
	char hash[ 65 ];
	HashSourceBytes( reinterpret_cast<const byte *>( reader.manifest.c_str( ) ), reader.manifest.Length( ), hash );
	rules.digest   = hash;
	rules.manifest = reader.manifest;
	return true;
}

static idStr SourceRuleCRC( const byte *bsp, int length ) {
	return va( "%08x", unsigned( zng_crc32_z( 0, bsp, size_t( length ) ) ) );
}

// Match the PK3 member CRC before expanding submaps. Loose BSPs use the
// same uncompressed bytes. Selectors and source guards still run on every revision.
bool ReadSourceRules( const char *key, mapRules_t &rules, const byte *bsp, int length ) {
	if ( !bsp || length <= 0 || !ReadMapRules( key, rules ) ) {
		return false;
	}
	if ( !rules.sourceCrc.IsEmpty( ) ) {
		const idStr actual = SourceRuleCRC( bsp, length );
		if ( rules.sourceCrc.Icmp( actual ) ) {
			common->Warning( "%s: BSP CRC32 %s differs from %s, checking rule selectors and guards", key,
							 actual.c_str( ), rules.sourceCrc.c_str( ) );
		}
	}
	return true;
}

static bool ApplyEntityRule( const mapRule_t &rule, idStr &map );
static bool ApplyBrushRule( const mapRule_t &rule, idStr &map );

bool ApplyMapRules( const char *key, const char *source, int length, idStr &out ) {
	mapRules_t rules;
	return ReadMapRules( key, rules ) && rules.sourceCrc.IsEmpty( ) && ApplyMapRules( rules, source, length, out );
}

bool ApplyMapRules( mapRules_t &rules, const char *source, int length, idStr &out ) {
	if ( !source || length <= 0 || memchr( source, 0, length ) ) {
		return false;
	}
	idStr result;
	result.Append( source, length );
	idDict claims;
	for ( int i = 0; i < rules.entries.Num( ); ++i ) {
		mapRule_t &rule = rules.entries[ i ];
		if ( !FinalRule( rule.kind ) ) {
			continue;
		}
		rule.claims		   = &claims;
		const bool applied = rule.kind == "entity" ? ApplyEntityRule( rule, result ) : ApplyBrushRule( rule, result );
		rule.claims		   = NULL;
		if ( !applied ) {
			return false;
		}
	}
	out = result;
	return true;
}

static bool TestMapRules( ) {
	const char crcTest[] = "\"CBF43926\" \"00000000\"";
	mapRules_t source;
	idLexer	   crcLexer( LEXFL_NOSTRINGCONCAT | LEXFL_NOFATALERRORS );
	if ( !crcLexer.LoadMemory( crcTest, sizeof( crcTest ) - 1, "CRC fixture" ) || !ReadRuleCRC( crcLexer, source ) ||
		 ReadRuleCRC( crcLexer, source ) ||
		 source.sourceCrc.Icmp( SourceRuleCRC( reinterpret_cast<const byte *>( "123456789" ), 9 ) ) ) {
		return false;
	}
	for ( int i = 0; i < MapCount( ); ++i ) {
		mapRules_t rules;
		if ( !ReadMapRules( MapEntry( i ).id, rules ) || rules.digest.Length( ) != 64 ) {
			return false;
		}
	}
	const char *tests[] = { "final { match entity { name \"x\" } optional }",
							"final { match brush { owner \"x\" } expect 2 remove }",
							"bind { match cast { index \"4\" classname \"NPC_Test\" } set { def \"actor\" } }",
							"bind { match lighting {} set { supplemental \"1\" } }",
							"final { match entity {} remove }",
							"final { match actor { name \"x\" } }",
							"final { match entity { name \"x\" } expect 0 }",
							"final { match entity { name \"x\" } remove set { name \"y\" } }",
							"final { match entity { name \"x\" name \"y\" } }" };
	int			index	= 0;
	for ( const char *text : tests ) {
		mapRule_t rule;
		idLexer	  lex( LEXFL_NOFATALERRORS );
		if ( !lex.LoadMemory( text, int( strlen( text ) ), "rule fixture" ) ||
			 ParseRuleBody( lex, rule ) != ( index < 4 ) ) {
			return false;
		}
		++index;
	}
	return !SafeRulePath( "../escape" ) && !SafeRulePath( "/abs" ) && !SafeRulePath( "abc//def" );
}
