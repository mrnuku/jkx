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

static bool RuleFields( idLexer &lex, idDict &dict, idStrList *keys = NULL ) {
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
	return dict.GetNumKeyVals( ) > 0;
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
			if ( !lex.ReadToken( &kind ) || !RuleFields( lex, rule.match ) ) {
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
			if ( !fragment && depth == 0 &&
				 ( !entry || !idStr::Cmp( entry->options, "brush_world" ) ||
				   !idStr::Cmp( entry->options, "arena" ) ) ) {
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
			if ( !fragment && lex.CheckTokenString( "sha256" ) ) {
				if ( !rules.checksum.IsEmpty( ) || !lex.ReadToken( &token ) || token.Length( ) != 64 ||
					 strspn( token, "0123456789abcdef" ) != 64 ) {
					return false;
				}
				rules.checksum = token;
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

static bool ApplyEntityRule( const mapRule_t &rule, idStr &map );
static bool ApplyBrushRule( const mapRule_t &rule, idStr &map );

bool ApplyMapRules( const char *key, const char *source, int length, idStr &out, const char *sourceHash ) {
	mapRules_t rules;
	if ( !source || length <= 0 || memchr( source, 0, length ) || !ReadMapRules( key, rules ) ) {
		return false;
	}
	if ( !rules.checksum.IsEmpty( ) && ( !sourceHash || rules.checksum != sourceHash ) ) {
		common->Warning( "%s: expected source BSP %s, got %s", key, rules.checksum.c_str( ),
						 sourceHash ? sourceHash : "none" );
		return false;
	}
	idStr result;
	result.Append( source, length );
	idDict claims;
	for ( int i = 0; i < rules.entries.Num( ); ++i ) {
		mapRule_t &rule = rules.entries[ i ];
		rule.claims		= &claims;
		if ( FinalRule( rule.kind ) &&
			 !( rule.kind == "entity" ? ApplyEntityRule( rule, result ) : ApplyBrushRule( rule, result ) ) ) {
			return false;
		}
	}
	out = result;
	return true;
}

static bool TestMapRules( ) {
	for ( int i = 0; i < MapCount( ); ++i ) {
		mapRules_t rules;
		if ( !ReadMapRules( MapEntry( i ).id, rules ) || rules.digest.Length( ) != 64 ) {
			return false;
		}
	}
	const char *tests[] = { "final { match entity { name \"x\" } optional }",
							"final { match brush { owner \"x\" } expect 2 remove }",
							"bind { match cast { index \"4\" classname \"NPC_Test\" } set { def \"actor\" } }",
							"final { match actor { name \"x\" } }",
							"final { match entity { name \"x\" } expect 0 }",
							"final { match entity { name \"x\" } remove set { name \"y\" } }",
							"final { match entity { name \"x\" name \"y\" } }" };
	int			index	= 0;
	for ( const char *text : tests ) {
		mapRule_t rule;
		idLexer	  lex( LEXFL_NOFATALERRORS );
		if ( !lex.LoadMemory( text, int( strlen( text ) ), "rule fixture" ) ||
			 ParseRuleBody( lex, rule ) != ( index < 3 ) ) {
			return false;
		}
		++index;
	}
	return !SafeRulePath( "../escape" ) && !SafeRulePath( "/abs" ) && !SafeRulePath( "abc//def" );
}
