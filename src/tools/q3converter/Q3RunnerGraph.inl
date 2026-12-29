// Copyright (C) 2026 JKX
// Particle, light and sound subset used by the stock fire, steam and
// falling-dust runners. A pair of vectors retains the authored component
// order, including reversed ranges such as the dust's downward gravity.
struct runnerStage_t {
	float count[ 2 ]		= { 1, 1 };
	float life[ 2 ]			= { 50, 50 };
	float delay[ 2 ]		= { };
	float origin2[ 6 ]		= { };
	float origin[ 6 ]		= { };
	float velocity[ 6 ]		= { };
	float acceleration[ 6 ] = { };
	float gravity[ 2 ]		= { };
	float rotation[ 2 ]		= { };
	float rotationDelta[ 2 ] = { };
	float size[ 2 ]			= { 1, 1 };
	float sizeEnd[ 2 ]		= { 1, 1 };
	float tint[ 6 ]			= { 1, 1, 1, 1, 1, 1 };
	float tintEnd[ 6 ]		= { 1, 1, 1, 1, 1, 1 };
	float fade[ 2 ]			= { 1, 1 };
	float fadeEnd[ 2 ]		= { 1, 1 };
	float cull				= 0;
	bool  alpha				= false;
	bool  light				= false;
	bool  sound				= false;
	bool  electricity		= false;
	bool  traceEnd			= false;
	bool  traceImpact		 = false;
	bool  traceOffset		 = false;
	bool  grow				= false;
	bool  taper				= false;
	bool  branch			= false;
	float intensity[ 2 ]	= { };
	// The extra primitives and impact fields are only admitted by the
	// destruction, storm impact and ship spray readers.
	bool		  line			  = false;
	bool  tail			  = false;
	bool		  shaderTime	  = false;
	bool  model			  = false;
	bool		  pointEmitter	  = false;
	bool		  play			  = false;
	bool		  emits			  = false;
	float		  mins[ 6 ]		  = { };
	float		  maxs[ 6 ]		  = { };
	// FxTemplate defaults also apply when the emitter omits variance.
	float		  density[ 2 ]	= { 10, 10 };
	float		  variance[ 2 ] = { 1, 1 };
	idStr		  deathFx, impactFx, emitFx;
	bool		  death			   = false;
	bool  shake			  = false;
	bool  physics		  = false;
	bool		  expensivePhysics = false;
	bool		  useBBox		   = false;
	bool  impactKills	   = false;
	bool  lessAttenuation  = false;
	runnerCurve_t alphaCurve;
	runnerCurve_t rgbCurve;
	bool		  pairedTint = false;
	bool		  evenDistribution = false;
	bool		  cheapOrigin	   = false;
	bool		  absoluteVelocity = false;
	bool		  absoluteAccel	   = false;
	bool		  bolted		   = false;
	bool		  relativeBolt	   = false;
	bool		  cylinder		   = false;
	bool		  sphere		   = false;
	bool		  radial		   = false;
	float		  height[ 2 ]	   = { };
	runnerCurve_t sizeCurve;
	runnerCurve_t lengthCurve;
	float bounce[ 2 ]	  = { };
	float radius[ 2 ]	  = { };
	float length[ 2 ]	  = { };
	float lengthEnd[ 2 ]  = { };
	float		  nearRadius[ 2 ] = { };
	float		  nearEnd[ 2 ]	  = { };
	runnerCurve_t nearCurve;
	bool		  ring			  = false;
	bool		  decal			  = false;
	bool		  oriented		  = false;
	float angles[ 6 ]	  = { };
	float angleDelta[ 6 ] = { };
	idStr		  refs[ 6 ];
	int	  refCount = 0;
};

static bool RunnerRange( idLexer &lex, float *values, int components ) {
	idToken token;
	int		n = 0;
	while ( lex.ReadTokenOnLine( &token ) ) {
		const bool negative = token == "-";
		if ( n >= 2 * components || ( negative && !lex.ReadTokenOnLine( &token ) ) || token.type != TT_NUMBER ) {
			return false;
		}
		const float v = token.GetFloatValue( );
		if ( !( v >= 0.0f && v <= 1000000.0f ) ) {
			return false;
		}
		values[ n++ ] = negative ? -v : v;
	}
	if ( n == components ) {
		memcpy( values + components, values, components * sizeof( float ) );
	}
	return n == components || n == 2 * components;
}

static bool RunnerEnvelope( idLexer &lex, float *start, float *end, int components, runnerCurve_t *curve = NULL ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	bool	hasEnd = false;
	idToken key;
	while ( lex.ReadToken( &key ) ) {
		if ( key == "}" ) {
			if ( !hasEnd && !curve ) {
				memcpy( end, start, 2 * components * sizeof( float ) );
			}
			return true;
		}
		if ( curve && ( !key.Icmp( "parm" ) || !key.Icmp( "parms" ) ) ) {
			if ( !RunnerRange( lex, curve->parm, 1 ) ) {
				return false;
			}
			continue;
		}
		if ( curve && ( !key.Icmp( "flags" ) || !key.Icmp( "flag" ) ) ) {
			idToken flag;
			while ( lex.ReadTokenOnLine( &flag ) ) {
				curve->AddFlag( flag.c_str( ) );
			}
			continue;
		}
		if ( !key.Icmp( "parm" ) || !key.Icmp( "flags" ) ) {
			lex.SkipRestOfLine( );
			continue;
		}
		const bool last = !key.Icmp( "end" );
		if ( ( !last && key.Icmp( "start" ) ) || !RunnerRange( lex, last ? end : start, components ) ) {
			return false;
		}
		hasEnd |= last;
	}
	return false;
}

struct bossShape_t {
	bool  sphere	  = false;
};

static bool ReadRunnerStage( idLexer &lex, runnerStage_t &stage, bool debris, bool drain, bool sprite,
							 bossShape_t *shape = NULL, idStr *primitiveName = NULL, bool repeatSounds = false,
							 const char *impactChild = NULL, bool simple = false ) {
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	if ( stage.shake ) {
		stage.radius[ 0 ] = 10.0f;
		stage.radius[ 1 ] = 10.0f;
	}
	bool	impactEnabled = false;
	idToken key;
	while ( lex.ReadToken( &key ) ) {
		if ( key == "}" ) {
			return ( !simple || !sprite || ( impactEnabled == !stage.impactFx.IsEmpty( ) &&
											  ( !impactEnabled || ( stage.physics && stage.impactKills ) ) ) ) &&
				   ( !impactChild || ( impactEnabled && !stage.impactFx.Icmp( impactChild ) ) ) &&
				   ( !stage.sound || RunnerSoundPulse( stage.count[ 0 ], stage.count[ 1 ] ) ||
					 ( repeatSounds && RunnerSoundVoices( stage.count[ 0 ], stage.count[ 1 ] ) == 2 ) ) &&
				   ( stage.light || stage.shake || stage.refCount > 0 ||
					 ( stage.pointEmitter && stage.emits && !stage.emitFx.IsEmpty( ) ) ) &&
				   stage.count[ 0 ] >= 0 && stage.count[ 1 ] >= 0 && stage.count[ 0 ] <= 1024 &&
				   stage.count[ 1 ] <= 1024 && stage.life[ 0 ] > 0 && stage.life[ 1 ] > 0;
		}
		// Reject axis generation and other unrepresented call options.
		if ( simple && stage.play && key.Icmp( "name" ) && key.Icmp( "count" ) && key.Icmp( "delay" ) &&
			 key.Icmp( "life" ) && key.Icmp( "playFx" ) && key.Icmp( "origin" ) && key.Icmp( "cullrange" ) &&
			 key.Icmp( "spawnFlags" ) ) {
			return false;
		}
		if ( shape && !key.Icmp( "height" ) ) {
			if ( !RunnerRange( lex, stage.height, 1 ) ) {
				return false;
			}
		} else if ( shape && !key.Icmp( "radius" ) ) {
			if ( !RunnerRange( lex, stage.radius, 1 ) ) {
				return false;
			}
		} else if ( shape && !key.Icmp( "origin2" ) ) {
			if ( !RunnerRange( lex, stage.origin2, 3 ) ) {
				return false;
			}
		} else if ( stage.model && ( !key.Icmp( "impactfx" ) || !key.Icmp( "deathfx" ) || !key.Icmp( "emitfx" ) ) ) {
			idStr &graph = !key.Icmp( "impactfx" )	? stage.impactFx
						   : !key.Icmp( "deathfx" ) ? stage.deathFx
													: stage.emitFx;
			int	   count = 0;
			if ( !graph.IsEmpty( ) || !ReadRavenValues( lex, &graph, 1, count ) || count != 1 ) {
				return false;
			}
		} else if ( stage.model && ( !key.Icmp( "density" ) || !key.Icmp( "variance" ) ) ) {
			if ( !RunnerRange( lex, !key.Icmp( "density" ) ? stage.density : stage.variance, 1 ) ) {
				return false;
			}
		} else if ( stage.model && ( !key.Icmp( "min" ) || !key.Icmp( "max" ) ) ) {
			if ( !RunnerRange( lex, !key.Icmp( "min" ) ? stage.mins : stage.maxs, 3 ) ) {
				return false;
			}
		} else if ( ( impactChild || simple ) && ( sprite || stage.tail ) && !key.Icmp( "impactfx" ) ) {
			int count;
			if ( !stage.impactFx.IsEmpty( ) || !ReadRavenValues( lex, &stage.impactFx, 1, count ) || count != 1 ) {
				return false;
			}
		} else if ( shape && stage.line && !key.Icmp( "impactfx" ) ) {
			int count = 0;
			if ( !stage.impactFx.IsEmpty( ) || !ReadRavenValues( lex, &stage.impactFx, 1, count ) || count != 1 ||
				 ( stage.impactFx.Icmp( "galak/spark" ) && stage.impactFx.Icmp( "env/btend" ) ) ) {
				return false;
			}
		} else if ( shape && !key.Icmp( "impactfx" ) ) {
			// GM_Laser performs the trace and owns impact scheduling.
			idStr graph;
			int	  count = 0;
			if ( !ReadRavenValues( lex, &graph, 1, count ) || count != 1 || graph.Icmp( "galak/spark" ) ) {
				return false;
			}
		} else if ( stage.electricity && !key.Icmp( "spawnFlags" ) ) {
			idToken flag;
			while ( lex.ReadTokenOnLine( &flag ) ) {
				if ( drain && !flag.Icmp( "rgbComponentInterpolation" ) ) {
					stage.pairedTint = true;
					continue;
				}
				if ( shape && !flag.Icmp( "evenDistribution" ) ) {
					stage.evenDistribution = true;
					continue;
				}
				if ( shape && !flag.Icmp( "org2isOffset" ) ) {
					stage.traceOffset = true;
					continue;
				}
				if ( flag.Icmp( "org2fromTrace" ) ) {
					return false;
				}
				stage.traceEnd = true;
			}
		} else if ( drain && stage.electricity && !key.Icmp( "origin2" ) ) {
			if ( !RunnerRange( lex, stage.origin2, 3 ) ) {
				return false;
			}
		} else if ( stage.electricity && ( !key.Icmp( "intensity" ) || ( drain && !key.Icmp( "bounce" ) ) ) ) {
			if ( !RunnerRange( lex, stage.intensity, 1 ) || stage.intensity[ 0 ] < 0 || stage.intensity[ 1 ] < 0 ) {
				return false;
			}
			if ( stage.intensity[ 0 ] > stage.intensity[ 1 ] ) {
				// Academy small_electricity supplies bounce in descending order.
				idSwap( stage.intensity[ 0 ], stage.intensity[ 1 ] );
			}
		} else if ( ( sprite || stage.tail || stage.light || stage.model ) && !key.Icmp( "spawnFlags" ) ) {
			idToken flag;
			while ( lex.ReadTokenOnLine( &flag ) ) {
				if ( simple && flag.Icmp( "rgbComponentInterpolation" ) &&
					 ( ( !sprite && !stage.pointEmitter ) ||
					   ( flag.Icmp( "absoluteVel" ) && flag.Icmp( "absoluteAccel" ) &&
						 flag.Icmp( "evenDistribution" ) && flag.Icmp( "cheapOrgCalc" ) ) ) ) {
					return false;
				}
				stage.cheapOrigin |= simple && !flag.Icmp( "cheapOrgCalc" );
				stage.pairedTint |= !flag.Icmp( "rgbComponentInterpolation" );
				stage.absoluteVelocity |= !flag.Icmp( "absoluteVel" );
				stage.absoluteAccel |= !flag.Icmp( "absoluteAccel" );
				stage.traceEnd |= stage.line && !flag.Icmp( "org2fromTrace" );
				stage.traceImpact |= stage.line && !flag.Icmp( "traceImpactFx" );
				stage.evenDistribution |= !flag.Icmp( "evenDistribution" );
				if ( shape ) {
					shape->sphere |= !flag.Icmp( "orgOnSphere" );
					stage.sphere = shape->sphere;
					stage.cylinder |= !flag.Icmp( "orgOnCylinder" );
					stage.radial |= !flag.Icmp( "axisFromSphere" );
					stage.cheapOrigin |= !flag.Icmp( "cheapOrgCalc" );
				}
			}
		} else if ( stage.sound && !key.Icmp( "spawnFlags" ) ) {
			idToken flag;
			while ( lex.ReadTokenOnLine( &flag ) ) {
				if ( simple && flag.Icmp( "lessAttenuation" ) && flag.Icmp( "evenDistribution" ) ) {
					return false;
				}
				stage.lessAttenuation |= !flag.Icmp( "lessAttenuation" );
				stage.evenDistribution |= !flag.Icmp( "evenDistribution" );
			}
		} else if ( primitiveName && !key.Icmp( "name" ) ) {
			idToken name;
			if ( !lex.ReadTokenOnLine( &name ) || !primitiveName->IsEmpty( ) ) {
				return false;
			}
			*primitiveName = name;
		} else if ( !key.Icmp( "spawnFlags" ) ) {
			idToken flag;
			while ( lex.ReadTokenOnLine( &flag ) ) {
				if ( simple && stage.play ) {
					if ( flag.Icmp( "cheapOrgCalc" ) && flag.Icmp( "evenDistribution" ) ) {
						return false;
					}
					stage.cheapOrigin |= !flag.Icmp( "cheapOrgCalc" );
				}
				stage.evenDistribution |= !flag.Icmp( "evenDistribution" );
			}
		} else if ( !key.Icmp( "name" ) ) {
			lex.SkipRestOfLine( );
		} else if ( !key.Icmp( "flags" ) ) {
			idToken flag;
			while ( lex.ReadTokenOnLine( &flag ) ) {
				if ( stage.electricity ) {
					// CElectricity reuses three physics bits for renderer flags.
					if ( !flag.Icmp( "useModel" ) ) {
						stage.taper = true;
					} else if ( !flag.Icmp( "usePhysics" ) ) {
						stage.branch = true;
					} else if ( !flag.Icmp( "useBBox" ) ) {
						stage.grow = true;
					} else if ( drain && !flag.Icmp( "useAlpha" ) ) {
						stage.alpha = true;
					} else {
						return false;
					}
					continue;
				}
				if ( simple && stage.pointEmitter ) {
					if ( flag.Icmp( "emitFx" ) && flag.Icmp( "usePhysics" ) && flag.Icmp( "expensivePhysics" ) &&
						 flag.Icmp( "impactKills" ) ) {
						return false;
					}
				} else if ( simple && ( !sprite || ( flag.Icmp( "useAlpha" ) && flag.Icmp( "usePhysics" ) &&
							flag.Icmp( "expensivePhysics" ) && flag.Icmp( "impactKills" ) && flag.Icmp( "impactFx" ) ) ) ) {
					return false;
				}
				stage.alpha |= !flag.Icmp( "useAlpha" );
				stage.shaderTime |= !flag.Icmp( "setShaderTime" );
				stage.physics |= debris && !flag.Icmp( "usePhysics" );
				stage.expensivePhysics |= debris && !flag.Icmp( "expensivePhysics" );
				stage.useBBox |= stage.model && !flag.Icmp( "useBBox" );
				stage.death |= stage.model && !flag.Icmp( "deathFx" );
				stage.emits |= stage.model && !flag.Icmp( "emitFx" );
				stage.impactKills |= debris && !flag.Icmp( "impactKills" );
				impactEnabled |= !flag.Icmp( "impactFx" );
			}
		} else if ( debris && ( !key.Icmp( "bounce" ) ||
								( ( stage.shake || stage.tail || sprite ) && !key.Icmp( "intensity" ) ) ) ) {
			if ( !RunnerRange( lex, stage.bounce, 1 ) ) {
				return false;
			}
		} else if ( stage.shake && !key.Icmp( "radius" ) ) {
			if ( !RunnerRange( lex, stage.radius, 1 ) ) {
				return false;
			}
		} else if ( stage.ring && !key.Icmp( "size2" ) ) {
			if ( !RunnerEnvelope( lex, stage.nearRadius, stage.nearEnd, 1, &stage.nearCurve ) ) {
				return false;
			}
		} else if ( ( stage.tail || stage.ring ) && !key.Icmp( "length" ) ) {
			if ( !RunnerEnvelope( lex, stage.length, stage.lengthEnd, 1, &stage.lengthCurve ) ) {
				return false;
			}
		} else if ( stage.model && ( !key.Icmp( "angle" ) || !key.Icmp( "angleDelta" ) ) ) {
			if ( !RunnerRange( lex, !key.Icmp( "angle" ) ? stage.angles : stage.angleDelta, 3 ) ) {
				return false;
			}
		} else if ( ( stage.play && !key.Icmp( "playFx" ) ) || ( stage.model && !key.Icmp( "models" ) ) ||
					!key.Icmp( "shader" ) || !key.Icmp( "shaders" ) || !key.Icmp( "sounds" ) ) {
			int		  count;
			const int capacity = ( shape && stage.sound ? 6 : stage.model || sprite ? 4 : 3 ) - stage.refCount;
			if ( stage.light || stage.sound != ( !key.Icmp( "sounds" ) ) ||
				 !ReadRavenValues( lex, stage.refs + stage.refCount, capacity, count ) || !count ) {
				return false;
			}
			for ( int i = 0; i < count; ++i ) {
				char checked[ 512 ];
				if ( !archiveView_t::Normalize( stage.refs[ stage.refCount + i ], checked ) ) {
					return false;
				}
			}
			stage.refCount += count;
		} else if ( !key.Icmp( "rgb" ) ) {
			if ( !RunnerEnvelope( lex, stage.tint, stage.tintEnd, 3,
								  sprite || stage.light || stage.tail || stage.electricity ? &stage.rgbCurve
																						   : NULL ) ) {
				return false;
			}
		} else if ( !key.Icmp( "size" ) || ( shape && !key.Icmp( "width" ) ) ) {
			if ( !RunnerEnvelope( lex, stage.size, stage.sizeEnd, 1,
								  sprite || stage.light || stage.tail || stage.electricity ? &stage.sizeCurve
																						   : NULL ) ) {
				return false;
			}
		} else if ( !key.Icmp( "alpha" ) ) {
			if ( !RunnerEnvelope( lex, stage.fade, stage.fadeEnd, 1,
								  sprite || stage.tail || stage.electricity ? &stage.alphaCurve : NULL ) ) {
				return false;
			}
		} else {
			float cull[ 2 ] = { };
			// FxTemplate stores wind, but FxScheduler never applies it.
			float wind[ 2 ] = { };

			struct range_t {
				const char *key;
				float	   *values;
				int			components;
			};

			const range_t ranges[] = { { "count", stage.count, 1 },
									   { "life", stage.life, 1 },
									   { "delay", stage.delay, 1 },
									   { "origin", stage.origin, 3 },
									   { "velocity", stage.velocity, 3 },
									   { "vel", stage.velocity, 3 },
									   { "acceleration", stage.acceleration, 3 },
									   { "accel", stage.acceleration, 3 },
									   { "gravity", stage.gravity, 1 },
									   { "wind", wind, 1 },
									   { "rotation", stage.rotation, 1 },
									   { "rotationDelta", stage.rotationDelta, 1 },
									   { "cullrange", cull, 1 } };
			bool		  found	   = false;
			for ( const range_t &range : ranges ) {
				if ( !key.Icmp( range.key ) ) {
					if ( !RunnerRange( lex, range.values, range.components ) ) {
						return false;
					}
					if ( range.values == cull ) {
						stage.cull = cull[ 0 ];
					}
					found = true;
					break;
				}
			}
			if ( !found ) {
				return false;
			}
		}
	}
	return false;
}

template<int capacity, bool simple = false>
static bool ReadRunnerGraph( assetSet_t &assets, const char *member, runnerStage_t ( &stages )[ capacity ], int &num,
							 uint64_t &work, bool debris = false, bool siege = false, bool directed = false,
							 bool rings = false, bool oriented = false, bool decals = false, bool repeatSounds = false,
							 bool endpoints = false, int *repeatDelay = NULL, const char *impactChild = NULL,
							 int impactIndex = 0 ) {
	num = 0;
	if ( repeatDelay ) {
		*repeatDelay = 0;
	}
	assetReference_t source;
	idList<byte>	 bytes;
	if ( !assets.Find( member, source ) || !assets.Read( source, bytes, 64u * 1024u ) ||
		 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
		return false;
	}
	work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
	bytes.Append( 0 );
	// RavenValue rejoins path punctuation. Treat // immediately following
	// a path as a comment, and adjacent quoted list entries as distinct.
	idLexer lex( LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_NOFATALERRORS );
	if ( !lex.LoadMemory( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, source.name ) ) {
		return false;
	}
	int		count = 0;
	idToken type;
	while ( lex.ReadToken( &type ) ) {
		if ( !type.Icmp( "repeatDelay" ) ) {
			if ( repeatDelay ) {
				float range[ 2 ];
				if ( *repeatDelay || !RunnerRange( lex, range, 1 ) || range[ 0 ] != range[ 1 ] || range[ 0 ] < 1 ||
					 range[ 0 ] != int( range[ 0 ] ) ) {
					return false;
				}
				*repeatDelay = int( range[ 0 ] );
			} else {
				lex.SkipRestOfLine( );
			}
			continue;
		}
		if ( count >= capacity ) {
			return false;
		}
		if ( simple && type.Icmp( "particle" ) && type.Icmp( "sound" ) && type.Icmp( "light" ) &&
			 type.Icmp( "emitter" ) && type.Icmp( "fxrunner" ) ) {
			return false;
		}
		runnerStage_t stage;
		// FxTemplate's omitted lifetime is a one-frame pulse in Outcast.
		// Academy raised the default to 50 ms. An explicit life replaces both.
		stage.life[ 0 ] = stage.life[ 1 ] = outputNamespace.academy ? 50.0f : 1.0f;
		if ( directed && ( !type.Icmp( "particle" ) || !type.Icmp( "tail" ) ) ) {
			// FxTemplate defaults changed between Outcast and Academy.
			const float extent = outputNamespace.academy ? 10.0f : 1.0f;
			stage.radius[ 0 ] = stage.radius[ 1 ] = extent;
			stage.height[ 0 ] = stage.height[ 1 ] = extent;
			stage.length[ 0 ] = stage.length[ 1 ] = stage.lengthEnd[ 0 ] = stage.lengthEnd[ 1 ] = 1.0f;
		}
		const bool drain = siege || endpoints || !idStr::Icmp( member, "effects/mp/drain.efx" ) ||
						   !idStr::Icmp( member, "effects/mp/drainwide.efx" );
		stage.electricity =
			( drain || !idStr::Icmp( member, "effects/env/electricity.efx" ) ) && !type.Icmp( "electricity" );
		stage.light = !type.Icmp( "light" );
		stage.sound		   = !type.Icmp( "sound" );
		stage.tail		   = debris && !type.Icmp( "tail" );
		stage.model		   = ( debris || simple ) && !type.Icmp( "emitter" );
		stage.pointEmitter = stage.model && ( simple || !idStr::Icmp( member, "effects/env/beam.efx" ) ||
											  !idStr::Icmp( member, "effects/env/beam_cairn.efx" ) ||
											  !idStr::Icmp( member, "effects/env/beam_cairn2.efx" ) ||
											  !idStr::Icmp( member, "effects/env/yavin_force.efx" ) );
		stage.play	= !type.Icmp( "fxrunner" ) && ( simple || !idStr::Icmp( member, "effects/env/beam_lights.efx" ) ||
													!idStr::Icmp( member, "effects/sparks/spark_explosion.efx" ) ||
													!idStr::Icmp( member, "effects/spark_explosion.efx" ) ||
													!idStr::Icmp( member, "effects/saber/saber_block.efx" ) ||
													!idStr::Icmp( member, "effects/saber/saber_cut.efx" ) ||
													!idStr::Icmp( member, "effects/saber/blood_sparks.efx" ) );
		stage.shake = debris && !type.Icmp( "cameraShake" );
		stage.line	= directed && !type.Icmp( "line" );
		bossShape_t shape;
		stage.ring		  = rings && !type.Icmp( "cylinder" );
		stage.oriented	  = oriented && !type.Icmp( "orientedParticle" );
		stage.decal		  = decals && !type.Icmp( "decal" );
		const bool sprite = stage.line || stage.ring || stage.oriented || !type.Icmp( "particle" );
		if ( ( !stage.light && !stage.sound && !stage.model && !stage.play && !stage.shake && !stage.tail &&
			   !stage.electricity && !sprite && !stage.decal ) ||
			 !ReadRunnerStage( lex, stage, debris || stage.pointEmitter || ( simple && sprite ), drain, sprite, directed ? &shape : NULL, NULL,
							   repeatSounds, count == impactIndex ? impactChild : NULL, simple ) ) {
			return false;
		}
		stages[ count++ ] = stage;
	}
	if ( lex.HadError( ) || !count || ( impactChild && ( impactIndex < 0 || impactIndex >= count ) ) ) {
		return false;
	}
	num = count;
	return true;
}
