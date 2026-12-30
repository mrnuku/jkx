// Copyright (C) 2026 JKX
// Native compiler-input export. Source brush planes remain in world coordinates.
#ifndef __Q3_CONVERTER_MAP_H__
#define __Q3_CONVERTER_MAP_H__
#include "Q3Geometry.h"
#include "Q3Entities.h"
#include "Q3Remap.h"
#include "Q3Roff.h"
class idDict;
class idFile;

namespace q3converter {
// The SP rigs keep their retail GLM leaves. MP and independent scene
// exports have distinct animation and attachment contracts.
inline const char *CampaignGun( bool web ) {
	return web ? "eweb_model" : "turret_chair";
}

class retainedLightSet_t;
class procAreaView_t;
class worldTriangleTrace_t;
struct ambientLight_t;
struct sunLight_t;
struct mapSurfaceLight_t;
struct lightRaySettings_t;
enum mapError_t {
	MAP_OK,
	MAP_BAD_INPUT,
	MAP_GEOMETRY_ERROR,
	MAP_WRITE_ERROR,
	MAP_OUTPUT_LIMIT,
	MAP_STRUCTURAL_ERROR,
	MAP_LIGHT_ROLE_CONFLICT
};

struct mapFog_t {
	int	  sourceFog;
	float origin[ 3 ];
	float radius[ 3 ];
	float rotation[ 9 ];
	float color[ 3 ];
	float depth;
	bool  global;
};

// Validate decimal inline brush indices before looking up the BSP record.
inline bool ModelIndex( const char *text, int count, int &value ) {
	value = 0;
	if ( text == NULL || text[ 0 ] == '\0' ) {
		return false;
	}
	for ( int i = 0; text[ i ] != '\0'; ++i ) {
		const int digit = text[ i ] - '0';
		if ( digit < 0 || digit > 9 || value > ( 0x7fffffff - digit ) / 10 ) {
			return false;
		}
		value = value * 10 + digit;
	}
	return value < count;
}

enum mapActorKind_t {
	MAP_ACTOR_NONE,
	MAP_ACTOR_JAN,
	MAP_ACTOR_JAN_CROUCH_READY,
	MAP_ACTOR_JAN_LIFT_READY,
	MAP_ACTOR_JAN_ARMED_READY,
	MAP_ACTOR_STORMTROOPER,
	MAP_ACTOR_BASE_AMBUSH_GUARD,
	MAP_ACTOR_BASE_SECURITY_OFFICER,
	MAP_ACTOR_CINEMATIC_JAN,
	MAP_ACTOR_CINEMATIC_KYLE,
	MAP_ACTOR_CINEMATIC3_KYLE,
	MAP_ACTOR_CINEMATIC3_JAN,
	MAP_ACTOR_CINEMATIC3_MOTHMA
};

static const int MAX_KEJIM_BEAM_TRAIN_CORNERS = 16;

struct mapBeamTrainCorner_t {
	float wait;
	float flags;
	float origin[ 3 ];
	float speed;
	char  fire[ 64 ];
};

enum mapPickupKind_t {
	MAP_PICKUP_NONE,
	MAP_PICKUP_SHIELD_SMALL,
	MAP_PICKUP_SHIELD_LARGE,
	MAP_PICKUP_BACTA,
	MAP_PICKUP_GOGGLES,
	MAP_PICKUP_BATTERY,
	MAP_PICKUP_BLASTER_AMMO
};

enum mapFloorStationKind_t {
	MAP_FLOOR_STATION_NONE,
	MAP_FLOOR_STATION_SHIELD,
	MAP_FLOOR_STATION_AMMO,
	MAP_FLOOR_STATION_HEALTH
};

enum mapRackKind_t {
	MAP_RACK_NONE,
	MAP_RACK_AMMO,
	MAP_RACK_GUN
};

struct mapActorBehavior_t {
	char key[ 32 ];
	char function[ 128 ];
};

struct mapScriptRunner_t {
	idList<mapActorBehavior_t> actorBehaviors;
	bool AddBehavior( const char *key, const char *function );
	const char *Behavior( const char *key, const char *existing = "" ) const;

	bool				  campaignBrush;
	bool				  brushMotion;
	char				  sourceModelClass[ 40 ];
	int					  modelFlags;
	char				  replacementStem[ 160 ];
	int					  replacementMask;
	bool				  cargo;
	int					  cargoDrops;
	mapRackKind_t		  rackKind;
	int					  rackFlags;
	char				  placedSource[ 256 ];
	char				  placedModel[ 256 ];
	float				  placedScale[ 3 ];
	float				  placedCullOffset;
	float				  placedCullScale[ 3 ];
	float				  placedExtents[ 3 ];
	bool				  academyStatic;
	float				  placedAngles[ 3 ];
	float				  placedAxis[ 3 ][ 3 ];
	float				  placedBounds[ 2 ][ 3 ];
	bool				  placedSolid;
	bool				  placedScenery;
	bool				  placedFrameZero;
	char				  throwTarget[ 128 ];
	char				  actorOpenTarget[ 128 ];
	int					  throwFlags;
	float				  throwGravity;
	float				  throwMass;
	float				  throwHealth;
	bool				  faller;
	int					  fallerInterval;
	int					  fallerFudge;
	int					  modelFrames;
	bool				  forceVisible;
	bool				  securityCamera;
	bool				  linearAimTrain;
	int					  securityFlags;
	int					  securityWaitMs;
	int					  securityNextEntity;
	float				  securityAxis[ 9 ];
	float				  securityBaseYaw;
	char				  securityAim[ 128 ];
	char				  securityOutput[ 3 ][ 128 ];
	mapFloorStationKind_t floorStation;
	int					  floorStationCharge;
	int					  floorStationFlags;
	int	  sourceEntity;
	float origin[ 3 ];
	char  targetName[ 128 ];
	char  scriptTargetName[ 128 ];
	char			 sourceScript[ 512 ];
	char  relayTarget[ 128 ];
	char  counterTarget2[ 128 ];
	int	  count;
	float delay;
	float wait;
	bool  inactive;
	bool  runOnActivator;
	bool  changesActiveState;
	bool  activeState;
	bool				  siegeTarget;
	bool				  siegeDecomplete;
	bool				  siegeEnd;
	bool				  siegeItem;
	char				  siegeIcon[ 256 ];
	int					  siegeSide;
	int					  siegeObjective;
	bool				  radarHidden;
	bool  counter;
	bool  checkpoint;
	bool				  secret;
	char			 nextMap[ 128 ];
	char				  exitSpawnTarget[ 128 ];
	char				  tierStory[ 12 ];
	char				  storyHead[ 64 ];
	char				  saberMenu[ 12 ];
	char				  weaponMenu[ 12 ];
	char				  exitFlags[ 12 ];
	bool				  worldTarget;
	bool				  relayCallback;
	bool				  worldSpawn;
	bool				  arenaSpawn;
	bool				  arenaRunner;
	bool				  siegeOnly;
	bool				 cinematicSkip;
	int					  skipIndex;
	bool				 crystalCallback;
	bool				 crystalPod;
	bool				 campaignBoundary;
	int					  triggerFlags;
	int	  triggerModel;
	int					 navigationObstacleModel;
	bool				  toggleFloor;
	int					 toggleActorClipModel;
	char				 locationName[ 128 ];
	int					  locationModel;
	float triggerYaw;
	float triggerRandom;
	bool  triggerFacing;
	bool  triggerUse;
	bool				  aimUseReplacesTouch;
	char				  triggerExitTarget[ 128 ];
	float				  triggerExitDelay;
	bool  triggerNPCOnly;
	bool			 triggerAnyActor;
	char  triggerNPCName[ 128 ];
	char				 triggerSound[ 128 ];
	bool  triggerCallback;
	mapActorKind_t	 actorKind;
	bool			 actorCinematic;
	bool				 actorHandProps;
	float			 actorYaw;
	float				  actorRadius;
	int					  actorCount;
	int					  actorHealth;
	bool			 actorInitialCrouch;
	bool			 actorSpawnCallback;
	char				 actorSpawnDef[ 48 ];
	bool				  randomCultist;
	bool				  noJediDelay;
	char				 actorSpawnFunction[ 64 ];
	char				 actorAngerFunction[ 64 ];
	char				  actorMindTrickFunction[ 64 ];
	char				  actorDeathFunction[ 64 ];
	char				  actorAttackFunction[ 64 ];
	char				  actorVictoryFunction[ 64 ];
	char				 actorUseFunction[ 64 ];
	char				  actorPainFunction[ 64 ];
	char				 actorNavParameter[ 64 ];
	char				 actorSecondNavParameter[ 64 ];
	char				 actorThirdNavParameter[ 64 ];
	char				  actorFifthNavParameter[ 64 ];
	bool				 actorUseOnPain;
	int					  actorSpawnFlags;
	float				  actorDelay;
	float				  actorWait;
	bool				 actorSpawnCombat;
	bool				 actorSpawnRemovalAlias;
	char				  actorRemoveTarget[ 128 ];
	char				  actorAwakeScript[ 128 ];
	char				  actorLostEnemyScript[ 128 ];
	bool				 actorSpawnOnStart;
	bool				  checkSpawnFloor;
	bool				 actorSpawnPatrol;
	int					 excludedSkills;
	int				 actorSpawnParm1;
	bool				  combatPoint;
	int					  combatPointFlags;
	int	  navGoalSize;
	float navGoalRadius;
	bool  navGoalSolidOK;
	int	  usableModel;
	bool				  wallBrush;
	bool				  worldBrush;
	bool				  staticBrush;
	int					  brushFlags;
	int					  brushHealth;
	char				  brushTarget2[ 128 ];
	bool				  playerUseBrush;
	bool				 alwaysOnUseBrush;
	bool  shaderFrames;
	bool				  aimUse;
	bool				  consoleSymbolOverlay;
	bool				  securityDisplay;
	int	  shaderEndFrame;
	bool				 staticFrameModel;
	float				 staticFrameYaw;
	bool  usableCallback;
	bool  slidingDoor;
	bool				  binaryButton;
	bool				  periodicMover;
	bool				  brushTrain;
	bool				  railTrack;
	bool				  railLane;
	bool				  railMover;
	int					  railVolume;
	bool				  platform;
	bool			   mouseSpawner;
	bool				  mouseOneShot;
	int					 beamTrainCount;
	bool				 beamTrainLoop;
	bool				 beamTrainStartOn;
	mapBeamTrainCorner_t beamTrainCorners[ MAX_KEJIM_BEAM_TRAIN_CORNERS ];
	char				 movingBeamTarget[ 64 ];
	bool			 fixedBeam;
	bool				 walkwayTrail;
	const char			 *walkwayTrailEffect;
	float				 walkwayTrailAim[ 3 ];
	float			 fixedBeamEndpoint[ 3 ];
	int				 fixedBeamDamage;
	int				 fixedBeamWait;
	int				 fixedBeamRandom;
	bool				 shotSwitch;
	float				 shotSwitchBounds[ 2 ][ 3 ];
	bool  scriptedMover;
	bool				 walkwayRoffBreak;
	bool				 noDrawBreakable;
	bool				 canonicalCoreShield;
	bool				 moverUseCallback;
	int					 numericParmCount;
	int					  numericParms[ 4 ];
	idList<roffClip_t> scriptedRoffs;
	idList<flightClip_t>  namedRoffs;
	bool				  visualMover;
	bool				  collisionOnlyMover;
	bool			   cinematicCrystal;
	float			   cinematicCrystalYaw;
	char			 scriptedModel[ 128 ];
	char				 alternateModel[ 128 ];
	char			 scriptedModelParms[ 2 ][ 64 ];
	float			 scriptedModelBounds[ 2 ][ 3 ];
	bool			 baseSecurityPanel;
	char				  keyMessage[ 128 ];
	char				  keyPickupSound[ 128 ];
	char				  keyFailSound[ 128 ];
	char				  keyPassSound[ 128 ];
	bool				  campaignPickup;
	bool				  campaignCarrier;
	bool				  tripMine;
	bool				  tripMineStartOn;
	int					  tripMineFlags;
	bool				  plantedBomb;
	bool				  omitHazard;
	char				  bombRunSound[ 128 ];
	mapPickupKind_t		 pickupKind;
	int					  pickupCount;
	bool				  pickupSuspended;
	int					  arsenalPickupSlot;
	bool				  arsenalAmmoOnly;
	int					  arsenalPickupCount;
	int					  arsenalPickupFlags;
	int				 securityKey;
	bool			 securityKeyRelease;
	bool			 hologram;
	bool  referenceTag;
	char				  tagOwner[ 128 ];
	bool			 cameraTrackCorner;
	bool			 lookPoint;
	char			 cockpitSound[ 128 ];
	bool				 cinematicAudio;
	bool				 sourceOneShotSpeaker;
	bool				 sourceSpeakerGlobal;
	bool				 cinematicMusic;
	bool				 stageLoopSpeaker;
	bool				 speakerOnActivator;
	bool  cameraTag;
	float cameraAxis[ 9 ];
	bool  breakable;
	bool				  breakableGrate;
	bool				  breakableGlass;
	bool				  breakableThin;
	bool				  maglock;
	bool				  maglockEffect;
	bool				  gasTank;
	int					  gasDamage;
	int					  gasRadius;
	char				  gasEffect[ 160 ];
	char				  gasFlame[ 160 ];
	bool				  siegeBrush;
	bool				  useNotBreak;
	int					  teamNoDamage;
	int					  teamOwner;
	bool				  showHealth;
	bool  breakableHeavy;
	bool				  breakableNoExplosion;
	bool				  breakableSaberOnly;
	int					 aimPropModel;
	int	  breakableHealth;
	int					  breakableSplashDamage;
	int					  breakableSplashRadius;
	char			 breakableSound[ 128 ];
	char				  glassMaterial[ 128 ];
	char				 breakableModel[ 128 ];
	bool				  breakableUsesAuthoredBounds;
	bool				  projectileShield;
	bool				  externalBrushClip;
	char				  painTarget[ 128 ];
	const char			 *breakableWreck;
	bool				 toggleBrushOutput;
	bool  doorLocked;
	bool				  doorStartOpen;
	bool  doorCrusher;
	bool				 doorToggle;
	bool				 doorSupplyKey;
	char				 doorSupplySounds[ 2 ][ 128 ];
	char				 doorTeam[ 32 ];
	bool				 doorTeamMember;
	float doorDirection;
	float doorSpeed;
	float doorLip;
	float doorDamage;
	char  doorTargets[ 3 ][ 128 ];
	char  doorSounds[ 3 ][ 128 ];
	bool  doorSoundSet;
};

// A scripted receiver replaces the generic SP runner. Its dedicated
// media are exported by that receiver, even when the source has fxFile.
inline bool ScriptOwnsRunner( bool multiplayer, const mapScriptRunner_t *runners, int count, int source ) {
	if ( !multiplayer ) {
		for ( int i = 0; i < count; ++i ) {
			if ( runners[ i ].sourceEntity == source ) {
				return true;
			}
		}
	}
	return false;
}

inline constexpr char PROVISIONAL_SURFACE_RAMP_DESCRIPTION[] = "JKX provisional surface projector";

struct mapReport_t;
class brushSiblingIndex_t;

struct mapVolumeCue_t {
	int			sourceEntity;
	idStr		key;
	char		shader[ 256 ];
};

struct mapPortal_t {
	int	  entity	  = -1;
	int	  shader	  = -1;
	float normal[ 3 ] = { };
	float distance	  = 0;
};

enum weatherBinding_t {
	WEATHER_RAIN,
	WEATHER_SNOW,
	WEATHER_DUST,
	WEATHER_FOG,
	WEATHER_HAZE,
	WEATHER_HAZE2,
	WEATHER_LIGHTNING,
	WEATHER_IMPACT,
	WEATHER_THUNDER1,
	WEATHER_THUNDER2,
	WEATHER_THUNDER3,
	WEATHER_THUNDER4,
	WEATHER_THUNDER_CLOSE1,
	WEATHER_THUNDER_CLOSE2,
	WEATHER_SABER_FIZZ,
	WEATHER_ACID_FIZZ,
	WEATHER_BREATH,
	WEATHER_WATERBREATH,
	WEATHER_BINDINGS
};

struct mapEffectMotion_t {
	int					 sourceEntity;
	idList<flightClip_t> tracks;
};

struct brushProjection_t {
	int brush, plane;
};

struct mapSettings_t {
	const char					 *objectImpactRoot				   = NULL;
	bool						  objectHurt					   = false;
	const char					 *weatherMedia[ WEATHER_BINDINGS ] = { };
	const idList<mapPortal_t>	 *portals	 = NULL;
	const idList<mapVolumeCue_t> *volumeCues = NULL;
	const idList<mapRemap_t>	 *remaps	 = NULL;
	const char ( *railSounds )[ 128 ] = NULL;
	bool inlineWorld = false;
	// In the brush-world trial these arrays belong to the scene exporter.
	const char *const	*brushMaterials																			= NULL;
	brushSiblingIndex_t *brushSiblings																			= NULL;
	const bool			*terrainBlends																			= NULL;
	bool ( *brushTextureMatrix )( const bspView_t &, const collisionHull_t &, const collisionSide_t &,
								  const bspSurface_t &, float[ 2 ][ 3 ], const mapSettings_t &, mapReport_t &, float *,
								  bool )																		= NULL;
	bool ( *entityTextureMatrix )( const bspView_t &, const collisionSide_t &, const bspSurface_t &, const float *,
								   float[ 2 ][ 3 ], const mapSettings_t &, mapReport_t & )						= NULL;
	bool ( *nonBlockingFace )( const bspView_t &, const collisionHull_t &, const collisionSide_t &,
							   const bspSurface_t &, float[ 2 ][ 3 ], idList<bspPlane_t> &, idList<int> *,
							   const mapSettings_t &, mapReport_t & )											= NULL;
	idList<brushProjection_t> *projectedSurfaces																= NULL;
	idList<bool> *nativeSurfaces																				= NULL;
	const char *jk2PlayerDefinition = NULL;
	bool		  academyScene																					= false;
	// Optional source metadata for typed collision-helper declarations. When set,
	// WriteMap requires the same BSP instance used by this declaration set.
	const bspView_t	   *surfaceSource	= NULL;
	const char		   *sourceBspSha256 = NULL;
	geometrySettings_t geometry;
	uint64_t		   outputLimit	  = 512u * 1024u * 1024u;
	const char		   *assetNamespace	  = "jk2";
	const char		   *materialPrefix	  = "textures/jk2/collision";
	const char		  *renderModel	  = NULL;
	const char		   *campaignModelStem = NULL;
	bool				installedGuns	  = false;
	idFile			   *asteroidDefs	  = NULL;
	const entityView_t *entities	   = NULL;
	// Borrowed native poses, in strictly increasing source-entity order.
	const struct mapStart_t *starts		= NULL;
	int						 startCount = 0;
	const mapFog_t			*fogs		= NULL;
	int						 fogCount	= 0;
	bool					 structuralCells = false;
	const retainedLightSet_t *retainedLights  = NULL;
	const ambientLight_t	 *ambient		  = NULL;
	const sunLight_t		 *suns			  = NULL;
	int						  sunCount		  = 0;
	const lightRaySettings_t *pointTrim		  = NULL;
	const worldTriangleTrace_t *worldTriangles	   = NULL;
	const procAreaView_t	 *projectorAreas	 = NULL;
	const lightRaySettings_t *spotTrim		  = NULL;
	const mapSurfaceLight_t	 *surfaceLights		= NULL;
	int						  surfaceLightCount = 0;
	const char				 *surfaceLightPrefix = NULL;
	bool						skipProvisionalRamps = false;
	bool					  bakeOnlyPoints	 = false;
	bool					  groupPoints		 = false;
	const idList<flightClip_t> *arenaRoffs			 = NULL;
	const idList<mapEffectMotion_t> *effectMotions		  = NULL;
	const idDict			   *behaviorPrograms	 = NULL;
	const idList<int>		   *vehicleCallbacks	 = NULL;
	const mapScriptRunner_t	   *scriptRunners		 = NULL;
	int						  scriptRunnerCount	 = 0;
	bool						jk2TavionDuel		 = false;
	bool						multiplayerArena	 = false;
	int							botLevelFlags		 = -1;
	bool					  jk2Campaign		 = false;
};

const char *WorldTargetClass( const entityView_t &entities, int index, bool academy, bool multiplayer );
bool GiveOnlyItem( const entityView_t &entities, const char *name );
const char *PlayerStartClass( const entityView_t &entities, int index, bool academy, bool multiplayer );
const char *VehicleProfile( const entityView_t &entities, int index, bool arena );

struct mapStart_t {
	int	  sourceEntity;
	float origin[ 3 ];
	float rotation[ 9 ];
	char  campaignTarget[ 128 ];
	char  spawnGroup[ 128 ];
};

enum encounterDecision_t {
	ENCOUNTER_ELIGIBLE,
	ENCOUNTER_CINEMATIC,
	ENCOUNTER_CARRIER,
	ENCOUNTER_PROTECTED,
	ENCOUNTER_REPEAT,
	ENCOUNTER_OBJECTIVE,
	ENCOUNTER_SCRIPT,
	ENCOUNTER_UNSUPPORTED,
	ENCOUNTER_DECISIONS
};

struct mapReport_t {
	int					 formationSlots[ 3 ]			   = { };
	int					 unsupportedFloors				   = 0;
	int					 encounters[ ENCOUNTER_DECISIONS ] = { };
	bool				 requiresRenderModel = false;
	mapError_t			 error = MAP_OK;
	geometryDiagnostic_t geometry;
	uint64_t			 bytesWritten		 = 0;
	uint64_t			 references			 = 0;
	uint64_t			 peakMemoryBytes	 = 0;
	int					 brushes			 = 0;
	int					 opaqueBrushes		 = 0;
	int					 nonOpaqueBrushes	 = 0;
	int					 filteredBrushes	 = 0;
	int					 sourceAreaPortals	 = 0;
	int					 nonCollisionBrushes = 0;
	int					 playerStarts		 = 0;
	int					 vehicleCount			= 0;
	int					 deferredVehicles		= 0;
	int					 sourceEntities		 = 0;
	int					 structuralBrushes	 = 0;
	int					 surfaceLightsRefreshed = 0;
	int					 retainedLights		 = 0;
	int					 trimmedPointLights	 = 0;
	uint64_t			 pointRays			 = 0;
	int					 failedLightEntity	 = -1;
	int					 failedRunner			= -1;
	int					 bakeOnlyPointLights   = 0;
	int					 areaTrimmedSpotlights = 0;
	int					 trimmedSpotlights	 = 0;
	int					 tiltedSpotlights	 = 0;
	uint64_t			 spotlightRays		 = 0;
	int					 groupedAuthoredLights = 0;
};

bool ReadPlacedTransform( const entityView_t &entities, int index, mapScriptRunner_t &runner, bool academyStatic,
						  bool multiplayer );

// Keep render batch selection consistent with world brush emission.
bool NonBlockingWorldBrush( const bspShader_t &shader );

// Writes a world collision map and optional zero-origin static render model.
// Activates supplied player-start markers, not source campaign logic or portals.
// The caller owns transactions and must discard partial output on failure.
bool WriteMap( const bspView_t &bsp, int modelIndex, idFile &file, const mapSettings_t &settings,
						mapReport_t &report );
// Writes the brush-only entity used to compile an external native collision model.
bool WriteBrushCollisionEntity( const bspView_t &bsp, int modelIndex, idFile &file, const mapSettings_t &settings,
								mapReport_t &report );
// Writes only retained world-model light entities, in full-map export order.
// The caller owns transactions and must discard partial output on failure.
bool WriteRetainedMapLights( const bspView_t &bsp, idFile &file, const mapSettings_t &settings, mapReport_t &report );
// Writes surface-light entities in full-map order, with any mover bindings.
bool WriteSurfaceMapLights( idFile &file, const mapSettings_t &settings, mapReport_t &report );
bool WriteSurfaceMapFlares( idFile &file, const mapSettings_t &settings, mapReport_t &report );
// Replaces only existing retained world-light spans. Caller owns output transaction.
bool SpliceRetainedMapLights( const char *original, int originalSize, const char *replacement, int replacementSize,
							  idFile &output, const mapSettings_t &settings, mapReport_t &report );
// Writes only the native declarations for the supplied surface-light ramp pairs.
bool WriteSurfaceLightMaterials( idFile &file, const mapSettings_t &settings, mapReport_t &report );

struct bespinLightLayout_t;
bool ValidateBespinBakeMap( const char *source, int size, const mapSettings_t &settings, mapReport_t &report );
bool WriteBespinDirectLights( idFile &entities, idFile &material, const bespinLightLayout_t &layout, const char *prefix,
							  const mapSettings_t &settings, mapReport_t &report );
// Updates the exact regenerated world-surface set, preserving authorized ramp bindings.
bool SpliceSurfaceMapLights( const char *original, int originalSize, const char *replacement, int replacementSize,
							 idFile &output, const mapSettings_t						 &settings,
							 bool ( *validateRampMaterial )( const char * ), mapReport_t &report );
bool WriteCollisionMaterials( idFile &file, const mapSettings_t &settings, mapReport_t &report );
bool WriteEntityProvenance( idFile &file, const mapSettings_t &settings, mapReport_t &report );
} // namespace q3converter
#endif
