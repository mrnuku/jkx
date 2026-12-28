// Copyright (C) 2026 JKX
#include "../../../idlib/precompiled.h"
#pragma hdrstop
#include "../../Game_local.h"
#include "Weather.h"
#include "CloudLayer.h"

static idCVar r_weatherScale( "r_weatherScale", "1", CVAR_GAME | CVAR_ARCHIVE | CVAR_FLOAT,
							  "Scale Outcast precipitation and control campaign weather at map start" );

namespace {
using jkx::weatherKind_t;

struct particle_t {
	idVec3 position;
	idVec3 velocity;
	float  mass;
	float  alpha;
};

bool Rain( weatherKind_t kind ) {
	return kind == weatherKind_t::RAIN || kind == weatherKind_t::LIGHT_RAIN || kind == weatherKind_t::HEAVY_RAIN ||
		   kind == weatherKind_t::ACID_RAIN;
}

static bool InsideWindZone( const idVec3 &point, const idBounds &bounds ) {
	for ( int i = 0; i < 3; ++i ) {
		if ( !jkx::InsideWindAxis( point[ i ], bounds[ 0 ][ i ], bounds[ 1 ][ i ] ) ) {
			return false;
		}
	}
	return true;
}

const char *WeatherMaterial( weatherKind_t kind ) {
	if ( Rain( kind ) ) {
		return "mtr_rain";
	}
	switch ( kind ) {
		case weatherKind_t::SNOW:
			return "mtr_snow";
		case weatherKind_t::DUST:
			return "mtr_dust";
		case weatherKind_t::FOG:
		case weatherKind_t::LIGHT_FOG:
		case weatherKind_t::HEAVY_FOG:
			return "mtr_fog";
		default:
			return NULL;
	}
}

float Between( idRandom &random, float low, float high ) {
	return low + ( high - low ) * random.RandomFloat( );
}

void AddVertex( srfTriangles_t &tri, const idVec3 &position, float s, float t, dword color ) {
	idDrawVert &v = tri.verts[ tri.numVerts++ ];
	v.Clear( );
	v.xyz = position;
	v.st.Set( s, t );
	v.SetColor( color );
	tri.bounds.AddPoint( position );
}

void AddTriangle( srfTriangles_t &tri, int a, int b, int c ) {
	tri.indexes[ tri.numIndexes++ ] = a;
	tri.indexes[ tri.numIndexes++ ] = b;
	tri.indexes[ tri.numIndexes++ ] = c;
}
}

struct jkxWeather::cloud_t {
	weatherKind_t		kind;
	jkx::weatherCloud_t profile;
	const idMaterial   *material;
	idList<particle_t>	particles;
	idRenderModel	   *model	  = NULL;
	int					handle	  = -1;
	int					change	  = 0;
	float				rotation  = 0;
	float				spin	  = 0;
	idVec3				direction = vec3_origin;
	idVec3				desired	  = vec3_origin;
	float				fade	  = 0;
	float				gustTime  = 0;
	float				gustPause = 0;

	void Clear( ) {
		if ( handle >= 0 ) {
			gameRenderWorld->FreeEntityDef( handle );
			handle = -1;
		}
	}

	~cloud_t( ) {
		Clear( );
		if ( model ) {
			renderModelManager->FreeModel( model );
		}
	}

	void UpdateJK2( const renderView_t &view, idRandom &random, float seconds, bool initial );
	void UpdateJK3( const renderView_t &view, jkxWeather &weather, const idVec3 &wind, float seconds, bool initial );
	void Present( const renderView_t &view, bool outcast );
};

jkxWeather::jkxWeather( const idDict &args ) {
	const jkx::gameVariant_t variant = gameLocal.GameVariant( );
	idDict					 commands;
	const idKeyValue		*entry = NULL;
	while ( ( entry = args.MatchPrefix( "weather_", entry ) ) != NULL ) {
		const char *key = entry->GetKey( ).c_str( );
		if ( !idStr::IsNumeric( key + 8 ) ) {
			continue;
		}
		char		name[ 64 ];
		int			flags;
		int			count;
		idAngles	angles;
		float		speed;
		const float scale = r_weatherScale.GetFloat( );
		if ( sscanf( entry->GetValue( ), "%63s %d %d %f %f %f %f", name, &flags, &count, &angles.pitch, &angles.yaw,
					 &angles.roll, &speed ) != 7 ) {
			continue;
		}
		if ( !gameLocal.isMultiplayer && jkx::WeatherClass( name, "fx_cloudlayer" ) ) {
			AddCloudLayer( args, key, flags );
			continue;
		}
		const jkx::weatherPolicy_t policy = jkx::WeatherPolicy( variant, name, flags, count, speed, scale );
		// In the Outcast release SP_CreateRain sets WF_RAINING for the map,
		// independent of particle count. OpenJK later added a renderer scale.
		if ( variant == jkx::gameVariant_t::JK2SP && jkx::WeatherClass( name, "fx_rain" ) ) {
			rainingJK2 = true;
		}
		outsideShake					  = outsideShake || policy.outsideShake;
		const weatherKind_t kinds[] = { policy.kind, policy.heavyFog ? weatherKind_t::HEAVY_FOG : weatherKind_t::NONE,
										policy.fog ? weatherKind_t::FOG : weatherKind_t::NONE,
										policy.lightFog ? weatherKind_t::LIGHT_FOG : weatherKind_t::NONE };
		// Both Academy renderers accept up to five particle clouds.
		// Commands without a particle system do not consume a slot.
		for ( weatherKind_t kind : kinds ) {
			const char *binding = WeatherMaterial( kind );
			if ( !binding ) {
				continue;
			}
			const jkx::weatherCloud_t profile = jkx::WeatherCloud( kind, variant );
			const int				  size	  = kind == policy.kind ? policy.count : profile.count;
			// Several source entities can request the same CS_WORLD_FX
			// command. Raven indexes it just once, notably "fog".
			const idStr command = va( "%d_%d", int( kind ), size );
			if ( commands.FindKey( command ) ) {
				continue;
			}
			commands.SetBool( command, true );
			if ( variant == jkx::gameVariant_t::JK2SP ) {
				// A second, distinct rain/snow init replaces the old system.
				for ( int i = 0; i < clouds.Num( ); ++i ) {
					if ( clouds[ i ]->kind == kind ) {
						delete clouds[ i ];
						clouds.RemoveIndex( i );
						break;
					}
				}
			}
			if ( size <= 0 || clouds.Num( ) >= 5 ) {
				continue;
			}
			const char		 *shader   = args.GetString( binding );
			const idMaterial *material = *shader ? declManager->FindMaterial( shader, false ) : NULL;
			if ( !material ) {
				gameLocal.Warning( "Unbound weather material %s", binding );
				continue;
			}
			cloud_t *cloud	= new cloud_t;
			cloud->kind		= kind;
			cloud->profile	= profile;
			cloud->material = material;
			// A quad uses four vertices from the native draw-index range.
			constexpr int maxParticles = 65535 / 4;
			if ( size > maxParticles ) {
				gameLocal.Warning( "Weather cloud exceeds the native draw index limit (%d)", size );
			}
			cloud->particles.SetNum( Min( size, maxParticles ) );
			clouds.Append( cloud );
			if ( variant == jkx::gameVariant_t::JK3SP ) {
				sample.Add( kind, profile.gravity );
			}
		}
		const bool local = policy.kind == weatherKind_t::WIND_ZONE;

		// SP_CreateWind issues constant wind before gusts. At capacity the
		// renderer keeps the first commands it received.
		enum {
			WIND_NORMAL,
			WIND_CONSTANT,
			WIND_GUSTING,
			WIND_SNOW,
			WIND_COUNT
		};

		const bool enabled[] = { policy.wind, policy.constantWind || local, policy.gustingWind, policy.snowWind };
		for ( int i = 0; i < WIND_COUNT && winds.Num( ) < jkx::WeatherWindLimit( variant ); ++i ) {
			if ( !enabled[ i ] ) {
				continue;
			}
			wind_t zone;
			zone.velocity.Zero( );
			zone.target.Zero( );
			zone.bounds.Zero( );
			zone.gusting   = i == WIND_GUSTING;
			zone.local	   = local && i == WIND_CONSTANT;
			zone.remaining = i == WIND_NORMAL || zone.gusting ? 0 : -1;
			if ( zone.local ) {
				const char *bounds = args.GetString( va( "%s_bounds", key ) );
				if ( sscanf( bounds, "%f %f %f %f %f %f", &zone.bounds[ 0 ].x, &zone.bounds[ 0 ].y, &zone.bounds[ 0 ].z,
							 &zone.bounds[ 1 ].x, &zone.bounds[ 1 ].y, &zone.bounds[ 1 ].z ) != 6 ) {
					continue;
				}
			}
			if ( zone.remaining < 0 ) {
				zone.velocity = i == WIND_SNOW ? idVec3( 100, 100, -100 ) : angles.ToForward( ) * policy.speed;
			}
			bool duplicate = false;
			for ( int j = 0; j < winds.Num( ); ++j ) {
				const wind_t &previous = winds[ j ];
				if ( zone.local == previous.local && zone.gusting == previous.gusting &&
					 zone.remaining == previous.remaining && zone.bounds == previous.bounds &&
					 zone.velocity == previous.velocity ) {
					duplicate = true;
					break;
				}
			}
			if ( !duplicate ) {
				winds.Append( zone );
			}
		}
	}
	if ( jkx::LogEnabled( d_world, 2 ) && args.MatchPrefix( "weather_" ) ) {
		idStr details;
		for ( int i = 0; i < clouds.Num( ); ++i ) {
			const cloud_t &cloud = *clouds[ i ];
			details += va( " [type=%s kind=%d count=%d material=%s]", WeatherMaterial( cloud.kind ) + 4,
						   int( cloud.kind ), cloud.particles.Num( ), cloud.material->GetName( ) );
		}
		for ( int i = 0; i < winds.Num( ); ++i ) {
			const wind_t &zone = winds[ i ];
			const char	 *type = zone.local ? "zone" : zone.gusting ? "gust" : zone.remaining < 0 ? "constant" : "wind";
			details += va( " [wind=%s velocity=%s]", type, zone.velocity.ToString( ) );
		}
		gameLocal.Printf( "JKX_WEATHER clouds=%d winds=%d layers=%d%s\n", clouds.Num( ), winds.Num( ), layers.Num( ),
						  details.c_str( ) );
	}
}

void jkxWeather::AddCloudLayer( const idDict &args, const char *key, int flags ) {
	const jkx::cloudLayer_t layer	= { flags, args.GetFloat( va( "%s_radius", key ), "2048" ),
										args.GetFloat( va( "%s_random", key ), "128" ),
										args.GetFloat( va( "%s_wait", key ), "0" ) };
	const char			   *binding = layer.Alternate( ) ? "mtr_haze2" : "mtr_haze";
	const char			   *shader	= args.GetString( binding );
	if ( !*shader ) {
		// Academy ships the declarations without the required bhaze image.
		return;
	}
	const idMaterial *material = declManager->FindMaterial( shader, false );
	if ( !material ) {
		gameLocal.Warning( "Unbound cloud layer material %s", shader );
		return;
	}
	const idVec3 origin = args.GetVector( va( "%s_origin", key ), "0 0 0" );
	// CG_Clouds supplies fixed world geometry. Only the material scrolls,
	// so build the surface once and let the render world handle visibility.
	idRenderModel *model = renderModelManager->AllocModel( );
	model->InitEmpty( "_cloud_layer" );
	const int		segments = jkx::CLOUD_SEGMENTS;
	srfTriangles_t &tri =
		*model->AllocSurfaceTriangles( segments * layer.Rings( ), segments * ( layer.Rings( ) - 1 ) * 6 );
	tri.numVerts   = 0;
	tri.numIndexes = 0;
	tri.bounds.Clear( );
	float sine;
	float cosine;
	idMath::SinCos( DEG2RAD( 360.0f / segments ), sine, cosine );
	for ( int i = 0; i < layer.Rings( ); ++i ) {
		const float intensity = layer.Strip( i ).brightness;
		const dword color	  = PackColor( idVec4( intensity, intensity, intensity, 1 ) );
		idVec3		point( layer.Radius( i ), 0, layer.Height( i ) );
		for ( int step = 0; step < segments; ++step ) {
			AddVertex( tri, point, ( origin.x + point.x ) * 0.1f, ( origin.y + point.y ) * 0.1f, color );
			const float x = cosine * point.x - sine * point.y;
			point.y		  = sine * point.x + cosine * point.y;
			point.x		  = x;
			if ( i ) {
				const int a = layer.Index( i - 1, step );
				const int b = layer.Index( i, step );
				const int c = layer.Index( i - 1, step + 1 );
				const int d = layer.Index( i, step + 1 );
				AddTriangle( tri, a, b, d );
				AddTriangle( tri, d, c, a );
			}
		}
	}
	modelSurface_t surface = { };
	surface.geometry	   = &tri;
	surface.shader		   = material;
	model->AddSurface( surface );
	renderEntity_t entity	 = { };
	entity.hModel			 = model;
	entity.axis				 = mat3_identity;
	entity.origin			 = origin;
	entity.bounds			 = tri.bounds.Expand( 1.0f );
	entity.noShadow			 = true;
	const layer_t registered = { model, gameRenderWorld->AddEntityDef( &entity ) };
	layers.Append( registered );
}

jkxWeather::~jkxWeather( ) {
	clouds.DeleteContents( true );
	for ( int i = 0; i < layers.Num( ); ++i ) {
		if ( layers[ i ].handle >= 0 ) {
			gameRenderWorld->FreeEntityDef( layers[ i ].handle );
		}
		renderModelManager->FreeModel( layers[ i ].model );
	}
}

idVec3 jkxWeather::UpdateWind( ) {
	idVec3 wind = vec3_origin;
	for ( int i = 0; i < winds.Num( ); ++i ) {
		wind_t &zone = winds[ i ];
		if ( zone.local ) {
			continue;
		}
		if ( zone.remaining == 0 ) {
			if ( random.RandomFloat( ) < ( zone.gusting ? 0.5f : 0.3f ) ) {
				zone.remaining = ( zone.gusting ? 2000 : 1000 ) + random.RandomInt( 2001 );
				zone.target.Zero( );
			} else {
				zone.remaining		= 1000 + random.RandomInt( zone.gusting ? 2001 : 1001 );
				const float lateral = zone.gusting ? 3000.0f : 1500.0f;
				zone.target.x		= random.CRandomFloat( ) * lateral;
				zone.target.y		= random.CRandomFloat( ) * lateral;
				zone.target.z		= random.CRandomFloat( ) * ( zone.gusting ? 100.0f : 10.0f );
			}
		} else if ( zone.remaining > 0 ) {
			--zone.remaining;
			idVec3 delta = zone.target - zone.velocity;
			delta.Truncate( 10.0f );
			zone.velocity += delta;
		}
		wind += zone.velocity;
	}
	return wind;
}

// Outcast rain travels in a cylinder tied to the eye. Snow stays in
// world space as the camera moves, replenishing the newly exposed volume.
void jkxWeather::cloud_t::UpdateJK2( const renderView_t &view, idRandom &random, float seconds, bool initial ) {
	if ( Rain( kind ) ) {
		if ( --change < 0 ) {
			desired.x = random.CRandomFloat( );
			desired.y = random.CRandomFloat( );
			desired.Normalize( );
			change = 200 + random.RandomInt( 250 );
		}
		direction += ( desired - direction ) * seconds;
		const bool outside = jkx::PointOutside( view.vieworg, false );
		fade			   = idMath::ClampFloat( 0, 1, fade + ( outside ? 0.5f : -0.5f ) * seconds );
		for ( int i = 0; i < particles.Num( ); ++i ) {
			particle_t &part = particles[ i ];
			if ( !initial ) {
				part.position += part.velocity * seconds;
			}
			if ( initial || part.position.z < -20 ) {
				part.position.x = random.RandomFloat( ) * idMath::TWO_PI;
				part.position.y = random.RandomFloat( ) * 20.0f;
				part.position.z = initial ? Between( random, -20, 40 ) : 40.0f;
				part.velocity.x = random.CRandomFloat( ) * 0.1f;
				part.velocity.y = random.CRandomFloat( ) * 0.1f;
				part.velocity.z = Between( random, -60, -50 );
			}
			part.alpha = fade * profile.color[ 3 ];
			if ( part.position.z < 0 ) {
				part.alpha *= Min( 1.0f, part.position.y / -part.position.z );
			}
		}
		return;
	}
	const idVec3 &eye = view.vieworg;
	// Snow's global wind pulse still has a center. Moving more than 300
	// units from where a gust began leaves its influence.
	const bool blowing = gustTime > 0 && ( eye - desired ).LengthSqr( ) <= 300 * 300;
	gustTime -= seconds;
	if ( gustTime < gustPause ) {
		direction.x = random.CRandomFloat( );
		direction.y = random.CRandomFloat( );
		direction.Normalize( );
		direction *= Between( random, 30, 70 );
		desired	  = eye;
		gustTime  = Between( random, 2, 4 );
		gustPause = -Between( random, 3, 9 );
	}
	for ( int i = 0; i < particles.Num( ); ++i ) {
		particle_t &part = particles[ i ];
		if ( !initial ) {
			if ( blowing ) {
				part.velocity += direction * seconds;
			}
			for ( int axis = 0; axis < 2; ++axis ) {
				float &v = part.velocity[ axis ];
				if ( v < -15 || v > 15 ) {
					v += ( v < 0 ? 18.0f : -18.0f ) * seconds;
				} else {
					v += random.CRandomFloat( ) * 1.4f;
				}
			}
			part.position += part.velocity * seconds;
		}
		const bool below = !initial && part.position.z < eye.z - 200;
		for ( int axis = 0; axis < 2; ++axis ) {
			if ( initial || below || idMath::Fabs( part.position[ axis ] - eye[ axis ] ) > 600 ) {
				part.position[ axis ] = eye[ axis ] + random.CRandomFloat( ) * 600;
			}
		}
		if ( initial || below || part.position.z > eye.z + 250 ) {
			part.position.z = below ? part.position.z + 450 : eye.z + Between( random, -200, 250 );
			if ( part.position.z < eye.z - 200 ) {
				part.position.z = eye.z + Between( random, -200, 250 );
			}
			part.velocity.Set( 0, 0, Between( random, -70, -20 ) );
		}
		part.alpha = jkx::PointOutside( part.position, false ) ? profile.color[ 3 ] : 0;
	}
}

void jkxWeather::cloud_t::UpdateJK3( const renderView_t &view, jkxWeather &weather, const idVec3 &wind, float seconds,
									 bool initial ) {
	idRandom &random = weather.random;
	if ( !Rain( kind ) ) {
		if ( !change ) {
			spin   = random.CRandomFloat( ) * 0.7f;
			change = 500 + random.RandomInt( 1501 );
		}
		--change;
		rotation += seconds * spin;
	}
	const bool plane = profile.gravity != 0;
	const bool dust	 = kind == weatherKind_t::DUST;
	const bool light = !plane && kind != weatherKind_t::HEAVY_FOG;
	idVec3	   force = wind;
	force.z -= profile.gravity;
	idVec3 normal = force;
	idVec3 right;
	idVec3 up;
	if ( plane ) {
		if ( !normal.Normalize( ) ) {
			normal.Set( 0, 0, -1 );
		}
		normal.NormalVectors( right, up );
	}
	const float	 spread = dust ? 1500 : 625;
	const idVec3 half( spread, spread, plane || dust ? spread : 150 );
	idBounds	 range( view.vieworg - half, view.vieworg + half );
	if ( plane ) {
		for ( int axis = 0; axis < 3; ++axis ) {
			if ( force[ axis ] > 0.01f ) {
				range[ 0 ][ axis ] -= 250;
			} else if ( force[ axis ] < -0.01f ) {
				range[ 1 ][ axis ] += 250;
			}
		}
	}
	for ( int i = 0; i < particles.Num( ); ++i ) {
		particle_t &part = particles[ i ];
		if ( initial ) {
			for ( int j = 0; j < 3; ++j ) {
				part.position[ j ] = Between( random, range[ 0 ][ j ], range[ 1 ][ j ] );
			}
			part.alpha = 0;
			part.mass  = light ? Between( random, 10, 30 ) : Between( random, 5, 10 );
			part.velocity.Zero( );
		}
		idVec3 applied = force;
		for ( int j = 0; j < weather.winds.Num( ); ++j ) {
			const wind_t &zone = weather.winds[ j ];
			if ( zone.local && InsideWindZone( part.position, zone.bounds ) ) {
				applied += zone.velocity;
			}
		}
		// The renderer adds force per update, then applies air friction.
		// Only the resulting displacement and fading integrate elapsed time.
		part.velocity += applied / part.mass;
		part.velocity *= 0.7f;
		part.position += part.velocity * seconds;
		const bool inside  = range.ContainsPoint( part.position );
		const bool visible = inside && ( part.position - view.vieworg ) * view.viewaxis[ 0 ] > 0 &&
							 jkx::PointOutside( part.position, true );
		if ( !inside && part.alpha == 0 ) {
			part.velocity.Zero( );
			if ( plane ) {
				part.position = view.vieworg - normal * 500;
				part.position += right * ( random.CRandomFloat( ) * 500 );
				part.position += up * ( random.CRandomFloat( ) * 500 );
			} else {
				for ( int j = 0; j < 3; ++j ) {
					float	   &p	 = part.position[ j ];
					const float span = half[ j ] * 2;
					if ( p < range[ 0 ][ j ] || p > range[ 1 ][ j ] ) {
						p -= span * idMath::Floor( ( p - range[ 0 ][ j ] ) / span );
					}
				}
			}
		}
		const float delta = profile.fade * seconds;
		part.alpha		  = idMath::ClampFloat( 0, profile.color[ 3 ], part.alpha + ( visible ? delta : -delta ) );
	}
}

void jkxWeather::cloud_t::Present( const renderView_t &view, bool outcast ) {
	const bool rain	   = Rain( kind );
	int		   visible = 0;
	for ( int i = 0; i < particles.Num( ); ++i ) {
		if ( particles[ i ].alpha > 0 ) {
			++visible;
		}
	}
	if ( !visible ) {
		Clear( );
		return;
	}
	if ( !model ) {
		model = renderModelManager->AllocModel( );
	}
	model->InitEmpty( "_weather" );
	srfTriangles_t &tri = *model->AllocSurfaceTriangles( visible * ( rain ? 3 : 4 ), visible * ( rain ? 3 : 6 ) );
	tri.numVerts		= 0;
	tri.numIndexes		= 0;
	tri.bounds.Clear( );
	float s;
	float c;
	idMath::SinCos( rotation, s, c );
	const idVec3 left	  = view.viewaxis[ 1 ] * c - view.viewaxis[ 2 ] * s;
	const idVec3 vertical = view.viewaxis[ 2 ] * c + view.viewaxis[ 1 ] * s;
	const float *tint	  = profile.color;
	const float	 pixel =
		outcast && !rain ? idMath::Tan( DEG2RAD( view.fov_y * 0.5f ) ) / Max( 1, renderSystem->GetScreenHeight( ) ) : 0;
	for ( int i = 0; i < particles.Num( ); ++i ) {
		const particle_t &part = particles[ i ];
		if ( part.alpha <= 0 ) {
			continue;
		}
		const int	start	 = tri.numVerts;
		const float factor	 = outcast ? 1.0f : part.alpha;
		const dword color	 = PackColor( idVec4( tint[ 0 ] * factor, tint[ 1 ] * factor, tint[ 2 ] * factor,
												  outcast ? part.alpha : tint[ 3 ] * factor ) );
		idVec3		position = part.position - view.vieworg;
		if ( rain ) {
			idVec3 height;
			if ( outcast ) {
				float sine;
				float cosine;
				idMath::SinCos( part.position.x, sine, cosine );
				position.Set( sine * part.position.y, cosine * part.position.y, part.position.z );
				position += direction * position.z;
				height = ( direction + idVec3( 0, 0, 1 ) ) * -profile.height;
			} else {
				height = part.velocity;
				height.Normalize( );
				height *= -profile.height;
			}
			const idVec3 edge = position + left * profile.width;
			AddVertex( tri, position, 1, 0, color );
			AddVertex( tri, edge, 0, outcast ? 0 : 1, color );
			AddVertex( tri, edge + height, 0, outcast ? 1 : 0, color );
		} else {
			// Outcast used untextured screen-space GL points. Recreate
			// their projected diameter with a depth-tested native quad.
			float size = 1.0f;
			if ( outcast ) {
				const float diameter =
					idMath::ClampFloat( 1, 4, 10.0f / idMath::Sqrt( 1 + 0.0004f * position.LengthSqr( ) ) );
				size = Max( 0.0f, position * view.viewaxis[ 0 ] ) * pixel * diameter / profile.width;
			}
			const idVec3 width	= left * ( profile.width * size );
			const idVec3 height = vertical * ( profile.height * size );
			AddVertex( tri, position - width - height, 0, 0, color );
			AddVertex( tri, position - width + height, 1, 0, color );
			AddVertex( tri, position + width + height, 1, 1, color );
			AddVertex( tri, position + width - height, 0, 1, color );
			AddTriangle( tri, start, start + 2, start + 3 );
		}
		AddTriangle( tri, start, start + 1, start + 2 );
	}
	modelSurface_t surface = { };
	surface.shader		   = material;
	surface.geometry	   = &tri;
	model->AddSurface( surface );
	renderEntity_t entity		= { };
	entity.hModel				= model;
	entity.axis					= mat3_identity;
	entity.origin				= view.vieworg;
	entity.bounds				= tri.bounds.Expand( 1.0f );
	entity.noShadow				= true;
	entity.forceUpdate			= true;
	entity.allowSurfaceInViewID = view.viewID;
	if ( handle < 0 ) {
		handle = gameRenderWorld->AddEntityDef( &entity );
	} else {
		gameRenderWorld->UpdateEntityDef( handle, &entity );
	}
}

void jkxWeather::Draw( const renderView_t &view ) {
	const bool initial = lastTime < 0 || lastTime > gameLocal.time;
	const int  elapsed = initial ? 1 : Min( 1000, gameLocal.time - lastTime );
	const bool outcast = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2SP;
	if ( elapsed > 0 ) {
		globalWind = outcast ? vec3_origin : UpdateWind( );
		for ( int i = 0; i < clouds.Num( ); ++i ) {
			if ( outcast ) {
				clouds[ i ]->UpdateJK2( view, random, MS2SEC( elapsed ), initial );
			} else {
				clouds[ i ]->UpdateJK3( view, *this, globalWind, MS2SEC( elapsed ), initial );
			}
		}
		lastTime = gameLocal.time;
	}
	for ( int i = 0; i < clouds.Num( ); ++i ) {
		clouds[ i ]->Present( view, outcast );
	}
}

jkxWeather *jkxWeather::Current( ) {
	idWorldspawn *world = gameLocal.world;
	if ( !world || !gameRenderWorld || world->GetGameTitle( ) == jkx::TITLE_UNSET ) {
		return NULL;
	}
	if ( !world->weather ) {
		world->weather = new jkxWeather( world->spawnArgs );
	}
	return world->weather;
}

void jkxWeather::Present( const renderView_t &view ) {
	jkxWeather *weather = Current( );
	if ( weather && weather->clouds.Num( ) ) {
		gameLocal.world->weatherInitialized = true;
		weather->Draw( view );
	}
}

bool jkxWeather::RainingAtJK2( const idVec3 &point ) {
	const jkxWeather *weather = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK2SP ? Current( ) : NULL;
	return weather && weather->rainingJK2 && jkx::PointOutside( point, false );
}

bool jkxWeather::AcidRainAt( const idVec3 &point ) {
	const jkxWeather *weather = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP ? Current( ) : NULL;
	return weather && weather->sample.acid && jkx::PointOutside( point, gameLocal.world->weatherInitialized );
}

// G_Damage uses the global water average for slime hits even indoors.
// Only the blade contact check tests the sampled point for exposure.
float jkxWeather::WaterFizzChance( ) {
	const jkxWeather *weather = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP ? Current( ) : NULL;
	return weather ? weather->sample.Fizz( ) : 0.0f;
}

float jkxWeather::SaberFizzChance( const idVec3 &point ) {
	const float chance = WaterFizzChance( );
	return chance > 0 && jkx::PointOutside( point, gameLocal.world->weatherInitialized ) ? chance : 0.0f;
}

bool jkxWeather::GustingAt( const idVec3 &point, idVec3 *direction ) {
	const jkxWeather *weather = gameLocal.GameVariant( ) == jkx::gameVariant_t::JK3SP ? Current( ) : NULL;
	if ( !weather || !weather->winds.Num( ) ) {
		return false;
	}
	// R_GetWindSpeed sums local magnitudes even for opposing zones.
	// R_GetWindVector adds those vectors to the global *direction*.
	idVec3 wind	 = weather->globalWind;
	float  speed = wind.Normalize( );
	bool   local = false;
	for ( int i = 0; i < weather->winds.Num( ); ++i ) {
		const wind_t &zone = weather->winds[ i ];
		if ( zone.local && InsideWindZone( point, zone.bounds ) ) {
			speed += zone.velocity.Length( );
			wind += zone.velocity;
			local = true;
		}
	}
	if ( !jkx::WeatherGusting( speed ) || !jkx::PointOutside( point, gameLocal.world->weatherInitialized ) ) {
		return false;
	}
	if ( direction ) {
		if ( local ) {
			wind.Normalize( );
		}
		*direction = wind;
	}
	return true;
}

// Academy G_RunFrame refreshes a short pulse before entity thinks. A later
// scripted kick wins this tick, and walking indoors lets the last pulse decay.
void jkxWeather::UpdateOutsideShake( idPlayer *player ) {
	const idWorldspawn *world = gameLocal.world;
	if ( !player || !world || !world->weather || !world->weather->outsideShake ) {
		return;
	}
	const bool	outside	  = jkx::PointOutside( player->GetPhysics( )->GetOrigin( ), world->weatherInitialized );
	const float amplitude = jkx::OutsideShakeAmplitude( gameLocal.GameVariant( ), outside, g_screenShake.GetFloat( ) );
	if ( amplitude > 0 ) {
		player->playerView.StartCameraShake( amplitude, 100 );
	}
}
