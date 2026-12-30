// Copyright (C) 2026 JKX
// Academy campaign imports. Keep generated files out of the mounted asset paths
// until staging has checked ownership of the complete batch.
#include "Q3Academy.h"
#include "Q3MenuLayout.h"
#include "Q3MapList.h"
#include "Q3DuelistScale.h"
#include "Q3NPCProfile.h"
#include "Q3Loading.h"
#include "Q3PickupText.h"
#include "Q3RunnerCurve.h"
#include "Q3RunnerRotation.h"
#include "Q3Flyby.h"
#include "Q3Arena.h"
#include "Q3ArenaNPC.h"
#include "Q3GestureSound.h"
#include "Q3AnimationFire.h"
#include "Q3TargetPrint.h"
#include "Q3Bsp.h"
#include "Q3Entities.h"
#include "Q3Md3.h"
#include "Q3Lwo.h"
#include "Q3ShaderLibrary.h"
#include "../../framework/FileOverlay.h"
#include "../../framework/GameDirPolicy.h"
#include "Q3Icarus.h"
#include "Q3ScriptClips.h"
#include "../../game/jkx/jk3sp/ai/StudentColor.h"
#include "../../game/jkx/jk3sp/script/MissionFailure.h"
#include "Q3Skeletal.h"
#include "Q3Combat.h"
#include "Q3ItemIndex.h"
#include "Q3MissileCallback.h"
#include "Q3WeaponDamage.h"
#include "Q3WeaponFields.h"
#include "../../idlib/LangDict.h"

#include "../../game/jkx/weapon/ThermalCylinder.h"

namespace q3converter {

#include "Q3MapRules.h"
namespace {
const int lexerFlags =
	LEXFL_NOERRORS | LEXFL_NOWARNINGS | LEXFL_NOSTRINGCONCAT | LEXFL_NOSTRINGESCAPECHARS | LEXFL_ALLOWPATHNAMES;

} // namespace

bool WriteAsset( const idStr &name, const void *bytes, int size ) {
	const idStr path	= "q3campaign/" + name;
	const idStr pending = path + ".pending";
	if ( size <= 0 || fileSystem->ReadFile( path, NULL ) >= 0 || fileSystem->ReadFile( pending, NULL ) >= 0 ) {
		return false;
	}
	bool success;
	{
		idFileLocal file( fileSystem->OpenFileWrite( pending ) );
		success = static_cast<idFile *>( file ) != NULL && file->Write( bytes, size ) == size && file->Sync( );
	}
	if ( !success || !fileSystem->PromoteFile( pending, path ) ) {
		fileSystem->RemoveFileChecked( pending );
		return false;
	}
	common->Printf( "jkxQ3Convert: campaign output %s\n", name.c_str( ) );
	return true;
}

namespace {
bool WriteText( const idStr &path, const idStr &text ) {
	return WriteAsset( path, text.c_str( ), text.Length( ) );
}

bool Source( assetSet_t &assets, const char *path, idList<byte> &bytes ) {
	assetReference_t ref;
	if ( !assets.Find( path, ref ) || !assets.Read( ref, bytes ) || !bytes.Num( ) ) {
		common->Warning( "jkxQ3Convert: missing campaign input %s", path );
		return false;
	}
	bytes.Append( 0 );
	return true;
}

bool CopyImage( assetSet_t &assets, const char *source, const idStr &path ) {
	idList<byte> bytes;
	return Source( assets, source, bytes ) && WriteAsset( path, bytes.Ptr( ), bytes.Num( ) - 1 );
}

static bool CampaignImage( assetSet_t &assets, const char *source, idStr &path ) {
	assetReference_t ref;
	idList<byte>	 bytes;
	return assets.Find( source, ref ) && assets.Read( ref, bytes ) && BindCampaignImage( ref, bytes, path );
}

struct image_t {
	const char *shader;
	const char *source;
};

const image_t images[] = { { "gfx/effects/gcircle", "gfx/effects/gcircle.tga" },
						   { "gfx/misc/spikeb", "gfx/effects/spikeb.jpg" },
						   { "gfx/effects/fire2", "gfx/effects/fire2.jpg" },
						   { "gfx/effects/fire3", "gfx/effects/fire3.jpg" },
						   { "gfx/effects/fire4", "gfx/effects/fire4.jpg" },
						   { "gfx/misc/black_smoke2", "gfx/effects/black_smoke2.tga" },
						   { "gfx/misc/steam", "gfx/misc/steam.jpg" },
						   { "gfx/misc/spark", "gfx/misc/spark.jpg" },
						   { "wake", "gfx/misc/splash.jpg" },
						   { "gfx/effects/alpha_smoke", "gfx/effects/alpha_smoke.tga" },
						   { "gfx/misc/dotfill_a", "gfx/misc/dotfill_a.tga" },
						   { "gfx/misc/redline", "gfx/misc/redline.jpg" },
						   { "gfx/effects/whiteFlare", "gfx/effects/whiteflare.jpg" },
						   { "gfx/effects/sabers/orange_line", "gfx/effects/sabers/orange_line.jpg" },
						   { "gfx/effects/flamejet", "gfx/effects/flamejet.jpg" },
						   { "gfx/effects/ftail", "gfx/effects/ftail.jpg" },
						   { "gfx/effects/ftail1", "gfx/effects/ftail1.jpg" },
						   { "gfx/effects/forcePush", "gfx/effects/force_push.jpg" } };

struct range_t {
	double v[ 6 ] = { };
	int	   count  = 2;

	bool Read( const idDict &dict, const char *key, int width = 2, double fallback = 0 ) {
		count			  = width;
		const char *value = dict.GetString( key );
		if ( !*value ) {
			for ( int i = 0; i < width; ++i ) {
				v[ i ] = fallback;
			}
			return true;
		}
		int i = 0;
		while ( *value && i < width ) {
			char *end = NULL;
			v[ i ]	  = strtod( value, &end );
			if ( end == value || !( v[ i ] >= -1e8 && v[ i ] <= 1e8 ) ) {
				return false;
			}
			value = end;
			++i;
		}
		if ( width == 6 && i == 3 ) {
			for ( int j = 0; j < 3; ++j ) {
				v[ j + 3 ] = v[ j ];
			}
			i = 6;
		}
		if ( width == 2 && i == 1 ) {
			v[ 1 ] = v[ 0 ];
			++i;
		}
		if ( width == 2 && v[ 0 ] > v[ 1 ] ) {
			const double first = v[ 0 ];
			v[ 0 ]			   = v[ 1 ];
			v[ 1 ]			   = first;
		}
		return !*value && i == width;
	}

	idStr Format( double divisor = 1, bool square = false ) const {
		idStr result;
		for ( int i = 0; i < count; ++i ) {
			if ( i ) {
				result += ",";
			}
			result += va( "%g", v[ i ] / divisor );
			if ( square ) {
				result += va( ",%g", v[ i ] / divisor );
			}
		}
		return result;
	}
};

// Keep the parameter range until BSE samples each sprite. A single time
// table cannot represent a random frequency or a variable lifetime.
static bool SpriteMotion( const idDict &fields, const char *channel, const char *directive, const range_t &start,
						  const range_t &end, idStr &motion ) {
	runnerCurve_t curve;
	const idStr	  prefix = idStr( channel ) + ".";
	const char	 *flags	 = fields.GetString( prefix + "flags", fields.GetString( prefix + "flag" ) );
	if ( *flags ) {
		idLexer lex( flags, idStr::Length( flags ), channel, lexerFlags );
		idToken flag;
		while ( lex.ReadToken( &flag ) ) {
			curve.AddFlag( flag.c_str( ) );
		}
		if ( lex.HadError( ) ) {
			return false;
		}
	}
	range_t parm;
	if ( !parm.Read( fields, prefix + ( fields.FindKey( prefix + "parm" ) ? "parm" : "parms" ) ) ) {
		return false;
	}
	curve.parm[ 0 ]	   = static_cast<float>( parm.v[ 0 ] );
	curve.parm[ 1 ]	   = static_cast<float>( parm.v[ 1 ] );
	bool	  constant = true;
	const int width	   = start.count / 2;
	for ( int i = 0; i < width; ++i ) {
		if ( start.v[ i ] != start.v[ i + width ] || start.v[ i ] != end.v[ i ] ||
			 start.v[ i ] != end.v[ i + width ] ) {
			constant = false;
			break;
		}
	}
	char text[ 96 ];
	curve.WriteDirective( text, directive, constant );
	motion += text;
	return true;
}

enum class spriteRotation_t {
	NATIVE,
	ACADEMY_SP,
	ACADEMY_MP
};

enum class pulseSource_t {
	DEFAULT,
	MELEE,
	ENVIRONMENT
};

enum class vehicleParticle_t {
	NONE,
	SHOT,
	FIGHTER_EXHAUST
};

bool Particle( idLexer &lex, const char *name, int index, idStr &output, int interval = 0, bool tail = false,
			   const image_t *media = images, int mediaCount = sizeof( images ) / sizeof( images[ 0 ] ),
			   bool burst = false, idStr *tables = NULL, bool boltedBeam = false, bool animationPulse = false,
			   idDict *clash = NULL, const char *movement = NULL, const char *materialRoot = NULL,
			   bool oriented = false, bool shortFields = false, bool electricity = false,
			   spriteRotation_t spriteRotation = spriteRotation_t::NATIVE, bool boltPulse = false, bool muzzle = false,
			   vehicleParticle_t vehicle = vehicleParticle_t::NONE, pulseSource_t source = pulseSource_t::DEFAULT ) {
	const bool	environment = source == pulseSource_t::ENVIRONMENT;
	const bool	flight		= vehicle == vehicleParticle_t::SHOT;
	const bool	exhaust		= vehicle == vehicleParticle_t::FIGHTER_EXHAUST;
	idToken		token;
	idDict		fields;
	idList<int> shaders;
	idStr		prefix;
	if ( !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	while ( lex.ReadToken( &token ) ) {
		if ( token == "}" ) {
			if ( prefix.IsEmpty( ) ) {
				break;
			}
			prefix.Clear( );
		} else if ( !token.Icmp( "shaders" ) || ( ( clash || shortFields ) && !token.Icmp( "shader" ) ) ) {
			if ( !lex.ExpectTokenString( "[" ) ) {
				return false;
			}
			while ( lex.ReadToken( &token ) && token != "]" ) {
				int i = 0;
				while ( i < mediaCount && token.Icmp( media[ i ].shader ) != 0 ) {
					++i;
				}
				if ( i == mediaCount ) {
					return false;
				}
				shaders.Append( i );
			}
		} else if ( !token.Icmp( "size" ) || !token.Icmp( "alpha" ) || !token.Icmp( "rgb" ) ||
					!token.Icmp( "length" ) || ( flight && !token.Icmp( "width" ) ) ) {
			if ( !prefix.IsEmpty( ) || !lex.ExpectTokenString( "{" ) ) {
				return false;
			}
			prefix = flight && !token.Icmp( "width" ) ? idStr( "size." ) : token + ".";
		} else {
			idStr value;
			lex.ReadRestOfLine( value );
			value.StripTrailingWhitespace( );
			fields.Set( prefix + token, value );
		}
	}
	range_t delay;
	// Each fx_runner pulse specifies a particle count, not a rate per second.
	// Boba's repeatDelay separates successive campaign bolt pulses.
	// Arena ignition plays just one pulse. Each birth chooses its image.
	const bool flame = interval > 0 && !idStr::Icmp( name, "fthrw" );
	const bool pulse = burst || tables != NULL || animationPulse || movement || flame || environment;
	if ( ( clash || shortFields ) && fields.FindKey( "vel" ) ) {
		fields.Set( "velocity", fields.GetString( "vel" ) );
	}
	if ( pulse && !delay.Read( fields, "delay" ) ) {
		return false;
	}
	range_t life;
	range_t count;
	range_t size;
	range_t end;
	range_t fade;
	range_t finalFade;
	range_t tint;
	range_t origin;
	range_t velocity;
	range_t acceleration;
	range_t gravity;
	range_t rotation;
	if ( token != "}" || !prefix.IsEmpty( ) || !shaders.Num( ) ||
		 !life.Read( fields, "life", 2, boltedBeam || flight || exhaust || environment ? 50 : 1000 ) ||
		 !count.Read( fields, "count", 2, 1 ) || !size.Read( fields, "size.start", 2, 1 ) ||
		 !end.Read( fields, "size.end" ) || !fade.Read( fields, "alpha.start", 2, 1 ) ||
		 !finalFade.Read( fields, "alpha.end" ) || !tint.Read( fields, "rgb.start", 6, 1 ) ||
		 !origin.Read( fields, "origin", 6 ) || !velocity.Read( fields, "velocity", 6 ) ||
		 !acceleration.Read( fields, "acceleration", 6 ) || !gravity.Read( fields, "gravity" ) ||
		 !rotation.Read( fields, "rotation" ) ) {
		return false;
	}
	if ( clash ) {
		// FxScheduler rounds the particle count once and chooses the delay of
		// each instance separately. One BSE spawner here represents one sample.
		if ( shaders.Num( ) != 1 || count.v[ 0 ] < 1 || count.v[ 1 ] > 32 || delay.v[ 0 ] != 0 || delay.v[ 1 ] < 0 ||
			 delay.v[ 1 ] > 1000 ) {
			return false;
		}
		clash->Set( name, fields.GetString( "count" ) );
		if ( index != 3 ) {
			if ( !index ) {
				clash->Set( "offset", fields.GetString( "origin" ) );
			}
			if ( fields.GetVector( "origin" ) != clash->GetVector( "offset" ) || delay.v[ 1 ] != 0 ) {
				return false;
			}
			origin		 = range_t( );
			origin.count = 6;
		}
		if ( !index ) {
			if ( idStr::Icmp( fields.GetString( "spawnFlags" ), "orgOnSphere axisFromSphere" ) ||
				 idStr::Icmp( fields.GetString( "alpha.flags" ), "nonlinear" ) ) {
				return false;
			}
			clash->SetFloat( "radius", fields.GetFloat( "radius" ) );
			clash->SetFloat( "height", fields.GetFloat( "height", "10" ) );
		}
		count.v[ 0 ] = count.v[ 1 ] = 1;
	}
	if ( ( burst || boltedBeam || clash || movement ) && !fields.FindKey( "alpha.end" ) ) {
		finalFade = fade;
	}
	if ( !fields.FindKey( "size.end" ) ) {
		end = size;
	}
	range_t length;
	range_t finalLength;
	range_t finalTint;
	if ( !length.Read( fields, "length.start" ) || !finalLength.Read( fields, "length.end" ) ||
		 !finalTint.Read( fields, "rgb.end", 6, 1 ) ) {
		return false;
	}
	if ( boltPulse ) {
		// FxSystem::GetBoltMatrix exchanges the socket's first two axes.
		// Keep negative Z aligned with the Rancor's breath damage trace.
		range_t *vectors[] = { &origin, &velocity, &acceleration };
		for ( range_t *vector : vectors ) {
			for ( int j = 0; j < 6; j += 3 ) {
				const double x	   = vector->v[ j ];
				vector->v[ j ]	   = vector->v[ j + 1 ];
				vector->v[ j + 1 ] = x;
			}
		}
	}
	if ( boltedBeam ) {
		// FxSystem::GetBoltMatrix swaps the first two vectors. This authored
		// beam runs down negative Y in FX space, negative X on the GLM socket.
		range_t endpoint;
		if ( !endpoint.Read( fields, "origin2", 6 ) || tail != ( fields.FindKey( "origin2" ) != NULL ) ) {
			return false;
		}
		for ( int i = 0; i < 2; ++i ) {
			const int j = i * 3;
			if ( endpoint.v[ j ] || endpoint.v[ j + 2 ] || origin.v[ j ] || origin.v[ j + 2 ] || velocity.v[ j ] ||
				 velocity.v[ j + 2 ] ) {
				return false;
			}
			length.v[ i ]		= endpoint.v[ j + 1 ];
			origin.v[ j ]		= origin.v[ j + 1 ];
			origin.v[ j + 1 ]	= 0;
			velocity.v[ j ]		= velocity.v[ j + 1 ];
			velocity.v[ j + 1 ] = 0;
		}
	}
	range_t	   endpoint;
	const bool contactLine = !oriented && ( movement || shortFields ) && fields.FindKey( "origin2" );
	if ( contactLine ) {
		if ( !endpoint.Read( fields, "origin2", 6 ) ) {
			return false;
		}
		// Mud kicks sideways as well as upward. Preserve the two lateral
		// components of the endpoint range in the native line domain.
		for ( int i = 0; i < 6; ++i ) {
			endpoint.v[ i ] -= origin.v[ i ];
		}
	}
	if ( !fields.FindKey( "length.end" ) ) {
		finalLength = length;
	}
	idStr fadeEnvelope = "linear";
	const bool sprite		= !tail && !oriented && !electricity;
	idStr	   motion;
	const bool movingTail = tail && !electricity && !boltedBeam && !fields.FindKey( "origin2" );
	if ( movingTail ) {
		motion += "ravenTail\n";
		if ( !SpriteMotion( fields, "length", "ravenLengthCurve", length, finalLength, motion ) ) {
			return false;
		}
	}
	if ( oriented ) {
		range_t delta;
		if ( !delta.Read( fields, "rotationDelta" ) ) {
			return false;
		}
		motion += muzzle ? "ravenMuzzleQuad\n" : "ravenQuad\n";
		if ( delta.v[ 0 ] || delta.v[ 1 ] ) {
			motion += va( "ravenRotationDelta %g %g 1\n", delta.v[ 0 ], delta.v[ 1 ] );
		}
	} else if ( sprite && ( flame || spriteRotation != spriteRotation_t::NATIVE ) ) {
		range_t delta;
		if ( !delta.Read( fields, "rotationDelta" ) ) {
			return false;
		}
		const float rate[ 2 ] = { float( delta.v[ 0 ] ), float( delta.v[ 1 ] ) };
		char		text[ 96 ];
		RunnerRotationText( text, rate, true, flame || spriteRotation == spriteRotation_t::ACADEMY_MP );
		motion += text;
	}
	if ( sprite || oriented || ( tail && !electricity ) ) {
		// FxTemplate initializes all three end values to one. With no flags
		// the start value is held, even when it came from a random range.
		if ( !end.Read( fields, "size.end", 2, 1 ) || !finalFade.Read( fields, "alpha.end", 2, 1 ) ||
			 !SpriteMotion( fields, "size", "ravenSizeCurve", size, end, motion ) ||
			 !SpriteMotion( fields, "alpha", "ravenAlphaCurve", fade, finalFade, motion ) ) {
			return false;
		}
	}
	const bool tintCurve = sprite || oriented || ( tail && !electricity );
	if ( tintCurve && !SpriteMotion( fields, "rgb", "ravenRGBCurve", tint, finalTint, motion ) ) {
		return false;
	}
	if ( clash && !index ) {
		// FX_ALPHA_NONLINEAR holds start until parm percent, then interpolates.
		const int hold = fields.GetInt( "alpha.parm" );
		if ( hold <= 0 || hold >= 100 ) {
			return false;
		}
		fadeEnvelope = "jk3_saber_clash_alpha";
		*tables += "table " + fadeEnvelope + " { clamp { ";
		for ( int i = 0; i <= 100; ++i ) {
			*tables += va( "%s%.7g", i ? ", " : "", ( i > hold ? i - hold : 0 ) / double( 100 - hold ) );
		}
		*tables += " } }\n";
	}
	const bool tintChange =
		tintCurve ? fields.FindKey( "rgb.start" ) || fields.FindKey( "rgb.flags" ) || fields.FindKey( "rgb.end" )
				  : ( interval || burst || movement ) && fields.FindKey( "rgb.end" );
	const idStr spawnFlags = fields.GetString( "spawnFlags" );
	if ( tintCurve && spawnFlags.Find( "rgbComponentInterpolation", false ) >= 0 ) {
		motion += "ravenPairedTint\n";
	}
	bool	   cylinder	   = false;
	const bool sphere	   = ( movement || oriented ) && spawnFlags.Find( "orgOnSphere" ) >= 0;
	const bool quadBurst   = oriented && pulse && !animationPulse && shaders.Num( ) == 1;
	const bool radialBurst = quadBurst || source != pulseSource_t::DEFAULT;
	idStr	   quadPlacement;
	if ( radialBurst ) {
		range_t cull;
		if ( !cull.Read( fields, "cullrange" ) ) {
			return false;
		}
		if ( cull.v[ 0 ] > 0 ) {
			quadPlacement +=
				va( "%s %g ", movement && !idStr::Icmp( movement, "jk2" ) ? "ravenCullRange" : "ravenCampaignCullRange",
					cull.v[ 0 ] );
		}
		if ( spawnFlags.Find( "cheapOrgCalc", false ) >= 0 ) {
			quadPlacement += "ravenWorldOffset ";
		}
		const bool ring = spawnFlags.Find( "orgOnCylinder", false ) >= 0;
		if ( sphere || ring ) {
			// FxTemplate defaults both axes to ten. The second kick ring
			// omits radius but explicitly sets height to zero.
			range_t radius, height;
			if ( !radius.Read( fields, "radius", 2, 10 ) || !height.Read( fields, "height", 2, 10 ) ) {
				return false;
			}
			const bool	radial	  = spawnFlags.Find( "axisFromSphere", false ) >= 0;
			const char *placement = sphere ? ( radial ? "ravenRadial" : "ravenSphere" )
										   : ( radial ? "ravenCylinderRadial" : "ravenCylinderOrigin" );
			quadPlacement +=
				va( "%s ( %g %g %g %g ) ", placement, radius.v[ 0 ], radius.v[ 1 ], height.v[ 0 ], height.v[ 1 ] );
		}
	}
	if ( movement || oriented ) {
		if ( spawnFlags.Find( "absoluteVel" ) >= 0 ) {
			// FX supplies world-up lava velocities. The BSE normal axis is local X.
			for ( int j = 0; j < 6; j += 3 ) {
				const double up		= velocity.v[ j + 2 ];
				velocity.v[ j + 2 ] = velocity.v[ j ];
				velocity.v[ j ]		= up;
			}
		}
		if ( spawnFlags.Find( "absoluteAccel" ) >= 0 ) {
			for ( int j = 0; j < 6; j += 3 ) {
				const double up			= acceleration.v[ j + 2 ];
				acceleration.v[ j + 2 ] = acceleration.v[ j ];
				acceleration.v[ j ]		= up;
			}
		}
		if ( sphere && !radialBurst ) {
			range_t radius;
			if ( !radius.Read( fields, "radius" ) ) {
				return false;
			}
			for ( int i = 0; i < 3; ++i ) {
				origin.v[ i ] -= radius.v[ 1 ];
				origin.v[ i + 3 ] += radius.v[ 1 ];
			}
		}
		if ( !radialBurst && spawnFlags.Find( "orgOnCylinder" ) >= 0 ) {
			range_t radius;
			range_t height;
			if ( !radius.Read( fields, "radius" ) || !height.Read( fields, "height" ) ) {
				return false;
			}
			cylinder = radius.v[ 1 ] > 0;
			origin.v[ 0 ] -= height.v[ 1 ];
			origin.v[ 3 ] += height.v[ 1 ];
			for ( int i = 1; i < 3; ++i ) {
				origin.v[ i ] -= radius.v[ 1 ];
				origin.v[ i + 3 ] += radius.v[ 1 ];
			}
		}
	}
	if ( environment ) {
		// CFxScheduler rotates the authored acceleration before adding
		// gravity in world Z. A wall jet can point in any direction.
		motion += "ravenGravity " + gravity.Format( ) + "\n";
	} else if ( !clash && !movement ) {
		acceleration.v[ 2 ] += gravity.v[ 0 ];
		acceleration.v[ 5 ] += gravity.v[ 1 ];
	}
	// FxScheduler distributes this burst by count, not count - 1. Each
	// start is truncated to milliseconds before it enters the effect queue.
	int copies = 1;
	if ( animationPulse ) {
		if ( ( movement ? spawnFlags.Find( "evenDistribution" ) < 0 : spawnFlags.Icmp( "evenDistribution" ) != 0 ) ||
			 shaders.Num( ) != 1 || count.v[ 0 ] != count.v[ 1 ] || count.v[ 0 ] < 1 || count.v[ 0 ] > 64 ||
			 count.v[ 0 ] != static_cast<int>( count.v[ 0 ] ) || delay.v[ 0 ] != 0 ) {
			return false;
		}
		copies		 = static_cast<int>( count.v[ 0 ] );
		count.v[ 0 ] = count.v[ 1 ] = 1;
	}
	if ( flame ) {
		if ( !sprite || shaders.Num( ) > 4 || spawnFlags.Find( "evenDistribution", false ) < 0 ||
			 idStr( fields.GetString( "flags" ) ).Find( "usePhysics", false ) < 0 ) {
			return false;
		}
		range_t bounce;
		if ( !bounce.Read( fields, "bounce" ) ) {
			return false;
		}
		motion += "ravenAcademyProbe impact { bounce " + bounce.Format( ) + " }\n";
	}
	// Fire wall chooses one shader for each birth in a single burst.
	// Dividing the count by the image count changes both the rounding
	// and the timing, and forces every shader to appear.
	const bool sampleMaterial = flame || flight || environment;
	if ( sampleMaterial ) {
		if ( shaders.Num( ) > 4 || ( flight && !materialRoot ) ) {
			return false;
		}
		for ( int i = 1; i < shaders.Num( ); ++i ) {
			idStr choice = media[ shaders[ i ] ].shader;
			choice.StripPath( );
			motion += va( "ravenMaterial \"%s/%s\"\n", flight ? materialRoot : "jk3/env", choice.c_str( ) );
		}
	}
	const int groups = sampleMaterial ? 1 : shaders.Num( );
	for ( int part = 0; part < copies * groups; ++part ) {
		const int	   i		= part % shaders.Num( );
		const image_t &image	= media[ shaders[ i ] ];
		idStr		   material = image.shader;
		material.StripPath( );
		const double duration = interval ? interval * 0.001 : 0.2;
		if ( radialBurst || clash || flame || flight || exhaust ) {
			const bool	 even  = spawnFlags.Find( "evenDistribution", false ) >= 0;
			const double start = even ? 0 : delay.v[ 0 ] * 0.001;
			const double span  = ( delay.v[ 1 ] - delay.v[ 0 ] ) * 0.001;
			output += va( "spawner \"%s_%d_%d\" { %s start %g,%g ", name, index, part,
						  even ? "ravenEvenBurst" : "ravenBurst", start, start );
			if ( span > 0 ) {
				output += va( "duration %g,%g ", span, span );
			}
			if ( !movement || !idStr::Icmp( movement, "jk3" ) ) {
				output += "ravenAcademyCount ";
			}
			// CG_VehicleEffects requests relative fighter exhaust. Schedule
			// even zero-delay births on the bolt and follow it for their lifetime.
			if ( exhaust ) {
				output += "ravenBolt locked ";
			}
			output += quadPlacement + "count ";
		} else if ( pulse ) {
			range_t start = delay;
			if ( animationPulse ) {
				start.v[ 0 ] = start.v[ 1 ] = static_cast<int>( part * ( delay.v[ 1 ] / copies ) );
			}
			output += va( "spawner \"%s_%d_%d\" { start ", name, index, part ) + start.Format( 1000 ) + " count ";
		} else {
			output += va( "emitter \"%s_%d_%d\" { duration %g,%g count ", name, index, i, duration, duration );
		}
		output += count.Format( groups );
		if ( boltedBeam ) {
			output += " locked";
		}
		output += ( electricity ? "\nelectricity { intensity 1,1 jitterRate 60 jitterSize 3,7,7 duration "
					: tail		? "\nline { duration "
					: oriented	? "\noriented { duration "
								: "\nsprite { duration " ) +
				  life.Format( 1000 );
		if ( clash || movement ) {
			// FX gravity is absolute world Z, independent of the bolt basis.
			output += va( " gravity %g,%g", -gravity.v[ 1 ], -gravity.v[ 0 ] );
			if ( tail && !fields.FindKey( "origin2" ) ) {
				output += " generatedLine";
			}
			if ( cylinder && spawnFlags.Find( "axisFromSphere" ) >= 0 ) {
				output += " generatedNormal";
			}
		}
		const bool sandDive = movement && !idStr::Icmp( name, "sand_dive" );
		if ( ( boltPulse || sandDive ) && idStr( fields.GetString( "flags" ) ).Find( "usePhysics", false ) >= 0 ) {
			range_t bounce;
			if ( !bounce.Read( fields, "bounce" ) ) {
				return false;
			}
			if ( sandDive ) {
				output += " ravenImpact";
			}
			output += " impact { bounce " + bounce.Format( ) + " }";
		}
		output += ( !oriented || movement ) &&
						  ( idStr( image.source ).Find( ".tga" ) >= 0 ||
							( movement && idStr( image.source ).Find( ".png" ) >= 0 ) ) &&
						  ( !burst || material != "burst" )
					  ? "  material "
					  : " blend add material ";
		output += materialRoot ? va( "\"%s/", materialRoot )
				  : movement   ? va( "\"%s/movement/", movement )
				  : burst	   ? "\"jk3/ships/"
							   : "\"jk3/env/";
		output += material + "\"\n" + motion + "start { position { ";
		output += cylinder ? "cylinder " : sphere && !radialBurst ? "sphere " : "box ";
		output += origin.Format( ) + " } velocity { box " + velocity.Format( );
		output += " } acceleration { box " + acceleration.Format( );
		if ( oriented ) {
			if ( muzzle ) {
				// Academy MP keeps origin2 as local angular offsets on the
				// weapon bolt. Texture spin has its own independent channel.
				range_t angles;
				if ( !angles.Read( fields, "origin2", 6 ) ) {
					return false;
				}
				output += " } angle { box " + angles.Format( 360 );
			}
			output += va( " } direction { point 1,0,0 } rotate { box 0,0,%g,0,0,%g", rotation.v[ 0 ] / 360.0,
						  rotation.v[ 1 ] / 360.0 );
		} else if ( !tail ) {
			output += " } rotate { box " + rotation.Format( 360 );
		}
		output += flame || environment ? " } size { line " : " } size { box ";
		output +=
			size.Format( 1, !tail ) + " } tint { box " + tint.Format( ) + " } fade { box " + fade.Format( ) + " }";
		if ( contactLine ) {
			output += " length { box " + endpoint.Format( ) + " }";
		} else if ( tail ) {
			output += va( " length { box %g,0,0,%g,0,0 }", length.v[ 0 ], length.v[ 1 ] );
		}
		output += " }\nmotion { size { envelope linear } fade { envelope " + fadeEnvelope + " }";
		if ( tail ) {
			output += " length { envelope linear }";
		}
		if ( tintChange ) {
			output += " tint { envelope linear }";
		}
		output += flame || environment ? "\n}\nend { size { line " : "\n}\nend { size { box ";
		output += end.Format( 1, !tail ) + " } fade { box " + finalFade.Format( ) + " }";
		if ( contactLine ) {
			output += " length { box " + endpoint.Format( ) + " }";
		} else if ( tail ) {
			output += va( " length { box %g,0,0,%g,0,0 }", finalLength.v[ 0 ], finalLength.v[ 1 ] );
		}
		if ( tintChange ) {
			output += " tint { box " + finalTint.Format( ) + " }";
		}
		output += " }\n}\n}\n";
	}
	return true;
}

#include "Q3ConcussionBeam.inl"
#include "Q3Disintegration.inl"

static bool ClashRunner( idLexer &lex, idDict &parameters, idStr &samples ) {
	if ( !lex.ExpectTokenString( "FxRunner" ) || !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	idToken token;
	while ( lex.ReadToken( &token ) && token != "playfx" ) {
		if ( token != "delay" && token != "origin" && token != "count" ) {
			return false;
		}
		idStr value;
		lex.ReadRestOfLine( value );
		value.StripTrailingWhitespace( );
		parameters.Set( token == "origin" ? "runnerOffset" : token == "count" ? "runners" : "delay", value );
	}
	range_t count;
	range_t delay;
	if ( !parameters.FindKey( "runnerOffset" ) ||
		 parameters.GetVector( "runnerOffset" ) != parameters.GetVector( "offset" ) ||
		 !count.Read( parameters, "runners" ) || count.v[ 0 ] < 1 || count.v[ 1 ] > 8 ||
		 !delay.Read( parameters, "delay" ) || delay.v[ 0 ] < 0 || delay.v[ 1 ] > 1000 ||
		 !lex.ExpectTokenString( "[" ) || !lex.ExpectTokenString( "volumetric/smoke" ) ||
		 !lex.ExpectTokenString( "]" ) || !lex.ExpectTokenString( "}" ) || !lex.ExpectTokenString( "Sound" ) ||
		 !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "sounds" ) || !lex.ExpectTokenString( "[" ) ) {
		return false;
	}
	for ( int i = 1; i <= 3; ++i ) {
		if ( !lex.ExpectTokenString( va( "sound/weapons/saber/saberhitwall%d.mp3", i ) ) ) {
			return false;
		}
		samples += va( "sound/jk3/weapons/saber/saberhitwall%d.wav\n", i );
	}
	parameters.Delete( "runnerOffset" );
	return lex.ExpectTokenString( "]" ) && lex.ExpectTokenString( "}" ) && !lex.ReadToken( &token ) && !lex.HadError( );
}

static bool BladeClash( assetSet_t &assets, idStr &materials ) {
	idDict		 parameters;
	idStr		 samples;
	idList<byte> source;
	idList<byte> child;
	const char	*path  = "effects/saber/saber_clash.efx";
	const char	*smoke = "effects/volumetric/smoke.efx";
	if ( !Source( assets, path, source ) || !Source( assets, smoke, child ) ) {
		return false;
	}
	idLexer root( reinterpret_cast<const char *>( source.Ptr( ) ), source.Num( ) - 1, path, lexerFlags );
	idLexer nested( reinterpret_cast<const char *>( child.Ptr( ) ), child.Num( ) - 1, smoke, lexerFlags );
	if ( !root.ExpectTokenString( "repeatDelay" ) || root.ParseInt( ) <= 0 ) {
		return false;
	}
	const char *names[] = { "radial", "tail", "puff", "smoke" };
	for ( int i = 0; i < 4; ++i ) {
		idLexer	   &lex	 = i == 3 ? nested : root;
		const idStr file = idStr( "effects/jk3/saber/clash_" ) + names[ i ];
		idStr		out	 = "effect " + file + "\n{\nsize 512\n";
		if ( !lex.ExpectTokenString( i < 2 ? "Tail" : "Particle" ) ||
			 !Particle( lex, names[ i ], i, out, 0, i < 2, images, sizeof( images ) / sizeof( images[ 0 ] ), false,
						&materials, false, false, &parameters ) ||
			 lex.HadError( ) || !WriteText( file + ".fx", out + "}\n" ) ) {
			return false;
		}
	}
	idToken tail;
	if ( !ClashRunner( root, parameters, samples ) || nested.ReadToken( &tail ) || nested.HadError( ) ) {
		return false;
	}
	idStr declaration = "entityDef jk3/animation/blade_clash\n{\n";
	for ( int i = 0; i < parameters.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = parameters.GetKeyVal( i );
		declaration += va( "\"%s\" \"%s\"\n", entry->GetKey( ).c_str( ), entry->GetValue( ).c_str( ) );
	}
	return WriteText( "def/jk3_blade_clash.def", declaration + "}\n" ) &&
		   WriteText( "effects/jk3/saber/clash_sound.fx",
					  "effect effects/jk3/saber/clash_sound\n{\n"
					  "sound \"clash\" { ravenBurst soundShader \"jk3/saber/clash\" }\n}\n" ) &&
		   WriteText( "sound/jk3_clash.sndshd",
					  "jk3/saber/clash\n{\n" + RavenSoundRange( true, false ) + samples + "}\n" );
}

bool Environment( assetSet_t &assets ) {
	idStr materials;
	for ( const image_t &image : images ) {
		idStr material = image.shader;
		material.StripPath( );
		idStr leaf = image.source;
		leaf.StripPath( );
		idStr path = "textures/jk3/env/" + leaf;
		if ( !CampaignImage( assets, image.source, path ) ) {
			return false;
		}
		materials += "jk3/env/" + material + "\n{\ntranslucent\nnoShadows\ntwoSided\n{\nblend ";
		materials += leaf.Find( ".tga" ) >= 0 && material != "gcircle" ? "blend" : "add";
		materials += "\nmap " + path + "\nclamp\nvertexColor\n}\n}\n";
	}
	const char *effects[] = { "scepter/beam",	"howler/sonic",			  "fire_wall",
							  "waterfall_mist", "waterfall_splash",		  "boba/fthrw",
							  "boba/jetsp",		"rockettrooper/flamenew", "force/pushblur" };
	for ( const char *name : effects ) {
		idList<byte> data;
		idStr		 leaf = name;
		leaf.StripPath( );
		const bool	attached = leaf != name;
		const idStr path	 = va( attached ? "effects/%s.efx" : "effects/env/%s.efx", name );
		if ( !Source( assets, path, data ) ) {
			return false;
		}
		idLexer lex( ( const char * )data.Ptr( ), data.Num( ) - 1, path, lexerFlags );
		idStr	output = va( "effect effects/jk3/%s\n{\nsize 512\n", name );
		idToken token;
		int		index	 = 0;
		int		interval = 0;
		while ( lex.ReadToken( &token ) ) {
			if ( attached && !token.Icmp( "repeatDelay" ) && !index ) {
				interval = lex.ParseInt( );
				if ( interval <= 0 ) {
					return false;
				}
				continue;
			}
			const bool beam = !idStr::Cmp( name, "scepter/beam" );
			const bool animationPulse = !idStr::Cmp( name, "force/pushblur" );
			const bool tail			  = ( attached && !token.Icmp( "Tail" ) ) || ( beam && !token.Icmp( "Line" ) );
			if ( ( !tail && token.Icmp( "Particle" ) && token.Icmp( "OrientedParticle" ) ) ||
				 !Particle( lex, leaf, index, output, interval, tail, images, sizeof( images ) / sizeof( images[ 0 ] ),
							false, NULL, beam, animationPulse, NULL, NULL, NULL, !token.Icmp( "OrientedParticle" ),
							false, false, attached ? spriteRotation_t::NATIVE : spriteRotation_t::ACADEMY_SP, false,
							false, vehicleParticle_t::NONE,
							attached ? pulseSource_t::DEFAULT : pulseSource_t::ENVIRONMENT ) ) {
				common->Warning( "jkxQ3Convert: bad particle %s line %d", name, lex.GetLineNum( ) );
				return false;
			}
			++index;
		}
		if ( lex.HadError( ) || ( attached ? !interval || !index : index != ( leaf == "waterfall_mist" ? 1 : 2 ) ) ||
			 !WriteText( va( "effects/jk3/%s.fx", name ), output + "}\n" ) ) {
			return false;
		}
	}
	idStr dust;
	idStr rocks;
	if ( !BobaDustGraph( assets, dust ) || !BindCampaignSound( assets, "sound/effects/fallingrocks.mp3", rocks ) ) {
		return false;
	}
	idStr sounds = "sound/jk3/boba_dust\n{\n" + rocks + "\n}\n";
	for ( int i = 1; i <= 4; ++i ) {
		idStr step;
		if ( !BindCampaignSound( assets, va( "sound/player/footsteps/boot%d.mp3", i ), step ) ) {
			return false;
		}
		sounds += va( "sound/jk3/boba_boot%d\n{\n%s\n}\n", i, step.c_str( ) );
	}
	return WriteText( "sound/jk3_boba_dust.sndshd", sounds ) && WriteText( "effects/jk3/chunks/dustfall.fx", dust ) &&
		   BladeClash( assets, materials ) && WriteText( "materials/jk3/env.mtr", materials );
}

struct caption_t {
	const char *table;
	const char *ref;
};

#define YAVIN_CAPTION( table, ref ) { table, ref },
const caption_t captions[] = {
#include "Q3AcademyCaptions.inc"
};
#undef YAVIN_CAPTION

// Published localization IDs are stable even if the installation order changes.
static const struct captionRange_t {
	const char *table;
	int			first;
} captionRanges[] = { { "academy1", 91101000 } };

const char *languages[] = { "english", "french", "german", "spanish" };

bool NextLine( const char *&cursor, idStr &line ) {
	if ( !*cursor ) {
		return false;
	}
	const char *start = cursor;
	while ( *cursor && *cursor != '\n' && *cursor != '\r' ) {
		++cursor;
	}
	line.Clear( );
	line.Append( start, int( cursor - start ) );
	while ( *cursor == '\r' || *cursor == '\n' ) {
		++cursor;
	}
	return true;
}

// The retail .str files contain literal embedded quotes. Preserve everything
// between the first and last quote of each LANG line.
bool StringTable( assetSet_t &assets, const char *language, const char *table, idDict &values,
				  const char *const *requested = NULL, int count = 0 ) {
	idList<byte> bytes;
	if ( !Source( assets, va( "strings/%s/%s.str", language, table ), bytes ) ) {
		return false;
	}
	idStr		converted;
	const char *cursor = ( const char * )bytes.Ptr( );
	// Keep the exact punctuation of the source strings. LangDict's runtime
	// legacy font conversion folds typographic characters to ASCII.
	if ( !LangDict_IsUtf8( cursor, bytes.Num( ) - 1 ) ) {
		const unsigned short punctuation[] = { 0x20AC, 0x0000, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
											   0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x0000, 0x017D, 0x0000,
											   0x0000, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
											   0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x0000, 0x017E, 0x0178 };
		for ( int i = 0; i < bytes.Num( ) - 1; ++i ) {
			const byte		   b  = bytes[ i ];
			const unsigned int cp = b >= 128 && b < 160 ? punctuation[ b - 128 ] : b;
			if ( !cp ) {
				return false;
			}
			char encoded[ UTF8_MAX_BYTES ];
			converted.Append( encoded, LangDict_EncodeUtf8( cp, encoded ) );
		}
		cursor = converted.c_str( );
	}
	idStr		line;
	idStr		ref;
	idStr		english;
	const idStr want = va( "LANG_%s", language );
	values.Clear( );
	while ( NextLine( cursor, line ) ) {
		const int split = line.Find( ' ' );
		const int tab	= line.Find( '\t' );
		const int n		= split < 0 || ( tab >= 0 && tab < split ) ? tab : split;
		if ( n <= 0 ) {
			continue;
		}
		const idStr key = line.Left( n );
		if ( key == "REFERENCE" ) {
			idLexer lex( line.c_str( ), line.Length( ), table, lexerFlags | LEXFL_ONLYSTRINGS );
			idToken token;
			if ( !lex.ReadToken( &token ) || !lex.ReadToken( &token ) ) {
				return false;
			}
			ref = token;
			// MENUS contains both NEW and NEW MISSION_DESC. The rest of
			// the reference line belongs to the key, not to the next value.
			if ( requested && !idStr::Icmp( table, "menus" ) ) {
				while ( lex.ReadToken( &token ) ) {
					ref += " ";
					ref += token;
				}
			}
			const idStr reference = ref;
			// MENUS contains duplicate unrelated references. Keep duplicate detection for all consumed keys.
			if ( requested ) {
				ref.Clear( );
				for ( int i = 0; i < count; ++i ) {
					if ( !reference.Icmp( requested[ i ] ) ) {
						ref = reference;
						break;
					}
				}
			}
			english.Clear( );
		} else if ( !ref.IsEmpty( ) && ( key == "LANG_ENGLISH" || !key.Icmp( want ) ) ) {
			const int first = line.Find( '"' );
			int		  last	= line.Last( '"' );
			// Some Siege descriptions continue after a bare CR and an escaped
			// newline. Keep the next reference or language outside the string.
			while ( first >= 0 && last == first && !idStr::Icmp( table, "siege" ) &&
					!idStr::Cmpn( cursor, "\\n", 2 ) ) {
				idStr more;
				if ( !NextLine( cursor, more ) ) {
					return false;
				}
				line += " ";
				line += more.c_str( ) + 2;
				last = line.Last( '"' );
			}
			if ( first < 0 || last <= first ) {
				return false;
			}
			idStr value = line.Mid( first + 1, last - first - 1 );
			if ( key == "LANG_ENGLISH" ) {
				english = value;
			}
			if ( !key.Icmp( want ) ) {
				if ( values.FindKey( ref ) ) {
					return false;
				}
				values.Set( ref, !value.Icmp( "#same" ) ? english.c_str( ) : value.c_str( ) );
			}
		}
	}
	return values.GetNumKeyVals( ) != 0;
}

bool AddString( idStr &output, int slot, idStr value ) {
	idStr check = value;
	check.StripTrailingWhitespace( );
	if ( check.IsEmpty( ) ) {
		return false;
	}
	value.Replace( "\\", "\\\\" );
	value.Replace( "\"", "\\\"" );
	value.Replace( "\t", "\\t" );
	value.Replace( "\r\n", "\n" );
	value.Replace( "\r", "\n" );
	value.Replace( "\n", "\\n" );
	output += va( "\"#str_%d\" \"%s\"\n", slot, value.c_str( ) );
	return true;
}

#include "Q3Selection.inl"

// CG_DrawInvenSelect resolves SP_INGAME_<classname>. Keep the MP additions
// separate so a refresh doesn't republish the campaign layout or its icons.
static bool HoldableLabels( assetSet_t &assets ) {
	static const char *const keys[]		 = { "ITEM_SHIELD", "ITEM_MEDPAC_BIG", "ITEM_EWEB_HOLDABLE", "ITEM_CLOAK",
											 "ITEM_MEDPAC" };
	const int				 count		 = sizeof( keys ) / sizeof( keys[ 0 ] );
	const int				 first		 = 91200102;
	idStr					 declaration = "entityDef academy_holdable_labels\n{\n";
	for ( int i = 0; i < count; ++i ) {
		declaration += va( "\"%s\" \"#str_%d\"\n", keys[ i ], first + i );
	}
	for ( const char *language : languages ) {
		idDict values;
		if ( !StringTable( assets, language, "sp_ingame", values, keys, count ) ) {
			return false;
		}
		idStr text = "{\n";
		for ( int i = 0; i < count; ++i ) {
			if ( !AddString( text, first + i, values.GetString( keys[ i ] ) ) ) {
				return false;
			}
		}
		if ( !WriteText( va( "strings/%s_jk3_holdables.lang", language ), text + "}\n" ) ) {
			return false;
		}
	}
	return WriteText( "def/jk3_holdables.def", declaration + "}\n" );
}

bool Presentation( assetSet_t &assets ) {
	if ( !ExportSharedEffectMaterials( assets ) ) {
		return false;
	}
	const char *const optics[] = { "zoomstart", "zoomend" };
	idStr			  cues;
	for ( const char *name : optics ) {
		idStr file;
		if ( !BindCampaignSound( assets, va( "sound/interface/%s.mp3", name ), file ) ) {
			return false;
		}
		cues += va( "jk3/%s\n{\n%s\n}\n", name, file.c_str( ) );
	}
	if ( !WriteText( "sound/jk3_feedback.sndshd", cues ) ) {
		return false;
	}
	idStr declaration = "entityDef jk3_presentation\n{\n";
	for ( const char *language : languages ) {
		idDict values;
		idStr  text = "{\n";
		int	   slot = 91100000;
		idStr  table;
		for ( const caption_t &entry : captions ) {
			if ( table != entry.table ) {
				if ( values.GetNumKeyVals( ) ) {
					return false;
				}
				table = entry.table;
				if ( !StringTable( assets, language, table, values ) ) {
					return false;
				}
			}
			idStr value = values.GetString( entry.ref );
			if ( !values.FindKey( entry.ref ) ) {
				return false;
			}
			values.Delete( entry.ref );
			if ( !AddString( text, slot, value ) ) {
				// German Yavin reuses this Academy2 line with a blank translation.
				idDict fallback;
				if ( idStr::Cmp( entry.ref, "09ROP004_Y1" ) || !StringTable( assets, language, "academy2", fallback ) ||
					 !AddString( text, slot, fallback.GetString( "09ROP004" ) ) ) {
					return false;
				}
			}
			++slot;
		}
		if ( values.GetNumKeyVals( ) || !WriteText( va( "strings/%s_jk3_captions.lang", language ), text + "}\n" ) ) {
			return false;
		}
		text = "{\n";
		for ( int tableIndex = 0; tableIndex < 2; ++tableIndex ) {
			const bool	failure = tableIndex == 1;
			const char *source	= failure ? "sp_ingame" : "objectives";
			if ( !StringTable( assets, language, source, values ) ) {
				return false;
			}
			for ( int i = 0;; ++i ) {
				const char *name = AcademyMissionKey( i, failure );
				if ( !name ) {
					break;
				}
				const int key = AcademyMissionId( name, failure );
				// Academy keeps three Outcast failure cases in CG_MissionFailed
				// without translations in any of its four SP_INGAME tables. Bind
				// them to the local language pack, never to an Outcast install.
				const bool tracked = failure && jkx::InheritedFailureJK3SP( name ) != 0;
				if ( !tracked && !AddString( text, key, values.GetString( name ) ) ) {
					common->Warning( "Missing %s %s entry %s", language, source, name );
					return false;
				}
				if ( !idStr::Icmp( language, "english" ) ) {
					declaration += va( "\"%s_%s\" \"#str_%d\"\n", failure ? "failure" : "objective", name, key );
				}
			}
		}
		static const char *const menu[] = {
			"MISSIONS",		   "FORCE_POWERS",	  "WEAPONS",		   "BACK_CAPS",		 "NEXT",
			"BEGIN_MISSION",   "T1_SOUR_TITLE",	  "T1_SURPRISE_TITLE", "T1_FATAL_TITLE", "T1_DANGER_TITLE",
			"T1_RAIL_TITLE",   "T2_RANCOR_TITLE", "T2_TRIP_TITLE",	   "T2_WEDGE_TITLE", "T2_ROGUE_TITLE",
			"T2_DPRED_TITLE",  "T3_RIFT_TITLE",	  "T3_STAMPEDE_TITLE", "T3_HEVIL_TITLE", "T3_BYSS_TITLE",
			"T3_BOUNTY_TITLE", "FORCE_HEAL",	  "FORCE_MINDTRICK",   "FORCE_PROTECT",	 "FORCE_ABSORB",
			"FORCE_DRAIN",	   "FORCE_GRIP",	  "FORCE_LIGHTNING",   "DARK_RAGE",		 "RETURN_TO_ACADEMY" };
		if ( !StringTable( assets, language, "menus", values, menu, sizeof( menu ) / sizeof( menu[ 0 ] ) ) ) {
			return false;
		}
		int menuId = 91130000;
		for ( const char *name : menu ) {
			if ( !AddString( text, menuId, values.GetString( name ) ) ) {
				common->Warning( "Missing %s campaign menu key %s", language, name );
				return false;
			}
			if ( !idStr::Icmp( language, "english" ) ) {
				declaration += va( "\"menu_%s\" \"#str_%d\"\n", name, menuId );
			}
			++menuId;
		}
		// Briefing references use map identifiers, including T3_STAMP rather
		// than the selection menu's T3_STAMPEDE_TITLE.
		static const char *const briefings[] = {
			"T1_SOUR",	 "T1_SURPRISE", "T1_FATAL", "T1_DANGER", "T1_RAIL",	 "T2_RANCOR", "T2_TRIP",
			"T2_WEDGE",	 "T2_ROGUE",	"T2_DPRED", "T3_RIFT",	 "T3_STAMP", "T3_HEVIL",  "T3_BYSS",
			"T3_BOUNTY", "ACADEMY2",	"ACADEMY4", "ACADEMY6",	 "HOTH2",	 "VJUN1",	  "TASPIR1" };
		if ( !StringTable( assets, language, "briefings", values, briefings,
						   sizeof( briefings ) / sizeof( briefings[ 0 ] ) ) ) {
			return false;
		}
		int briefingId = 91130100;
		for ( const char *name : briefings ) {
			if ( !AddString( text, briefingId, values.GetString( name ) ) ) {
				common->Warning( "Missing %s campaign briefing %s", language, name );
				return false;
			}
			if ( !idStr::Icmp( language, "english" ) ) {
				declaration += va( "\"briefing_%s\" \"#str_%d\"\n", name, briefingId );
			}
			++briefingId;
		}
		// The common door and speeder scripts and the Rosh choice pass package
		// references through cp. Keep the complete authored names for lookup.
		const char *const prompts[]	  = { "DOOR_ELSEWHERE",		  "USE_TURBO", "WRONG_WAY",
										  "LSDS_CHOICE",		  "EXIT_VIEW", "ALONGTIME",
										  "YOU_TOOK_SECURITY_KEY" };
		const int		  promptCount = sizeof( prompts ) / sizeof( prompts[ 0 ] );
		for ( int i = 0; i < promptCount; ++i ) {
			const char *package = i >= 3 ? "SP_INGAME" : "MENUS";
			if ( ( i == 0 || i == 3 ) && !StringTable( assets, language, i == 3 ? "sp_ingame" : "menus", values,
													   prompts + i, i == 3 ? promptCount - i : 3 ) ) {
				return false;
			}
			const int key = 91130200 + i;
			idStr	  prompt = values.GetString( prompts[ i ] );
			if ( !idStr::Cmp( prompts[ i ], "ALONGTIME" ) ) {
				prompt.Replace( "\\n", "\n" );
			}
			if ( !AddString( text, key, prompt ) ) {
				return false;
			}
			if ( !idStr::Icmp( language, "english" ) ) {
				declaration += va( "\"%s_%s\" \"#str_%d\"\n", package, prompts[ i ], key );
			}
		}
		idDict mpPickup;
		if ( StringTable( assets, language, "mp_ingame", mpPickup, pickupTextKeys, 1 ) &&
			 AddString( text, 91130399, mpPickup.GetString( "PICKUPLINE" ) ) && !idStr::Icmp( language, "english" ) ) {
			declaration += "\"pickupMP_PICKUPLINE\" \"#str_91130399\"\n";
		}
		if ( !StringTable( assets, language, "sp_ingame", values, pickupTextKeys, pickupTextCount ) ) {
			return false;
		}
		for ( int i = 0; i < pickupTextCount; ++i ) {
			const int key = 91130300 + i;
			if ( !AddString( text, key, values.GetString( pickupTextKeys[ i ] ) ) ) {
				continue;
			}
			if ( !idStr::Icmp( language, "english" ) ) {
				declaration += va( "\"pickup_%s\" \"#str_%d\"\n", pickupTextKeys[ i ], key );
			}
		}
		if ( !WriteText( va( "strings/%s_jk3_objectives.lang", language ), text + "}\n" ) ) {
			return false;
		}
	}
	return WriteText( "def/jk3_presentation.def", declaration + "}\n" );
}

// Mounted content can take priority over fs_savepath. Link the fresh
// conversion, never a previously published unit containing the same callbacks.
bool ReadGenerated( const idStr &path, idStr &text, bool scratchOnly = false ) {
	if ( path.Find( ".." ) >= 0 || path.Find( ':' ) >= 0 || path.Find( '\\' ) >= 0 ) {
		return false;
	}
	idFile *source = NULL;
	if ( !idFileOverlayScope::ReadGenerated( path, source ) ) {
		source = fileSystem->OpenExplicitFileRead( fileSystem->RelativePathToOSPath( path, "fs_savepath" ) );
		if ( !source && !scratchOnly ) {
			source = fileSystem->OpenFileRead( path, false );
		}
	}
	idFileLocal file( source );
	if ( !source || source->Length( ) <= 0 || source->Length( ) > 64 * 1024 * 1024 ) {
		return false;
	}
	const int	 length = source->Length( );
	idList<char> data;
	data.SetNum( length + 1 );
	if ( source->Read( data.Ptr( ), length ) != length || memchr( data.Ptr( ), 0, length ) ) {
		return false;
	}
	data[ length ] = 0;
	text		   = data.Ptr( );
	text.Replace( "\r\n", "\n" );
	return true;
}

static bool Script( assetSet_t &assets, const idCmdArgs &args ) {
	const idStr stem = args.Argv( 4 );
	idStr		script;
	if ( !idGameDirPolicy::IsPortableSegment( stem ) || args.Argc( ) != 5 ||
		 !ReadGenerated( "maps/jk3/" + stem + ".script", script ) ) {
		return false;
	}
	const char *cursor = script.c_str( );
	idStr		line;
	idStr		output;
	idDict		seen;
	idDict		ceremony;
	int			captionBase = 0;
	for ( const captionRange_t &range : captionRanges ) {
		if ( !stem.Icmp( range.table ) ) {
			captionBase = range.first;
			break;
		}
	}
	if ( captionBase > 0 ) {
		if ( !StringTable( assets, "english", stem, ceremony ) ) {
			return false;
		}
		for ( const char *language : languages ) {
			idDict translations;
			if ( !StringTable( assets, language, stem, translations ) ) {
				return false;
			}
			idStr text = "{\n";
			for ( int i = 0; i < ceremony.GetNumKeyVals( ); ++i ) {
				const char *key = ceremony.GetKeyVal( i )->GetKey( );
				if ( !AddString( text, captionBase + i, translations.GetString( key ) ) ) {
					return false;
				}
			}
			if ( !WriteText( va( "strings/%s_jk3_%s.lang", language, stem.c_str( ) ), text + "}\n" ) ) {
				return false;
			}
		}
	}
	const idStr prefix = "sound/jk3/" + stem + "_cue_";
	while ( NextLine( cursor, line ) ) {
		if ( line.Find( "// ICARUS sample " ) != 0 ) {
			continue;
		}
		line			= line.Mid( 17, line.Length( ) - 17 );
		const int split = line.Find( ' ' );
		if ( split <= prefix.Length( ) || line.Find( prefix ) != 0 ) {
			return false;
		}
		const idStr shader = line.Left( split );
		const idStr ref	   = line.Mid( split + 1, line.Length( ) - split - 1 );
		if ( captionBase > 0 ) {
			const int index = ceremony.FindKeyIndex( ref );
			if ( index < 0 || seen.FindKey( shader ) ) {
				return false;
			}
			seen.Set( shader, "1" );
			output += va( "lipSync %s\n{\ntext \"#str_%d\"\n}\n", shader.c_str( ), captionBase + index );
			continue;
		}
		int slot = 91100000;
		for ( const caption_t &entry : captions ) {
			if ( !ref.Icmp( entry.ref ) ) {
				if ( seen.FindKey( shader ) ) {
					return false;
				}
				seen.Set( shader, "1" );
				output += va( "lipSync %s\n{\ntext \"#str_%d\"\n}\n", shader.c_str( ), slot );
				break;
			}
			++slot;
		}
	}
	return !output.IsEmpty( ) && WriteText( "lipsync/jk3_" + stem + "_captions.lipsync", output );
}

bool ReadLibrary( const idStr &actor, idDict &clips, const idStr &root = "models/jk3/", idDict *frameCounts = NULL,
				  idDict *firstFrames = NULL ) {
	idStr index;
	if ( !ReadGenerated( root + actor + ".q3anims", index ) ) {
		return false;
	}
	index.StripTrailingWhitespace( );
	index.Strip( '"' );
	if ( index.Find( root + "anims/" ) != 0 || index.Find( ".." ) >= 0 ) {
		return false;
	}
	idStr	library;
	idLexer lex( lexerFlags );
	if ( !ReadGenerated( index, library ) || !lex.LoadMemory( library.c_str( ), library.Length( ), index ) ) {
		return false;
	}
	idToken token;
	bool	bindFrames = false;
	while ( lex.ReadToken( &token ) ) {
		if ( token == "source" && frameCounts ) {
			idToken config;
			if ( !lex.ReadTokenOnLine( &config ) ) {
				return false;
			}
			bindFrames = firstFrames || config.Icmp( "models/players/_humanoid/animation.cfg" ) == 0;
		} else if ( token == "clip" ) {
			idToken name;
			idToken path;
			if ( !lex.ReadTokenOnLine( &name ) || !lex.ReadTokenOnLine( &path ) || path.Find( root ) != 0 ||
				 path.Find( ".." ) >= 0 ) {
				return false;
			}
			clips.Set( name, path );
			if ( bindFrames ) {
				const int first = lex.ParseInt( );
				if ( firstFrames ) {
					firstFrames->SetInt( name, first );
				}
				const int count = lex.ParseInt( );
				lex.ParseInt( ); // Loop.
				const int rate = lex.ParseInt( );
				frameCounts->SetInt( name, rate < 0 ? -count : count );
			}
		}
		lex.SkipRestOfLine( );
	}
	return !lex.HadError( ) && clips.GetNumKeyVals( ) != 0;
}

bool BindClip( idStr &output, const char *name, const idStr &path ) {
	if ( path.IsEmpty( ) || fileSystem->ReadFile( path, NULL ) <= 0 ) {
		common->Warning( "jkxQ3Convert: missing %s animation %s", name, path.c_str( ) );
		return false;
	}
	output += va( "anim %s \"%s\"\n", name, path.c_str( ) );
	return true;
}

bool Portraits( bool plan ) {
	idStr		output;
	const char *speakers[] = { "kyle", "luke", "protocol", "wedge" };
	for ( const char *speaker : speakers ) {
		const bool	protocol = !idStr::Cmp( speaker, "protocol" );
		const bool	pilot	 = !idStr::Cmp( speaker, "wedge" );
		const idStr actor	 = idStr( "portrait_" ) + speaker;
		if ( plan ) {
			const idStr folder = va( "models/players/%s/", pilot ? "rebel_pilot" : speaker );
			output +=
				"skeletal-skin " + folder + "model.glm " +
				( protocol ? "models/players/protocol/protocol.gla " : "models/players/_humanoid/_humanoid.gla " ) +
				folder + ( pilot ? "model_default.skin " : "model_menu.skin " ) + actor + " portrait\n";
			continue;
		}
		idDict clips;
		output += "model " + actor + "\n{\nmesh models/jk3/" + actor + ".md5mesh\n";
		if ( !ReadLibrary( actor, clips ) ||
			 !BindClip( output, "talk", clips.GetString( protocol ? "BOTH_TALK1" : "BOTH_STAND1_TALK2" ) ) ) {
			return false;
		}
		output += "}\n";
	}
	return WriteText( plan ? "jobs/portraits.txt" : "def/jk3_portraits.def", output );
}

// The scene catalog is ordered for installation. Shared exports must visit
// participating maps in stable name order regardless of installation order.
static bool SceneInputs( const idStr &selected, idStrList &stems ) {
	for ( int i = 0; i < MapCount( ); ++i ) {
		const mapEntry_t &map = MapEntry( i );
		if ( !idStr::Cmpn( map.id, "jk3/", 4 ) && !idStr::Cmp( map.modes, "sp" ) &&
			 ( selected.IsEmpty( ) ? !idStr::Cmp( map.status, "playable" ) : selected == map.id + 4 ) ) {
			stems.Append( map.id + 4 );
		}
	}
	stems.Sort( );
	return stems.Num( ) > 0;
}

#include "Q3AcademyCast.inl"

// BOTH_CIN identifiers are reused across independent animation banks. Carry
// the selected group through skin conversion, pose binding and event lookup.
struct castLibrary_t {
	idStrList clips;
	idDict	  settings;
	idDict	  model;
	idDict	  roles;
	idDict	  skins;
	bool	  separateScepter = false;
};

// Conversion jobs retain their existing output namespaces. Retail BSP and
// animation assets supply the actual actor, clip and skin dependencies.
struct castExport_t {
	const char *stem;
	const char *clipPrefix;
};

static const castExport_t introExport	  = { sharedCastStem, "cin_" };
static const castExport_t companionExport = { "yavin1b", "y1b_" };

// SP_NPC_Jedi rolls 0..11 in this order, rerolling the player family.
static const int studentCount = int( sizeof( campaignStudentRoles ) / sizeof( campaignStudentRoles[ 0 ] ) );

static idStr StudentProfile( int index ) {
	return campaignStudentRoles[ index ];
}

static void StudentSpawner( idStr &out, const char *prefix ) {
	out += va( "entityDef %sstudent\n{\n\"spawn_variants\" \"%d\"\n", prefix, studentCount );
	for ( int i = 0; i < studentCount; ++i ) {
		out += va( "\"student_type_%d\" \"%s\"\n", i + 1, StudentProfile( i ).c_str( ) );
	}
	out += "}\n";
}

static bool CastAnimations( assetSet_t &assets, const castExport_t &job, bool students, castLibrary_t &scene,
							idStr *jobs = NULL, const char *companion = NULL, const idStrList *shared = NULL );

static bool HumanoidSteps( assetSet_t &assets, const idDict &frames, const idDict &library, idStr &output,
						   int modelStart, const char *eventModel, const castLibrary_t *scene = NULL,
						   const idStrList *arenaPoses = NULL );

static bool BindSpeechPoses( idStr &out, const idDict &library ) {
	const char *faces[] = { "FACE_TALK1", "FACE_TALK2", "FACE_TALK3", "FACE_TALK4", "FACE_DEAD" };
	for ( const char *face : faces ) {
		if ( !BindClip( out, face, library.GetString( face ) ) ) {
			return false;
		}
	}
	return true;
}

// Keep speech poses already bound at the front of a campaign bank.
// Append new clips only after the actor's last animation command so a
// restored channel still selects the same clip by its original index.
static bool BindExpressions( idStr &out, const idDict &library, bool speechBound ) {
	if ( !speechBound && !BindSpeechPoses( out, library ) ) {
		return false;
	}
	const char *expressions[] = { "FACE_ALERT", "FACE_FROWN", "FACE_SMILE", "FACE_TALK0" };
	for ( const char *pose : expressions ) {
		if ( !BindClip( out, pose, library.GetString( pose ) ) ) {
			return false;
		}
	}
	return true;
}

static bool BindWampaVictim( idStr &out, const idDict &library ) {
	const char *const hanging[] = { "BOTH_GRABBED", "BOTH_HANG_IDLE", "BOTH_HANG_ATTACK", "BOTH_HANG_PAIN",
									"BOTH_SWIM_IDLE1" };
	for ( const char *clip : hanging ) {
		if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
			return false;
		}
	}
	return true;
}

static void StudentColorField( const idDict &profile, idStr &out ) {
	if ( const jkx::studentPalette_t *palette = jkx::StudentPaletteJK3SP( profile.GetString( "customRGBA" ) ) ) {
		out += va( "\"customRGBA\" \"%s\"\n", palette->family );
	}
}

// Append after existing aliases to keep the indices in campaign saves.
// Several NPC profiles share a model and scripts can replace the weapon.
static bool BindInfantryPoses( idStr &out, int modelStart, const idDict &library, bool armored ) {
	const char *const poses[] = { "BOTH_STAND3",		"TORSO_WEAPONREADY2", "TORSO_WEAPONIDLE2",
								  "TORSO_WEAPONREADY3", "TORSO_WEAPONIDLE3",  "TORSO_WEAPONIDLE10" };
	if ( !BindJediPoses( out, modelStart, library, poses ) ) {
		return false;
	}
	if ( armored ) {
		// The separate armored rigs already have their own attack bindings.
		return true;
	}
	// BOTH_GUNSIT1 also has a firing alias. The ready loop must never
	// execute its attack frame command.
	if ( library.FindKey( "BOTH_GUNSIT1" ) && !BindClip( out, "dual_ready", library.GetString( "BOTH_GUNSIT1" ) ) ) {
		return false;
	}
	const char *const attacks[][ 2 ] = { { "rifle_attack", "BOTH_ATTACK3" }, { "sniper_attack", "BOTH_ATTACK4" } };
	for ( const char *const( &attack )[ 2 ] : attacks ) {
		if ( library.FindKey( attack[ 1 ] ) ) {
			if ( !BindClip( out, attack[ 0 ], library.GetString( attack[ 1 ] ) ) ) {
				return false;
			}
			out += "{\nframe 2 ai_attack weapon rhand\n}\n";
		}
	}
	return true;
}

bool Actor( assetSet_t &assets, const idStr &role, const idStr &actor, idStr &out, const castLibrary_t *scene = NULL,
			const idDict *gaits = NULL, bool infantry = false, bool armored = false,
			const char *armoredAttack = "BOTH_ATTACK1", const char *eventModel = "", const idDict *student = NULL ) {
	const bool	cinematic = scene != NULL;
	const bool	duelist	  = actor.Find( "duelist_" ) == 0 || role.Find( "duelist_" ) == 0;
	const idStr gait	  = scene ? scene->settings.GetString( "gait" ) : "";
	const bool	family	  = actor.Find( "jedi_" ) == 0;
	const bool	companion = !cinematic && actor == "rosh_penin";
	const char *const settling[] = { "BOTH_DEADFLOP1", "BOTH_DEADFLOP2" };
	const idStr mesh	  = "models/jk3/" + actor + ".md5mesh";
	idDict		library;
	idDict		frames;
	const int	modelStart = out.Length( );
	if ( fileSystem->ReadFile( mesh, NULL ) <= 0 || !ReadLibrary( actor, library, "models/jk3/", &frames ) ) {
		common->Warning( "jkxQ3Convert: missing mesh or clip table for %s", actor.c_str( ) );
		return false;
	}
	out += "model " + role + "_model\n{\nmesh " + mesh + "\n";
	if ( cinematic || ( role != "jaden" && !family ) ) {
		out += "offset ( 0 0 24 )\n";
	}
	idStr model;
	if ( !ReadGenerated( mesh, model ) ) {
		return false;
	}
	const bool hasFace =
		model.Find( "\n\"face\" " ) >= 0 && model.Find( "\n\"jaw\" " ) >= 0 && library.FindKey( "FACE_TALK1" );
	const bool speechBound = cinematic || companion || family;
	if ( ( speechBound || role == "jaden" ) && !hasFace ) {
		common->Warning( "jkxQ3Convert: missing required face bindings on %s", actor.c_str( ) );
		return false;
	}
	if ( armored ) {
		if ( model.Find( "\n\"lower_lumbar\" " ) < 0 || model.Find( "\n\"rhand\" " ) < 0 ) {
			common->Warning( "jkxQ3Convert: incomplete armored bindings on %s", actor.c_str( ) );
			return false;
		}
		// Armored attack bindings do not imply a separate animation rig.
		// Keep Motion on the legs even when the head has its own channel.
		out += hasFace ? "channel torso ( *lower_lumbar -*face )\nchannel legs ( *origin -*lower_lumbar -*face )\n"
						 "channel head ( *face )\n"
					   : "channel torso ( *lower_lumbar )\nchannel legs ( *origin -*lower_lumbar )\n";
	} else if ( hasFace ) {
		out += playerChannels;
		if ( speechBound && !BindSpeechPoses( out, library ) ) {
			return false;
		}
	} else {
		out += "channel torso ( *lower_lumbar *Motion )\nchannel legs ( *origin -*lower_lumbar -*Motion )\n";
	}
	const char *aliases[][ 2 ] = { { "ik_pose", "BOTH_STAND1" }, { "idle", "BOTH_STAND1" },
								   { "walk", "BOTH_WALK1" },	 { "run", "BOTH_RUN1" },
								   { "pain", "BOTH_PAIN1" },	 { "death", "BOTH_DEATH1" } };
	for ( const char *const( &entry )[ 2 ] : aliases ) {
		const idStr alias = entry[ 0 ];
		if ( cinematic && alias == "pain" ) {
			continue;
		}
		idStr path = library.GetString( entry[ 1 ] );
		if ( gaits && gaits->FindKey( alias ) ) {
			path = gaits->GetString( alias );
		} else if ( ( companion || !gait.IsEmpty( ) ) && ( alias == "run" || alias == "walk" ) ) {
			// ICARUS navigation needs root travel even on a cinematic double.
			// These humanoid gaits carry NPC_ParseParms defaults (90 and 300 units/s).
			path = idStr( "models/jk3/" ) + ( companion ? actor : gait ) + "_" + alias + ".md5anim";
		}
		if ( !BindClip( out, alias, path ) ) {
			return false;
		}
	}
	if ( !cinematic && library.FindKey( "BOTH_SONICPAIN_START" ) ) {
		const char *sonic[] = { "BOTH_SONICPAIN_START", "BOTH_SONICPAIN_HOLD" };
		for ( const char *pose : sonic ) {
			if ( !BindClip( out, pose, library.GetString( pose ) ) ) {
				return false;
			}
		}
	}
	if ( infantry && library.FindKey( "BOTH_MELEE1" ) &&
		 !BindClip( out, "BOTH_MELEE1", library.GetString( "BOTH_MELEE1" ) ) ) {
		return false;
	}
	if ( actor == "duelist_jawa" || actor == "duelist_ugnaught" ) {
		const char *poses[] = { "BOTH_COWER1", "BOTH_COWER1_START", "BOTH_COWER1_STOP", "TORSO_SURRENDER_START",
								"TORSO_SURRENDER_STOP" };
		for ( const char *pose : poses ) {
			if ( !BindClip( out, pose, library.GetString( pose ) ) ) {
				return false;
			}
		}
	}
	if ( ( role == "duelist_boba_fett" || role.Find( "duelist_rockettrooper" ) == 0 ) &&
		 !BindClip( out, "BOTH_FORCEJUMP1", library.GetString( "BOTH_FORCEJUMP1" ) ) ) {
		return false;
	}
	if ( role == "duelist_boba_fett" ) {
		const char *reactions[] = { "BOTH_FLIP_F", "BOTH_FLIP_B", "BOTH_FLIP_L", "BOTH_FLIP_R",
									"BOTH_ROLL_F", "BOTH_ROLL_B", "BOTH_ROLL_L", "BOTH_ROLL_R" };
		for ( const char *clip : reactions ) {
			if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
				return false;
			}
		}
	}
	if ( armored ) {
		if ( library.FindKey( "BOTH_KNEELATTACK" ) &&
			 ( !BindClip( out, "BOTH_PAIN1", library.GetString( "BOTH_PAIN1" ) ) ||
			   !BindClip( out, "BOTH_PAIN4", library.GetString( "BOTH_PAIN4" ) ) ) ) {
			return false;
		}
		if ( library.FindKey( "BOTH_KNEELATTACK" ) ) {
			const char *kneeling[] = { "BOTH_STAND_TO_KNEEL", "BOTH_KNEEL_TO_STAND", "BOTH_KNEELATTACK" };
			for ( const char *clip : kneeling ) {
				if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
					return false;
				}
			}
			out += "{\nframe 2 ai_attack weapon rhand\n}\n";
		}
		if ( !BindClip( out, "ranged_attack", library.GetString( armoredAttack ) ) ) {
			return false;
		}
		out += "{\nframe 2 ai_attack weapon rhand\n}\n";
		if ( !HumanoidSteps( assets, frames, library, out, modelStart, eventModel, scene ) ||
			 ( hasFace && !BindExpressions( out, library, speechBound ) ) ||
			 !BindCombatPoses( out, modelStart, library ) ) {
			return false;
		}
		// Armored attack flags can also be used by a regular humanoid.
		// Dedicated hazard and rocket rigs do not have these clips.
		if ( library.FindKey( "BOTH_RELEASED" ) &&
			 ( !BindClip( out, "BOTH_RELEASED", library.GetString( "BOTH_RELEASED" ) ) ||
			   !BindWampaVictim( out, library ) ) ) {
			return false;
		}
		if ( !BindJediPoses( out, modelStart, library, settling ) ||
			 !BindInfantryPoses( out, modelStart, library, true ) ) {
			return false;
		}
		out += "}\n";
		return true;
	}
	if ( cinematic ) {
		for ( int i = 0; i < scene->clips.Num( ); ++i ) {
			const idStr &name = scene->clips[ i ];
			idStr		 path = library.GetString( name );
			if ( name.Find( "BOTH_CIN_" ) == 0 ) {
				path = idStr( "models/jk3/" ) + scene->settings.GetString( "prefix" ) + name + ".md5anim";
				path.ToLower( );
			}
			if ( !BindClip( out, name, path ) ) {
				return false;
			}
		}
		if ( !HumanoidSteps( assets, frames, library, out, modelStart, eventModel, scene ) ||
			 ( hasFace && !BindExpressions( out, library, speechBound ) ) ) {
			return false;
		}
		if ( family ) {
			out += "}\n";
			return true;
		}
		out += "}\nentityDef " + role + "\n{\n\"spawnclass\" \"jkxNPC\"\n\"title\" \"jk3\"\n\"model\" \"" + role +
			   "_model\"\n";
		if ( student ) {
			StudentColorField( *student, out );
		}
		if ( scene->model.FindKey( "npc" ) ) {
			out += va( "\"npc_type\" \"%s\"\n", scene->model.GetString( "npc" ) );
		}
		if ( scene->model.FindKey( "playerModel" ) ) {
			out += va( "\"playerModel\" \"%s\"\n", scene->model.GetString( "playerModel" ) );
		}
		out += "\"health\" \"100\"\n"
			   "\"team\" \"0\"\n"
			   "\"cinematic\" \"1\"\n"
			   "\"actor_fill_material\" \"1\"\n"
			   "\"passive\" \"1\"\n"
			   "\"ignore_enemies\" \"1\"\n"
			   "\"behavior\" \"bs_cinematic\"\n"
			   "\"neverDormant\" \"1\"\n"
			   "\"weapon_none\" \"1\"\n"
			   "\"mins\" \"-16 -16 0\"\n"
			   "\"maxs\" \"16 16 64\"\n"
			   "\"ik_numLegs\" \"0\"\n"
			   "\"cinematic_hand_props\" \"1\"\n"
			   "\"cinematic_hand_left_joint\" \"lhang_tag_bone\"\n"
			   "\"cinematic_hand_left_offset\" \"0 0 0\"\n"
			   "\"cinematic_hand_left_angles\" \"0 -90 0\"\n";
		const bool custom = scene->model.GetBool( "customCharacter" );
		if ( scene->settings.GetBool( "castAAS" ) || ( custom && scene->settings.GetBool( "playerAAS" ) ) ) {
			out += "\"use_aas\" \"aas32\"\n";
		}
		if ( custom ) {
			const idStr rolePrefix = scene->settings.GetString( "rolePrefix" );
			if ( rolePrefix != "cin_" ) {
				out += "\"cinematic_model_prefix\" \"" + rolePrefix + "\"\n";
			}
			out += "\"custom_character\" \"1\"\n\"npc_type\" \"player\"\n\"playerModel\" \"player\"\n"
				   "\"blaster_attachment\" \"academy_pistol_held\"\n";
		}
		if ( scene->model.FindKey( "attachment" ) ) {
			out += va( "\"def_attach_scepter\" \"%s\"\n", scene->model.GetString( "attachment" ) );
		}
		out += "}\n";
		return true;
	}
	// The multiplayer body declarations inherit the player's library. Bind
	// the named torso clips used by PlayerAnimation for both player rigs.
	if ( role == "jaden" || family ) {
		const char *const poses[] = { "BOTH_MELEE1",  "BOTH_MELEE2",		"BOTH_ATTACK2", "BOTH_ATTACK3",
									  "BOTH_ATTACK4", "BOTH_THERMAL_THROW", "BOTH_PAIN2",	"BOTH_PAIN3" };
		for ( const char *name : poses ) {
			if ( !BindClip( out, name, library.GetString( name ) ) ) {
				return false;
			}
		}
	}
	if ( family || role == "jaden" || infantry ) {
		for ( int i = 0; i < library.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = library.GetKeyVal( i );
			const idStr		 &name	= entry->GetKey( );
			if ( ( !name.Icmpn( "BOTH_VS_", 8 ) || !name.Icmpn( "BOTH_VT_", 8 ) ||
				   ( infantry && name == "BOTH_DEATHBACKWARD1" ) ) &&
				 ( name.Find( "_AT" ) < 0 || name.Find( "_TO_" ) >= 0 || name == "BOTH_VS_ATL_G" ||
				   name == "BOTH_VS_ATR_G" ||
				   ( !infantry && ( name == "BOTH_VS_ATF_G" || name == "BOTH_VT_ATF_G" || name == "BOTH_VT_ATL_G" ||
									name == "BOTH_VT_ATR_G" ) ) ) &&
				 !BindClip( out, name, entry->GetValue( ) ) ) {
				return false;
			}
		}
	}
	// Match the Academy saber animation groups by name, never by the numerical GLA index.
	if ( !companion ) {
		for ( int i = 0; i < library.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = library.GetKeyVal( i );
			const idStr		 &name	= entry->GetKey( );
			if ( ( !name.Icmpn( "BOTH_LK_", 8 ) ||
				   ( name.Length( ) > 7 && !name.Icmpn( "BOTH_", 5 ) && strchr( "ABDHKPRSTV", name[ 5 ] ) &&
					 name[ 6 ] >= '1' && name[ 6 ] <= '7' && name[ 7 ] == '_' ) ) &&
				 !BindClip( out, name, entry->GetValue( ) ) ) {
				return false;
			}
		}
		const char *specials[] = { "BOTH_ALORA_SPIN_SLASH",	  "BOTH_ARIAL_LEFT",
								   "BOTH_ARIAL_RIGHT",		  "BOTH_ATTACK_BACK",
								   "BOTH_BF1BREAK",			  "BOTH_BF1LOCK",
								   "BOTH_BF2BREAK",			  "BOTH_BF2LOCK",
								   "BOTH_BUTTERFLY_FL1",	  "BOTH_BUTTERFLY_FR1",
								   "BOTH_BUTTERFLY_LEFT",	  "BOTH_BUTTERFLY_RIGHT",
								   "BOTH_CARTWHEEL_LEFT",	  "BOTH_CARTWHEEL_RIGHT",
								   "BOTH_CCWCIRCLEBREAK",	  "BOTH_CCWCIRCLELOCK",
								   "BOTH_CROUCHATTACKBACK1",  "BOTH_CWCIRCLEBREAK",
								   "BOTH_CWCIRCLELOCK",		  "BOTH_FLIP_ATTACK7",
								   "BOTH_FORCELEAP2_T__B_",	  "BOTH_FORCELONGLEAP_ATTACK",
								   "BOTH_JUMPATTACK6",		  "BOTH_JUMPATTACK7",
								   "BOTH_JUMPFLIPSLASHDOWN1", "BOTH_JUMPFLIPSTABDOWN",
								   "BOTH_LUNGE2_B__T_",		  "BOTH_PULL_IMPALE_STAB",
								   "BOTH_PULL_IMPALE_SWING",  "BOTH_ROLL_STAB",
								   "BOTH_SPINATTACK6",		  "BOTH_SPINATTACK7",
								   "BOTH_STABDOWN",			  "BOTH_STABDOWN_DUAL",
								   "BOTH_STABDOWN_STAFF",	  "BOTH_STAND1",
								   "BOTH_STAND1TO2",		  "BOTH_STAND2TO1",
								   "BOTH_VS_ATL_S",			  "BOTH_VS_ATR_S",
								   "BOTH_VT_ATL_S",			  "BOTH_VT_ATR_S" };
		for ( const char *name : specials ) {
			if ( !BindClip( out, name, library.GetString( name ) ) ) {
				return false;
			}
		}
	}
	// G_Knockdown and PM_GettingUpFromKnockDown share the gameplay humanoid library.
	const char *powers[] = { "BOTH_SABERDUAL_STANCE",
							 "BOTH_SABERSTAFF_STANCE",
							 "BOTH_SABERFAST_STANCE",
							 "BOTH_SABERSLOW_STANCE",
							 "BOTH_STAND2",
							 "BOTH_FORCE_ABSORB",
							 "BOTH_FORCE_PROTECT",
							 "BOTH_FORCE_PROTECT_FAST",
							 "BOTH_FORCE_RAGE",
							 "BOTH_FORCE_DRAIN_START",
							 "BOTH_FORCE_DRAIN_HOLD",
							 "BOTH_FORCE_DRAIN_RELEASE",
							 "BOTH_FORCE_DRAIN_GRAB_START",
							 "BOTH_FORCE_DRAIN_GRAB_HOLD",
							 "BOTH_FORCE_DRAIN_GRAB_END",
							 "BOTH_FORCE_DRAIN_GRABBED" };
	for ( const char *clip : powers ) {
		if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
			return false;
		}
	}
	const char *falls[] = {
		"BOTH_KNOCKDOWN2",	   "BOTH_KNOCKDOWN3",	  "BOTH_KNOCKDOWN4",	  "BOTH_GETUP2",
		"BOTH_GETUP3",		   "BOTH_GETUP4",		  "BOTH_GETUP_CROUCH_B1", "BOTH_GETUP_CROUCH_F1",
		"BOTH_FORCE_GETUP_B1", "BOTH_FORCE_GETUP_B2", "BOTH_FORCE_GETUP_B3",  "BOTH_FORCE_GETUP_B4",
		"BOTH_FORCE_GETUP_B5", "BOTH_FORCE_GETUP_B6", "BOTH_FORCE_GETUP_F1",  "BOTH_FORCE_GETUP_F2" };
	for ( const char *clip : falls ) {
		if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
			return false;
		}
	}
	if ( !cinematic ) {
		const char *victimMoves[] = { "BOTH_PULLED_INAIR_F", "BOTH_PULLED_INAIR_B",	 "BOTH_PLAYER_PA_1",
									  "BOTH_PLAYER_PA_3",	 "BOTH_PLAYER_PA_3_FLY", "BOTH_KNOCKDOWN1",
									  "BOTH_GETUP1",		 "BOTH_KNOCKDOWN5",		 "BOTH_GETUP5",
									  "BOTH_RELEASED" };
		for ( const char *clip : victimMoves ) {
			if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
				return false;
			}
		}
	}
	if ( !cinematic && !family && role != "jaden" ) {
		if ( actor == "academy_reborn" || duelist ) {
			const char *combatMoves[] = { "BOTH_FORCEPUSH",
										  "BOTH_FORCEPULL",
										  "BOTH_RESISTPUSH",
										  "BOTH_FORCEGRIP_HOLD",
										  "BOTH_FORCEGRIP_RELEASE",
										  "BOTH_FORCELIGHTNING",
										  "BOTH_FORCELIGHTNING_START",
										  "BOTH_FORCELIGHTNING_HOLD",
										  "BOTH_FORCELIGHTNING_RELEASE",
										  "BOTH_SABERPULL",
										  "BOTH_WALL_FLIP_LEFT",
										  "BOTH_WALL_FLIP_RIGHT",
										  "BOTH_WALL_RUN_LEFT",
										  "BOTH_WALL_RUN_RIGHT",
										  "BOTH_WALL_RUN_LEFT_STOP",
										  "BOTH_WALL_RUN_RIGHT_STOP",
										  "BOTH_WALL_RUN_LEFT_FLIP",
										  "BOTH_WALL_RUN_RIGHT_FLIP" };
			for ( const char *clip : combatMoves ) {
				if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
					return false;
				}
			}
		}
		if ( duelist ) {
			const char *specials[] = { "BOTH_ALORA_SPIN",
									   "BOTH_ALORA_SPIN_THROW",
									   "BOTH_ALORA_FLIP_1",
									   "BOTH_ALORA_FLIP_2",
									   "BOTH_ALORA_FLIP_3",
									   "BOTH_KYLE_GRAB",
									   "BOTH_FORCEHEAL_START",
									   "BOTH_FORCEHEAL_STOP",
									   "BOTH_FORCE_2HANDEDLIGHTNING_HOLD",
									   "BOTH_KYLE_PA_1",
									   "BOTH_KYLE_PA_3",
									   "BOTH_KYLE_MISS",
									   "BOTH_SCEPTER_START",
									   "BOTH_SCEPTER_HOLD",
									   "BOTH_SCEPTER_STOP",
									   "BOTH_TAVION_SCEPTERGROUND",
									   "BOTH_TAVION_SWORDPOWER",
									   "BOTH_RUN_DUAL" };
			for ( const char *clip : specials ) {
				if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
					return false;
				}
			}
		}
		const char *attacks[] = { "BOTH_TUSKENATTACK1", "BOTH_TUSKENATTACK2", "BOTH_TUSKENATTACK3",
								  "BOTH_TUSKENLUNGE1" };
		for ( const char *attack : attacks ) {
			if ( !BindClip( out, attack, library.GetString( attack ) ) ) {
				return false;
			}
		}
	}
	if ( infantry && library.FindKey( "BOTH_GUNSIT1" ) ) {
		// Academy PM_Weapon selects this short torso clip with two pistols.
		if ( !BindClip( out, "BOTH_GUNSIT1", library.GetString( "BOTH_GUNSIT1" ) ) ) {
			return false;
		}
		out += "{\nframe 2 ai_attack weapon rhand\n}\n";
	}
	if ( companion || infantry ) {
		if ( !BindClip( out, "ranged_attack", library.GetString( "BOTH_ATTACK2" ) ) ) {
			return false;
		}
		out += "{\nframe 2 ai_attack weapon rhand\n}\n";
	}
	if ( companion ) {

		castLibrary_t requested;
		if ( !CastAnimations( assets, companionExport, false, requested, NULL, actor ) ||
			 !BindClip( out, "BOTH_FORCEPULL", "models/jk3/rosh_penin_pull.md5anim" ) ) {
			return false;
		}
		for ( int i = 0; i < requested.clips.Num( ); ++i ) {
			const idStr &name = requested.clips[ i ];
			if ( out.Find( va( "\nanim %s ", name.c_str( ) ), false, modelStart ) >= 0 ) {
				continue;
			}
			idStr path = library.GetString( name );
			if ( name.Find( "BOTH_CIN_" ) == 0 ) {
				path = idStr( "models/jk3/" ) + requested.settings.GetString( "prefix" ) + name + ".md5anim";
				path.ToLower( );
			}
			if ( !BindClip( out, name, path ) ) {
				return false;
			}
		}
	}
	if ( !HumanoidSteps( assets, frames, library, out, modelStart, eventModel, scene ) ||
		 ( hasFace && !BindExpressions( out, library, speechBound ) ) ||
		 !BindCombatPoses( out, modelStart, library ) ) {
		return false;
	}
	// Append after all existing aliases to preserve saved animation indices.
	if ( !cinematic && !BindWampaVictim( out, library ) ) {
		return false;
	}
	if ( !cinematic && ( family || actor == "jaden" ) ) {
		// PM_AdjustAngleForWallRunUp can crest the wall or kick away from it.
		// Only the backward exit asks G_CheckClampUcmd for a camera pullback.
		const char *const wallExits[] = { "BOTH_FORCEWALLRUNFLIP_END", "BOTH_FORCEWALLRUNFLIP_ALT",
										  "BOTH_WALL_FLIP_BACK2" };
		for ( const char *clip : wallExits ) {
			if ( !BindClip( out, clip, library.GetString( clip ) ) ) {
				return false;
			}
		}
	}
	// The arena appearances inherit Jaden. Append the two use poses so
	// existing animation indices in saved campaigns do not move.
	if ( !cinematic && actor == "jaden" &&
		 ( !BindClip( out, "BOTH_BUTTON_HOLD", library.GetString( "BOTH_BUTTON_HOLD" ) ) ||
		   !BindClip( out, "BOTH_CONSOLE1", library.GetString( "BOTH_CONSOLE1" ) ) ) ) {
		return false;
	}
	if ( !cinematic && !family && role != "jaden" &&
		 !BindJediReactions( out, modelStart, library, actor == "academy_reborn" || duelist ) ) {
		return false;
	}
	// Arena appearances inherit Jaden. Append the two settling bases last
	// so saved and replicated animation numbers remain unchanged.
	if ( !BindJediPoses( out, modelStart, library, settling ) ||
		 ( ( infantry || companion ) && !BindInfantryPoses( out, modelStart, library, false ) ) ) {
		return false;
	}
	out += "}\n";
	if ( family ) {
		return true;
	}
	if ( companion ) {
		out += "model academy_pistol_model\n"
			   "{\n"
			   "mesh models/jk3/academy_pistol.md5mesh\n"
			   "}\n"
			   "entityDef academy_pistol_held\n"
			   "{\n"
			   "\"spawnclass\" \"idAnimatedEntity\"\n"
			   "\"model\" \"academy_pistol_model\"\n"
			   "\"weapon_attachment\" \"1\"\n"
			   "\"noclipmodel\" \"1\"\n"
			   "\"remove\" \"1\"\n"
			   "\"joint\" \"rhang_tag_bone\"\n"
			   "\"angles\" \"0 -90 0\"\n"
			   "\"muzzle_attack\" \"bryar\"\n"
			   "}\n"
			   "entityDef rosh_penin_noforce\n"
			   "{\n"
			   "\"inherit\" \"humanoid_death\"\n"
			   "\"spawnclass\" \"jkxNPC\"\n"
			   "\"npc_class\" \"rebel\"\n"
			   "\"voice_profile\" \"rosh\"\n"
			   "\"aim\" \"1\"\n"
			   "\"team\" \"0\"\n"
			   "\"health\" \"100\"\n"
			   "\"force_pull_level\" \"1\"\n"
			   "\"use_aas\" \"aas32\"\n"
			   "\"mins\" \"-16 -16 0\"\n"
			   "\"maxs\" \"16 16 64\"\n"
			   "\"weapon_none\" \"1\"\n"
			   "\"pistol_attachment\" \"academy_pistol_held\"\n"
			   "\"action_rangedAttack\" \"1\"\n"
			   "\"action_rangedAttack_anim\" \"ranged_attack\"\n"
			   "\"action_rangedAttack_overrideLegs\" \"0\"\n"
			   "\"def_attack_bryar\" \"bryar_player_projectile\"\n"
			   "\"snd_footstep\" \"footstep_boot\"\n"
			   "\"dismemberProbHead\" \"0\"\n"
			   "\"dismemberProbArms\" \"0\"\n"
			   "\"dismemberProbHands\" \"0\"\n"
			   "\"dismemberProbWaist\" \"0\"\n"
			   "\"dismemberProbLegs\" \"0\"\n";
	} else if ( actor == "jaden" ) {
		// Non-cheat WP_InitForcePowers gives offense and defense. Yavin's
		// opening script separately teaches saber throw.
		out += "entityDef player_jaden\n"
			   "{\n"
			   "\"inherit\" \"player_humanoid\"\n"
			   "\"snd_saber_slam\" \"sound/jk3/movers/objects/saber_slam.wav\"\n"
			   "\"snd_kick1\" \"sound/jk3/weapons/melee/punch1.wav\"\n"
			   "\"snd_kick2\" \"sound/jk3/weapons/melee/punch2.wav\"\n"
			   "\"snd_kick3\" \"sound/jk3/weapons/melee/punch3.wav\"\n"
			   "\"snd_kick4\" \"sound/jk3/weapons/melee/punch4.wav\"\n"
			   "\"custom_character\" \"1\"\n"
			   "\"weapon_joint\" \"rhang_tag_bone\"\n"
			   "\"weapon_angles\" \"0 -90 0\"\n"
			   "\"def_weapon2\" \"weapon_saber\"\n"
			   "\"weapon_bits\" \"4\"\n"
			   "\"current_weapon\" \"2\"\n"
			   "\"force_jump_level\" \"0\"\n"
			   "\"saber_throw\" \"0\"\n"
			   "\"saber_offense\" \"1\"\n"
			   "\"saber_defense\" \"1\"\n"
			   "\"force_energy\" \"100\"\n";
	} else {
		return true;
	}
	out += "\"model\" \"" + actor + "_model\"\n\"title\" \"jk3\"\n\"terrain_foot_placement\" \"" +
		   ( companion ? "1" : "0" ) + "\"\n\"ik_numLegs\" \"0\"\n\"ragdoll\" \"\"\n}\n";
	return true;
}

static bool StudentRoot( const entityView_t &entities, int index ) {
	const entityString_t *type = entities.LastField( index, "classname" );
	float				  flags;
	bool				  found;
	if ( !type || !entities.Scalar( index, "spawnflags", flags, found ) || !found || flags < 0 || flags > 65535 ) {
		return false;
	}
	const char *role = AcademyCastRole( entities, *type, int( flags ), true );
	return role && !idStr::Cmp( role, "student" );
}

static bool CastRoot( const entityView_t &entities, int index ) {
	return !StudentRoot( entities, index );
}

static bool CastReceiver( const entityView_t &entities, int index ) {
	const entityString_t *type = entities.LastField( index, "classname" );
	// A model-local BOTH_CIN_* is unrelated to the same name on the
	// humanoid bank. BindRigAnimations owns those clips and frame cues.
	if ( type && AcademyCastRig( entities, *type, index ) ) {
		return false;
	}
	float				  flags;
	bool				  found;
	return type && ( entities.Equal( *type, "NPC_Player" ) ||
					 ( entities.Scalar( index, "spawnflags", flags, found ) && found && flags >= 0 && flags <= 65535 &&
					   ( int( flags ) & 32 ) && AcademyCastRole( entities, *type, int( flags ), true, index ) ) );
}

static bool CastAnimations( assetSet_t &assets, const castExport_t &job, bool students, castLibrary_t &scene,
							idStr *jobs, const char *companion, const idStrList *shared ) {
	const idStr	 stem	 = job.stem;
	const idStr	 library = "_humanoid_" + stem;
	const char	*bank	 = library.c_str( );
	const char	*prefix	 = job.clipPrefix;
	const char	*map	 = job.stem;
	idList<byte> bytes;
	bspView_t	 bsp;
	entityView_t entities;
	idStr		 rolePrefix;
	bool		 playerOnly;
	if ( !Source( assets, "maps/" + stem + ".bsp", bytes ) || !bsp.Open( bytes.Ptr( ), bytes.Num( ) - 1 ) ||
		 !entities.Open( bsp ) ||
		 !DiscoverCastBank( assets, stem, entities, rolePrefix, scene.separateScepter, playerOnly, &scene.roles ) ||
		 rolePrefix.IsEmpty( ) ) {
		common->Warning( "jkxQ3Convert: cannot read cinematic cast from %s", map );
		return false;
	}
	const bool splitStudents = rolePrefix == "cin_";
	if ( students && !splitStudents ) {
		return false;
	}
	scene.settings.Set( "bank", bank );
	scene.settings.Set( "prefix", prefix );
	scene.settings.Set( "rolePrefix", rolePrefix );
	assetReference_t events;
	scene.settings.SetBool( "events", assets.Find( "models/players/" + library + "/animevents.cfg", events ) );
	if ( !splitStudents ) {
		if ( scene.roles.GetBool( "rosh" ) || scene.roles.GetBool( "jaden" ) ) {
			scene.settings.Set( "gait", "rosh_penin" );
		}
		scene.settings.SetBool( "castAAS", scene.roles.GetBool( "master" ) || scene.roles.GetBool( "trainer" ) );
		scene.settings.SetBool( "playerAAS", scene.roles.GetBool( "companion" ) || scene.roles.GetBool( "jaden" ) );
		if ( scene.roles.GetBool( "master" ) ) {
			scene.skins.Set( "jedimaster", stem + "_master" );
		}
		if ( scene.roles.GetBool( "trainer" ) ) {
			scene.skins.Set( "jeditrainer", stem + "_trainer" );
		}
		if ( scene.roles.GetBool( "jedi" ) ) {
			scene.skins.Set( "jedi2", stem + "_jedi2" );
		}
		if ( scene.roles.GetBool( "stormtrooper" ) || scene.roles.GetBool( "trooperSkin" ) ) {
			scene.skins.Set( "stormtrooper", idStr( prefix ) + "trooper" );
		}
	}
	idStrList				   &clips = scene.clips;
	const idStr					npc	  = companion ? idStr( "NPC_" ) + companion : "";
	scriptClips_t				scan( assets, true, companion ? npc.c_str( ) : NULL );
	idStrList					requested;
	scriptClips_t::rootFilter_t filter = NULL;
	if ( splitStudents ) {
		filter = students ? StudentRoot : CastRoot;
	}
	// Keep every caller when finding scripted poses. Only humanoid cast
	// receivers can contribute clips to this bank, not creatures or movers.
	const bool ownedReceivers = !splitStudents && !companion && !shared;
	if ( !scan.Discover( map, requested, filter, ownedReceivers ? CastReceiver : NULL ) ||
		 ( !ownedReceivers && !requested.Num( ) ) ) {
		common->Warning( "jkxQ3Convert: missing animation dependencies for %s", map );
		return false;
	}
	idList<byte> configuration;
	if ( !Source( assets, idStr( "models/players/" ) + bank + "/animation.cfg", configuration ) ) {
		common->Warning( "jkxQ3Convert: missing animation bank %s", bank );
		return false;
	}
	// Keep ordinary aliases before cinematic clips, as in the original export.
	idStrList cinema;
	for ( int i = 0; i < requested.Num( ); ++i ) {
		const idStr &name = requested[ i ];
		if ( name.Find( "BOTH_CIN_" ) != 0 ) {
			clips.Append( name );
			continue;
		}
		ravenClip_t clip;
		if ( !ReadRavenClip( configuration.Ptr( ), configuration.Num( ) - 1, name, idMath::INT_MAX, clip ) ) {
			common->Warning( "jkxQ3Convert: %s unavailable in %s", name.c_str( ), bank );
			return false;
		}
		cinema.Append( name );
	}
	clips.Append( cinema );
	if ( jobs ) {
		for ( int i = 0; i < clips.Num( ); ++i ) {
			if ( clips[ i ].Find( "BOTH_CIN_" ) == 0 && ( !shared || shared->FindIndex( clips[ i ] ) < 0 ) ) {
				idStr clipStem = prefix + clips[ i ];
				clipStem.ToLower( );
				*jobs +=
					va( "skeletal-clip models/players/rosh_penin/model.glm models/players/%s/%s.gla %s %s anatomical\n",
						bank, bank, clipStem.c_str( ), clips[ i ].c_str( ) );
			}
		}
	}
	return true;
}

// G_ParseAnimationEvtFile registers extra events against the model, while
// CG_PlayerAnimEvents compares modelOnly to NPC_type. A skin or mesh match
// alone would give the Tusken sniper the staff wielder's taunt.
static const char *const humanoidEventModels[] = { "stormtrooper", "reborn_new", "tusken", "cultist" };

static const char *AnimationEventModel( const char *npcType, const idStr &model ) {
	for ( const char *name : humanoidEventModels ) {
		if ( !idStr::Icmp( npcType, name ) && !model.Icmp( name ) ) {
			return name;
		}
	}
	return "";
}

// The sound job adds the title directory and the decoded wave extension.
static idStr VoiceSampleStem( const idStr &member ) {
	idStr stem = member.Mid( 6, member.Length( ) - 6 );
	stem.StripFileExtension( );
	stem.ToLower( );
	return stem;
}

static bool MechanicalCues( assetSet_t &assets, const idStr &model, const idDict &counts, const idDict &first,
							idDict &commands );
static bool BindRigAnimations( assetSet_t &assets, const char *model, const idStr &mesh, const char *idle, bool outcast,
							   idDict &seen, idStr &output, bool cinematic = false );
#include "Q3Duelists.inl"
#include "Q3Vehicles.inl"

bool SkinJob( assetSet_t &assets, const idList<assetReference_t> &sources, const char *role, const char *actor,
			  idStr &jobs ) {
	for ( int i = 0; i < sources.Num( ); ++i ) {
		idList<byte> bytes;
		if ( !Source( assets, sources[ i ].name, bytes ) ) {
			return false;
		}
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, sources[ i ].name,
					 lexerFlags | LEXFL_ONLYSTRINGS );
		idToken token;
		while ( lex.ReadToken( &token ) ) {
			if ( token.Icmp( role ) || !lex.CheckTokenString( "{" ) ) {
				continue;
			}
			idStr model;
			idStr skin = "model_default";
			while ( lex.ReadToken( &token ) && token != "}" ) {
				const bool player = !token.Icmp( "playerModel" );
				if ( player || !token.Icmp( "customSkin" ) ) {
					idStr value;
					lex.ReadRestOfLine( value );
					const int comment = value.Find( "//" );
					if ( comment >= 0 ) {
						value.CapLength( comment );
					}
					value.StripTrailingWhitespace( );
					value.Strip( '"' );
					if ( value.IsEmpty( ) || value.Find( ' ' ) >= 0 || value.Find( ".." ) >= 0 ) {
						return false;
					}
					if ( player ) {
						model = value;
					} else {
						skin = value;
					}
				}
			}
			if ( model.IsEmpty( ) || token != "}" ) {
				return false;
			}
			idStr directory = "models/players/" + model + "/";
			directory.ToLower( );
			skin.ToLower( );
			if ( skin.Find( "|" ) < 0 && skin.Find( "model_" ) != 0 ) {
				skin = "model_" + skin;
			}
			skin.Replace( "|", ".skin|" + directory );
			jobs += "skeletal-skin " + directory + "model.glm models/players/_humanoid/_humanoid.gla " + directory +
					skin + ".skin " + actor + " actor-fill\n";
			return true;
		}
	}
	common->Warning( "jkxQ3Convert: Academy npc definition missing %s", role );
	return false;
}

struct animationSound_t {
	const char *fireEvent = NULL;
	idStr		clip;
	idStr		sample;
	idStr		shader;
	int			offset;
	int			first;
	int			last;
	bool		upper;
	bool		channelEvent;
	bool		voice;
	bool		weaponChannel;
	bool		distant;
	bool		globalVoice;
};

struct creatureEffects_t {
	const idDict &counts;
	const idDict &first;
	idDict		  frames;
};

static bool ReadAnimationSounds( assetSet_t &assets, const char *path, idList<animationSound_t> &sounds,
								 bool outcast = false, bool arena = false, creatureEffects_t *effects = NULL,
								 bool *includeHumanoid = NULL, bool cinematic = false ) {
	idList<byte> events;
	if ( !Source( assets, path, events ) ) {
		return false;
	}
	const char *cursor = reinterpret_cast<const char *>( events.Ptr( ) );
	idStr		line;
	bool		upper = false;
	while ( NextLine( cursor, line ) ) {
		idLexer lex( line.c_str( ), line.Length( ), path, lexerFlags );
		idToken clip;
		if ( !lex.ReadToken( &clip ) ) {
			continue;
		}
		if ( includeHumanoid && !clip.Icmp( "include" ) ) {
			if ( !lex.ExpectTokenString( "_humanoid" ) ) {
				return false;
			}
			*includeHumanoid = true;
			continue;
		}
		if ( outcast ) {
			// Outcast animsounds.cfg uses bare sound rows inside each channel.
			if ( clip == "UPPERSOUNDS" || clip == "LOWERSOUNDS" ) {
				upper = clip == "UPPERSOUNDS";
				continue;
			}
			if ( clip == "{" || clip == "}" ) {
				continue;
			}
		} else if ( clip == "UPPEREVENTS" || clip == "LOWEREVENTS" ) {
			upper = clip == "UPPEREVENTS";
			continue;
		}
		if ( cinematic && lex.CheckTokenString( "AEV_FIRE" ) ) {
			animationSound_t cue  = { };
			cue.clip			  = clip;
			cue.offset			  = lex.ParseInt( );
			const int alternate	  = lex.ParseInt( );
			const int probability = lex.ParseInt( );
			cue.fireEvent		  = AnimationFireEvent( upper, alternate, probability );
			if ( !cue.fireEvent || cue.offset < 0 || lex.HadError( ) ) {
				common->Warning( "jkxQ3Convert: unsupported cinematic fire in %s: %s", path, line.c_str( ) );
				return false;
			}
			sounds.Append( cue );
			continue;
		}
		if ( effects && lex.CheckTokenString( "AEV_EFFECT" ) ) {
			// Rancor and sand creature author unbolted, guaranteed lower
			// effects. Index independently from sounds on the same pose.
			const int offset = lex.ParseInt( );
			idToken	  graph;
			if ( upper || offset < 0 || offset >= idMath::Abs( effects->counts.GetInt( clip ) ) ||
				 !lex.ReadToken( &graph ) || !lex.ExpectTokenString( "0" ) || !lex.ExpectTokenString( "0" ) ||
				 lex.HadError( ) ||
				 ( graph.Icmp( "env/quake_smaller.efx" ) && graph.Icmp( "env/sand_spray.efx" ) &&
				   graph.Icmp( "env/sand_dive.efx" ) ) ) {
				common->Warning( "jkxQ3Convert: unsupported creature effect in %s: %s", path, line.c_str( ) );
				return false;
			}
			idStr leaf;
			graph.ExtractFileBase( leaf );
			effects->frames.Set( va( "%d", effects->first.GetInt( clip ) + offset ), "fx_" + leaf );
			continue;
		}
		const bool channel = !outcast && lex.CheckTokenString( "AEV_SOUNDCHAN" );
		if ( !outcast && !channel && !lex.CheckTokenString( "AEV_SOUND" ) ) {
			continue;
		}
		animationSound_t cue;
		cue.channelEvent = channel;
		cue.upper  = upper;
		cue.clip   = clip;
		cue.offset = lex.ParseInt( );
		idToken bus;
		idToken name;
		if ( ( channel && !lex.ReadToken( &bus ) ) || !lex.ReadToken( &name ) ) {
			return false;
		}
		// CG_PlayerAnimEventDo resolves * sounds on the speaker at playback.
		cue.voice = name == "*";
		if ( cue.voice && !lex.ReadToken( &name ) ) {
			return false;
		}
		// PM_SetSaberMove has its own swing in addition to the authored cues.
		// Tusken staff swings, in contrast, come solely from these upper frames.
		cue.sample			= name;
		const bool numbered = lex.CheckTokenString( "%" );
		if ( numbered ) {
			idToken suffix;
			if ( !lex.ReadToken( &suffix ) || ( suffix != "d.wav" && suffix != "d.mp3" ) ) {
				return false;
			}
			cue.sample += "%" + idStr( suffix );
		}
		cue.first			  = lex.ParseInt( );
		cue.last			  = lex.ParseInt( );
		const int probability = lex.ParseInt( );
		const bool swing	   = numbered && name == "sound/weapons/saber/saberhup";
		cue.weaponChannel = channel && bus == "CHAN_WEAPON" && upper && !cue.voice;
		cue.distant			   = ( arena || cinematic ) && channel && bus == "CHAN_LESS_ATTEN";
		cue.globalVoice		   = arena && channel && bus == "CHAN_VOICE_GLOBAL";
		const bool announcer   = ( arena || cinematic ) && channel && bus == "CHAN_ANNOUNCER";
		if ( lex.HadError( ) ||
			 ( channel && bus != "CHAN_AUTO" && !cue.weaponChannel && !cue.distant && !cue.globalVoice &&
			   !announcer ) ||
			 ( probability != 0 && ( !cue.voice || probability != 30 ) ) ||
			 ( cue.voice ? cue.sample.Find( "/" ) >= 0 : cue.sample.Find( "sound/" ) != 0 ) ||
			 cue.sample.Find( ".." ) >= 0 || cue.sample.Find( "\\" ) >= 0 ||
			 ( numbered ? cue.first < 1 || cue.last < cue.first || cue.last > ( swing ? 9 : 8 )
						: cue.first != 0 || cue.last != 0 ) ) {
			common->Warning( "jkxQ3Convert: unsupported sound in %s: %s", path, line.c_str( ) );
			return false;
		}
		cue.shader = cue.sample;
		cue.shader.StripFileExtension( );
		cue.shader.Replace( "%d", "" );
		// The same filename pattern has independent fast, medium and strong banks.
		if ( swing ) {
			cue.shader += va( "_%d_%d", cue.first, cue.last );
		}
		if ( cue.voice ) {
			if ( !idGameDirPolicy::IsPortableSegment( cue.shader ) ) {
				return false;
			}
			cue.shader = va( "snd_jk3frame_%d_%s", probability, cue.shader.c_str( ) );
		} else {
			cue.shader = ( outcast ? "jk2/anim/" : "jk3/anim/" ) + cue.shader.Mid( 6, cue.shader.Length( ) - 6 );
		}
		sounds.Append( cue );
	}
	return true;
}

static bool AnimationSample( assetSet_t &assets, const animationSound_t &cue, int number, idStr &source ) {
	source = cue.sample;
	source.Replace( "%d", va( "%d", number ) );
	assetReference_t entry;
	if ( assets.Find( source, entry ) ) {
		return true;
	}
	source.SetFileExtension( source.Right( 4 ) == ".wav" ? ".mp3" : ".wav" );
	return assets.Find( source, entry );
}

// Both SP clients compare absolute GLA frames. An alias such as AT-ST
// WALK1 shares RUN1's sounds even though animsounds.cfg names only RUN1.
static void AppendRigFrames( const idDict &bank, const char *part, int start, int frames, idStr &commands ) {
	for ( int i = 0; i < bank.GetNumKeyVals( ); ++i ) {
		const idKeyValue *cue	 = bank.GetKeyVal( i );
		const int		  offset = atoi( cue->GetKey( ) ) - start;
		if ( offset >= 0 && offset < idMath::Abs( frames ) ) {
			const int frame = frames < 0 ? -frames - offset : offset + 1;
			commands += va( "frame %d %s %s\n", frame, part, cue->GetValue( ).c_str( ) );
		}
	}
}

static void RigFrameCommands( const idDict &counts, const idDict &first, const idDict &upper, const idDict &lower,
							  idDict &commands, const idDict *effects = NULL ) {
	for ( int i = 0; i < counts.GetNumKeyVals( ); ++i ) {
		const idStr &clip = counts.GetKeyVal( i )->GetKey( );
		idStr		 block;
		AppendRigFrames( upper, "sound_upper", first.GetInt( clip ), counts.GetInt( clip ), block );
		AppendRigFrames( lower, "sound_lower", first.GetInt( clip ), counts.GetInt( clip ), block );
		if ( effects ) {
			AppendRigFrames( *effects, "jkxEffectLower", first.GetInt( clip ), counts.GetInt( clip ), block );
		}
		if ( !block.IsEmpty( ) ) {
			commands.Set( clip, "{\n" + block + "}\n" );
		}
	}
}

static bool MechanicalCues( assetSet_t &assets, const idStr &model, const idDict &counts, const idDict &first,
							idDict &commands ) {
	idList<animationSound_t> cues;
	if ( !ReadAnimationSounds( assets, "models/players/" + model + "/animevents.cfg", cues ) ) {
		return false;
	}
	idDict upper;
	idDict lower;
	for ( int i = 0; i < cues.Num( ); ++i ) {
		const animationSound_t &cue = cues[ i ];
		if ( cue.voice || cue.offset < 0 || cue.offset >= idMath::Abs( counts.GetInt( cue.clip ) ) ) {
			common->Warning( "jkxQ3Convert: invalid %s event %s %d", model.c_str( ), cue.clip.c_str( ), cue.offset );
			return false;
		}
		idDict &bank = cue.upper ? upper : lower;
		bank.Set( va( "%d", first.GetInt( cue.clip ) + cue.offset ), cue.shader );
	}
	RigFrameCommands( counts, first, upper, lower, commands );
	return true;
}

static bool BindRigAnimations( assetSet_t &assets, const char *model, const idStr &mesh, const char *idle, bool outcast,
							   idDict &seen, idStr &output, bool cinematic ) {
	const idStr title = outcast ? "jk2" : "jk3";
	const idStr root  = "models/" + title + "/";
	idDict		clips;
	idDict		counts;
	idDict		first;
	const bool	mech	 = outcast && !idStr::Icmp( model, "galak_mech" );
	const bool	protocol = !idStr::Icmp( model, "protocol" );
	if ( !ReadLibrary( mesh, clips, root, &counts, &first ) ||
		 ( idle && !mech && !protocol && !BindClip( output, "idle", clips.GetString( idle ) ) ) ) {
		return false;
	}
	idDict upper;
	idDict lower;
	if ( cinematic || mech || protocol || !idStr::Icmp( model, "atst" ) || !idStr::Icmp( model, "tauntaun" ) ) {
		const idStr				 path = va( "models/players/%s/%s.cfg", model, outcast ? "animsounds" : "animevents" );
		idList<animationSound_t> sounds;
		if ( !ReadAnimationSounds( assets, path, sounds, outcast, false, NULL, NULL, cinematic ) || !sounds.Num( ) ) {
			return false;
		}
		idStr shaders;
		for ( int i = 0; i < sounds.Num( ); ++i ) {
			const animationSound_t &cue = sounds[ i ];
			if ( cue.voice || cue.offset < 0 || cue.offset >= idMath::Abs( counts.GetInt( cue.clip ) ) ) {
				common->Warning( "jkxQ3Convert: invalid rig cue %s %s %d", path.c_str( ), cue.clip.c_str( ),
								 cue.offset );
				return false;
			}
			idDict	   &byFrame = cue.upper ? upper : lower;
			const idStr key		= va( "%d", first.GetInt( cue.clip ) + cue.offset );
			// CG_PlayerAnimSounds stops at the first match. Academy replaces
			// the earlier event of the same type at a shared frame.
			if ( !outcast || !byFrame.FindKey( key ) ) {
				byFrame.Set( key, cue.shader );
			}
			if ( seen.FindKey( cue.shader ) ) {
				continue;
			}
			seen.Set( cue.shader, model );
			shaders += cue.shader + "\n{\n";
			if ( cue.distant ) {
				shaders += "minDistance 160\nmaxDistance 2400\n";
			}
			for ( int n = cue.first; n <= cue.last; ++n ) {
				idStr source;
				idStr sample;
				if ( !AnimationSample( assets, cue, n, source ) || !BindCampaignSound( assets, source, sample ) ) {
					common->Warning( "jkxQ3Convert: missing %s sample %d for %s", cue.sample.c_str( ), n, model );
					return false;
				}
				shaders += sample + "\n";
			}
			shaders += "}\n";
		}
		if ( !shaders.IsEmpty( ) && !WriteText( "sound/" + title + "_" + model + "_frames.sndshd", shaders ) ) {
			return false;
		}
	}

	// Retain the five original aliases in saved animation order. The
	// corrected walking and running clips still sample the same GLA frames.
	const int aliases = mech || protocol ? sizeof( mechAliases ) / sizeof( mechAliases[ 0 ] ) : 0;
	for ( int i = 0; i < aliases + clips.GetNumKeyVals( ); ++i ) {
		const bool	alias	= i < aliases;
		const char *name	= alias ? mechAliases[ i ].clip : clips.GetKeyVal( i - aliases )->GetKey( ).c_str( );
		const char *binding = alias ? mechAliases[ i ].alias : name;
		const idStr path = alias && mech ? va( "models/jk2/galak_mech_%s.md5anim", binding ) : clips.GetString( name );
		if ( !counts.FindKey( name ) || !BindClip( output, binding, path ) ) {
			return false;
		}
		const int start	 = first.GetInt( name );
		const int frames = counts.GetInt( name );
		idStr	  commands;
		AppendRigFrames( upper, "sound_upper", start, frames, commands );
		AppendRigFrames( lower, "sound_lower", start, frames, commands );
		if ( !commands.IsEmpty( ) ) {
			output += "{\n" + commands + "}\n";
		}
	}
	return true;
}

static bool AddModelSounds( assetSet_t &assets, const char *model, idList<animationSound_t> &sounds,
							bool *includeHumanoid = NULL, bool cinematic = false ) {
	const int				 firstModelSound = sounds.Num( );
	idList<animationSound_t> overlay;
	const idStr				 path = va( "models/players/%s/animevents.cfg", model );
	if ( !ReadAnimationSounds( assets, path, overlay, false, false, NULL, includeHumanoid, cinematic ) ) {
		return false;
	}
	for ( int i = 0; i < overlay.Num( ); ++i ) {
		animationSound_t &cue = overlay[ i ];
		if ( cue.fireEvent ) {
			sounds.Append( cue );
			continue;
		}
		// The shipped hand-loss event names bodyfall1/2, absent from Academy.
		// Leave unrelated gestures and the skeleton's own events intact.
		idStr source;
		int	  n = cue.first;
		for ( ; !cue.voice && n <= cue.last; ++n ) {
			if ( !AnimationSample( assets, cue, n, source ) ) {
				idStr stem = cue.sample.Mid( 6, cue.sample.Length( ) - 6 );
				stem.StripFileExtension( );
				stem.Replace( "%d", "" );
				if ( MissingGestureBank( false, model, cue.clip, cue.offset, stem, cue.first, cue.last ) ) {
					common->Printf( "jkxQ3Convert: omitted optional %s %s event, missing %s sample %d\n", path.c_str( ),
									cue.clip.c_str( ), cue.sample.c_str( ), n );
					break;
				}
				common->Warning( "jkxQ3Convert: %s %s event missing %s sample %d", path.c_str( ), cue.clip.c_str( ),
								 cue.sample.c_str( ), n );
				break;
			}
		}
		if ( !cue.voice && n <= cue.last ) {
			continue;
		}
		// The Tusken voice bank already owns this exact group.
		if ( cue.sample == "sound/chars/tusken/misc/anger%d.wav" && cue.first == 1 && cue.last == 3 ) {
			cue.shader = "jk3/npc/tusken/anger";
		}
		// CG_CheckAnimFrameForEventType replaces only events of the same
		// type and model. The armor impact accompanies the skeleton's
		// bodyfall even though both play on CHAN_AUTO.
		int slot = firstModelSound;
		for ( ; slot < sounds.Num( ); ++slot ) {
			const animationSound_t &base = sounds[ slot ];
			if ( !base.fireEvent && base.upper == cue.upper && base.channelEvent == cue.channelEvent &&
				 base.offset == cue.offset && !base.clip.Icmp( cue.clip ) ) {
				break;
			}
		}
		if ( slot < sounds.Num( ) ) {
			sounds[ slot ] = cue;
		} else {
			sounds.Append( cue );
		}
	}
	return true;
}

static bool BindAnimationSounds( assetSet_t &assets, const idDict &frames, const idStr &output, int modelStart,
								 idDict &commands, const char *eventModel, const castLibrary_t *scene,
								 const idStrList *arenaPoses ) {
	idList<animationSound_t> sounds;
	if ( !ReadAnimationSounds( assets, "models/players/_humanoid/animevents.cfg", sounds ) ) {
		return false;
	}
	const int skeleton		  = sounds.Num( );
	bool	  includeHumanoid = !arenaPoses || !*eventModel;
	if ( *eventModel && !AddModelSounds( assets, eventModel, sounds, arenaPoses ? &includeHumanoid : NULL ) ) {
		return false;
	}
	const int	 generic = sounds.Num( );
	idList<byte> configuration;
	const idStr	 prefix = scene ? scene->settings.GetString( "prefix" ) : "";
	if ( scene && scene->settings.GetBool( "events" ) &&
		 output.Find( "\"models/jk3/" + prefix + "both_cin_", false, modelStart ) >= 0 ) {
		const idStr directory = idStr( "models/players/" ) + scene->settings.GetString( "bank" ) + "/";
		if ( !AddModelSounds( assets, scene->settings.GetString( "bank" ), sounds, NULL, true ) ||
			 !Source( assets, directory + "animation.cfg", configuration ) ) {
			return false;
		}
	}
	idDict cinema;
	for ( int i = 0; i <= sounds.Num( ); ++i ) {
		// Keep the published arena pose order even for a standalone event bank.
		// Its animation clips stay addressable without inheriting skeleton audio.
		if ( arenaPoses && i == skeleton ) {
			for ( int j = 0; j < arenaPoses->Num( ); ++j ) {
				const idStr &pose = ( *arenaPoses )[ j ];
				if ( !commands.FindKey( pose ) ) {
					commands.Set( pose, "" );
				}
			}
		}
		if ( i == sounds.Num( ) ) {
			break;
		}
		const animationSound_t &cue		= sounds[ i ];
		if ( !includeHumanoid && i < skeleton ) {
			if ( !commands.FindKey( cue.clip ) ) {
				commands.Set( cue.clip, "" );
			}
			continue;
		}
		int						samples = frames.GetInt( cue.clip );
		if ( i >= generic ) {
			if ( output.Find( va( "\nanim %s \"models/jk3/%s%s.md5anim\"", cue.clip.c_str( ), prefix.c_str( ),
								  cue.clip.c_str( ) ),
							  false, modelStart ) < 0 ) {
				continue;
			}
			if ( !cinema.FindKey( cue.clip ) ) {
				ravenClip_t clip;
				if ( !ReadRavenClip( configuration.Ptr( ), configuration.Num( ) - 1, cue.clip, idMath::INT_MAX,
									 clip ) ) {
					common->Warning( "jkxQ3Convert: missing scene animation %s", cue.clip.c_str( ) );
					return false;
				}
				cinema.SetInt( cue.clip, clip.frameRate < 0 ? -clip.count : clip.count );
			}
			samples = cinema.GetInt( cue.clip );
		}
		const int frame = AnimationCueFrame( samples, cue.offset );
		if ( !frame ) {
			common->Warning( "jkxQ3Convert: invalid %s event frame %d (%d samples)", cue.clip.c_str( ), cue.offset,
							 samples );
			return false;
		}
		if ( cue.fireEvent ) {
			commands.Set( cue.clip,
						  idStr( commands.GetString( cue.clip ) ) + va( "frame %d event %s\n", frame, cue.fireEvent ) );
			continue;
		}
		const char *command = cue.weaponChannel ? "sound_upper_weapon" : cue.upper ? "sound_upper" : "sound_lower";
		commands.Set( cue.clip, idStr( commands.GetString( cue.clip ) ) +
									va( "frame %d %s %s\n", frame, command, cue.shader.c_str( ) ) );
	}
	if ( commands.FindKey( "BOTH_DEATH1" ) ) {
		commands.Set( "death", commands.GetString( "BOTH_DEATH1" ) );
	}
	return true;
}

// Academy's CG_PlayerFootsteps uses the authored side and impact strength, including
// on acrobatics. The same model can expose BOTH_WALK1 and a root-motion walk alias.
static bool HumanoidSteps( assetSet_t &assets, const idDict &frames, const idDict &library, idStr &output,
						   int modelStart, const char *eventModel, const castLibrary_t *scene,
						   const idStrList *arenaPoses ) {
	if ( !frames.GetNumKeyVals( ) ) {
		return true;
	}
	idList<byte> events;
	const char	*path = "models/players/_humanoid/animevents.cfg";
	if ( !Source( assets, path, events ) ) {
		common->Warning( "jkxQ3Convert: missing %s", path );
		return false;
	}
	idDict		steps;
	bool		upper		   = false;
	const char *cursor = reinterpret_cast<const char *>( events.Ptr( ) );
	idStr		line;
	while ( NextLine( cursor, line ) ) {
		idLexer lex( line.c_str( ), line.Length( ), path, lexerFlags );
		idToken clip;
		if ( !lex.ReadToken( &clip ) ) {
			continue;
		}
		if ( clip == "UPPEREVENTS" || clip == "LOWEREVENTS" ) {
			upper = clip == "UPPEREVENTS";
			continue;
		}
		if ( lex.CheckTokenString( "AEV_EFFECT" ) ) {
			const int offset  = lex.ParseInt( );
			const int samples = frames.GetInt( clip );
			idToken	  effect;
			idToken	  bolt;
			if ( !lex.ReadToken( &effect ) || !lex.CheckTokenString( "*" ) || !lex.ReadToken( &bolt ) ||
				 lex.ParseInt( ) != 0 || lex.HadError( ) || !upper || offset < 0 || offset >= idMath::Abs( samples ) ) {
				common->Warning( "jkxQ3Convert: unsupported animation effect in %s: %s", path, line.c_str( ) );
				return false;
			}
			const bool clash = !effect.Icmp( "saber/saber_clash.efx" ) && !bolt.Icmp( "blade1" );
			if ( !clash && ( effect.Icmp( "force/pushblur.efx" ) || bolt.Icmp( "r_hand" ) ) ) {
				common->Warning( "jkxQ3Convert: unknown animation effect in %s: %s", path, line.c_str( ) );
				return false;
			}
			const int frame = samples < 0 ? -samples - offset : offset + 1;
			steps.Set( clip, idStr( steps.GetString( clip ) ) +
								 va( "frame %d event %s\n", frame, clash ? "jkxBladeClash" : "jkxPushBlur" ) );
			continue;
		}
		if ( !lex.CheckTokenString( "AEV_FOOTSTEP" ) ) {
			continue;
		}
		const int frame = lex.ParseInt( );
		idToken	  side;
		if ( !lex.ReadToken( &side ) || lex.ParseInt( ) != 0 || lex.HadError( ) ) {
			common->Warning( "jkxQ3Convert: unsupported footstep in %s: %s", path, line.c_str( ) );
			return false;
		}
		const char *command = NULL;
		if ( side == "footstep_l" ) {
			command = "leftfoot";
		} else if ( side == "footstep_r" ) {
			command = "rightfoot";
		} else if ( side == "footstep_heavy_l" ) {
			command = "event heavyLeftFoot";
		} else if ( side == "footstep_heavy_r" ) {
			command = "event heavyRightFoot";
		}
		const int samples = frames.GetInt( clip );
		const int count	  = idMath::Abs( samples );
		if ( !command || frame < 0 || frame >= count ) {
			common->Warning( "jkxQ3Convert: invalid %s %s frame %d (%d samples) in %s", clip.c_str( ), side.c_str( ),
							 frame, count, path );
			return false;
		}
		const int eventFrame = samples < 0 ? count - frame : frame + 1;
		steps.Set( clip, idStr( steps.GetString( clip ) ) + va( "frame %d %s\n", eventFrame, command ) );
	}
	if ( !steps.FindKey( "BOTH_WALK1" ) || !steps.FindKey( "BOTH_RUN1" ) ) {
		return false;
	}
	steps.Set( "walk", steps.GetString( "BOTH_WALK1" ) );
	steps.Set( "run", steps.GetString( "BOTH_RUN1" ) );
	if ( !BindAnimationSounds( assets, frames, output, modelStart, steps, eventModel, scene, arenaPoses ) ) {
		return false;
	}
	// Some of the Academy gestures carry no frame commands. Bind these
	// directly from the same humanoid library as the audible gestures.
	static const char *const gestures[] = { "BOTH_ENGAGETAUNT",	 "BOTH_BOW",		 "BOTH_MEDITATE",
											"BOTH_MEDITATE_END", "BOTH_STAFF_TAUNT", "BOTH_VICTORY_FAST" };
	for ( const char *clip : gestures ) {
		if ( !steps.FindKey( clip ) && output.Find( va( "\nanim %s ", clip ), false, modelStart ) < 0 &&
			 !BindClip( output, clip, library.GetString( clip ) ) ) {
			return false;
		}
	}
	static const char *const idles[] = { "BOTH_STAND1IDLE1", "BOTH_STAND2IDLE1", "BOTH_STAND2IDLE2",
										 "BOTH_STAND3IDLE1" };
	for ( const char *clip : idles ) {
		if ( !steps.FindKey( clip ) && output.Find( va( "\nanim %s ", clip ), false, modelStart ) < 0 &&
			 !BindClip( output, clip, library.GetString( clip ) ) ) {
			return false;
		}
	}
	for ( int i = 0; i < steps.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = steps.GetKeyVal( i );
		const idStr		 &clip	  = entry->GetKey( );
		const int		  binding = output.Find( va( "\nanim %s ", clip.c_str( ) ), false, modelStart );
		int				  insert  = output.Length( );
		if ( binding >= 0 ) {
			insert = output.Find( "\n", true, binding + 1 ) + 1;
			if ( !insert ) {
				return false;
			}
		} else {
			if ( !BindClip( output, clip, library.GetString( clip ) ) ) {
				return false;
			}
			insert = output.Length( );
		}
		if ( entry->GetValue( ).IsEmpty( ) ) {
			continue;
		}
		if ( insert < output.Length( ) && output[ insert ] == '{' ) {
			output.Insert( entry->GetValue( ), insert + 2 );
		} else {
			output.Insert( "{\n" + entry->GetValue( ) + "\t}\n", insert );
		}
	}
	return true;
}

static bool AnimationSounds( assetSet_t &assets, idStr &jobs ) {
	idList<animationSound_t> sounds;
	idList<assetReference_t> events;
	if ( !ReadAnimationSounds( assets, "models/players/_humanoid/animevents.cfg", sounds ) ||
		 !assets.List( "models/players", ".cfg", events, bspSettings_t( ), true ) ) {
		return false;
	}
	for ( int i = 0; i < events.Num( ); ++i ) {
		idStr path = events[ i ].name;
		path.ToLower( );
		idStr stem = path;
		if ( stem.StripLeadingOnce( "models/players/_humanoid_" ) && stem.StripTrailingOnce( "/animevents.cfg" ) &&
			 idGameDirPolicy::IsPortableSegment( stem ) &&
			 !AddModelSounds( assets, "_humanoid_" + stem, sounds, NULL, true ) ) {
			return false;
		}
	}
	if ( !ReadAnimationSounds( assets, "models/players/assassin_droid/animevents.cfg", sounds ) ||
		 !ReadAnimationSounds( assets, "models/players/saber_droid/animevents.cfg", sounds ) ) {
		return false;
	}
	for ( const char *model : humanoidEventModels ) {
		idList<animationSound_t> overlay;
		if ( !AddModelSounds( assets, model, overlay ) ) {
			return false;
		}
		sounds.Append( overlay );
	}
	idStr  shaders;
	idDict banks;
	for ( int i = 0; i < sounds.Num( ); ++i ) {
		const animationSound_t &cue = sounds[ i ];
		if ( cue.fireEvent || cue.voice || cue.shader.Find( "jk3/npc/" ) == 0 ) {
			continue;
		}
		const idStr				range = va( "%d %d", cue.first, cue.last );
		if ( banks.FindKey( cue.shader ) ) {
			if ( range != banks.GetString( cue.shader ) ) {
				common->Warning( "jkxQ3Convert: conflicting sample ranges for %s", cue.shader.c_str( ) );
				return false;
			}
			continue;
		}
		banks.Set( cue.shader, range );
		shaders += cue.shader + "\n{\nminDistance 40\nmaxDistance 600\n";
		for ( int n = cue.first; n <= cue.last; ++n ) {
			idStr source;
			if ( !AnimationSample( assets, cue, n, source ) ) {
				common->Warning( "jkxQ3Convert: missing %s sample %d for %s", cue.sample.c_str( ), n,
								 cue.clip.c_str( ) );
				return false;
			}
			// Keep the media owner's path even for loose jobs. The impact
			// bank and the step groups already supply these two sets.
			source.ToLower( );
			idStr stem = source.Mid( 6, source.Length( ) - 6 );
			stem.StripFileExtension( );
			if ( source.Find( "sound/weapons/melee/punch" ) != 0 &&
				 source.Find( "sound/player/footsteps/stone_step" ) != 0 ) {
				jobs += "sound " + source + " " + stem + "\n";
			}
			shaders += "sound/jk3/" + stem + ".wav\n";
		}
		shaders += "}\n";
	}
	// FlightSound selects all three ranks. The frame cues above only supply spins 1 and 2.
	jobs += "sound sound/weapons/saber/saberspin3.wav weapons/saber/saberspin3\n";
	// The first sample also has its own authored frame cue.
	for ( int i = 2; i <= 3; ++i ) {
		jobs += va( "sound sound/weapons/saber/saberhitwall%d.mp3 weapons/saber/saberhitwall%d\n", i, i );
	}
	return WriteText( "sound/jk3_anim.sndshd", shaders );
}

static bool FootstepSounds( assetSet_t &assets ) {
	idStr		jobs;
	idStr		shaders;
	const char *groups[] = { "stone_step", "stone_run", "metal_step", "metal_run", "wood_walk",	  "wood_run",
							 "rug_step",   "rug_run",	"water_walk", "water_run", "water_wade_0" };
	for ( const char *group : groups ) {
		shaders += va( "jk3/steps/%s\n{\nminDistance 40\nmaxDistance 600\n", group );
		for ( int i = 1; i <= 4; ++i ) {
			const idStr		 stem	= va( "player/footsteps/%s%d", group, i );
			const idStr		 source = "sound/" + stem + ".mp3";
			assetReference_t entry;
			if ( !assets.Find( source, entry ) ) {
				common->Warning( "jkxQ3Convert: missing %s", source.c_str( ) );
				return false;
			}
			jobs += "sound " + source + " " + stem + "\n";
			shaders += "sound/jk3/" + stem + ".wav\n";
		}
		shaders += "}\n";
	}
	return AnimationSounds( assets, jobs ) && WriteText( "sound/jk3_steps.sndshd", shaders ) &&
		   WriteText( "jobs/voice.txt", jobs );
}

static bool CharacterChoices( assetSet_t &assets, const idStr &model, idStr &output ) {
	// UI_BuildPlayerModel_List exposes only skin parts with a matching
	// portrait. Explicit playerModel requests can still use every skin.
	const idStr				 directory = "models/players/" + model;
	idList<assetReference_t> skins;
	if ( !assets.List( directory, ".skin", skins ) ) {
		return false;
	}
	const char *groups[]	= { "head", "torso", "lower" };
	int			counts[ 3 ] = { };
	for ( int i = 0; i < skins.Num( ); ++i ) {
		idStr part = skins[ i ].name;
		part.StripPath( );
		part.StripFileExtension( );
		part.ToLower( );
		const int group = part.Find( "head_" ) == 0	   ? 0
						  : part.Find( "torso_" ) == 0 ? 1
						  : part.Find( "lower_" ) == 0 ? 2
													   : -1;
		if ( group < 0 || counts[ group ] >= 32 || !idGameDirPolicy::IsPortableSegment( part ) ) {
			continue;
		}
		const idStr		 icon = directory + "/icon_" + part;
		assetReference_t image;
		if ( assets.Find( icon + ".jpg", image ) || assets.Find( icon + ".png", image ) ||
			 assets.Find( icon + ".tga", image ) ) {
			output += va( "\"%s_%d\" \"%s\"\n", groups[ group ], counts[ group ]++, part.c_str( ) );
		}
	}
	return counts[ 0 ] && counts[ 1 ] && counts[ 2 ];
}

static bool Character( assetSet_t &assets, const idStr &model ) {
	if ( model.Find( "jedi_" ) != 0 || !idGameDirPolicy::IsPortableSegment( model ) ) {
		return false;
	}
	const idStr	 dir = "models/players/" + model + "/";
	idList<byte> sounds;
	idList<byte> choices;
	if ( !Source( assets, dir + "sounds.cfg", sounds ) || !Source( assets, dir + "playerchoice.txt", choices ) ) {
		return false;
	}
	idLexer sound( reinterpret_cast<const char *>( sounds.Ptr( ) ), sounds.Num( ) - 1, "sounds.cfg", lexerFlags );
	idToken voice;
	idToken sex;
	if ( !sound.ReadToken( &voice ) || !sound.ReadToken( &sex ) || ( sex != "f" && sex != "m" ) ) {
		return false;
	}

	castLibrary_t opening;
	idStr		  output;
	if ( !CastAnimations( assets, introExport, false, opening ) || !Actor( assets, model, model, output ) ||
		 !Actor( assets, opening.settings.GetString( "rolePrefix" ) + model, model, output, &opening ) ) {
		return false;
	}
	output += "entityDef appearance_" + model + "\n{\n\"voice\" \"" + voice + "\"\n\"sex\" \"" + sex + "\"\n";
	if ( !CharacterChoices( assets, model, output ) ) {
		common->Warning( "jkxQ3Convert: incomplete character menu choices for %s", model.c_str( ) );
		return false;
	}
	idLexer colors( reinterpret_cast<const char *>( choices.Ptr( ) ), choices.Num( ) - 1, "playerchoice.txt",
					lexerFlags );
	idToken name;
	int		count = 0;
	while ( colors.ReadToken( &name ) ) {
		if ( name == "*" && !colors.ExpectTokenString( "white" ) ) {
			return false;
		}
		if ( !colors.ExpectTokenString( "{" ) ) {
			return false;
		}
		idVec3 rgb( -1, -1, -1 );
		while ( !colors.CheckTokenString( "}" ) ) {
			idToken key;
			if ( !colors.ExpectTokenString( "setcvar" ) || !colors.ReadToken( &key ) ) {
				return false;
			}
			const int channel = key == "ui_char_color_red"	   ? 0
								: key == "ui_char_color_green" ? 1
								: key == "ui_char_color_blue"  ? 2
															   : -1;
			if ( channel < 0 ) {
				return false;
			}
			rgb[ channel ] = colors.ParseInt( );
		}
		if ( colors.HadError( ) || rgb.x < 0 || rgb.y < 0 || rgb.z < 0 || rgb.x > 255 || rgb.y > 255 || rgb.z > 255 ) {
			return false;
		}
		output += va( "\"tint_%d\" \"%s\"\n", count++, rgb.ToString( 0 ) );
	}
	output += "}\n";
	// Model slots must be drawable for idDeclSkin remapping. A zero-stage
	// material hides unselected slots without leaving a shadow caster.
	idStr mesh;
	if ( !ReadGenerated( "models/jk3/" + model + ".md5mesh", mesh ) ) {
		return false;
	}
	idLexer		md5( mesh.c_str( ), mesh.Length( ), model, lexerFlags );
	// A Jaden family serves both gameplay and the cinematic stand-in. The
	// selected parts must not remove either equipment socket or the face rig.
	if ( !md5.SkipUntilString( "joints" ) || !md5.ExpectTokenString( "{" ) ) {
		return false;
	}
	idStrList joints;
	idToken	  joint;
	while ( md5.ReadToken( &joint ) && joint != "}" ) {
		joints.Append( joint );
		md5.SkipRestOfLine( );
	}
	const char *const required[] = { "origin",	"Motion", "pelvis", "lower_lumbar",	  "thoracic",	   "cervical",
									 "cranium", "face",	  "jaw",	"rhang_tag_bone", "lhang_tag_bone" };
	for ( const char *name : required ) {
		if ( joints.FindIndex( name ) < 0 ) {
			common->Warning( "jkxQ3Convert: Jaden rig %s lacks %s", model.c_str( ), name );
			return false;
		}
	}
	const idStr prefix	 = "jk3/" + model + "/";
	idStr		slots	 = prefix + "hidden\n{\nnoshadows\n}\n";
	int			surfaces = 0;
	while ( md5.SkipUntilString( "shader" ) ) {
		idToken slot;
		if ( !md5.ReadToken( &slot ) || slot.Find( prefix + "surface_" ) != 0 ) {
			return false;
		}
		slots += slot + "\n{\ndiffusemap _white\n}\n";
		++surfaces;
	}
	if ( !surfaces || !WriteText( "materials/jk3/" + model + "_slots.mtr", slots ) ) {
		return false;
	}
	const idStr path = "def/jk3_character_" + model + ".def";
	if ( !PublishWalkIKDefinition( "q3campaign/" + path, output ) ) {
		return false;
	}
	common->Printf( "jkxQ3Convert: campaign output %s\n", path.c_str( ) );
	return true;
}

#include "Q3Sabers.inl"

static bool CastSkins( assetSet_t &assets, const castLibrary_t &scene, idStr &jobs ) {
	idList<assetReference_t> sources;
	if ( !assets.List( "ext_data/npcs", ".npc", sources, bspSettings_t( ), true ) ) {
		return false;
	}
	for ( int i = 0; i < scene.skins.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = scene.skins.GetKeyVal( i );
		if ( !SkinJob( assets, sources, entry->GetKey( ), entry->GetValue( ), jobs ) ) {
			common->Warning( "jkxQ3Convert: could not bind skin %s to %s", entry->GetKey( ).c_str( ),
							 entry->GetValue( ).c_str( ) );
			return false;
		}
	}
	return true;
}

static bool BindScepterBeam( assetSet_t &assets, idStr &output, int modelStart, const castLibrary_t &scene,
							 const idStr &role );


struct cinematicModel_t {
	idStr  role;
	idDict settings;
};

// A bank's animation directory can belong to a different mission. Resolve
// the cast from the scene's own entities, never from that directory.
static bool CinematicModels( assetSet_t &assets, const castLibrary_t &scene, bool exportSkins,
							 idList<cinematicModel_t> &models ) {
	const idDict &present = scene.roles;
	const idDict &skins	  = scene.skins;

	// The shared bank produces cinematic skins. Subsequent libraries can
	// reuse those meshes or a gameplay profile with the same appearance.
	static const struct castProfile_t {
		const char *role;
		const char *npc;
		const char *mesh;
	} profiles[] = { { "luke", "luke", "cin_luke" },
					 { "tavion", "tavion_scepter", "duelist_tavion_new" },
					 { "alora", "alora", "cin_alora" },
					 { "rebel", "rebel", "cin_rebel" },
					 { "jaden", "jaden", "jaden" },
					 { "rosh", "rosh_penin", "rosh_penin" },
					 { "kyle", "kyle", "duelist_kyle" },
					 { "kothos", "dkothos", "duelist_dkothos" },
					 { "cultist", "cultist_saber", "duelist_cultist_saber" },
					 { "master", "jedimaster", "" },
					 { "trainer", "jeditrainer", "" },
					 // In SP_NPC_Jedi a zero draw selects Jedi2.
					 { "jedi_1", "jedi2", "" },
					 { "jedi_2", "jedi", "duelist_jedi" },
					 { "stormtrooper", "stormtrooper", "" } };

	idList<assetReference_t> sources;
	if ( !assets.List( "ext_data/npcs", ".npc", sources, bspSettings_t( ), true ) ) {
		return false;
	}
	idDict resolved;
	for ( const castProfile_t &profile : profiles ) {
		if ( !present.GetBool( !idStr::Cmpn( profile.role, "jedi_", 5 ) ? "jedi" : profile.role ) ) {
			continue;
		}
		cinematicModel_t &model = models.Alloc( );
		model.role				= profile.role;
		model.settings.Set( "source", exportSkins ? profile.npc : skins.GetString( profile.npc, profile.mesh ) );
		if ( !idStr::Cmp( profile.npc, "jaden" ) ) {
			model.settings.SetBool( "customCharacter", true );
		} else {
			const char *npc = model.role == "tavion" && !present.GetBool( "equipped" ) ? "tavion_new" : profile.npc;
			idDict		actor;
			if ( !ReadActorProfile( assets, sources, npc, actor ) ) {
				common->Warning( "jkxQ3Convert: missing cast profile %s", npc );
				return false;
			}
			model.settings.Set( "npc", npc );
			model.settings.Set( "playerModel", actor.GetString( "playerModel" ) );
		}
		resolved.SetBool( profile.role, true );
		if ( model.role == "tavion" && present.GetBool( "equipped" ) ) {
			if ( scene.separateScepter ) {
				model.settings.SetBool( "scepter", true );
				model.settings.Set( "scepterEntity", "cin_outro_scepter" );
			} else {
				model.settings.Set( "attachment", "cin_tavion_scepter" );
			}
		}
		if ( exportSkins && !idStr::Cmp( profile.npc, profile.mesh ) ) {
			model.settings.SetBool( "shared", true );
		}
	}
	// Other scripted humanoids retain the same skin as their ordinary
	// profile, but receive their own model declaration and animation bank.
	int pending = 0;
	for ( const char *role : academyCombatRoles ) {
		if ( present.GetBool( role ) && !resolved.GetBool( role ) && idStr::Cmp( role, "jedi" ) ) {
			++pending;
		}
	}
	idDict appearances;
	for ( const char *role : academyCombatRoles ) {
		if ( !pending ) {
			break;
		}
		if ( !idStr::Cmp( role, "reborn" ) ) {
			continue;
		}
		idDict actor;
		if ( !ReadActorProfile( assets, sources, role, actor ) ) {
			return false;
		}
		const idStr source = actor.GetString( "playerModel" );
		idStr		skin   = idStr( "model_" ) + actor.GetString( "customSkin", "default" );
		ResolveRebornSkin( assets, source, skin );
		const idStr mesh = AcademyAppearanceMesh( appearances, source + "/" + skin, role );
		if ( !present.GetBool( role ) || resolved.GetBool( role ) || !idStr::Cmp( role, "jedi" ) ) {
			continue;
		}
		cinematicModel_t &model = models.Alloc( );
		model.role				= role;
		model.settings.Set( "npc", role );
		model.settings.Set( "playerModel", source );
		model.settings.Set( "source", mesh );
		model.settings.SetBool( "shared", true );
		--pending;
	}
	return models.Num( ) > 0;
}

static bool WriteCastModels( assetSet_t &assets, idStr &out, castLibrary_t &scene ) {
	const idStr				 prefix = scene.settings.GetString( "rolePrefix" );
	for ( const castRig_t &rig : castRigs ) {
		if ( scene.roles.GetBool( rig.role ) ) {
			out += va( "entityDef %s%s\n{\n\"inherit\" \"academy_%s\"\n}\n", prefix.c_str( ), rig.role, rig.role );
		}
	}
	idDict					 seen;
	idList<cinematicModel_t> models;
	if ( !CinematicModels( assets, scene, false, models ) ) {
		return false;
	}
	for ( int i = 0; i < models.Num( ); ++i ) {
		scene.model				= models[ i ].settings;
		const idStr &role		= models[ i ].role;
		const char	*mesh		= scene.model.GetString( "source" );
		const int	 modelStart = out.Length( );
		if ( !idGameDirPolicy::IsPortableSegment( mesh ) || !Actor( assets, prefix + role, mesh, out, &scene ) ||
			 ( scene.model.GetBool( "scepter" ) &&
			   !BindScepterBeam( assets, out, modelStart, scene, prefix + role ) ) ) {
			common->Warning( "jkxQ3Convert: could not bind role %s to %s", role.c_str( ), mesh );
			return false;
		}
		seen.Set( role, mesh );
	}
	for ( const academyAppearanceGroup_t &choice : academyAppearanceGroups ) {
		if ( !scene.roles.GetBool( choice.group ) ) {
			continue;
		}
		const int count = choice.members[ 2 ] ? 4 : 2;
		out += va( "entityDef %s%s\n{\n\"title\" \"jk3\"\n\"spawn_variants\" \"%d\"\n}\n", prefix.c_str( ),
				   choice.group, count );
		for ( int i = 0; i < count; ++i ) {
			if ( !seen.FindKey( choice.members[ i ] ) ) {
				return false;
			}
			out += va( "entityDef %s%s_%d\n{\n\"inherit\" \"%s%s\"\n}\n", prefix.c_str( ), choice.group, i + 1,
					   prefix.c_str( ), choice.members[ i ] );
		}
	}
	scene.model.Clear( );
	const char *families[] = { "jedi_hm", "jedi_hf", "jedi_kdm", "jedi_rm", "jedi_tf", "jedi_zf" };
	for ( const char *family : families ) {
		if ( !Actor( assets, prefix + family, family, out, &scene ) ) {
			return false;
		}
	}
	const int	variants	  = scene.roles.GetBool( "jedi" ) ? 2 : 0;
	const int	students	  = scene.roles.GetBool( "student" ) ? studentCount : 0;
	const idStr studentPrefix = "cin_student_";
	if ( variants ) {
		for ( int i = 1; i <= variants; ++i ) {
			if ( !seen.FindKey( va( "jedi_%d", i ) ) ) {
				return false;
			}
		}
		out += va( "entityDef %sjedi\n{\n\"spawn_variants\" \"%d\"\n}\n", prefix.c_str( ), variants );
	}
	idList<assetReference_t> sources;
	if ( students ) {
		if ( !assets.List( "ext_data/npcs", ".npc", sources, bspSettings_t( ), true ) ) {
			return false;
		}
		StudentSpawner( out, prefix );
	}
	for ( int i = 1; i <= students; ++i ) {
		const idStr suffix = va( "%d", i );
		idDict		profile;
		if ( !ReadActorProfile( assets, sources, StudentProfile( i - 1 ), profile ) ||
			 !Actor( assets, prefix + "student_" + suffix, studentPrefix + suffix, out, &scene, NULL, false, false,
					 "BOTH_ATTACK1", "", &profile ) ) {
			return false;
		}
	}
	return true;
}

// A cinematic library is a reusable asset of its title. Discover banks
// from the winning GLA entries even if their maps are not selected for setup.
static bool CastList( assetSet_t &assets ) {
	idList<assetReference_t> rigs;
	if ( !assets.List( "models/players", ".gla", rigs, bspSettings_t( ), true ) ) {
		return false;
	}
	idStrList banks;
	for ( int i = 0; i < rigs.Num( ); ++i ) {
		idStr file = rigs[ i ].name;
		file.ToLower( );
		idStr stem = file;
		stem.StripPath( );
		stem.StripFileExtension( );
		if ( !stem.StripLeadingOnce( "_humanoid_" ) || !idGameDirPolicy::IsPortableSegment( stem ) ||
			 stem == introExport.stem || stem == companionExport.stem ) {
			continue;
		}
		const idStr		 directory = "models/players/_humanoid_" + stem + "/";
		assetReference_t source;
		if ( file != directory + "_humanoid_" + stem + ".gla" || !assets.Find( directory + "animation.cfg", source ) ||
			 !assets.Find( "maps/" + stem + ".bsp", source ) ) {
			continue;
		}
		idList<byte> bytes;
		bspView_t	 bsp;
		entityView_t entities;
		idStr		 prefix;
		bool		 scepter, playerOnly;
		if ( !assets.Read( source, bytes ) || !bsp.Open( bytes.Ptr( ), bytes.Num( ) ) || !entities.Open( bsp ) ||
			 !DiscoverCastBank( assets, stem, entities, prefix, scepter, playerOnly ) ) {
			return false;
		}
		if ( !prefix.IsEmpty( ) ) {
			banks.AddUnique( stem );
		}
	}
	banks.Sort( );
	idStr jobs;
	for ( int i = 0; i < banks.Num( ); ++i ) {
		jobs += "cast " + banks[ i ] + "\n";
	}
	return WriteText( "jobs/cast-list.txt", jobs.IsEmpty( ) ? "\n" : jobs.c_str( ) );
}

static bool SceneCast( assetSet_t &assets, const castExport_t &job, bool plan ) {
	const idStr	  stem = job.stem;
	castLibrary_t scene;
	idStr		  out;
	if ( !CastAnimations( assets, job, false, scene, plan ? &out : NULL ) ) {
		return false;
	}
	if ( plan ) {
		return CastSkins( assets, scene, out ) &&
			   WriteText( "jobs/" + stem + ".txt", out.IsEmpty( ) ? "\n" : out.c_str( ) );
	}
	if ( !WriteCastModels( assets, out, scene ) ) {
		return false;
	}
	return WriteText( "def/jk3_" + stem + "_cast.def", out );
}

// Academy's Howler uses lower-body sound events even on full-body clips.
static bool HowlerSounds( assetSet_t &assets ) {
	struct group_t {
		const char *name;
		int			first;
		int			last;
	};

	const group_t groups[] = {
		{ "howl", 0, 0 },		  { "attack1", 0, 0 },	   { "attack2", 0, 0 },	  { "howler_bodyfall", 0, 0 },
		{ "swipe", 1, 3 },		  { "howler_step", 1, 4 }, { "pant", 1, 3 },	  { "2ft_land", 1, 3 },
		{ "idle_hiss", 1, 2 },	  { "howl_talk", 1, 5 },   { "howl_yell", 1, 5 }, { "misc/death", 1, 3 },
		{ "misc/pain", 25, 100 }, { "prespit", 0, 0 },	   { "spit", 0, 0 },	  { "tongue", 0, 0 } };
	idStr shaders;
	for ( const group_t &group : groups ) {
		idStr key = group.name;
		key.StripPath( );
		shaders += "jk3/howler/" + key + "\n{\nminDistance 60\nmaxDistance 1024\n";
		for ( int i = group.first; i <= group.last; i += group.first == 25 ? 25 : 1 ) {
			const idStr		 suffix = i ? va( "%d", i ) : "";
			const idStr		 source = idStr( "sound/chars/howler/" ) + group.name + suffix + ".mp3";
			idStr			 sample;
			if ( !BindCampaignSound( assets, source, sample ) ) {
				common->Warning( "Missing Howler sound %s", source.c_str( ) );
				return false;
			}
			shaders += sample + "\n";
		}
		shaders += "}\n";
	}
	return WriteText( "sound/jk3_howler.sndshd", shaders );
}

static int HowlerSoundOffset( const idStr &pose, int frame ) {
	// The walk's closing sample aliases the first frame and cannot
	// carry a native frame command itself.
	return ( pose == "BOTH_WALK1" || pose == "BOTH_WALKBACK1" ) && frame == 15 ? 0 : frame;
}

static bool HowlerAnimations( assetSet_t &assets, idStr &out ) {
	idList<byte> bytes;
	const char	*path = "models/players/howler/animevents.cfg";
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
	idToken token;
	idDict	frames;
	if ( !lex.ExpectTokenString( "LOWEREVENTS" ) || !lex.ExpectTokenString( "{" ) ) {
		return false;
	}
	while ( lex.ReadToken( &token ) && token != "}" ) {
		const idStr pose = token;
		if ( !lex.ExpectTokenString( "AEV_SOUND" ) ) {
			return false;
		}
		const int frame = lex.ParseInt( );
		idStr	  line;
		lex.ReadRestOfLine( line );
		idStr key;
		line.ExtractFileBase( key );
		key.Replace( "%d", "" );
		if ( frame < 0 || key.IsEmpty( ) || lex.HadError( ) ) {
			return false;
		}
		const int	eventFrame = HowlerSoundOffset( pose, frame ) + 1;
		const idStr command	   = va( "frame %d sound_body jk3/howler/%s\n", eventFrame, key.c_str( ) );
		frames.Set( pose, idStr( frames.GetString( pose ) ) + command );
	}
	if ( token != "}" ) {
		return false;
	}
	const char *anims[][ 2 ] = { { "walk", "BOTH_WALK1" },
								 { "run", "BOTH_RUN1" },
								 { "pain", "BOTH_PAIN1" },
								 { "death", "BOTH_DEATH1" },
								 { "melee_attack", "BOTH_ATTACK1" },
								 { "tongue", "BOTH_ATTACK2" },
								 { "howl", "BOTH_GESTURE1" },
								 { "jump", "BOTH_JUMP1" },
								 { "BOTH_WALKBACK1", "BOTH_WALKBACK1" },
								 { "BOTH_LAND1", "BOTH_LAND1" },
								 { "BOTH_ATTACK3", "BOTH_ATTACK3" },
								 { "BOTH_STAND6", "BOTH_STAND6" } };
	for ( const char *const( &anim )[ 2 ] : anims ) {
		idStr stem = anim[ 1 ];
		stem.ToLower( );
		out += va( "anim %s models/jk3/y1b_howler_%s.md5anim\n", anim[ 0 ], stem.c_str( ) );
		if ( frames.FindKey( anim[ 1 ] ) ) {
			out += idStr( "{\n" ) + frames.GetString( anim[ 1 ] ) + "}\n";
		}
	}
	return true;
}

static bool BindScepterBeam( assetSet_t &assets, idStr &output, int modelStart, const castLibrary_t &scene,
							 const idStr &role ) {
	const idStr	 directory = idStr( "models/players/" ) + scene.settings.GetString( "bank" ) + "/";
	const idStr	 path	   = directory + "animevents.cfg";
	const char	*equipment = scene.model.GetString( "scepterEntity" );
	idList<byte> events;
	idList<byte> configuration;
	if ( !idGameDirPolicy::IsPortableSegment( equipment ) || !Source( assets, path, events ) ||
		 !Source( assets, directory + "animation.cfg", configuration ) ) {
		return false;
	}
	const char *cursor = reinterpret_cast<const char *>( events.Ptr( ) );
	idStr		line;
	bool		upper = false;
	while ( NextLine( cursor, line ) ) {
		idLexer lex( line.c_str( ), line.Length( ), path, lexerFlags );
		idToken name;
		if ( !lex.ReadToken( &name ) ) {
			continue;
		}
		if ( name == "UPPEREVENTS" || name == "LOWEREVENTS" ) {
			upper = name == "UPPEREVENTS";
			continue;
		}
		if ( !upper || !lex.CheckTokenString( "AEV_EFFECT" ) ) {
			continue;
		}
		const int offset = lex.ParseInt( );
		if ( !lex.CheckTokenString( "special" ) || !lex.CheckTokenString( "scepter_beam" ) ) {
			continue;
		}
		// CG_PlayerAnimEventDo uses the probability column as the lifetime in ms.
		const int	duration = lex.ParseInt( );
		ravenClip_t clip;
		if ( lex.HadError( ) || duration <= 0 ||
			 !ReadRavenClip( configuration.Ptr( ), configuration.Num( ) - 1, name, idMath::INT_MAX, clip ) ||
			 offset < 0 || offset >= clip.count ) {
			return false;
		}
		const idStr binding = va( "\nanim %s \"models/jk3/%s%s.md5anim\"\n", name.c_str( ),
								  scene.settings.GetString( "prefix" ), name.c_str( ) );
		const int	start	= output.Find( binding, false, modelStart );
		if ( start < 0 ) {
			return false;
		}
		const int	insert	= start + binding.Length( );
		const int	frame	= clip.frameRate < 0 ? clip.count - offset : offset + 1;
		const idStr command = va( "frame %d event jkxScepterBeam\n", frame );
		if ( output[ insert ] == '{' ) {
			output.Insert( command, insert + 2 );
		} else {
			output.Insert( "{\n" + command + "}\n", insert );
		}
		output += "entityDef " + role + "_scepter\n{\n\"inherit\" \"" + role + "\"\n";
		output += va( "\"def_attach_scepter\" \"%s\"\n", equipment );
		output += va( "\"scepter_clip\" \"%s\"\n}\n", name.c_str( ) );
		output += va( "entityDef %s\n{\n\"inherit\" \"cin_tavion_scepter\"\n", equipment );
		output += "\"fx_scepterBeam\" \"effects/jk3/scepter/beam\"\n";
		output += va( "\"scepter_duration\" \"%d\"\n", duration );
		if ( !AcademyScepterTags( assets, output ) ) {
			return false;
		}
		output += "}\n";
		return true;
	}
	return false;
}

bool FollowupCast( assetSet_t &assets, bool plan ) {

	castLibrary_t scene;
	idStr		  out;
	castLibrary_t companion;
	if ( ( plan && !CastAnimations( assets, companionExport, false, companion, NULL, "rosh_penin" ) ) ||
		 !CastAnimations( assets, companionExport, false, scene, plan ? &out : NULL, NULL, &companion.clips ) ) {
		return false;
	}
	if ( plan ) {
		if ( !CastSkins( assets, scene, out ) ) {
			return false;
		}
		// StormTrooper's final walkSpeed and runSpeed in stormtrooper.npc.
		out += "skeletal-clip models/players/stormtrooper/model.glm models/players/_humanoid/_humanoid.gla "
			   "y1b_trooper_walk BOTH_WALK1 55\n"
			   "skeletal-clip models/players/stormtrooper/model.glm models/players/_humanoid/_humanoid.gla "
			   "y1b_trooper_run BOTH_RUN1 200\n";
		out += "skeletal-skin models/players/howler/model.glm models/players/howler/howler.gla "
			   "models/players/howler/model_default.skin y1b_howler\n";
		const char *poses[] = { "BOTH_STAND1",	"BOTH_WALK1",	"BOTH_RUN1",	 "BOTH_PAIN1", "BOTH_DEATH1",
								"BOTH_ATTACK1", "BOTH_ATTACK2", "BOTH_GESTURE1", "BOTH_JUMP1", "BOTH_WALKBACK1",
								"BOTH_LAND1",	"BOTH_ATTACK3", "BOTH_STAND6" };
		for ( const char *pose : poses ) {
			idStr stem = "y1b_howler_";
			stem += pose;
			stem.ToLower( );
			out += va( "skeletal-clip models/players/howler/model.glm models/players/howler/howler.gla %s %s 0\n",
					   stem.c_str( ), pose );
		}
		return WriteText( "jobs/yavin1b.txt", out );
	}

	if ( !WriteCastModels( assets, out, scene ) ) {
		return false;
	}
	idDict trooperGaits;
	trooperGaits.Set( "walk", "models/jk3/y1b_trooper_walk.md5anim" );
	trooperGaits.Set( "run", "models/jk3/y1b_trooper_run.md5anim" );
	idList<assetReference_t> sources;
	idDict					 profile;
	if ( !assets.List( "ext_data/npcs", ".npc", sources, bspSettings_t( ), true ) ||
		 !ReadActorProfile( assets, sources, "stormtrooper", profile ) ||
		 !Actor( assets, "y1b_trooper", "y1b_trooper", out, NULL, &trooperGaits, true, true, "BOTH_ATTACK3",
				 AnimationEventModel( "stormtrooper", profile.GetString( "playerModel" ) ) ) ) {
		return false;
	}
	out += "entityDef academy_stormtrooper\n{\n\"inherit\" \"stormtrooper\"\n\"title\" \"jk3\"\n"
		   "\"model\" \"y1b_trooper_model\"\n\"ragdoll\" \"\"\n\"npc_type\" \"stormtrooper\"\n";
	NPCProfileFields( profile, out );
	out += "}\n";
	// Academy's NPC origin is 24 units above the hull floor (DEFAULT_MINS_2).
	out += "model y1b_howler_model\n{\nmesh models/jk3/y1b_howler.md5mesh\noffset ( 0 0 24 )\n"
		   "anim idle models/jk3/y1b_howler_both_stand1.md5anim\n"
		   "anim ik_pose models/jk3/y1b_howler_both_stand1.md5anim\n";
	if ( !HowlerSounds( assets ) || !HowlerAnimations( assets, out ) ) {
		return false;
	}
	out += "}\n"
		   "entityDef damage_howler\n{\n\"damage\" \"1\"\n\"knockback\" \"0\"\n\"noDifficultyScale\" \"1\"\n"
		   "\"noDynamicProtection\" \"1\"\n}\n"
		   "entityDef academy_howler\n{\n\"spawnclass\" \"jkxHowler\"\n\"title\" \"jk3\"\n"
		   "\"snd_howl\" \"jk3/howler/howl\"\n\"snd_death\" \"jk3/howler/death\"\n\"snd_pain\" \"jk3/howler/pain\"\n"
		   "\"snd_hiss\" \"jk3/howler/idle_hiss\"\n\"snd_talk\" \"jk3/howler/howl_talk\"\n\"snd_yell\" "
		   "\"jk3/howler/howl_yell\"\n"
		   "\"fx_sonic\" \"effects/jk3/howler/sonic\"\n\"death_anim\" \"death\"\n\"death_af\" "
		   "\"jk3_howler\"\n\"death_af_base_joint\" \"model_root\"\n\"aggression\" \"3\"\n\"turn_rate\" \"60\"\n"
		   "\"model\" \"y1b_howler_model\"\n\"npc_class\" \"howler\"\n\"team\" \"1\"\n"
		   "\"health\" \"60\"\n\"use_aas\" \"aas32\"\n\"mins\" \"-16 -16 0\"\n\"maxs\" \"16 16 32\"\n"
		   "\"ik_numLegs\" \"0\"\n\"walk_speed\" \"100\"\n\"run_speed\" \"300\"\n}\n"
		   "entityDef academy_howler_cinematic\n{\n\"inherit\" \"academy_howler\"\n\"behavior\" \"bs_cinematic\"\n}\n";
	return WriteText( "def/jk3_yavin1b_cast.def", out );
}

static bool CastProps( assetSet_t &assets, bool plan, idStr &output ) {
	idDict skins, rigs, props;
	if ( !ScriptAppearanceRequests( assets, skins, rigs, &props ) ) {
		return false;
	}
	idStr definitions, jobs, hilt;
	if ( plan && !SaberCatalog( assets, definitions, jobs, hilt ) ) {
		return false;
	}

	// The catalog hilt and Tavion's equipped scepter are also requested
	// outside SET. The loose scepter has its own two-bone animation library.
	const struct prop_t {
		const char *model;
		const char *rig;
		const char *name;
		const char *mesh;
		bool		equipment;
	} bindings[] = { { "models/items/datapad.glm", "*default", "datapad", "datapad", false },
					 { hilt.c_str( ), "*default", "hilt", "hilt_single_1", true },
					 { "models/weapons2/sith_scepter/sith_scepter_w.glm", "*default", "scepter", "scepter", true },
					 { "models/weapons2/sith_scepter/sith_scepter_only.glm",
					   "models/weapons2/sith_scepter/unused/sith_scepter_only.gla", "scepter_only", "scepter_only",
					   false },
					 { "models/map_objects/cinematics/comlink.glm", "*default", "comlink", "comlink", false } };

	for ( const prop_t &prop : bindings ) {
		if ( !prop.equipment && !props.FindKey( prop.model ) ) {
			continue;
		}
		if ( plan ) {
			output += va( "skeletal-skin %s %s - cin_%s\n", prop.model, prop.rig, prop.mesh );
		} else {
			output += va( "model cin_%s_model\n{\nmesh models/jk3/cin_%s.md5mesh\n}\n", prop.name, prop.mesh );
		}
	}
	return true;
}

bool Cast( assetSet_t &assets, bool students, bool plan ) {

	castLibrary_t scene;
	idStr		  out;
	if ( !CastAnimations( assets, introExport, students, scene, plan ? &out : NULL ) ) {
		return false;
	}
	const idStr				 studentPrefix = "cin_student_";
	idList<assetReference_t> sources;
	if ( ( plan || students ) && !assets.List( "ext_data/npcs", ".npc", sources, bspSettings_t( ), true ) ) {
		return false;
	}
	if ( !plan && students ) {
		StudentSpawner( out, scene.settings.GetString( "rolePrefix" ) );
		StudentSpawner( out, "academy_" );
	} else if ( !plan ) {
		if ( !CastProps( assets, false, out ) ) {
			return false;
		}
		out += "entityDef cin_tavion_scepter\n"
			   "{\n"
			   "\"inherit\" \"cinematic_hand_prop\"\n"
			   "\"model\" \"cin_scepter_model\"\n"
			   "\"joint\" \"lhang_tag_bone\"\n"
			   "\"angles\" \"0 -90 0\"\n"
			   "}\n";
	}

	idList<cinematicModel_t> models;
	if ( !students && !CinematicModels( assets, scene, true, models ) ) {
		return false;
	}
	idDict speakers;
	idStr  shaders;
	for ( int i = 0; i < ( students ? studentCount : models.Num( ) ); ++i ) {
		if ( !students ) {
			scene.model = models[ i ].settings;
		}
		const idStr role   = students ? StudentProfile( i ) : idStr( scene.model.GetString( "source" ) );
		const idStr name   = students ? idStr( va( "%s%d", studentPrefix.c_str( ), i + 1 ) )
									  : scene.settings.GetString( "rolePrefix" ) + models[ i ].role;
		const bool	shared = scene.model.GetBool( "shared" );
		if ( !idGameDirPolicy::IsPortableSegment( role ) || !idGameDirPolicy::IsPortableSegment( name ) ) {
			return false;
		}
		idDict profile;
		if ( students && !plan && !ReadActorProfile( assets, sources, role, profile ) ) {
			return false;
		}
		if ( plan ) {
			if ( !shared && !SkinJob( assets, sources, role, name, out ) ) {
				return false;
			}
		} else if ( !Actor( assets, name, shared ? role : name, out, &scene, NULL, false, false, "BOTH_ATTACK1", "",
							students ? &profile : NULL ) ) {
			common->Warning( "jkxQ3Convert: failed to bind %s", name.c_str( ) );
			return false;
		} else if ( students ) {
			// A scripted cast member and a combat student use the same skin
			// and skeleton, but only the latter has combat poses and NPC gaits.
			if ( !DeflectVoice( assets, profile, speakers, shaders ) ) {
				return false;
			}
			idDict gaits;
			gaits.Set( "walk", va( "models/jk3/duelist_walk_%d.md5anim", profile.GetInt( "walkSpeed", "90" ) ) );
			gaits.Set( "run", va( "models/jk3/duelist_run_%d.md5anim", profile.GetInt( "runSpeed", "300" ) ) );
			const idStr binding = "duelist_" + role;
			if ( !Actor( assets, binding, name, out, NULL, &gaits ) ) {
				return false;
			}
			DuelistDefinition( role, binding, profile, out );
			out += va( "entityDef academy_student_%d\n{\n\"inherit\" \"academy_%s\"\n}\n", i + 1, role.c_str( ) );
		}
	}
	if ( !students && plan && !CastProps( assets, true, out ) ) {
		return false;
	}
	if ( plan ) {
		return WriteText( "jobs/cast.txt", out );
	}
	return WriteText( students ? "def/jk3_students.def" : "def/jk3_intro.def", out );
}

// Bind only the samples requested by the event. In particular *choke1 is
// fixed and *taunt%d excludes the separate, unnumbered taunt in Kyle's bank.
static bool AnimationVoice( assetSet_t &assets, const idStr &speaker, const idDict &samples, const idDict &groups,
							idStr &definition, idStr &shaders ) {
	idList<animationSound_t> sounds;
	if ( !ReadAnimationSounds( assets, "models/players/_humanoid/animevents.cfg", sounds ) ) {
		return false;
	}
	idStrList bound;
	for ( int i = 0; i < sounds.Num( ); ++i ) {
		const animationSound_t &cue = sounds[ i ];
		if ( !cue.voice || bound.FindIndex( cue.shader ) >= 0 ) {
			continue;
		}
		bound.Append( cue.shader );
		idStr stem = cue.sample;
		stem.StripFileExtension( );
		idStr bank;
		for ( int n = cue.first; n <= cue.last; ++n ) {
			idStr sample = stem;
			sample.Replace( "%d", va( "%d", n ) );
			bank += samples.GetString( sample );
		}
		if ( bank.IsEmpty( ) ) {
			continue;
		}
		stem.Replace( "%d", "" );
		const idStr base   = "jk3/npc/" + speaker + "/";
		idStr		shader = base + stem;
		if ( bank != groups.GetString( stem ) ) {
			shader = base + cue.shader;
			shaders += shader + "\n{\nminDistance 80\nmaxDistance 1200\n" + bank + "}\n";
		}
		definition += "\"" + cue.shader + "\" \"" + shader + "\"\n";
	}
	return true;
}

bool Voice( assetSet_t &assets, const idStr &speaker ) {
	idList<assetReference_t> files;
	if ( !assets.List( "sound/chars/" + speaker + "/misc", ".mp3", files ) ) {
		return false;
	}
	if ( speaker != "rosh" && speaker != "jaden_male" && speaker != "jaden_fmle" ) {
		idList<assetReference_t> waves;
		if ( !assets.List( "sound/chars/" + speaker + "/misc", ".wav", waves ) ) {
			return false;
		}
		files.Append( waves );
	}
	if ( !files.Num( ) ) {
		common->Warning( "jkxQ3Convert: missing voice assets for %s", speaker.c_str( ) );
		return false;
	}
	idStrList cues;
	idDict	  groups;
	idDict	  samples;
	idStr	  jobs;
	for ( int i = 0; i < files.Num( ); ++i ) {
		idStr path = files[ i ].name;
		path.ToLower( );
		idStr name = path;
		name.StripPath( );
		name.StripFileExtension( );
		idStr cue = name;
		if ( cue.Find( "pain" ) != 0 ) {
			while ( !cue.IsEmpty( ) && idStr::CharIsNumeric( cue[ cue.Length( ) - 1 ] ) ) {
				cue.CapLength( cue.Length( ) - 1 );
			}
		}
		if ( cue == "jchase" ) {
			cue = "chase";
		} else if ( cue == "jlost" ) {
			cue = "lost";
		} else if ( cue == "jdetected" ) {
			cue = "battle";
		}
		if ( cue.IsEmpty( ) ) {
			return false;
		}
		// Animation and numbered voice banks share the same converted sample.
		// A second source format may not silently overwrite that output.
		if ( samples.FindKey( name ) ) {
			common->Warning( "jkxQ3Convert: conflicting voice sample %s", path.c_str( ) );
			return false;
		}
		const idStr stem   = VoiceSampleStem( path );
		const idStr sample = "sound/jk3/" + stem + ".wav\n";
		samples.Set( name, sample );
		cues.AddUnique( cue );
		groups.Set( cue, idStr( groups.GetString( cue ) ) + sample );
		jobs += "sound " + path + " " + stem + "\n";
	}
	const char *required[] = { "death", "anger", "pain100", "ffwarn", "combat" };
	for ( const char *key : required ) {
		if ( speaker == "rosh" && !groups.FindKey( key ) ) {
			return false;
		}
	}
	cues.Sort( );
	idStr definition = "entityDef voice_" + speaker + "\n{\n";
	idStr shaders;
	for ( int i = 0; i < cues.Num( ); ++i ) {
		const idStr shader = "jk3/npc/" + speaker + "/" + cues[ i ];
		definition += "\"" + cues[ i ] + "\" \"" + shader + "\"\n";
		shaders += shader + "\n{\nminDistance 80\nmaxDistance 1200\n" + groups.GetString( cues[ i ] ) + "}\n";
	}
	if ( !AnimationVoice( assets, speaker, samples, groups, definition, shaders ) ) {
		return false;
	}
	if ( speaker == "jaden_fmle" ) {
		// Academy Q3_Interface substitutes the Jaden directory in a retail
		// sound path. Index the archive pairs once, independently of maps.
		idStr					 captionsOut;
		idList<assetReference_t> dialogue;
		if ( !assets.List( "sound/chars/jaden_fmle", ".mp3", dialogue ) ) {
			return false;
		}
		definition += "\"dialogue_source\" \"sound/jk3/chars/jaden_male/\"\n";
		idDict captionIds;
		int	   slot = 91100000;
		for ( const caption_t &caption : captions ) {
			captionIds.SetInt( caption.ref, slot++ );
		}
		for ( const captionRange_t &range : captionRanges ) {
			idDict strings;
			if ( !StringTable( assets, "english", range.table, strings ) ) {
				return false;
			}
			for ( int i = 0; i < strings.GetNumKeyVals( ); ++i ) {
				captionIds.SetInt( strings.GetKeyVal( i )->GetKey( ), range.first + i );
			}
		}
		for ( int i = 0; i < dialogue.Num( ); ++i ) {
			idStr source = dialogue[ i ].name;
			source.ToLower( );
			idStr male = source;
			male.Replace( "/jaden_fmle/", "/jaden_male/" );
			assetReference_t counterpart;
			if ( !assets.Find( male, counterpart ) ) {
				continue;
			}
			const idStr sample	  = VoiceSampleStem( source );
			const idStr alternate = "sound/jk3/" + sample;
			jobs += "sound " + source + " " + sample + "\n";
			definition += "\"sound/jk3/" + VoiceSampleStem( male ) + ".wav\" \"" + alternate + "\"\n";
			// StartScriptSound supplies the global flag or ordinary voice
			// range at playback. The other voice channel is attenuated.
			shaders += alternate + "\n{\nminDistance 345.6\nmaxDistance 595.6\n" + alternate + ".wav\n}\n";
			idStr ref = sample;
			ref.StripPath( );
			const int id = captionIds.GetInt( ref );
			if ( id ) {
				captionsOut += va( "lipSync %s\n{\ntext \"#str_%d\"\n}\n", alternate.c_str( ), id );
			}
		}
		if ( !WriteText( "lipsync/jk3_jaden_fmle.lipsync", captionsOut ) ) {
			return false;
		}
	}
	return WriteText( "def/jk3_" + speaker + "_voice.def", definition + "}\n" ) &&
		   WriteText( "sound/jk3_" + speaker + ".sndshd", shaders ) && WriteText( "jobs/voice.txt", jobs );
}

bool Movies( assetSet_t &assets ) {
	idStrList owned;
	idStr	  binding;
	if ( !BindCrawlAudio( assets, true, binding, owned ) ) {
		return false;
	}
	idStr		materials;
	idStr		definitions;
	idStr		sounds	= "jk3/crawl_music\n{\nglobal\n" + binding + "\n}\n";
	// Movie bindings are shared by all campaign scenes. Use the same
	// winning PK3 entries as the video exporter, including the opening logos.
	idList<assetReference_t> movies;
	if ( !assets.List( "video", ".roq", movies ) || !movies.Num( ) || movies.Num( ) > 128 ) {
		return false;
	}
	for ( int i = 0; i < movies.Num( ); ++i ) {
		const idStr source = movies[ i ].name;
		idStr		stem;
		source.ExtractFileBase( stem );
		if ( !idGameDirPolicy::IsPortableSegment( stem ) || source != "video/" + stem + ".roq" ) {
			return false;
		}
		const char *name  = stem.c_str( );
		const bool	crawl = !idStr::Cmp( name, "jk0101_sw" );
		int		   duration;
		if ( !CampaignMovieDuration( assets, name, crawl, duration, true ) ) {
			return false;
		}
		const idStr video	 = va( "video/jk3/%s.roq", name );
		const idStr material = va( "jkx/jk3/video/%s", name );
		materials += material + "\n{\n{\nvideoMap ";
		if ( crawl ) {
			materials += "hold ";
		}
		materials += video + "\ncolored\n}\n}\n";
		definitions +=
			va( "entityDef video_jk3_%s\n{\n\"video_material\" \"%s\"\n\"video_ms\" \"%d\"\n\"has_audio\" \"1\"\n",
				name, material.c_str( ), duration );
		if ( crawl ) {
			definitions +=
				"\"duration_ms\" \"81000\"\n\"audio\" \"jk3/crawl_music\"\n\"crawl\" \"1\"\n"
				"\"crawl_start_ms\" \"9000\"\n\"crawl_fade_ms\" \"2480\"\n\"crawl_uv_per_ms\" \"0.000015\"\n";
			for ( const char *language : languages ) {
				idStr texture = va( "textures/jk3/crawl/tc_%s.tga", language );
				if ( !CampaignImage( assets, va( "menu/video/tc_%s.tga", language ), texture ) ) {
					return false;
				}
				definitions += va( "\"crawl_%s\" \"jk3/crawl/%s\"\n", language, language );
				materials +=
					va( "jk3/crawl/%s\n{\nnoShadows\nnoOverlays\n{\nblend blend\nmap %s\nclamp\nvertexColor\n}\n}\n",
						language, texture.c_str( ) );
			}
		} else {
			sounds += material + "\n{\nglobal\n" + video + "\n}\n";
		}
		definitions += "}\n";
	}
	return WriteText( "def/jk3_opening_movies.def", definitions ) &&
		   WriteText( "materials/jk3/opening.mtr", materials ) && WriteText( "sound/jk3_opening.sndshd", sounds );
}

// The campaign weapon, ammo and item tables use symbolic record keys and one
// property per line. Later values replace earlier ones (Tusken rifle fireTime).
bool ArsenalTable( assetSet_t &assets, const char *path, bool items, bool academy, idDict &records, idStr &output ) {
	campaignItemIndex_t itemIndex;
	int					weaponPool	 = -1;
	bool				authoredPool = false;
	idDict itemDefaults;
	if ( items ) {
		itemDefaults.Set( "min", "-16 -16 -2" );
		itemDefaults.Set( "max", "16 16 16" );
		itemDefaults.Set( "pickupsound", "sound/weapons/w_pkup.wav" );
	}
	idList<byte> bytes;
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
	idToken token;
	while ( lex.ReadToken( &token ) ) {
		if ( token != "{" ) {
			common->Warning( "jkxQ3Convert: %s:%d expected a record, got %s", path, lex.GetLineNum( ), token.c_str( ) );
			return false;
		}
		idDict fields;
		const missileCallback_t *primary   = NULL;
		const missileCallback_t *alternate = NULL;
		while ( lex.ReadToken( &token ) && token != "}" ) {
			idToken value;
			if ( !lex.ReadTokenOnLine( &value ) || value == "}" ) {
				common->Warning( "jkxQ3Convert: %s:%d missing value for %s", path, lex.GetLineNum( ), token.c_str( ) );
				return false;
			}
			// IT_Min/Max and WPN_MissileLightColor consume three components.
			// idLexer splits a leading minus from the numeric token.
			const bool vector = items ? !token.Icmp( "min" ) || !token.Icmp( "max" )
									  : !token.Icmp( "missilelightcolor" ) || !token.Icmp( "altmissilelightcolor" );
			idStr	   fieldValue;
			for ( int i = 0; i < ( vector ? 3 : 1 ); ++i ) {
				if ( i > 0 ) {
					if ( !lex.ReadTokenOnLine( &value ) ) {
						common->Warning( "jkxQ3Convert: %s incomplete %s", path, token.c_str( ) );
						return false;
					}
					fieldValue += " ";
				}
				const bool negative = value.type == TT_PUNCTUATION && value == "-";
				if ( negative ) {
					if ( !lex.ReadTokenOnLine( &value ) ) {
						return false;
					}
					fieldValue += "-";
				}
				if ( ( vector || negative ) && value.type != TT_NUMBER ) {
					common->Warning( "jkxQ3Convert: %s invalid %s component %s", path, token.c_str( ), value.c_str( ) );
					return false;
				}
				fieldValue += value;
			}
			if ( !items && !AcceptWeaponField( token, fieldValue, academy ) ) {
				common->Warning( "jkxQ3Convert: %s:%d ignoring out-of-range %s '%s'", path, lex.GetLineNum( ),
								 token.c_str( ), fieldValue.c_str( ) );
				continue;
			}
			const bool altCallback = !token.Icmp( "altmissilefuncname" );
			if ( !items && ( altCallback || !token.Icmp( "missilefuncname" ) ) ) {
				// WPN_FuncName and WPN_AltFuncName leave an earlier
				// successful binding in place on an unknown label.
				const missileCallback_t *callback = MissileCallback( fieldValue, academy );
				if ( !callback ) {
					common->Warning( "jkxQ3Convert: %s:%d %s unresolved %s '%s'", path, lex.GetLineNum( ),
									 fields.GetString( "weapontype" ), token.c_str( ), fieldValue.c_str( ) );
				} else if ( altCallback ) {
					alternate = callback;
				} else {
					primary = callback;
				}
			}
			fields.Set( token, fieldValue );
			lex.SkipRestOfLine( );
		}
		// Outcast spells the initial AMMO_NONE key AMMOTYPE, the same
		// spelling used for a weapon's pool. Only the leading key identifies a row.
		const bool	legacyNone = !academy && !items && fields.GetNumKeyVals( ) &&
								 !fields.GetKeyVal( 0 )->GetKey( ).Icmp( "ammotype" ) &&
								 !idStr::Icmp( fields.GetString( "ammotype" ), "AMMO_NONE" );
		const bool	ammo	   = !items && fields.FindKey( "ammo" );
		const bool	weapon	   = !items && !legacyNone && !ammo;
		const char *key		   = items ? "itemname" : legacyNone ? "ammotype" : ammo ? "ammo" : "weapontype";
		idStr		name = fields.GetString( key );
		name.ToLower( );
		if ( token != "}" || !name.Length( ) || records.FindKey( name ) || fields.GetNumKeyVals( ) == 0 ||
			 fields.GetKeyVal( 0 )->GetKey( ).Icmp( key ) ) {
			common->Warning( "jkxQ3Convert: %s:%d invalid or duplicate %s %s", path, lex.GetLineNum( ), key,
							 name.c_str( ) );
			return false;
		}
		for ( int i = 0; i < name.Length( ); ++i ) {
			if ( !idStr::CharIsAlpha( name[ i ] ) && !idStr::CharIsNumeric( name[ i ] ) && name[ i ] != '_' ) {
				return false;
			}
		}
		records.Set( name, path );
		if ( legacyNone && weaponPool >= 0 ) {
			// WP_ParseWeaponParms keeps weaponNum across braces. Outcast's
			// AMMOTYPE AMMO_NONE therefore calls WPN_AmmoType on the last
			// weapon (stock WP_TURRET). COM_ParseInt uses atoi, yielding zero.
			// Keep the authored binding alongside the effective value.
			if ( authoredPool ) {
				output.Insert( "authored_", weaponPool + idStr::Length( "\t\"source_" ) );
			}
			output.Insert( "\t\"source_ammotype\" \"0\"\n", weaponPool );
		}
		if ( items ) {
			// IT_SetDefaults initializes each record before its overrides.
			fields.SetDefaults( &itemDefaults );
		} else if ( weapon && !ApplyWeaponDamageDefaults( name, academy, fields ) ) {
			common->Warning( "jkxQ3Convert: %s:%d no campaign damage defaults for %s", path, lex.GetLineNum( ),
							 name.c_str( ) );
		}
		output += ( academy ? "entityDef jk3_data_" : "entityDef jk2_data_" ) + name + " {\n";
		const char *const keys[] = { "weapontype",
									 "ammo",
									 "itemname",
									 "weaponclass",
									 "weaponmodel",
									 "weaponicon",
									 "ammotype",
									 "min",
									 "max",
									 "pickupsound",
									 "ammoicon",
									 "range",
									 "altrange",
									 "barrelcount",
									 "firingsound",
									 "altfiringsound",
									 "stopsound",
									 "chargesound",
									 "altchargesound",
									 "selectsound",
									 "missilemodel",
									 "altmissilemodel",
									 "missilesound",
									 "altmissilesound",
									 "missilelight",
									 "altmissilelight",
									 "missilelightcolor",
									 "altmissilelightcolor",
									 "missilefuncname",
									 "altmissilefuncname",
									 "missilehitsound",
									 "altmissilehitsound",
									 "muzzleeffect",
									 "altmuzzleeffect",
									 "ammolowcount",
									 "energypershot",
									 "altenergypershot",
									 "firetime",
									 "altfiretime",
									 "ammomax",
									 "damage",
									 "altdamage",
									 "splashdamage",
									 "altsplashdamage",
									 "splashradius",
									 "altsplashradius",
									 "classname",
									 "worldmodel",
									 "icon",
									 "count",
									 "type",
									 "tag" };
		for ( const char *field : keys ) {
			const idKeyValue *entry = fields.FindKey( field );
			if ( !entry ) {
				continue;
			}
			const idStr &value = entry->GetValue( );
			if ( value.Find( '"' ) >= 0 || value.Find( '\n' ) >= 0 || value.Find( '\r' ) >= 0 ) {
				return false;
			}
			if ( weapon && !idStr::Cmp( field, "ammotype" ) ) {
				weaponPool = output.Length( );
			}
			output += va( "\t\"source_%s\" \"%s\"\n", field, value.c_str( ) );
		}
		if ( weapon && primary ) {
			output += va( "\t\"source_missilecallback\" \"%s\"\n", primary->function );
		}
		if ( weapon && alternate ) {
			output += va( "\t\"source_altmissilecallback\" \"%s\"\n", alternate->function );
		}
		if ( academy && weapon && !name.Icmp( "wp_concussion" ) &&
			 !idStr::Icmp( fields.GetString( "missilesound" ), "sound/weapons/concussion/missleloop.wav" ) ) {
			output += "\t\"snd_missile\" \"jk3/concussion_flight\"\n";
		}
		if ( weapon ) {
			authoredPool = fields.FindKey( "ammotype" ) != NULL;
			if ( !authoredPool ) {
				weaponPool = output.Length( );
			}
		}
		output += "}\n";
		if ( items ) {
			itemIndex.Add( name, fields );
		}
	}
	if ( items ) {
		idDict index;
		itemIndex.Build( academy, index );
		output += academy ? "entityDef jk3_data_item_index {\n" : "entityDef jk2_data_item_index {\n";
		for ( int i = 0; i < index.GetNumKeyVals( ); ++i ) {
			const idKeyValue *entry = index.GetKeyVal( i );
			output += va( "\t\"%s\" \"%s\"\n", entry->GetKey( ).c_str( ), entry->GetValue( ).c_str( ) );
		}
		output += "}\n";
	}
	return !lex.HadError( );
}

} // namespace

bool ReadExplosionShake( assetSet_t &assets, const idStr &path, idStr &output ) {
	idList<byte> bytes;
	if ( !Source( assets, path, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
	idToken token;
	bool	found = false;
	while ( lex.ReadToken( &token ) ) {
		if ( !token.Icmp( "CameraShake" ) ) {
			if ( found || !VehicleFireFlash( lex, true, output ) ) {
				return false;
			}
			found = true;
		} else if ( !lex.ExpectTokenString( "{" ) || !lex.SkipBracedSection( false ) ) {
			return false;
		}
	}
	return found && !lex.HadError( );
}

bool ReadShockRipple( idLexer &lex, int &rings, idStr &profile ) {
	idDict	fields;
	range_t delay;
	if ( !VehicleStageFields( lex, fields ) ||
		 idStr::Icmp( fields.GetString( "media0" ), "gfx/effects/shock_ripple" ) || !delay.Read( fields, "delay" ) ) {
		return false;
	}
	const int count = fields.GetInt( "count", "1" );
	const int life	= fields.GetInt( "life" );
	if ( life < 1 || count < 1 || count > 4 - rings ||
		 ( count > 1 && idStr::FindText( fields.GetString( "spawnFlags" ), "evenDistribution" ) < 0 ) ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		const int n = rings++;
		profile += va( "\"life%d\" \"%d\"\n\"delay%d\" \"%d\"\n\"cull%d\" \"%d\"\n", n, life, n,
					   jkx::ImpactDelayJK3( i, count, int( delay.v[ 0 ] ), int( delay.v[ 1 ] ) ), n,
					   fields.GetInt( "cullrange" ) );
		// Raven initializes both radii and length to one, including omitted slam fields.
		const char *const sizes[] = { "size", "size2" };
		for ( const char *key : sizes ) {
			profile += va( "\"%s_%d\" \"%g %g %g\"\n", key, n, fields.GetFloat( va( "%s.start", key ), "1" ),
						   fields.GetFloat( va( "%s.end", key ) ), fields.GetFloat( va( "%s.parm", key ) ) );
		}
		profile +=
			va( "\"extent%d\" \"0 %g %g\"\n\"lengthSplit%d\" \"%g\"\n", n, fields.GetFloat( "length.start", "1" ),
				fields.GetFloat( "length.end", fields.GetString( "length.start", "1" ) ), n,
				fields.GetFloat( "length.parm" ) );
	}
	return true;
}

// effects.shader uses identity RGB and two independent modulation passes.
void ShockRippleStages( idStr &materials, const idStr &path ) {
	materials += "{\nblend gl_dst_color, gl_src_color\nmap " + path + "\nscale 3, 1\nscroll time * 0.9, 0\n}\n";
	materials += "{\nblend gl_dst_color, gl_src_color\nmap " + path + "\nscale 2, 1\nscroll time * -0.4, 0\n}\n";
}

bool BuildMutantBreath( assetSet_t &assets, idStr &output, idDict &imagesByShader ) {
	const image_t media[] = { { "gfx/effects/snowpuff2", "gfx/effects/snowpuff2.tga" },
							  { "gfx/effects/puffdark", "gfx/effects/darkpuff.tga" },
							  { "gfx/misc/fxflare", "gfx/misc/flare.jpg" } };
	const char	 *source  = "effects/mrancor/breath.efx";
	idList<byte>  bytes;
	if ( !Source( assets, source, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, source, lexerFlags );
	// The actor restarts each pulse on its current mouth transform.
	if ( !lex.ExpectTokenString( "repeatDelay" ) || lex.ParseInt( ) != 280 ) {
		return false;
	}
	for ( const image_t &image : media ) {
		idStr shader = image.shader;
		shader.StripPath( );
		imagesByShader.Set( shader, image.source );
	}
	output = "effect effects/jk3/mrancor/breath\n{\nsize 1024\n";
	idToken token;
	int		index = 0;
	while ( lex.ReadToken( &token ) ) {
		if ( token.Icmp( "Particle" ) ||
			 !Particle( lex, "breath", index, output, 0, false, media, 3, false, NULL, false, false, NULL, "jk3",
						"jk3/mrancor", false, false, false, spriteRotation_t::ACADEMY_SP, true ) ) {
			common->Warning( "jkxQ3Convert: unsupported %s component %d", source, index );
			return false;
		}
		++index;
	}
	output += "}\n";
	return index == 4 && !lex.HadError( );
}

bool BuildSandPulse( assetSet_t &assets, const char *name, idStr &output, idList<idStr> &sounds ) {
	const image_t media[] = { { "textures/danger/sand_decal", "textures/danger/sand_decal1.png" },
							  { "gfx/effects/wclouda", "gfx/effects/wclouda.tga" },
							  { "gfx/misc/steam", "gfx/misc/steam.jpg" },
							  { "gfx/sprites/cry_rock_md", "gfx/sprites/cry_rock_md.tga" } };
	const idStr	  source  = va( "effects/env/%s.efx", name );
	idList<byte>  bytes;
	if ( !Source( assets, source, bytes ) ) {
		return false;
	}
	idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, source, lexerFlags );
	idToken token;
	int		index = 0;
	output		  = va( "effect effects/jk3/sand/%s\n{\nsize 512\n", name );
	while ( lex.ReadToken( &token ) ) {
		if ( !index && !token.Icmp( "repeatDelay" ) ) {
			// AI_SandCreature owns the pulse cadence, not an fx_runner.
			lex.ParseInt( );
		} else if ( !token.Icmp( "Sound" ) ) {
			if ( sounds.Num( ) || !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "sounds" ) ||
				 !lex.ExpectTokenString( "[" ) ) {
				return false;
			}
			while ( lex.ReadToken( &token ) && token != "]" ) {
				if ( token.Find( "sound/" ) != 0 || token.Find( ".." ) >= 0 || sounds.Num( ) >= 4 ) {
					return false;
				}
				sounds.Append( token );
			}
			if ( !sounds.Num( ) || token != "]" || !lex.ExpectTokenString( "}" ) ) {
				return false;
			}
			output += va( "sound \"sand\" { soundShader \"jk3/sand/%s\" }\n", name );
		} else {
			const bool tail		= !token.Icmp( "Tail" );
			const bool oriented = !token.Icmp( "OrientedParticle" );
			// The spray tail has ten evenly timed samples. Movement uses
			// a random zero-to-two count and must keep its ranged spawner.
			const bool distribute = tail && !idStr::Icmp( name, "sand_spray" );
			if ( ( !tail && !oriented && token.Icmp( "Particle" ) ) ||
				 !Particle( lex, name, index, output, 0, tail, media, 4, false, NULL, false, distribute, NULL, "jk3",
							"jk3/sand", oriented, false, false, spriteRotation_t::ACADEMY_SP ) ) {
				common->Warning( "jkxQ3Convert: unsupported %s component %d", source.c_str( ), index );
				return false;
			}
			++index;
		}
	}
	output += "}\n";
	return index > 0 && !lex.HadError( );
}

bool BindArenaHumanoidEvents( assetSet_t &assets, const idStr &actor, idStr &output, int modelStart, const idStr &model,
							  const idStrList &poses ) {
	// ET_NPC uses CG_G2AnimEntModelLoad. Its event directory comes from
	// the model even when the animations use the shared humanoid GLA.
	const char *eventModel = AnimationEventModel( model.c_str( ), model );
	idDict library;
	idDict frames;
	return ReadLibrary( actor, library, "models/jk3/", &frames ) && frames.GetNumKeyVals( ) > 0 &&
		   HumanoidSteps( assets, frames, library, output, modelStart, eventModel, NULL, &poses );
}

bool ReadArenaSounds( assetSet_t &assets, const idStr &model, const idStr &root, const idDict &counts,
					  const idDict &first, idDict &commands, idDict &samples, idStr &shaders ) {
	const idStr				 file = "models/players/" + model + "/animevents.cfg";
	idList<animationSound_t> events;
	// The mutant's event file includes the Rancor bank before overriding individual poses.
	creatureEffects_t effects = { counts, first, { } };
	if ( model == "mutant_rancor" &&
		 !ReadAnimationSounds( assets, "models/players/rancor/animevents.cfg", events, false, true, &effects ) ) {
		return false;
	}
	if ( !ReadAnimationSounds( assets, file, events, false, true, &effects ) ) {
		return false;
	}
	idDict upper;
	idDict lower;
	idDict banks;
	for ( int i = 0; i < events.Num( ); ++i ) {
		const animationSound_t &cue = events[ i ];
		if ( cue.voice || cue.offset < 0 || cue.offset >= idMath::Abs( counts.GetInt( cue.clip ) ) ) {
			common->Warning( "jkxQ3Convert: inactive arena cue %s %s %d", file.c_str( ), cue.clip.c_str( ),
							 cue.offset );
			continue;
		}
		const idStr key	   = va( "%s_%d_%d_%d_%d", cue.sample.c_str( ), cue.first, cue.last, int( cue.distant ),
								 int( cue.globalVoice ) );
		idStr		shader = banks.GetString( key );
		if ( shader.IsEmpty( ) ) {
			idStr paths;
			for ( int n = cue.first; n <= cue.last; ++n ) {
				idStr source;
				if ( !AnimationSample( assets, cue, n, source ) ) {
					common->Warning( "jkxQ3Convert: missing arena sample %s %d", cue.sample.c_str( ), n );
					continue;
				}
				if ( !samples.FindKey( source ) ) {
					samples.Set( source, va( "%s_%d.wav", root.c_str( ), samples.GetNumKeyVals( ) ) );
				}
				paths += idStr( samples.GetString( source ) ) + "\n";
			}
			if ( paths.IsEmpty( ) ) {
				continue;
			}
			shader = va( "%s_bank%d", root.c_str( ), banks.GetNumKeyVals( ) );
			banks.Set( key, shader );
			shaders += shader + "\n{\n";
			// Academy keeps CHAN_VOICE_GLOBAL at the listener. Give it a separate
			// bank even when another frame uses the same sample positionally.
			if ( cue.globalVoice ) {
				shaders += "global\n";
			} else if ( cue.distant ) {
				shaders += "minDistance 160\nmaxDistance 2400\n";
			}
			shaders += paths + "}\n";
		}
		// Academy replaces the same event at the same absolute pose.
		// Retain the winning cue on every alias that samples that frame.
		idDict &frames = cue.upper ? upper : lower;
		const int offset = model == "howler" ? HowlerSoundOffset( cue.clip, cue.offset ) : cue.offset;
		frames.Set( va( "%d", first.GetInt( cue.clip ) + offset ), shader );
	}
	RigFrameCommands( counts, first, upper, lower, commands, &effects.frames );
	return true;
}

bool ReadOutcastNPCProfile( assetSet_t &assets, const char *role, idDict &profile ) {
	assetReference_t source;
	if ( !assets.Find( "ext_data/npcs.cfg", source ) ) {
		return false;
	}
	idList<assetReference_t> sources;
	sources.Append( source );
	return ReadActorProfile( assets, sources, role, profile, false, false, !idStr::Icmp( role, "remote" ) );
}

bool ReadSmallDroidProfile( assetSet_t &assets, const char *role, idDict &profile ) {
	idList<assetReference_t> sources;
	return assets.List( "ext_data/npcs", ".npc", sources, bspSettings_t( ), true ) &&
		   ReadActorProfile( assets, sources, role, profile, false, false, true );
}

bool ReadArenaNPCProfile( assetSet_t &assets, const char *role, idDict &profile, bool campaign ) {
	idList<assetReference_t> sources;
	if ( !assets.List( "ext_data/npcs", ".npc", sources, bspSettings_t( ), true ) ||
		 !ReadActorProfile( assets, sources, role, profile, false, !campaign ) ) {
		return false;
	}
	const idStr requested = idStr( "model_" ) + profile.GetString( "customSkin", "default" );
	idStr		skin	  = requested;
	ResolveRebornSkin( assets, profile.GetString( "playerModel" ), skin );
	if ( skin != requested ) {
		common->Warning( "jkxQ3Convert: arena skin absent: %s uses Reborn default materials (%s)", role,
						 requested.c_str( ) );
		profile.Set( "customSkin", "default" );
	}
	return true;
}

bool BuildArsenalData( assetSet_t &assets, bool academy, idStr &output ) {
	idDict records;
	if ( !ArsenalTable( assets, "ext_data/weapons.dat", false, academy, records, output ) ||
		 !ArsenalTable( assets, "ext_data/items.dat", true, academy, records, output ) ) {
		return false;
	}
	const char *const shared[] = { "wp_blaster_pistol", "wp_bryar_pistol",	"wp_blaster",
								   "wp_saber",			"ammo_blaster",		"ammo_rockets",
								   "ammo_powercell",	"ammo_metal_bolts", "itm_bacta_pickup" };
	for ( const char *name : shared ) {
		if ( !records.FindKey( name ) ) {
			common->Warning( "jkxQ3Convert: missing campaign arsenal record %s", name );
			return false;
		}
	}
	if ( !academy ) {
		common->Printf( "jkxQ3Convert: Outcast arsenal records %d\n", records.GetNumKeyVals( ) );
		return true;
	}
	const char *const required[] = { "wp_concussion",
									 "wp_melee",
									 "wp_jawa",
									 "wp_tusken_rifle",
									 "wp_tusken_staff",
									 "wp_noghri_stick",
									 "wp_scepter",
									 "itm_seeker_pickup",
									 "itm_blaster_pistol_pickup",
									 "itm_concussion_rifle_pickup" };
	for ( const char *name : required ) {
		if ( !records.FindKey( name ) ) {
			common->Warning( "jkxQ3Convert: missing Academy arsenal record %s", name );
			return false;
		}
	}
	common->Printf( "jkxQ3Convert: Academy arsenal records %d\n", records.GetNumKeyVals( ) );
	return true;
}

bool ExportArsenalBatch( assetSet_t &assets, bool academy ) {
	idStr output;
	if ( !BuildArsenalData( assets, academy, output ) ) {
		return false;
	}
	if ( academy ) {
		idStr slam;
		if ( !BindCampaignSound( assets, "sound/movers/objects/saber_slam.mp3", slam ) ) {
			return false;
		}
	}
	if ( academy && output.Find( "\"jk3/concussion_flight\"" ) >= 0 ) {
		idStr audio;
		if ( !BindCampaignSound( assets, "sound/weapons/concussion/missleloop.wav", audio ) ||
			 !WriteText( "sound/jk3_concussion_flight.sndshd",
						 "jk3/concussion_flight\n{\nlooping\n" + audio + "\n}\n" ) ) {
			return false;
		}
	}
	return WriteText( academy ? "def/jk3_arsenal_data.def" : "def/jk2_arsenal_data.def", output );
}

#include "MovementMedia.inl"
#include "Q3TargetPrint.inl"

bool ReadSiegeSaberTypes( assetSet_t &assets, idDict &types ) {
	idStr definitions, jobs, defaultModel;
	return SaberCatalog( assets, definitions, jobs, defaultModel, NULL, &types );
}

bool ReadArenaTextTable( assetSet_t &assets, const char *language, const char *table, idDict &values ) {
	return StringTable( assets, language, table, values );
}

#include "Q3ClassicLabels.inl"

bool ReadAcademyMenuLabels( assetSet_t &assets, const char *language, const char *const *keys, int count, int first,
							idStr &output ) {
	idDict values;
	if ( !StringTable( assets, language, "menus", values, keys, count ) ) {
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( !AddString( output, first + i, values.GetString( keys[ i ] ) ) ) {
			return false;
		}
	}
	return true;
}

bool ReadSiegeLabels( assetSet_t &assets, const char *language, const char *const *keys, int count, int first,
					  idStr &output ) {
	idDict values;
	if ( !StringTable( assets, language, "siege", values, keys, count ) ) {
		common->Warning( "jkxQ3Convert: unreadable Siege table %s (%d keys)", language, count );
		return false;
	}
	for ( int i = 0; i < count; ++i ) {
		if ( !AddString( output, first + i, values.GetString( keys[ i ] ) ) ) {
			common->Warning( "jkxQ3Convert: missing Siege key %s (%s)", keys[ i ], language );
			return false;
		}
	}
	return true;
}

bool ReadAcademyLoading( assetSet_t &assets, const char *table, const char *reference, idStr &decl ) {
	for ( const char *language : languages ) {
		idDict	   values;
		const bool english = idStr::Cmp( language, "english" ) == 0;
		if ( !StringTable( assets, language, table, values, &reference, 1 ) || !*values.GetString( reference ) ) {
			if ( english ) {
				return false;
			}
			continue;
		}
		const char *value = values.GetString( reference );
		if ( ( english && !CampaignMessageKey( decl, "", value ) ) || !CampaignMessageKey( decl, language, value ) ) {
			return false;
		}
	}
	return true;
}

bool BuildObjectImpactEffects( assetSet_t &assets, const idStr &root, idStr &effects, idStr &materials,
							   idList<idStr> &samples, uint64_t &work, bool punch ) {
	const image_t steam	  = { "gfx/misc/steam", "gfx/misc/steam.jpg" };
	const char	 *names[] = { "kick_impact", "kick_impact_silent", "punch_impact" };
	const char	 *cue	  = punch ? "punch" : "kick";
	const int	  count	  = punch ? 4 : 5;
	for ( int effect = punch ? 2 : 0; effect < ( punch ? 3 : 2 ); ++effect ) {
		const char		*leaf = names[ effect ];
		const idStr		 path = va( "effects/melee/%s.efx", leaf );
		assetReference_t source;
		idList<byte>	 bytes;
		if ( !assets.Find( path, source ) || !assets.Read( source, bytes, 64u * 1024u ) ||
			 assets.Diagnostic( ).references + uint64_t( bytes.Num( ) ) > work ) {
			return false;
		}
		work -= assets.Diagnostic( ).references + uint64_t( bytes.Num( ) );
		bytes.Append( 0 );
		idLexer lex( reinterpret_cast<const char *>( bytes.Ptr( ) ), bytes.Num( ) - 1, path, lexerFlags );
		effects += "effect effects/" + root + "/" + leaf + "\n{\n";
		idToken token;
		int		particles = 0;
		bool	sound	  = false;
		while ( lex.ReadToken( &token ) ) {
			if ( token == "repeatDelay" ) {
				// G_RunObject submits each impact once, without an EFX loop.
				lex.ParseInt( );
			} else if ( token == "Sound" ) {
				if ( sound || !lex.ExpectTokenString( "{" ) || !lex.ExpectTokenString( "sounds" ) ||
					 !lex.ExpectTokenString( "[" ) ) {
					return false;
				}
				while ( lex.ReadToken( &token ) && token != "]" ) {
					if ( samples.Num( ) >= count ||
						 token.Icmp( va( "sound/weapons/melee/%s%d.mp3", cue, samples.Num( ) + 1 ) ) ) {
						return false;
					}
					samples.Append( token );
				}
				if ( token != "]" || !lex.ExpectTokenString( "}" ) ) {
					return false;
				}
				sound = true;
				effects += va( "sound \"%s\" { ravenBurst soundShader \"sound/%s/%s\" }\n", cue, root.c_str( ), cue );
			} else if ( token == "Particle" && particles < 4 ) {
				// The last kick burst owns one count and eight scheduled births.
				// Let FxScheduler's even distribution run on the presentation clock.
				if ( !Particle( lex, leaf, particles, effects, 0, false, &steam, 1, false, &materials, false, false,
								NULL, "jk3", root, false, false, false, spriteRotation_t::ACADEMY_SP, false, false,
								vehicleParticle_t::NONE, pulseSource_t::MELEE ) ) {
					return false;
				}
				++particles;
			} else {
				return false;
			}
		}
		if ( particles != ( punch ? 1 : 4 ) || lex.HadError( ) || sound != ( effect != 1 ) ) {
			return false;
		}
		effects += "}\n";
	}
	return samples.Num( ) == count;
}

bool BuildGasTankEffects( assetSet_t &assets, const idStr &root, idDict &images, idStr &materials, idStr &effects ) {
	const image_t media[] = { { "gfx/misc/steam", "gfx/misc/steam.jpg" },
							  { "gfx/effects/fire2", "gfx/effects/fire2.jpg" },
							  { "gfx/effects/fire3", "gfx/effects/fire3.jpg" },
							  { "gfx/effects/fire4", "gfx/effects/fire4.jpg" } };
	for ( const image_t &image : media ) {
		idStr leaf = image.shader;
		leaf.StripPath( );
		images.Set( root + "/" + leaf, image.source );
	}
	const char *jets[] = { "mini_gasjet", "mini_flamejet" };
	for ( const char *jet : jets ) {
		const idStr	 path = va( "effects/env/%s.efx", jet );
		idList<byte> bytes;
		if ( !Source( assets, path, bytes ) ) {
			return false;
		}
		idLexer lex( ( const char * )bytes.Ptr( ), bytes.Num( ) - 1, path, lexerFlags );
		effects += "effect effects/" + root + "/" + jet + "\n{\n";
		idToken token;
		int		index = 0;
		while ( lex.ReadToken( &token ) ) {
			const bool tail = !token.Icmp( "Tail" );
			if ( ( !tail && token.Icmp( "Particle" ) ) ||
				 !Particle( lex, jet, index, effects, 0, tail, media, sizeof( media ) / sizeof( media[ 0 ] ), false,
							&materials, false, tail, NULL, root, root ) ) {
				return false;
			}
			++index;
		}
		if ( lex.HadError( ) || !index ) {
			return false;
		}
		effects += "}\n";
	}
	return true;
}

bool BindProtocolRig( assetSet_t &assets, const idStr &mesh, bool outcast, idDict &seen, idStr &out ) {
	return BindRigAnimations( assets, "protocol", mesh, "BOTH_STAND1", outcast, seen, out );
}

bool ExportGalakMech( assetSet_t &assets ) {
	idDict seen;
	idStr  out = "model galak_mech_model {\nmesh models/jk2/galak_mech.md5mesh\n"
				 "offset ( 0 0 24 )\nchannel torso ( *lower_lumbar *Motion -*face )\n"
				 "channel legs ( *origin -*lower_lumbar -*Motion -*face )\nchannel head ( *face )\n";
	if ( !BindRigAnimations( assets, "galak_mech", "galak_mech", "BOTH_STAND1", true, seen, out ) ) {
		return false;
	}
	out += "}\n";
	idStr		shaders;
	const char *sounds[] = { "skewerhit", "lasercharge", "lasercutting", "laserdamage" };
	for ( const char *sound : sounds ) {
		idStr sample;
		if ( !BindCampaignSound( assets, va( "sound/weapons/galak/%s.wav", sound ), sample ) ) {
			return false;
		}
		shaders += va( "jk2_galak_%s\n{\n", sound );
		if ( !idStr::Icmp( sound, "lasercutting" ) ) {
			shaders += "looping\n";
		}
		shaders += sample + "\n}\n";
	}
	return GalakAttachments( assets, out ) && ExportBossEffects( assets, false, out ) &&
		   WriteText( "sound/jk2_galak_mech_combat.sndshd", shaders ) && WriteText( "def/jk2_galak_mech.def", out );
}

bool ExportLegacyWalker( assetSet_t &assets ) {
	idDict seen;
	idStr out = "model legacy_atst_default {\nmesh models/jk2/legacy_atst_default.md5mesh\n";
	if ( !BindRigAnimations( assets, "atst", "legacy_atst_default", "BOTH_STAND1", true, seen, out ) ) {
		return false;
	}
	out += "}\n";
	return WalkerTags( assets, "jk2", out ) && WriteText( "def/jk2_walker.def", out );
}

// A scaled or BSP-recovered instance can have a different file name than its
// source MD3. Resolve the final model after scene publication, without editing it.
#include "Q3Vegetation.inl"

static bool ExportVegetation( assetSet_t &assets, const idStr &scene ) {
	idStrList scenes;
	if ( !SceneInputs( scene, scenes ) ) {
		return false;
	}
	const char *trees[]	 = { "tree02_b", "tree06_b", "tree08_b", "tree09_b", "tree10_b", "tree_sidehill_b" };
	idDict		profiles;
	idDict		excluded;
	shaderLibrary_t library;
	idDict			images;
	idStr			materials;
	if ( !library.Open( assets ) ) {
		return false;
	}
	for ( int sceneIndex = 0; sceneIndex < scenes.Num( ); ++sceneIndex ) {
		idStr filename = scenes[ sceneIndex ];
		filename.ToLower( );
		const idStr path = "maps/jk3/" + filename + ".map";
		if ( fileSystem->ReadFile( path, NULL ) < 0 ) {
			continue;
		}
		idMapFile map;
		if ( !map.Parse( path, true, false, false ) ) {
			return false;
		}
		if ( !ExportSprites( assets, library, map, path, images, materials, profiles ) ) {
			return false;
		}
		int count = 0;
		for ( int i = 1; i < map.GetNumEntities( ); ++i ) {
			const idDict &args	 = map.GetEntity( i )->epairs;
			const idStr	  model	 = args.GetString( "model" );
			const char	 *prefix = "models/jk3/map_objects/yavin/";
			if ( model.Icmpn( prefix, idStr::Length( prefix ) ) || !idStr::CheckExtension( model, ".lwo" ) ) {
				continue;
			}
			if ( idStr::Icmp( args.GetString( "classname" ), "func_static" ) || args.FindKey( "bind" ) ) {
				excluded.SetBool( model, true );
				continue;
			}
			idStr source = args.GetString( "source_model" );
			if ( source.IsEmpty( ) ) {
				source = "models/map_objects/yavin/" + model.Mid( idStr::Length( prefix ), model.Length( ) );
				source.SetFileExtension( "md3" );
			}
			idStr stem;
			source.ExtractFileBase( stem );
			const char *profile = NULL;
			for ( const char *tree : trees ) {
				if ( !stem.Icmp( tree ) ) {
					profile = "tree";
				}
			}
			if ( stem == "grass_b" || stem == "grass_tall_b" ) {
				profile = "grass";
			} else if ( stem == "fern3_b" || stem == "plant_b" ) {
				profile = "fern";
			}
			if ( !profile ) {
				if ( stem.Find( "rock" ) != 0 ) {
					common->Printf( "Vegetation: static %s\n", source.c_str( ) );
				}
				continue;
			}
			assetReference_t ref;
			if ( !assets.Find( source, ref ) || model.Find( ".." ) >= 0 || model.Find( "\"" ) >= 0 ||
				 idStr::Cmp( profiles.GetString( model, profile ), profile ) ) {
				return false;
			}
			profiles.Set( model, profile );
			++count;
		}
		common->Printf( "Vegetation: %s %d candidates\n", path.c_str( ), count );
	}
	idStr out;
	for ( int i = 0; i < profiles.GetNumKeyVals( ); ++i ) {
		const idKeyValue *entry = profiles.GetKeyVal( i );
		if ( !excluded.FindKey( entry->GetKey( ) ) ) {
			out += va( "\"%s\" %s\n", entry->GetKey( ).c_str( ), entry->GetValue( ).c_str( ) );
		}
	}
	if ( !materials.IsEmpty( ) && !WriteText( "materials/jk3/surface_sprites.mtr", materials ) ) {
		return false;
	}
	return !out.IsEmpty( ) && WriteText( "models/vegetation.wind", out );
}

#include "Q3Moves.inl"
#include "Q3SaberMenu.inl"

static bool BactaSounds( assetSet_t &assets ) {
	const char *const voices[] = { "m", "f" };
	for ( const char *voice : voices ) {
		for ( int i = 1; i <= 4; ++i ) {
			const idStr source = va( "sound/weapons/force/heal%d_%s.mp3", i, voice );
			idStr		wave;
			if ( !BindCampaignSound( assets, source, wave ) ) {
				return false;
			}
		}
	}
	return true;
}

bool ExportAcademyCampaign( assetSet_t &assets, const idCmdArgs &args ) {
	const idStr task = args.Argv( 3 );
	if ( task == "equipment" ) {
		return args.Argc( ) == 4 && BactaSounds( assets );
	}
	if ( task == "movies" ) {
		return args.Argc( ) == 4 && Movies( assets );
	}
	if ( task == "voice" ) {
		const idStr speaker = args.Argc( ) == 4 ? "rosh" : args.Argv( 4 );
		return args.Argc( ) <= 5 && idGameDirPolicy::IsPortableSegment( speaker ) && Voice( assets, speaker );
	}
	if ( task == "vegetation" ) {
		return args.Argc( ) <= 5 && ExportVegetation( assets, args.Argv( 4 ) );
	}
	if ( task == "disintegration" ) {
		return args.Argc( ) == 4 && Disintegration( assets );
	}
	if ( task == "concussion-beam" ) {
		return args.Argc( ) == 4 && ConcussionBeam( assets );
	}
	if ( task == "vehicle-hud" ) {
		return VehicleHUD( assets );
	}
	if ( task == "vehicles" || task == "vehicle-plan" || task == "vehicle-models" || task == "vehicle-actors" ) {
		return Vehicles( assets, task );
	}
	if ( task == "sabers" ) {
		idStr definitions;
		idStr jobs;
		idStr model;
		idStr shaders;
		return SaberCatalog( assets, definitions, jobs, model, &shaders ) &&
			   SaberPresentationMedia( assets, shaders ) && WriteText( "sound/jk3_sabers.sndshd", shaders ) &&
			   WriteText( "jobs/sabers.txt", jobs ) && WriteText( "def/jk3_sabers.def", definitions );
	}
	if ( task == "arsenal" ) {
		return ExportArsenalBatch( assets, true );
	}
	if ( task == "hud-holdables" ) {
		return HoldableLabels( assets );
	}
	if ( task == "saber-menu" && args.Argc( ) == 4 ) {
		return ExportSaberMenu( assets );
	}
	if ( task == "moves" && args.Argc( ) == 4 ) {
		return ExportAcademyMoves( assets );
	}
	if ( task == "character" && args.Argc( ) == 5 ) {
		return Character( assets, args.Argv( 4 ) );
	}
	if ( task == "duelists" || task == "duelists-plan" || task == "academy_reborn" ) {
		return Duelists( assets, task );
	}
	if ( task == "companion-plan" ) {

		castLibrary_t companion;
		idStr		  jobs;
		return CastAnimations( assets, companionExport, false, companion, &jobs, "rosh_penin" ) &&
			   WriteText( "jobs/companion.txt", jobs );
	}
	if ( task == "jaden" || task == "rosh_penin" ) {
		idStr definition;
		const idStr path = "def/jk3_" + task + ".def";
		if ( !Actor( assets, task, task, definition ) ) {
			return false;
		}
		if ( task == "jaden" ) {
			return WriteText( path, definition );
		}
		if ( !PublishWalkIKDefinition( "q3campaign/" + path, definition ) ) {
			return false;
		}
		common->Printf( "jkxQ3Convert: campaign output %s\n", path.c_str( ) );
		return true;
	}
	if ( task == "cast-list" ) {
		return args.Argc( ) == 4 && CastList( assets );
	}
	if ( ( task == "cast" || task == "cast-plan" ) && args.Argc( ) == 5 ) {
		const idStr		  stem	= args.Argv( 4 );
		if ( !idGameDirPolicy::IsPortableSegment( stem ) || !stem.Icmp( introExport.stem ) ||
			 !stem.Icmp( companionExport.stem ) ) {
			return false;
		}
		const idStr		   prefix = stem + "_";
		const castExport_t job	  = { stem.c_str( ), prefix.c_str( ) };
		return SceneCast( assets, job, task == "cast-plan" );
	}
	if ( task == "followup" || task == "followup-plan" ) {
		return FollowupCast( assets, task == "followup-plan" );
	}
	if ( task == "cast" || task == "students" || task == "cast-plan" || task == "students-plan" ) {
		return Cast( assets, task.Find( "students" ) == 0, task.Find( "-plan" ) > 0 );
	}
	if ( task == "footsteps" ) {
		return FootstepSounds( assets );
	}
	if ( task == "portraits" || task == "portraits-plan" ) {
		return Portraits( task == "portraits-plan" );
	}
	if ( task == "selection" ) {
		return Selection( assets );
	}
	if ( task == "presentation" ) {
		return Presentation( assets );
	}
	if ( task == "captions" ) {
		return Script( assets, args );
	}
	return task == "environment" && Environment( assets );
}
} // namespace q3converter
