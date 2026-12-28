# Gameplay cleanup review

## CL1 file review

Baseline paths are relative to src/game/jkx/ at cb3a3c446a. Each row records a file without a direct block target at CL0. A decision is a lead for source comparison. Reverse IDs show function-level evidence anywhere in that file at CL1. A dash means no reverse anchor. Neither column assigns implementation credit. See the [cleanup campaign](roadmap/jkx.md#gameplay-cleanup-campaign) for follow-up.

## ai

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [ai/AlertEvents.h](../../src/game/jkx/ai/AlertEvents.h) | declaration | — | AddAlertEvent Player.cpp:12244 Weapon.cpp:4300 |
| [ai/CeilingTurret.h](../../src/game/jkx/sp/ai/CeilingTurret.h) | support | world.ceiling-turret | jkxCeilingTurret contract. Native registration in CeilingTurret.cpp:18, accessors CurrentEnemy, AttackDebounceTime, ProtectedTeam |
| [ai/DroidDeath.h](../../src/game/jkx/ai/DroidDeath.h) | decision | — | DroidDeathOffset uses source actor origin, separate mouse and heavy offsets. See Gonk.cpp:33, GroundDroid.cpp:37. |
| [ai/EnemyContact.h](../../src/game/jkx/ai/EnemyContact.h) | decision | — | AcceptEnemy checks confusion and charm, AngerVoice separates arena push behavior. See EnemyContact.inl:7. |
| [ai/EnemySearch.h](../../src/game/jkx/ai/EnemySearch.h) | decision | — | HiddenFromSearchSP evaluates range and target-relative direction. See NPC.cpp:3831. |
| [ai/Facing.h](../../src/game/jkx/ai/Facing.h) | decision | — | FacingExactSP tests incoming pitch and yaw before decay, FastAimJK3SP specializes. See Facing.inl:80. |
| [ai/FollowerAim.inl](../../src/game/jkx/ai/FollowerAim.inl) | decision | — | FollowerAimPoint shares a deadline with TurnFollowerAim. See NPC_Weapon.cpp:122, JediFollow.inl:205. |
| [ai/FullName.h](../../src/game/jkx/ai/FullName.h) | decision | — | InitSpawnerFullName supplies Humanoid Lifeform, CopySpawnerFullName preserves profile precedence. See NPCSpawner.cpp:22, CinematicSpawner.cpp:27. |
| [ai/GalakMech.h](../../src/game/jkx/sp/ai/GalakMech.h) | declaration | — | jkxGalakMech contract. Native registration in GalakMech.cpp:15 |
| [ai/Gaze.h](../../src/game/jkx/ai/Gaze.h) | decision | — | ReleaseLook expires strictly after deadline and distinguishes actors. See NPC.cpp:362. |
| [ai/Gonk.h](../../src/game/jkx/sp/ai/Gonk.h) | declaration | — | jkxGonk contract. Native registration in Gonk.cpp:8 |
| [ai/GroundDroid.h](../../src/game/jkx/ai/GroundDroid.h) | declaration | — | jkxGroundDroid contract. Native registration in GroundDroid.cpp:12 |
| [ai/ImperialProbe.h](../../src/game/jkx/ai/ImperialProbe.h) | declaration | — | jkxImperialProbe contract. Native registration in ImperialProbe.cpp:16 |
| [ai/Interrogator.h](../../src/game/jkx/ai/Interrogator.h) | declaration | — | jkxInterrogator contract. Native registration in Interrogator.cpp:14 |
| [ai/Investigation.h](../../src/game/jkx/ai/Investigation.h) | decision | — | HostileDanger filters client team and self, DangerResponse selects reaction. See AlertEvents.cpp:266. |
| [ai/Jedi.h](../../src/game/jkx/ai/Jedi.h) | decision | saber.playback | jkxJedi::SaberMarkHilt chooses offhand starting index 8 Jedi.cpp:517. |
| [ai/JediJumpPolicy.h](../../src/game/jkx/ai/JediJumpPolicy.h) | decision | jedi.flip-clearance | JediJumpSegmentMask removes bot clip only for descending arcs. See JediJump.h:33. |
| [ai/JediPredictionPolicy.h](../../src/game/jkx/ai/JediPredictionPolicy.h) | decision | — | JediEnemyLead projects 0.3 seconds, separate JediStrikeRangeJK3SP approach bands. See JediPrediction.h:25. |
| [ai/Ladder.h](../../src/game/jkx/ai/Ladder.h) | decision | — | LadderCommand permits vertical control, arena requires water content. See AI_Move.cpp:56. |
| [ai/Mark.h](../../src/game/jkx/ai/Mark.h) | declaration | — | jkxMark contract. Native registration in Mark.cpp:15 |
| [ai/MouseDroid.h](../../src/game/jkx/ai/MouseDroid.h) | declaration | — | jkxMouseDroid contract. Native registration in MouseDroid.cpp:10 |
| [ai/MouseSpawner.h](../../src/game/jkx/sp/ai/MouseSpawner.h) | declaration | — | jkxMouseSpawner contract. Native registration in MouseSpawner.cpp:8 |
| [ai/NPC.h](../../src/game/jkx/ai/NPC.h) | decision | — | jkxNPC::ContactFall gates living unmounted actors before BeginFall SpecialContact.inl:93. |
| [ai/NPCPain.h](../../src/game/jkx/ai/NPCPain.h) | decision | npc.pain | NPCPainChance uses post-hit health and halves the Desann chance. See GroundDroid.cpp:56, ImperialProbe.cpp:79. |
| [ai/PortableSentry.h](../../src/game/jkx/ai/PortableSentry.h) | support | npc.portable-target | jkxPortableSentry contract. Native registration in PortableSentry.cpp:19, accessors DeploymentSideMP, CurrentEnemy, AttackDebounceTime, Ammo, Owner |
| [ai/ProbeCombat.h](../../src/game/jkx/ai/ProbeCombat.h) | declaration | — | ProbeStrafe and ProbeFire ImperialProbe.cpp:256 and Airborne.inl:75 |
| [ai/RoutePolicy.h](../../src/game/jkx/ai/RoutePolicy.h) | decision | — | WithinNodeRadius tests strict height +/-18 and radial distance, review Academy danger costs separately. See Waypoints.cpp:406. |
| [ai/Sentry.h](../../src/game/jkx/ai/Sentry.h) | decision | npc.flying-sentry | jkxSentry::CheckActions suppresses native idAI action selection via override, see Sentry.cpp registration. Check SDK virtual reachability before credit. |
| [ai/SightGrid.h](../../src/game/jkx/ai/SightGrid.h) | declaration | — | DirectedLightLevel SightGrid.cpp:65 NPC.cpp:4618 |
| [ai/Squad.h](../../src/game/jkx/ai/Squad.h) | declaration | — | CurrentCommander Squad.cpp:130 NPC.cpp:5691 |
| [ai/Victory.h](../../src/game/jkx/ai/Victory.h) | decision | — | VictoryOwner requires an Academy client for arena victory, VictoryReady uses strict deadline. See NPC.cpp:5663. |
| [ai/WaypointRanks.h](../../src/game/jkx/ai/WaypointRanks.h) | decision | — | ArenaPathsDue waits four retail frames and a strict deadline, CalculatePathRanks computes paths. See Waypoints.cpp:1069. |
| [ai/Waypoints.h](../../src/game/jkx/ai/Waypoints.h) | decision | — | ReachedSearchGoal differs between downhill search and squared-distance wander. See NPC.cpp:3402. |

## combat

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [combat/Death.h](../../src/game/jkx/combat/Death.h) | declaration | — | FallingDeath Death.inl:137 DeathReaction.h:24 |
| [combat/Ledge.h](../../src/game/jkx/combat/Ledge.h) | decision | — | LedgeFallLevel suppresses a fall for floor hits on the 256-unit probe. See LedgeDive.inl:33. |
| [combat/LedgeDive.h](../../src/game/jkx/combat/LedgeDive.h) | declaration | — | DeathLedgeDive LedgeDive.inl:71 DeathReaction.h:29 |
| [combat/Pain.h](../../src/game/jkx/combat/Pain.h) | declaration | — | PickSaberPainAnim Pain.inl:25 NPC.cpp:1937 |

## common

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [common/entity/BrushChunk.h](../../src/game/jkx/common/entity/BrushChunk.h) | declaration | — | jkxBrushChunk contract. Native registration in BrushChunk.cpp:8 |
| [common/gamesys/MusicTokens.h](../../src/game/jkx/common/gamesys/MusicTokens.h) | decision | — | ParseTargetMusic tokenizes intro and optional loop, consumed in score and native export. See Score.cpp:57, Q3Convert.cpp:3532. |
| [common/weapon/DisruptorImpact.h](../../src/game/jkx/common/weapon/DisruptorImpact.h) | declaration | — | jkxDisruptorImpact contract. Native registration in DisruptorImpact.inl:4 |
| [common/weapon/WeaponE11.h](../../src/game/jkx/common/weapon/WeaponE11.h) | declaration | — | jkxWeaponE11 contract. Native registration in WeaponE11.cpp:6 |
| [common/weapon/WeaponFlechette.h](../../src/game/jkx/common/weapon/WeaponFlechette.h) | declaration | — | jkxWeaponFlechette contract. Native registration in WeaponFlechette.cpp:9 |
| [common/weapon/WeaponRepeater.h](../../src/game/jkx/common/weapon/WeaponRepeater.h) | declaration | — | jkxWeaponRepeater contract. Native registration in WeaponRepeater.cpp:9 |

## entity

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [entity/AmbientSet.h](../../src/game/jkx/entity/AmbientSet.h) | declaration | — | jkxAmbientSet WorldSpawn.h:4 AmbientSet.cpp:3 |
| [entity/AmbientSetPolicy.h](../../src/game/jkx/entity/AmbientSetPolicy.h) | decision | — | AmbientFadeVolume truncates incoming volume before complementing it. See AmbientSet.cpp:60. |
| [entity/BinaryMover.h](../../src/game/jkx/entity/BinaryMover.h) | declaration | — | jkxBinaryMover contract. Native registration in BinaryMover.cpp:7 |
| [entity/CinematicMusic.h](../../src/game/jkx/entity/CinematicMusic.h) | declaration | — | jkxCinematicMusic contract. Native registration in CinematicMusic.cpp:8 |
| [entity/CloudLayer.h](../../src/game/jkx/entity/CloudLayer.h) | decision | — | Radius applies disk or tube profile and Height reverses bend for tube. See Weather.cpp:289. |
| [entity/Disintegration.h](../../src/game/jkx/entity/Disintegration.h) | declaration | — | jkxDisintegration Disintegration.inl:2 Corpse.cpp:9 |
| [entity/FixedBeam.h](../../src/game/jkx/sp/entity/FixedBeam.h) | declaration | — | jkxFixedBeam contract. Native registration in FixedBeam.cpp:10 |
| [entity/FloorStation.h](../../src/game/jkx/entity/FloorStation.h) | decision | — | DisplaysReserve requires publishReserve and reserveKnown ClassicHud.cpp:224. |
| [entity/Glass.h](../../src/game/jkx/entity/Glass.h) | declaration | — | jkxGlass contract. Native registration in Glass.cpp:9 |
| [entity/GlassPolicy.h](../../src/game/jkx/entity/GlassPolicy.h) | decision | — | GlassHealth preserves explicit health under INVINCIBLE. See Glass.cpp:15. |
| [entity/GlassPolygon.h](../../src/game/jkx/entity/GlassPolygon.h) | decision | — | SaberFragmentJK3MP filters arena shards and CubeCornerJK3MP orders faces, separate common grid math. See ArenaPolygon.inl:275. |
| [entity/HallTrail.h](../../src/game/jkx/sp/entity/HallTrail.h) | declaration | — | jkxHallTrail contract. Native registration in HallTrail.cpp:8 |
| [entity/HallTrailPulse.h](../../src/game/jkx/sp/entity/HallTrailPulse.h) | declaration | — | jkxHallTrailPulse contract. Native registration in HallTrailPulse.cpp:7 |
| [entity/IonCannon.h](../../src/game/jkx/sp/entity/IonCannon.h) | declaration | — | jkxIonCannon contract. Native registration in IonCannon.cpp:10 |
| [entity/IonCannonPolicy.h](../../src/game/jkx/entity/IonCannonPolicy.h) | decision | — | IonCannonWait defaults to 1500 and clamps low values at 500. See IonCannon.cpp:97. |
| [entity/Laser.h](../../src/game/jkx/entity/Laser.h) | declaration | — | jkxLaser contract. Native registration in Laser.cpp:13 |
| [entity/LaserArm.h](../../src/game/jkx/sp/entity/LaserArm.h) | declaration | — | jkxLaserArm contract. Native registration in LaserArm.cpp:10 |
| [entity/LaserArmPolicy.h](../../src/game/jkx/entity/LaserArmPolicy.h) | decision | — | LaserArmStep scales authored speed and LaserHeadPitch wraps the angle. See LaserArm.cpp:108. |
| [entity/LightSwitch.h](../../src/game/jkx/entity/LightSwitch.h) | declaration | — | jkxLightSwitch contract. Native registration in LightSwitch.cpp:12 |
| [entity/LocalSoundSet.h](../../src/game/jkx/entity/LocalSoundSet.h) | decision | — | PlayLocalSet redraws wait threshold even outside radius, uses half-radius attenuation. See AmbientSetPolicy.h:23, Speaker.cpp:211. |
| [entity/Maglock.h](../../src/game/jkx/entity/Maglock.h) | declaration | — | jkxMaglock contract. Native registration in Maglock.cpp:8 |
| [entity/MapShooter.h](../../src/game/jkx/entity/MapShooter.h) | declaration | — | jkxMapShooter contract. Native registration in MapShooter.cpp:11 |
| [entity/MoverEffects.h](../../src/game/jkx/entity/MoverEffects.h) | decision | — | BrushLoopVisible distinguishes Academy SP hidden loops, BrushLightVisible tracks owner loss (2958a9f2e9). See Entity.cpp:2217. |
| [entity/MoverPolicy.h](../../src/game/jkx/entity/MoverPolicy.h) | decision | — | PlatReady and HoldPlatform preserve Outcast arena delay and health rules. See BinaryMover.cpp:81. |
| [entity/MoverUse.h](../../src/game/jkx/entity/MoverUse.h) | decision | — | InitMoverUse disables dormancy, skips flag binding in JK2MP. See BinaryMover.cpp:29, PeriodicMover.cpp:28. |
| [entity/MovingBeamTarget.h](../../src/game/jkx/sp/entity/MovingBeamTarget.h) | declaration | — | jkxMovingBeamTarget contract. Native registration in MovingBeamTarget.cpp:9 |
| [entity/Outside.h](../../src/game/jkx/entity/Outside.h) | declaration | — | jkxOutside WorldSpawn.h:5 Outside.cpp:3 |
| [entity/OutsidePolicy.h](../../src/game/jkx/entity/OutsidePolicy.h) | decision | — | WeatherOutside changes default after cloud grid initialization. See Outside.cpp:93. |
| [entity/PeriodicMover.h](../../src/game/jkx/entity/PeriodicMover.h) | support | — | AsteroidMaximumJK3MP getter Game_network.cpp:1778 |
| [entity/PortalCamera.h](../../src/game/jkx/entity/PortalCamera.h) | declaration | — | jkxPortalCamera contract. Native registration in PortalCamera.cpp:7 |
| [entity/PortalSurface.h](../../src/game/jkx/entity/PortalSurface.h) | declaration | — | jkxPortalSurface contract. Native registration in PortalSurface.cpp:8 |
| [entity/PresentationPose.h](../../src/game/jkx/entity/PresentationPose.h) | decision | — | ActorRadius selects walker and vehicle bounds, SamePoseBinding compares attachment identity. See Entity.cpp:1527. |
| [entity/Push.h](../../src/game/jkx/entity/Push.h) | declaration | — | jkxPush contract. Native registration in Push.cpp:14 |
| [entity/Speaker.h](../../src/game/jkx/entity/Speaker.h) | declaration | — | jkxSpeaker contract. Native registration in Speaker.cpp:8 |
| [entity/Spotlight.h](../../src/game/jkx/sp/entity/Spotlight.h) | declaration | — | jkxSpotlight contract. Native registration in Spotlight.cpp:11 |
| [entity/SpotlightPolicy.h](../../src/game/jkx/entity/SpotlightPolicy.h) | decision | — | SpotlightDetects checks distance from solid ray impact. See Spotlight.cpp:143. |
| [entity/Teleporter.h](../../src/game/jkx/entity/Teleporter.h) | declaration | — | jkxTeleporter contract. Native registration in Teleporter.cpp:11 |
| [entity/ToggleFloor.cpp](../../src/game/jkx/entity/ToggleFloor.cpp) | decision | world.tree-passage | jkxToggleFloor::SetBlocked adds/removes AAS obstacle on Hide/Show, recreated on restore, released on destruction. Git afb5eb1bf0, Q3Map.cpp:5528 emits toggle_floor, content/jkx/def/script_runner.def:401 registers class. Warm resolver confirmed five paths. |
| [entity/ToggleFloor.h](../../src/game/jkx/entity/ToggleFloor.h) | declaration | — | jkxToggleFloor contract. Native registration in ToggleFloor.cpp:5 |
| [entity/Train.h](../../src/game/jkx/entity/Train.h) | declaration | — | jkxTrain contract. Native registration in Train.cpp:10 |
| [entity/Usable.h](../../src/game/jkx/entity/Usable.h) | declaration | — | jkxUsable contract. Native registration in Usable.cpp:8 |
| [entity/WeaponShooter.h](../../src/game/jkx/entity/WeaponShooter.h) | declaration | — | jkxWeaponShooter contract. Native registration in WeaponShooter.cpp:17 |
| [entity/Weather.h](../../src/game/jkx/entity/Weather.h) | declaration | — | jkxWeather PlayerView.cpp:11 Weather.cpp:5 |
| [entity/Welder.h](../../src/game/jkx/sp/entity/Welder.h) | declaration | — | jkxWelder contract. Native registration in Welder.cpp:8 |
| [entity/WelderPolicy.h](../../src/game/jkx/entity/WelderPolicy.h) | decision | — | WelderAvailable restricts to campaigns, WelderDelay separates spawn and use. See Welder.cpp:14. |
| [entity/WorldTarget.h](../../src/game/jkx/entity/WorldTarget.h) | declaration | — | jkxWorldTarget contract. Native registration in WorldTarget.cpp:12 |

## force

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [force/DoorPolicy.h](../../src/game/jkx/force/DoorPolicy.h) | decision | — | DoorForceDirection handles ties at second endpoint, DoorForceCandidate filters targets. See Door.h:82. |
| [force/ThrowImpulse.h](../../src/game/jkx/force/ThrowImpulse.h) | decision | — | ThrowSpeedSP uses optional mass or 200, ThrowHoldSP clamps 50..200 ms. See NPC.cpp:2025, Impact.inl:18. |

## gamesys

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [gamesys/ClientFrame.h](../../src/game/jkx/gamesys/ClientFrame.h) | decision | — | ClientWorldEffects gates spectator and intermission in MP, FrameDamage totals channels. See Player.cpp:13204. |
| [gamesys/CommandSubject.h](../../src/game/jkx/gamesys/CommandSubject.h) | decision | — | CommandSlotMP resolves leading digits before fallback name matching. See SysCmds.cpp:6920, ArenaTeamVote.inl:30. |
| [gamesys/ForceBindings.h](../../src/game/jkx/gamesys/ForceBindings.h) | decision | force.reserve | FindForceBinding limits direct jump binding to SP. See Powers.inl:35. |
| [gamesys/ShieldShell.h](../../src/game/jkx/gamesys/ShieldShell.h) | declaration | — | shieldShell_t PlayerView.h:10 NPC.h:5 |
| [gamesys/TargetMP.h](../../src/game/jkx/gamesys/TargetMP.h) | decision | — | RoleForIconMP resolves duel side, SameDuelRoleMP filters tags. See IconManager.cpp:57. |
| [gamesys/View.h](../../src/game/jkx/gamesys/View.h) | decision | — | ChaseRangeJK3 changes default 80 to 90, FallTiltSP and damping have different scopes. See Player.cpp:19436, Mount.cpp:668. |
| [gamesys/ViewFeedback.h](../../src/game/jkx/gamesys/ViewFeedback.h) | decision | — | ExplosionShake gates Outcast MP camera shake independently of attenuation. See PlayerView.cpp:1868. |

## hud

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [hud/CampaignClock.h](../../src/game/jkx/hud/CampaignClock.h) | support | — | campaignClock_t converts milliseconds to minutes/seconds ClassicHud.cpp:39 |
| [hud/ClassicHud.h](../../src/game/jkx/hud/ClassicHud.h) | declaration | — | jkxClassicHud API Player.cpp:6424 ClassicHud.cpp:157 |
| [hud/Controls.h](../../src/game/jkx/hud/Controls.h) | decision | — | Enabled and Slot map storage and grouped bindings, Controls.inl:138 and CallVote.inl:14 uses ProposalCount. |
| [hud/Layers.h](../../src/game/jkx/hud/Layers.h) | decision | — | ShowSiegeItem and Hide2D gate arena objective and Classic player layers separately. See Model.inl:127. |
| [hud/MenuCursor.h](../../src/game/jkx/hud/MenuCursor.h) | decision | — | CursorExtent chooses 40 only in Academy arena, otherwise 48. See MenuCursor.inl:58. |
| [hud/Meter.inl](../../src/game/jkx/hud/Meter.inl) | decision | — | MeterTint and CampaignAmmoColor select Classic campaign gauge colors. See ClassicHudJK3.cpp:486, ClassicHudJK2.cpp:199. |
| [hud/Selector.h](../../src/game/jkx/hud/Selector.h) | decision | — | StripIconX and strip timing select icon layout and winner on ties. See ClassicHudJK3.cpp:414, ClassicHudJK2.cpp:122. |
| [hud/Text.h](../../src/game/jkx/hud/Text.h) | decision | — | ShowProportionalText and TextBaseline apply font blink and baseline policy. See EditField.inl:49, ArenaFont.inl:216. |
| [hud/Vehicle.h](../../src/game/jkx/hud/Vehicle.h) | decision | — | TurboHeightJK3 maps elapsed recharge to the Academy gauge. See ClassicHudJK3.cpp:576. |

## jk2mp

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [jk2mp/ArenaPickup.h](../../src/game/jkx/mp/ArenaPickup.h) | declaration | — | jkxArenaPickup Spawn/Pickup and snapshot hooks. ArenaPickup.cpp registers the idItem subclass. Check both arena users before any JK2-only placement. |
| [jk2mp/BotRoute.h](../../src/game/jkx/mp/BotRoute.h) | declaration | — | jkxBotRoute traversal and camp API used by Bot.cpp and NavMesh.cpp. BotRoute.cpp:171-192 explicitly selects by title. |
| [jk2mp/PortableShield.h](../../src/game/jkx/mp/PortableShield.h) | declaration | bots.progress | jkxPortableShield placement, field replay, geometry and owner accessor. PortableShield.cpp registers entity, Game_network.cpp replays state. |
| [jk2mp/SaberThrow.h](../../src/game/jkx/mp/SaberThrow.h) | decision | saber.catch, saber.flight-steering, saber.throw | saberThrow_t Launch/ShouldReturn governs costs, hold and return. mp/FlightState.h inherits it, mp/Player.cpp:4019 and jk3mp/ai/JediHilt.inl:317 execute it. Strong shared-MP lead. |
| [jk2mp/Scope.h](../../src/game/jkx/jk2mp/Scope.h) | decision | weapon.disruptor | disruptorScope_t::Update tracks held zoom, lock and movement cancellation. mp/Player.cpp:3206 drives this from the disruptor. Check both title settings. |
| [jk2mp/SeekerDrone.h](../../src/game/jkx/mp/SeekerDrone.h) | declaration | — | jkxSeekerDrone deployment and event API. SeekerDrone.cpp registers entity and Player.cpp calls deployment. Separate optional Siege actor branch. |
| [jk2mp/ai/BotCombat.h](../../src/game/jkx/mp/ai/BotCombat.h) | decision | — | BotReactionReadyMP, BotAcquiresMP, BotRetainsTrickedMP and BotMasterOpponentMP gate targeting in Bot.cpp, BotRoute.cpp and BotCombat.cpp. mp/ai/Bot.cpp:26-34,481 enables both rosters and enters ScanForEnemies. |
| [jk2mp/ai/BotFirePolicy.h](../../src/game/jkx/mp/ai/BotFirePolicy.h) | decision | — | BotWeaponSelectableMP, BotCombatHalfAngleMP and BotThermalFireMP select shots and ranges in BotCombat.cpp. Bot.cpp uses BotWeaponSlotMP too. |
| [jk2mp/ai/BotPersonality.h](../../src/game/jkx/mp/ai/BotPersonality.h) | decision | bots.aim | jkxBotPersonality::Handicap assigns 50/70/90 for skill under four in BotPersonality.cpp:39. AimDivisor also inline. BotPersonality.cpp:25-39 selects defaults for both games. |
| [jk2mp/ai/BotPersonalityPolicy.h](../../src/game/jkx/mp/ai/BotPersonalityPolicy.h) | decision | — | BotProtects, BotMourns and BotClaimsKill govern personality reactions. BotPersonality.cpp also consumes BotChatLine and BotTyping. |

## jk2sp

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [jk2sp/camera/MouseCamera.h](../../src/game/jkx/sp/camera/MouseCamera.h) | declaration | mission.remote-view | jkxMouseCamera accessors expose viewEntity and returnAngles to sp/camera/PlayerViewControl.inl. both campaign titles use this class, move declaration with implementation. History 94aef0f9ed. |
| [jk2sp/hud/Strip.inl](../../src/game/jkx/jk2sp/hud/Strip.inl) | decision | — | DrawStripJK2SP selects visible force or inventory strip only if the Classic menu key exists. hud/ClassicHud.cpp:230. History c26e68e9f1. |

## jk3mp

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [jk3mp/ActionCamera.h](../../src/game/jkx/jk3mp/ActionCamera.h) | decision | — | ActionSampleJK3MP and ActionBlendJK3MP set camera cadence and interpolation for Player.cpp. Check sampling and reset at view changes. |
| [jk3mp/ArenaModel.h](../../src/game/jkx/jk3mp/ArenaModel.h) | declaration | — | jkxArenaModel exposes ModelAxis plus pose and snapshot methods. Entity.cpp and Mover.cpp dispatch through ArenaModel.cpp. |
| [jk3mp/Cloak.h](../../src/game/jkx/jk3mp/Cloak.h) | decision | — | cloak_t::Admit and Update gate activation, fuel use and recharge. Cloak.inl:58 runs update only on a living nonspectator. |
| [jk3mp/Deployment.h](../../src/game/jkx/jk3mp/Deployment.h) | decision | weapon.mine | TriggersProximityJK3 and ProximityExpiredJK3 in DeployedCharge.cpp, LimitDeploymentsJK3 in Deploy.h. TrapActivationJK3 merely forwards to mp/Deployment.h. Check cross-mode use. |
| [jk3mp/DuelTeam.inl](../../src/game/jkx/jk3mp/DuelTeam.inl) | decision | modes.power-duel-switch | TeamCommandMP and ServerReceiveEvent route arena teams from MultiplayerGame.cpp. DuelTeamCommand via SysCmds.cpp:1341 gates Power Duel roles. Split common transport from Academy choices. |
| [jk3mp/ExPhysics.h](../../src/game/jkx/jk3mp/ExPhysics.h) | decision | — | GravityJK3MP and ImpactJK3MP integrate and deflect entities for AmmoSupply.cpp and ClientLimb.cpp. Verify title gates on both callers. |
| [jk3mp/Faller.h](../../src/game/jkx/jk3mp/Faller.h) | declaration | — | jkxFaller think, physics, touch and snapshot interfaces. Faller.cpp implements the registered actor. |
| [jk3mp/FallerSpawner.h](../../src/game/jkx/jk3mp/FallerSpawner.h) | declaration | — | jkxFallerSpawner schedule/create/use API bound in FallerSpawner.cpp. |
| [jk3mp/Idle.h](../../src/game/jkx/jk3mp/Idle.h) | decision | — | IdleResetJK3MP and idlePoseJK3MP_t::Queue/Initial control interruption and life/time acceptance. Idle.inl and Player.cpp consume the pose. |
| [jk3mp/LightningStrike.h](../../src/game/jkx/jk3mp/LightningStrike.h) | declaration | — | jkxLightningStrike exposes activation, strike and pause hooks implemented by LightningStrike.cpp. |
| [jk3mp/Pistol.h](../../src/game/jkx/jk3mp/Pistol.h) | decision | — | pistolIntervalJK3MP fixes 800 ms in mp/Charge.h:130 for Academy Bryar. Keep distinct from WP_BRYAR_OLD. |
| [jk3mp/Profile.h](../../src/game/jkx/jk3mp/Profile.h) | declaration | — | ArenaProfileJK3MP and ArenaPreviewJK3MP called by Game_local.cpp:7743-46, implemented on the saber menu side. |
| [jk3mp/SaberClash.h](../../src/game/jkx/jk3mp/SaberClash.h) | decision | — | SaberDefensePowerJK3MP, SaberAttackPowerJK3MP, MirrorGuardJK3MP and DisarmRollJK3MP feed SaberGuard.inl and SaberMoveController.cpp. |
| [jk3mp/SaberHilts.h](../../src/game/jkx/jk3mp/SaberHilts.h) | support | — | hiltNames maps 15 hilts plus empty to stable wire IDs. SaberLoadout.inl and SaberMenu.cpp rely on the same ordering. |
| [jk3mp/SaberMissile.h](../../src/game/jkx/jk3mp/SaberMissile.h) | decision | — | MissilePoseJK3MP and MissileCandidateJK3MP filter saber defense poses and projectiles for Player.cpp and SaberMissile.inl. |
| [jk3mp/SaberMissileImpact.h](../../src/game/jkx/jk3mp/SaberMissileImpact.h) | declaration | — | BlockMissileJK3MP NPC contact API invoked from Projectile.cpp:1285. Impact resolution is elsewhere. |
| [jk3mp/SaberMissileScan.h](../../src/game/jkx/jk3mp/SaberMissileScan.h) | declaration | — | IncomingMissileJK3MP scanner signature shared by Player.cpp and JediDefense.inl. SaberMissile.inl supplies implementation. |
| [jk3mp/SaberStyle.h](../../src/game/jkx/jk3mp/SaberStyle.h) | decision | — | saberStylesJK3MP_t::FirstValid and Correct filter allowed and paired styles in SaberLoadout.inl. Preserve partial-hilt handling. |
| [jk3mp/SiegeItem.h](../../src/game/jkx/jk3mp/SiegeItem.h) | decision | — | jkxSiegeItem::OnRadar adds a hidden-state gate to the radar flag. Carrier and pulse queries feed SiegeItem.cpp and SiegeRadar.inl. Other methods declared only. |
| [jk3mp/SiegeItemPolicy.h](../../src/game/jkx/jk3mp/SiegeItemPolicy.h) | decision | — | SiegePickup, SiegeDelivery, SiegeItemCharge and SiegeReturnDue govern touch, delivery and reset in SiegeItem.cpp. |
| [jk3mp/SiegeRound.h](../../src/game/jkx/jk3mp/SiegeRound.h) | decision | — | SiegeLimitJK3MP, SiegeTimeoutWinnerJK3MP, SiegeWinningTimeJK3MP and SiegeReplayJK3MP govern SiegeRound.inl and SiegeClock.h. |
| [jk3mp/SiegeSpawn.h](../../src/game/jkx/jk3mp/SiegeSpawn.h) | decision | — | SiegeDesiredTeamJK3MP and SiegeTeamsReadyJK3MP gate team entry and active round startup in MultiplayerGame.cpp and GameState.cpp. |
| [jk3mp/SiegeStats.h](../../src/game/jkx/jk3mp/SiegeStats.h) | decision | — | SiegeStatsDueJK3MP, Viewer/Peer and SiegeBarWidthJK3MP gate recipients, cadence and bars in SiegeStats.inl. |
| [jk3mp/SiegeSwitch.h](../../src/game/jkx/jk3mp/SiegeSwitch.h) | decision | — | siegeClassMatch_t::Consider prioritizes matching name or previous role for SiegeSwitch.inl on side changes. |
| [jk3mp/SiegeTarget.h](../../src/game/jkx/jk3mp/SiegeTarget.h) | declaration | — | jkxSiegeTarget activation and radar interface implemented by SiegeTarget.cpp and read by SiegeRadar.inl. |
| [jk3mp/SnapshotCull.h](../../src/game/jkx/jk3mp/SnapshotCull.h) | decision | — | CullSnapshotJK3MP policy consumed by Game_network.cpp. Inspect PVS eligibility separately from Crosshair.inl includes. |
| [jk3mp/Telepathy.h](../../src/game/jkx/jk3mp/Telepathy.h) | decision | force.trick | MindTrickRadiusJK3MP and MindTrickTargetJK3MP drive Academy target filtering in mp/Player.cpp. Keep campaign targeting separate. |
| [jk3mp/ai/ArenaTurret.h](../../src/game/jkx/jk3mp/ai/ArenaTurret.h) | decision | — | jkxArenaTurret::DisplayTeam falls back to alliedteam on Hoth. DisplayMaximum checks showhealth. mp/hud/ClassicHud.cpp:268-274 consumes both. |
| [jk3mp/ai/ArenaTurretHead.h](../../src/game/jkx/jk3mp/ai/ArenaTurretHead.h) | declaration | — | jkxArenaTurretHead interface used by ArenaTurret.cpp and ClassicHud.cpp. ArenaTurretHead.cpp handles the head entity. |
| [jk3mp/ai/BotPopulation.h](../../src/game/jkx/jk3mp/ai/BotPopulation.h) | decision | bots.join | CheckMinimumPlayersJK3 blocks Siege and intermission and delays population. bots/Bot.cpp:12949 and RemovalCandidateJK3 handle the roster. Compare MinimumPlayersJK2 separately. |
| [jk3mp/ai/FollowRoute.h](../../src/game/jkx/jk3mp/ai/FollowRoute.h) | decision | — | RouteLookupJK3MP, RouteCostJK3MP and RetryRouteJK3MP choose candidate paths and retry timing in Waypoints.cpp and Steering.inl. |
| [jk3mp/ai/Group.h](../../src/game/jkx/jk3mp/ai/Group.h) | decision | — | Group.inl consumes SquadContactKindJK3MP, MergeSquadsJK3MP, SquadPanicJK3MP and morale/weapon eligibility. Separate declarations from tactical policy. |
| [jk3mp/ai/Mark.h](../../src/game/jkx/jk3mp/ai/Mark.h) | decision | — | MarkMaskJK3MP restricts Mark II to three bits versus eight on Mark I. Mark.inl applies break and corpse shot tests. Verify media availability separately. |
| [jk3mp/ai/NPCSpawner.h](../../src/game/jkx/jk3mp/ai/NPCSpawner.h) | declaration | — | jkxNPCSpawner interface for NPCSpawner.cpp and script dispatch in AffectEvents.inl. Verify spawned actor versus spawner on assignment. |
| [jk3mp/ai/Steering.h](../../src/game/jkx/jk3mp/ai/Steering.h) | decision | — | DoorTriggerAllowsJK3MP and flight projection/arc tests feed Steering.inl. Locomotion.inl calls NPCSpeedJK3MP and Beast.inl uses AdvanceCreatureJK3MP. |
| [jk3mp/ai/ThrowPolicy.h](../../src/game/jkx/jk3mp/ai/ThrowPolicy.h) | decision | — | KnockDownableJK3MP excludes mounts and emplaced actors in Throw.h and Impact.inl. Throw.inl uses ThrowDeadlineJK3MP to avoid extending active holds. |
| [jk3mp/entity/AmmoSupply.h](../../src/game/jkx/jk3mp/entity/AmmoSupply.h) | declaration | — | jkxAmmoSupply think, prediction and snapshot declarations. AmmoSupply.cpp implements dropped-pack physics and item checks. |
| [jk3mp/entity/AsteroidField.h](../../src/game/jkx/jk3mp/entity/AsteroidField.h) | declaration | — | jkxAsteroidField interface for AsteroidField.cpp. Scheduling and selection owned by implementation and AsteroidPolicy.h. |
| [jk3mp/entity/AsteroidPolicy.h](../../src/game/jkx/jk3mp/entity/AsteroidPolicy.h) | decision | — | AsteroidNeeded, AsteroidInterval and CanPickAsteroid feed AsteroidField.cpp. PeriodicMover.cpp also uses AsteroidHealthJK3MP. |
| [jk3mp/entity/ScreenShake.h](../../src/game/jkx/jk3mp/entity/ScreenShake.h) | declaration | — | jkxScreenShake target and receive interface implemented by ScreenShake.cpp. Beast.inl and NPC.inl send and receive the shake. |
| [jk3mp/hud/CharacterPreview.h](../../src/game/jkx/jk3/hud/CharacterPreview.h) | declaration | — | DrawCharacterPreviewJK3MP and ClearCharacterPreviewJK3MP declarations. CharacterMenu.inl and ForceMenu.inl consume CharacterPreview.cpp. |
| [jk3mp/hud/Inventory.h](../../src/game/jkx/jk3mp/hud/Inventory.h) | decision | — | InventorySideJK3MP finds the next nonhidden item and rejects invalid lists. ClassicHudJK3.cpp consumes the side choices. |
| [jk3mp/vehicle/EWeb.h](../../src/game/jkx/jk3mp/vehicle/EWeb.h) | declaration | — | jkxEWeb runtime and operator interface. EWeb.cpp registers the animated entity, Player.cpp and Game_network.cpp handle player/peer integration. |
| [jk3mp/vehicle/FlightBoundary.h](../../src/game/jkx/jk3mp/vehicle/FlightBoundary.h) | declaration | — | jkxFlightBoundary trigger lifecycle and Refresh declarations. FlightBoundary.cpp supplies trigger behavior for Hyperspace.inl. |
| [jk3mp/vehicle/Mine.h](../../src/game/jkx/jk3mp/vehicle/Mine.h) | declaration | — | jkxVehicleMine launch, arm and touch hooks registered by Mine.cpp on idProjectile. |
| [jk3mp/vehicle/MinePolicy.h](../../src/game/jkx/jk3mp/vehicle/MinePolicy.h) | decision | — | VehicleMineContactMP filters vehicle mine contact in Mine.cpp. Compare arming and owner cases. |
| [jk3mp/vehicle/ShipPart.h](../../src/game/jkx/jk3mp/vehicle/ShipPart.h) | declaration | — | jkxShipPart client model launch and think API registered in ShipPart.inl. |

## jk3sp

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [jk3sp/Character.h](../../src/game/jkx/jk3sp/Character.h) | declaration | — | characterSelection_t and CampaignCreationJK3 interfaces consumed by Game_local.cpp:7748 and Character.cpp. voice hooks in Player.cpp. History af3b353d50. |
| [jk3sp/MovementReset.h](../../src/game/jkx/jk3sp/MovementReset.h) | decision | player.academy-traversal | ResetMovementJK3 clears the jump/roll/landing timers and flags only for JK3SP on Player.cpp:2618,6869. History a65294b2c2. |
| [jk3sp/WindPose.h](../../src/game/jkx/jk3sp/WindPose.h) | decision | — | WindWeaponReady and FacingGust gate torso gust reactions by weapon, shot age and direction in gamesys/PlayerAnimation.inl:431,444 and ai/NPC.cpp:1719. History ffa902d1ed. |
| [jk3sp/ai/Beast.h](../../src/game/jkx/jk3sp/ai/Beast.h) | declaration | — | jkxBeast state, pain and victim handling declared for Beast.cpp and ai/Capture.inl:297. History da5a3e9456. |
| [jk3sp/ai/BoltPolicy.h](../../src/game/jkx/jk3sp/ai/BoltPolicy.h) | decision | jedi.kyle-grab | KyleGrabRange and HowlerDamageRange set different reach thresholds in JediSpecial.inl:154 and Howler.inl:68. split actor-specific decisions. History 827f1101d6. |
| [jk3sp/ai/Disarm.h](../../src/game/jkx/jk3sp/ai/Disarm.h) | decision | — | KylePullReadyJK3 and TakeSaberAllowedJK3 gate disarm by cooldown, flags and rank in jk3sp/ai/Disarm.inl:6,11. History 837d6d8df8. |
| [jk3sp/ai/EffectLoop.h](../../src/game/jkx/jk3sp/ai/EffectLoop.h) | decision | — | EffectPulseJK3SP and RestoredLoopStopJK3SP govern deadline equality and restored pulse timing for EffectLoop.inl:19,29 and RocketTrooper.inl:167. History 5be9445525. |
| [jk3sp/ai/SandCreature.h](../../src/game/jkx/jk3sp/ai/SandCreature.h) | declaration | — | jkxSandCreature state, movement and pain interface registered by SandCreature.cpp:14. History 4e773cc900. |
| [jk3sp/ai/Spotlight.h](../../src/game/jkx/jk3sp/ai/Spotlight.h) | decision | — | RocketSpotlightRadius, InSpotlight and SpotlightSuspect distinguish immediate detection from suspicion in ai/Stormtrooper.cpp:823 and Spotlight.inl:49. History e0f11c13f4. |
| [jk3sp/entity/Beacon.h](../../src/game/jkx/jk3sp/entity/Beacon.h) | declaration | — | jkxBeacon activation and animation event declarations registered in Beacon.cpp:9. History 7dd82c9959. |
| [jk3sp/entity/BeaconPolicy.h](../../src/game/jkx/jk3sp/entity/BeaconPolicy.h) | decision | — | BeaconSpawnCount, BeaconNextFrame and BeaconStartSignal decide auto-deploy and frame 30/60 transitions in Beacon.cpp:34,77,79. History 7dd82c9959. |
| [jk3sp/entity/ModelThrow.h](../../src/game/jkx/jk3sp/entity/ModelThrow.h) | decision | — | ThrowHorizontalJK3 and ThrowVerticalJK3 set mass floor and gravity impulse in ThrownModel.cpp:218 and gamesys/ForceThrowLoose.inl:96 outside its academy branch. separate shared impulse from ThrowKnockbackJK3. History 6c94d4ce2b. |
| [jk3sp/entity/PlantedBomb.h](../../src/game/jkx/jk3sp/entity/PlantedBomb.h) | declaration | — | jkxPlantedBomb declares arm/activate/think callbacks registered by PlantedBomb.cpp:7. History c60b5c3e68. |
| [jk3sp/entity/RailMover.h](../../src/game/jkx/jk3sp/entity/RailMover.h) | declaration | — | jkxRailMover Launch and Event_EndPass interface implemented in RailMover.cpp and invoked from RailTrack.cpp. History f0599e244d. |
| [jk3sp/entity/RailPolicy.h](../../src/game/jkx/jk3sp/entity/RailPolicy.h) | decision | — | RailSnap, RailAvailable and RailPassingSound decide lane availability, grid rounding and audible passes in RailTrack.cpp:57,153. History f0599e244d. |
| [jk3sp/entity/RailTrack.h](../../src/game/jkx/jk3sp/entity/RailTrack.h) | declaration | — | jkxRailTrack mover state and scheduling declarations implemented in RailTrack.cpp:8. History f0599e244d. |
| [jk3sp/force/HeldPowerRequest.h](../../src/game/jkx/jk3sp/force/HeldPowerRequest.h) | decision | — | SetHeldPowerRequestJK3 accepts only 0/1 grip and lightning writes for ai/NPC.cpp:5839 and script/PlayerDispatch.inl:221. inspect both actor gates before sharing. History 591ed96564. |
| [jk3sp/script/Prisoner.h](../../src/game/jkx/jk3sp/script/Prisoner.h) | support | — | PrisonerTotalJK3 bounds float-to-int conversion for sp/script/VariableEvents.inl:85. actual objective mirroring is in CampaignCvars.inl. History c0adaf10e0. |
| [jk3sp/weapon/HiltStyles.inl](../../src/game/jkx/jk3sp/weapon/HiltStyles.inl) | support | — | HiltStylesSP normalizes two hilt dictionaries for SaberStylesSP in ai/Jedi.cpp:375 and jk3sp/weapon/Saber.inl:151. style policy belongs downstream. History 7b3efff7aa. |
| [jk3sp/weapon/Kick.h](../../src/game/jkx/jk3sp/weapon/Kick.h) | declaration | — | AutoKickJK3SP and SelectKickJK3SP declared for Kick.inl:68 and jk3sp/ai/JediAttack.inl:11. History 8441dbd94d. |
| [jk3sp/weapon/MissileDodge.h](../../src/game/jkx/jk3sp/weapon/MissileDodge.h) | decision | — | DodgeChoicesJK3 and DodgeDirectionJK3 determine body-location dodge direction and random range in MissileDodge.inl:36–38. History 0a6d3205f8. |
| [jk3sp/weapon/SaberActivation.h](../../src/game/jkx/jk3sp/weapon/SaberActivation.h) | decision | — | DualCycleJK3SP and StaffCycleJK3SP mask manual blades in Saber.inl:463. SaberLiquidBlocksSP also serves Outcast via SaberControl.inl:17, keep mixed rules separate. History 50932bf956. |
| [jk3sp/weapon/SaberMenu.h](../../src/game/jkx/jk3sp/weapon/SaberMenu.h) | declaration | — | campaignSaberMenu_t state and reward API consumed by Campaign.cpp:979 and Game_local.cpp:7058. History d396814cb9. |
| [jk3sp/weapon/Selection.h](../../src/game/jkx/jk3sp/weapon/Selection.h) | decision | weapon.switch | CycleWeaponJK3 interposes concussion in retail weapon cycling at sp/WeaponSelection.h:65. WeaponNumberJK3 used separately for stats and fire. History 096e428aa8. |
| [jk3sp/weapon/Special.h](../../src/game/jkx/jk3sp/weapon/Special.h) | decision | — | SpecialCostJK3SP, JumpForwardJK3SP, AirKickJK3SP and MultiKickJK3SP set costs, windows and move choices in Saber.inl:600, Special.inl:152 and Kick.inl. History 8441dbd94d. |
| [jk3sp/weapon/WeaponConcussion.h](../../src/game/jkx/jk3/weapon/WeaponConcussion.h) | declaration | — | jkxWeaponConcussion registered in WeaponConcussion.cpp:7 and weapon/WeaponFire.cpp:59. ProcessTrigger explicitly handles JK3SP and JK3MP. Move with cross-mode owner. History 2c50088cc9. |

## mp

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [mp/ArenaCamera.h](../../src/game/jkx/mp/ArenaCamera.h) | decision | — | IntermissionInputMP suppresses movement and preserves score and tracked aim. Player.cpp:16425 and :23572 apply it to command copies. |
| [mp/ArenaScore.h](../../src/game/jkx/mp/ArenaScore.h) | decision | — | MultiplayerGame.cpp:14526 and :14568 consume DuelDeathCreditMP and CountTeamFragMP. ChargeTeamExitMP specifically gates a living Outcast team change. |
| [mp/ArenaSound.h](../../src/game/jkx/mp/ArenaSound.h) | decision | — | ReturningHumJK2MP latches the 512-unit hand threshold in weapon/SaberBlade.h:402. Keep Academy immediate hum separate from shared tracker constants. |
| [mp/ArenaSpecial.h](../../src/game/jkx/mp/ArenaSpecial.h) | decision | — | MasterCreditMP, MasterProtectsMP and MasterFragMP feed ArenaSpecial.inl and MultiplayerGame.cpp. MasterBladeDamageMP used by Player.cpp. |
| [mp/ArenaVoteLimits.h](../../src/game/jkx/mp/ArenaVoteLimits.h) | decision | — | VoteOptionMP and ToggleVoteJK3MP map vote availability for ArenaVoteLimits.inl. Preserve Academy-specific toggle names and shared voting checks. |
| [mp/BoltPrediction.h](../../src/game/jkx/mp/BoltPrediction.h) | declaration | — | jkxBoltPrediction exposes Start/Update/Confirm and clear lifecycle. Player.h consumes the implementation in BoltPrediction.cpp. |
| [mp/Breakable.h](../../src/game/jkx/mp/Breakable.h) | decision | — | BrushTakesDamage, BrushPlayerUse and BrushBreakDelay feed SiegeBrush.cpp and PeriodicMover.cpp. Keep JO raw use wait versus JA lethal delay in seconds. |
| [mp/BrushExplosion.h](../../src/game/jkx/mp/BrushExplosion.h) | decision | — | BrushSplash applies radial damage with scoped actor radius state in SiegeBrush.cpp and BrushDamage.h. Check cross-mode brush reachability. |
| [mp/Character.h](../../src/game/jkx/mp/Character.h) | decision | — | TeamAppearanceMP excludes Academy Siege and Jedi vs Merc from ordinary team colors. Character.inl and SaberLoadout.inl consume it. |
| [mp/ClientLimb.h](../../src/game/jkx/mp/ClientLimb.h) | declaration | — | jkxClientLimb launch/think and smoke API. SeveredLimb.cpp invokes ClientLimb.cpp for detached parts. |
| [mp/Corpse.h](../../src/game/jkx/mp/Corpse.h) | declaration | — | jkxCorpse, jkxVisualDeath and RagReferenceJK3MP declarations plus figure accessor. Corpse.cpp handles capture and replay, Game_network.cpp handles relevance. |
| [mp/DeadSaber.h](../../src/game/jkx/mp/DeadSaber.h) | declaration | — | jkxDeadSaber creation, pause and snapshot API plus velocity/push forwarding to motion. DeadSaber.cpp used by Player.cpp and JediHilt.inl. |
| [mp/DeathPose.h](../../src/game/jkx/mp/DeathPose.h) | decision | — | deathPose_t and limbEventMP_t queue and consume by life, pose range and dead state. mp/Player.cpp handles death replay and dismemberment. |
| [mp/Dismemberment.h](../../src/game/jkx/mp/Dismemberment.h) | decision | — | SeveredLimb.cpp consumes ShowLimbMP and LimbLocationMP. HitQuadMP partitions contact by height and lateral position. |
| [mp/DrainNetwork.h](../../src/game/jkx/mp/DrainNetwork.h) | decision | — | drainSampleMP_t::Valid, Changed and At filter stale, wrong-arena or expired state before DrainNetwork.inl replays it. |
| [mp/DuelContact.h](../../src/game/jkx/mp/DuelContact.h) | decision | — | DuelOpponentMP and DuelIsolatedMP gate ForceDefense.inl, ItemButton.inl and Crosshair.inl. DuelIgnoresShotMP in Game_local.cpp protects nonparticipants. |
| [mp/DuelQueue.h](../../src/game/jkx/mp/DuelQueue.h) | decision | — | RegularDuelQueueMP, DuelAdmissionMP and DuelQueueBeforeMP arbitrate live duel entry and ordering in Duel.cpp. |
| [mp/DuelReview.h](../../src/game/jkx/mp/DuelReview.h) | decision | — | DuelIdentityMP, DuelRotationDue and FillLiveDuelMP drive Duel.cpp. Keep DuelHealthFeedJK3MP separate from shared rotation. |
| [mp/DuelSession.h](../../src/game/jkx/mp/DuelSession.h) | decision | — | duelSession_t::Take checks identity on Player.cpp:833 restore. Preserve one-use state and session matching. |
| [mp/Enhancement.h](../../src/game/jkx/mp/Enhancement.h) | decision | — | enhancementMP_t::Toggle/Update drive cost, exclusion and recovery in Enhancement.inl:41,92. EnhancementCostMP also feeds BotForce.h and JediPower.h. |
| [mp/EnhancementNetwork.inl](../../src/game/jkx/mp/EnhancementNetwork.inl) | decision | — | SendEnhancementMP filters authority and changes, ReceiveEnhancementMP gates wire size and life, RestoreEnhancementMP branches by title. Player.cpp and initial Game_network.cpp replay. |
| [mp/ForceDefense.h](../../src/game/jkx/mp/ForceDefense.h) | decision | — | AbsorbConversionMP, LightningImmunityMP, ProtectDamageMP and RageHealthDamageMP serve ForceDefense.inl and Academy NPC JediForce.inl/JediPower.inl. Check actor variants. |
| [mp/ForceNetwork.h](../../src/game/jkx/mp/ForceNetwork.h) | decision | — | Queue and Restore enforce chronology, bounded replacement and snapshot/life selection for DrainNetwork.h and EnhancementNetwork.h consumers. |
| [mp/SaberFacing.h](../../src/game/jkx/mp/SaberFacing.h) | decision | saber.flight-guard | SaberBlockFacing shared by player saber defense in Player.cpp and NPC decisions in JediDefense.inl. Compare facing thresholds. |
| [mp/SaberLoadout.h](../../src/game/jkx/mp/SaberLoadout.h) | decision | saber.mp-loadout | SaberColorMP handles team versus forced Siege color in SaberLoadout.inl and SaberMenu.cpp. SaberPairStyleJK3MP and ClassSaberStyleJK3MP are Academy choices. |
| [mp/SaberSnapshot.h](../../src/game/jkx/mp/SaberSnapshot.h) | decision | network.snapshot | SaberStyleBits chooses three bits for JK3MP and two otherwise. Player.cpp and WeaponSaber.cpp must agree on layout. |
| [mp/SaberTrace.h](../../src/game/jkx/mp/SaberTrace.h) | decision | — | SaberTrace.inl and SaberMoveController.cpp consume first-hit, reach, repeat, object damage and Siege rules. Keep SaberLeadJK3MP and midpoint gates variant-specific. |
| [mp/ShaderRemap.h](../../src/game/jkx/mp/ShaderRemap.h) | decision | — | shaderState_t::AddRemap rejects gaps, overflow and invalid source/time in ShaderRemap.inl:138. Verify append versus replacement. |
| [mp/SiegeBrush.h](../../src/game/jkx/mp/SiegeBrush.h) | declaration | — | jkxSiegeBrush damage, ROFF and snapshot interface. SiegeBrush.cpp registers the brush, Game_network.cpp handles replay. |
| [mp/SpecialForce.h](../../src/game/jkx/mp/SpecialForce.h) | decision | — | HolocronRankMP and MasterRankMP drive ForceLoadout.inl and SpecialForce.inl. Player.cpp selects and pulses holocrons under special modes. |
| [mp/Spectator.h](../../src/game/jkx/mp/Spectator.h) | decision | — | FollowCycleFirstMP, FollowRankSlotMP and SpectatorTargetCount feed Player.cpp follow choices. ArenaStart.h consumes starts. |
| [mp/TeleportEmitter.h](../../src/game/jkx/mp/TeleportEmitter.h) | declaration | — | SpawnBeamEmitter and jkxTeleportEmitter client effect lifecycle called by Teleporter.cpp and implemented in TeleportEmitter.cpp. |
| [mp/ViewTint.h](../../src/game/jkx/common/hud/ViewTint.h) | decision | — | tintEnvelope_t::Update and viewTint_t::Rage govern alpha, recovery and chase view. mp/Player.cpp:4608,4641 and PlayerView.cpp:1074-75 Academy campaignTint.Draw prove wider scope. H6 88490c9e19. |
| [mp/ai/Bot.h](../../src/game/jkx/mp/ai/Bot.h) | declaration | — | jkxBot, StandardBotAI and BotChangeViewAngles interfaces bridge SDK bots/Bot.cpp to JKX combat and squad code. No independent inline AI policy. |
| [mp/ai/BotAdmission.h](../../src/game/jkx/mp/ai/BotAdmission.h) | decision | — | MinimumPlayersJK2 caps team and free slots in bots/Bot.cpp:12965. botSpawnQueue_t Add/Cancel manages delayed admissions. Split title gate from shared queue. |
| [mp/ai/BotAim.h](../../src/game/jkx/mp/ai/BotAim.h) | decision | — | BotLeadUnits, BotAimError, BotTurnFactor and BotTurnAxis govern lead, aim spread and turn limits in BotAim.inl. |
| [mp/ai/BotFrame.h](../../src/game/jkx/mp/ai/BotFrame.h) | decision | — | BotCommandFrameMP, BotReactionMP and BotRespawnAttackMP select command timing and respawn input for mp/ai/Bot.cpp. |
| [mp/ai/BotObjectiveAim.h](../../src/game/jkx/mp/ai/BotObjectiveAim.h) | decision | — | BotAimObjectiveMP and BotObjectiveConeMP filter objective aiming and alignment in mp/ai/Bot.cpp:451-457. |
| [mp/ai/BotObjectiveBinding.h](../../src/game/jkx/mp/ai/BotObjectiveBinding.h) | decision | — | BotObjectiveTerminalMP governs terminal target selection in BotObjectiveBinding.inl included from mp/BotRoute.cpp. Verify bot title dispatch. |
| [mp/ai/BotObjectiveGoal.h](../../src/game/jkx/mp/ai/BotObjectiveGoal.h) | decision | — | BotChaseObjectiveWeaponMP, BotObjectivePointMP and BotObjectiveDeadlineMP select action and timeout in mp/BotRoute.cpp. |
| [mp/ai/BotOrders.h](../../src/game/jkx/mp/ai/BotOrders.h) | decision | — | BotAttackFlagMP, BotChooseObjectiveMP and BotIssueObjectiveMP guide BotOrders.inl and BotObjectiveBinding.inl. BotRoute.cpp also checks defense. |
| [mp/ai/BotPriority.h](../../src/game/jkx/mp/ai/BotPriority.h) | decision | — | BotPushProjectileMP, BotSeekMasterMP and BotCloseOnSaberMP arbitrate BotRoute.cpp priorities. BotChallenge.inl handles duel challenge. |
| [mp/ai/BotSquad.h](../../src/game/jkx/mp/ai/BotSquad.h) | decision | — | BotLeaderEligibleMP, BotSquadOrderMP and BotRegroupMP govern BotSquad.inl. BotFollowLeaderMP also feeds bots/Bot.cpp. |
| [mp/ai/BotTraps.h](../../src/game/jkx/mp/ai/BotTraps.h) | decision | — | BotHasTrapMP, BotPlantNearMP, BotGuessPackMP and BotPackRangeMP select trap and pack actions in BotTraps.inl. |
| [mp/entity/EffectPolicy.h](../../src/game/jkx/common/entity/EffectPolicy.h) | decision | — | EffectRunnerPolicy, EffectUseReady and EffectDamage explicitly dispatch JK2SP/JK3SP/JK3MP versus JK2MP in EffectRunner.cpp. EffectPresentation.cpp consumes EffectDeadline. Wider than physical MP. |
| [mp/entity/EffectRunner.h](../../src/game/jkx/common/entity/EffectRunner.h) | declaration | — | jkxEffectRunner save, stale and prediction API with broadcast accessor. EffectRunner.cpp registers the entity and Game_network.cpp uses it. Campaign also executes it. |
| [mp/hud/ClassicHud.h](../../src/game/jkx/mp/hud/ClassicHud.h) | declaration | — | jkxClassicMatchHud, AcceptChatMP and chat/label drawing declarations. ClassicHud.cpp and MultiplayerGame.cpp provide HUD and match bridge. |
| [mp/hud/HudState.cpp](../../src/game/jkx/mp/hud/HudState.cpp) | decision | presentation.reticle | jkxHudState constructor chooses received versus local equipment fuel and defaults to 100 before matching life. Limits ammo timer to living local Academy player. ClassicHudJK2.cpp and ClassicHudJK3.cpp consume it. |
| [mp/hud/HudState.h](../../src/game/jkx/mp/hud/HudState.h) | declaration | — | jkxHudState data and constructor contract consumed by ClassicHudJK2.cpp and ClassicHudJK3.cpp. Snapshot decisions live in HudState.cpp. |
| [mp/hud/Pickup.h](../../src/game/jkx/mp/hud/Pickup.h) | decision | — | PickupNoticeMP, PickupScaleMP and PickupIconJK3MP select feedback visibility, size and image. ClassicHud.cpp and ArenaPrecache.inl consume them. |
| [mp/vehicle/ArenaEmplaced.h](../../src/game/jkx/mp/vehicle/ArenaEmplaced.h) | declaration | — | jkxArenaEmplaced operator, snapshot and draw interface. DisplayMaximum forwards to EmplacedHealthMP. ArenaEmplaced.cpp registers the gun, ClassicHud.cpp:250 reads it. |

## root

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [GameTitle.h](../../src/game/jkx/GameTitle.h) | decision | systems.map-title | ParseGameTitle parses JK2/JK3 and falls back to TITLE_UNSET. See Entity.cpp:1462, Game_local.cpp:2611. |
| [GameVariant.h](../../src/game/jkx/GameVariant.h) | decision | systems.actor-title, systems.campaign-boundary, systems.variant-dispatch | GameVariant maps title and mode, EffectiveTitle retains unset and honors actor overrides. See Actor.cpp:4185, Camera.cpp:2659. |
| [OutcastRandom.h](../../src/game/jkx/OutcastRandom.h) | decision | systems.random-stream | RandomInteger advances the saved RNG seed with Raven distribution, RandomFloat uses 15 bits. See Player.cpp:12229, AlertEvents.cpp:56. |

## script

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [script/AnimationHold.h](../../src/game/jkx/script/AnimationHold.h) | decision | — | AnimationHoldDeadline preserves negative holds and AnimationHoldActive treats -1 as indefinite. See NPC.cpp:4827. |
| [script/AnimationState.h](../../src/game/jkx/script/AnimationState.h) | support | — | ReadAnimationHold WriteAnimationHold serialize hold fields, Actor.cpp:1428 and 1431 |
| [script/Expression.h](../../src/game/jkx/script/Expression.h) | decision | — | IcarusFloat compares values rounded through three-decimal strings. See Script_Thread.cpp:1646, VariableEvents.inl:223. |

## sp

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [sp/CampaignCvars.h](../../src/game/jkx/sp/CampaignCvars.h) | declaration | — | SetMissionStatusJK2 and InitCampaignHandicap declared for Target.cpp:281 and Game_local.cpp:1005. implementation in CampaignCvars.inl. History 2782bad17a. |
| [sp/CampaignTrigger.h](../../src/game/jkx/sp/CampaignTrigger.h) | declaration | — | jkxCampaignTrigger activation and visibility callback declarations registered by CampaignTrigger.cpp:10. History 0b74a45973. |
| [sp/Credits.h](../../src/game/jkx/sp/Credits.h) | decision | — | PlayClosingMovie suppresses Academy and repeated requests. CreditAlpha and CreditScroll drive Credits.inl:22,83,91. History 88b9a93e75. |
| [sp/CustomSound.h](../../src/game/jkx/sp/CustomSound.h) | decision | — | CustomVoiceSP prioritizes addressed female, numbered and first samples by title in ai/NPC.cpp:188. History f2e0508248. |
| [sp/ItemPose.h](../../src/game/jkx/sp/ItemPose.h) | decision | — | LockerPitchSP, SaberPickupGlowSP and HolocronHeightSP govern flagged item poses and halos in ItemPose.inl:31,35,85. History b760f1d608. |
| [sp/Knockback.h](../../src/game/jkx/sp/Knockback.h) | declaration | — | damageImpulse_t, DamageImpulse and DeathKnockback contracts used in Actor.cpp:3752,3972 and Player.cpp:13221,18723. History 0de71e96f9. |
| [sp/PlayerPain.h](../../src/game/jkx/sp/PlayerPain.h) | decision | — | PlayerPainPose, PlayerPainLock and PlayerPainTier control melee/crush, repeated hits and health thresholds in weapon/WeaponSaber.cpp:445,499,541. History 6d6627bc1f. |
| [sp/Score.h](../../src/game/jkx/sp/Score.h) | declaration | — | ScoreDeath and NPCScore_f declared for Player.cpp:17752, ai/AI.cpp:2606 and gamesys/SysCmds.cpp:7832. unrelated to the script music class. History 90e6d6a914. |
| [sp/Skill.h](../../src/game/jkx/sp/Skill.h) | decision | — | jkxSkill::GetInteger and GetFloat apply CampaignSkill only in campaign mode while preserving selected value in gamesys/SysCvar.cpp:362. History 6e23660252. |
| [sp/Snapshot.h](../../src/game/jkx/sp/Snapshot.h) | decision | — | ActorHistoryResetSP restricts pose reset to campaign actors and adds view reset for players in Snapshot.inl:9 via Actor.cpp:3184 and Player.cpp:4544. History 4732759666. |
| [sp/Spawn.h](../../src/game/jkx/sp/Spawn.h) | decision | — | SpawnVariantSP bounded retries, SafeSpawn, SpawnDelayTime and campaignStarts_t::Select encode distinct policies for CinematicSpawner.cpp:46, NPC spawners and campaign starts. split by caller. History 0c0ec7cd7a. |
| [sp/Speech.h](../../src/game/jkx/sp/Speech.h) | decision | — | SkipSpeechSP, SpeechVolumeSP and SpeechTargetSP control cinematic suppression and mouth movement in ai/NPC.cpp:141 and Speech.inl:21,37. History 75649b4d1a. |
| [sp/TriggerPolicy.h](../../src/game/jkx/sp/TriggerPolicy.h) | decision | — | VisibleTriggerRequiresSight and InTriggerView gate title-specific visibility, radius and FOV in CampaignTrigger.cpp:100,108. History 0b74a45973. |
| [sp/Vegetation.inl](../../src/game/jkx/sp/Vegetation.inl) | decision | presentation.actor-wind, presentation.blast-wind | SubmitVegetationMovement and SubmitVegetationBlast filter living moving actors/vehicles and non-gas non-DEMP blasts in Game_local.cpp:6510,9911. JKX enhancement, not retail credit. History 7b15abedc9. |
| [sp/WeaponStats.h](../../src/game/jkx/sp/WeaponStats.h) | decision | — | WeaponDamageScoreSP, WeaponUseTimeSP and KeepMissionStatsSP select damage rounding, time and Academy carryover in Actor.cpp:3900, WeaponStats.inl:122 and Player.cpp:5012. History f04c8c80c2. |
| [sp/ai/AttackRoll.h](../../src/game/jkx/sp/ai/AttackRoll.h) | decision | — | RollClearanceJK3 and AttackRollChoicesJK3 handle bot clip and skill/rank for ai/Jedi.cpp:229,2977. audit migration to Academy with TryForwardRollJK3 and AttackRollJK3. History 827f1101d6. |
| [sp/ai/CombatPoint.h](../../src/game/jkx/ai/CombatPoint.h) | decision | — | AvailableCombatPoint and OwnsCombatPoint validate claims. CanTransferPointJK2SP serves Outcast squad transfer. History 0f0a705f7f. |
| [sp/ai/Follow.h](../../src/game/jkx/sp/ai/Follow.h) | decision | — | WaitForNavGoalSP and RetryJumpSP distinguish marker waits and Academy pending jumps in ai/NPC.cpp:6527,1472. History 5e2a185fd5. |
| [sp/ai/Howler.h](../../src/game/jkx/sp/ai/Howler.h) | declaration | — | jkxHowler shared state declaration dispatches CombatJK2 and CombatJK3 via Howler.cpp and separate title inls. History 06af6b02c8. |
| [sp/ai/MineMonster.h](../../src/game/jkx/sp/ai/MineMonster.h) | declaration | — | jkxMineMonster state, pain and attack declarations registered by MineMonster.cpp:13,16. History 4e773cc900. |
| [sp/ai/NavigationJump.h](../../src/game/jkx/sp/ai/NavigationJump.h) | decision | — | JumpInRangeJK3 and jumpArcJK3_t select range and bounded probes for jk3sp/ai/Howler.inl:195 and WaypointJump.inl:150. Keep JumpLandedSP with shared ai/Jedi.cpp:8092. History b53d15ff63. |
| [sp/ai/Patrol.h](../../src/game/jkx/sp/ai/Patrol.h) | decision | — | SleepInterval and SearchFiresSP determine hard saber polling and lost-node fire decisions in ai/NPC.cpp:3138,3380. History 52555624e2. |
| [sp/ai/Perception.h](../../src/game/jkx/sp/ai/Perception.h) | decision | — | LocalInterestSP, ReconsiderPlayerSP and CloseNoticeSP gate proximity and target replacement in Look.inl, ai/NPC.cpp and Walker.inl. History 2d0092eee7. |
| [sp/ai/Remote.h](../../src/game/jkx/sp/ai/Remote.h) | declaration | — | jkxRemote floating combat and death declarations registered in Remote.inl:6,9. History 78989f5011. |
| [sp/ai/Route.h](../../src/game/jkx/sp/ai/Route.h) | decision | — | DirectRouteJK3, NeighborEdgeJK3 and AvoidSideJK3 choose direct path/probe, graph edges and steering in Route.inl:38,113,280. Check Academy-only guards before moving. History 5e2a185fd5. |
| [sp/ai/Seeker.h](../../src/game/jkx/sp/ai/Seeker.h) | declaration | — | jkxSeeker owner and combat interface implemented in Seeker.cpp and called in gamesys/SysCmds.cpp:1409. History dae99c0da7. |
| [sp/ai/UseResponse.h](../../src/game/jkx/common/ai/UseResponse.h) | decision | npc.use-response | ResponseCue selects class-dependent randomized dialogue for jkxNPC::Respond in ai/NPC.cpp:397 including arena and campaign branches. resolver confirms N9UseTest.inl. Split arena policy from common choices. History dabaff27bb. |
| [sp/camera/AttackView.h](../../src/game/jkx/sp/camera/AttackView.h) | decision | — | attackClockSP_t::PullBack and Protect control attack view offsets and CircleGrappleJK3SP gates slow death in AttackView.inl:62,111. History f490e4b142. |
| [sp/camera/MatrixFocus.h](../../src/game/jkx/sp/camera/MatrixFocus.h) | declaration | — | MatrixViewSP and MatrixFocusViewJK3SP signatures consumed by Player.cpp:19317,19453 and vehicle/Mount.cpp:709,712. History 40d29e49ed. |
| [sp/camera/Motion.h](../../src/game/jkx/sp/camera/Motion.h) | decision | — | CameraPanDelta, CameraCornerSpeed and SpeedCameraFactor choose wrap, interpolation and speed recovery in Camera.cpp:526,433 and PlayerView.cpp:1956. History 94aef0f9ed. |
| [sp/camera/PanelPolicy.h](../../src/game/jkx/sp/camera/PanelPolicy.h) | decision | — | PanelExit, PanelShotRadius and PanelFov decide title-specific blocking, blast size and zoom for PanelTurret.cpp:139,164,42. History c00efc64e5. |
| [sp/camera/PanelTurret.h](../../src/game/jkx/sp/camera/PanelTurret.h) | declaration | — | jkxPanelTurret update and fire event declarations used in Player.cpp:16444 and PanelTurret.cpp. History c00efc64e5. |
| [sp/camera/SecurityViewCamera.h](../../src/game/jkx/sp/camera/SecurityViewCamera.h) | decision | presentation.use-hint | HasNextCamera filters absent, self and wrong-class targets for UseHintJK3SP in Player.cpp:10387 (warm resolver). Rest of interface is shared camera declarations. History d3528dcae2. |
| [sp/camera/Skip.h](../../src/game/jkx/sp/camera/Skip.h) | decision | — | CameraUseSP and ResetSkipClockSP guard new skip input and scale reset in Player.cpp:16437 and Game_local.cpp:5891. History d9ab94b09a. |
| [sp/entity/BreakableBrush.h](../../src/game/jkx/sp/entity/BreakableBrush.h) | declaration | — | jkxBreakableBrush and CrushStickyMissiles declarations for BreakableBrush.cpp, entity/Glass.cpp:81 and weapon/Disruptor.inl:28. History 591ed96564. |
| [sp/entity/BreakableModel.h](../../src/game/jkx/sp/entity/BreakableModel.h) | declaration | — | At intake the jkxBreakableModel interface exposed BreakableBehavior to mp/SiegeBrush.cpp:228 and BreakablePainBehavior to jk3mp/BrushDamage.h:141. CL5 separated the reusable callbacks. History 591ed96564. |
| [sp/entity/BreakablePolicy.h](../../src/game/jkx/sp/entity/BreakablePolicy.h) | decision | — | ModelUse, KeepBrokenModel and ReplicatorHealth choose interaction, broken model retention and heal cap in BreakableModel.cpp:77,244 and Replicator.cpp:46. History a7f2742874. |
| [sp/entity/Flyby.h](../../src/game/jkx/sp/entity/Flyby.h) | declaration | — | jkxFlyby fighter and bomber method declarations registered in Flyby.cpp:9,11. History b23d407b47. |
| [sp/entity/FlybyAttack.h](../../src/game/jkx/sp/entity/FlybyAttack.h) | declaration | — | FlybyShot and FlybyBomb API called in Flyby.cpp:167,169,224. Bomb implementation is Academy-only. History 664c542dfe. |
| [sp/entity/FlybyAttackPolicy.h](../../src/game/jkx/sp/entity/FlybyAttackPolicy.h) | decision | — | FlybyAttackEnabled chooses JK2 single vs JK3 paired shots in FlybyAttack.cpp:10. TieBombTouch and TieBombSettle now live in jk3sp/entity/TieBombPolicy.h. History 9ee9f1dce3. |
| [sp/entity/GasTank.h](../../src/game/jkx/sp/entity/GasTank.h) | declaration | — | jkxGasTank activation, jet and destruction callback declarations registered by GasTank.cpp:8. History c60b5c3e68. |
| [sp/entity/Hazards.h](../../src/game/jkx/sp/entity/Hazards.h) | decision | — | GasJetDelay, PlantedBombUseJK3 and ConcealedTripMine encode separate hazards in GasTank.cpp:19, PlantedBomb.cpp:39 and weapon/TripMine.cpp:77. History c60b5c3e68. |
| [sp/entity/Rack.h](../../src/game/jkx/sp/entity/Rack.h) | declaration | — | jkxRack item spawn declarations registered in Rack.cpp:8. History ab67c0a005. |
| [sp/entity/Replicator.h](../../src/game/jkx/sp/entity/Replicator.h) | declaration | — | jkxReplicator usage and finish-spawn callback declarations registered in Replicator.cpp:8. History a7f2742874. |
| [sp/entity/Secret.h](../../src/game/jkx/sp/entity/Secret.h) | declaration | — | jkxSecret activation contract implemented and registered in Secret.cpp:6. History 64559f1c2d. |
| [sp/entity/ThrownModel.h](../../src/game/jkx/sp/entity/ThrownModel.h) | declaration | — | jkxThrownModel collision, gravity and throw declarations used by Game_local.cpp:5762 and gamesys/ForceThrowLoose.inl:85. History 25f186b881. |
| [sp/entity/TieBomb.h](../../src/game/jkx/jk3sp/entity/TieBomb.h) | declaration | — | jkxTieBomb launch and trail interface used by FlybyAttack.cpp:44–62 and gamesys/ForceThrowLoose.inl:107. Moved with the Academy campaign bomb in 9066e74bbb. History 9ee9f1dce3. |
| [sp/force/Stats.h](../../src/game/jkx/sp/force/Stats.h) | decision | — | CountsForceUseSP excludes nonlocal actors and JK2 movement jumps at Powers.inl:11, reached by gamesys/PlayerForce.inl:292,326. History 4245b704f5. |
| [sp/force/ThrowObject.h](../../src/game/jkx/sp/force/ThrowObject.h) | decision | — | MissileThrowSP and ThrowableMissileSP choose reflect, accelerate, toss and title gates in gamesys/ForceThrowLoose.inl:147,164. Separate AimObjectJK3. History 8dbcb22de9. |
| [sp/hud/Datapad.h](../../src/game/jkx/sp/hud/Datapad.h) | declaration | — | datapadLayout_t and jkxDatapad menu input API used in Player.cpp:16565 and CampaignInput.inl:159. History 3f33396add. |
| [sp/hud/Moves.h](../../src/game/jkx/jk3sp/hud/Moves.h) | declaration | — | movePreview_t and MoveCategoryAvailable declarations used in Datapad.cpp:217 and DatapadJK3.cpp:54. History 649b0c149f. |
| [sp/hud/Notice.h](../../src/game/jkx/sp/hud/Notice.h) | decision | — | ObjectiveNoticeSP, ObjectiveNoticeY and MessageLitJK2SP choose notification state, position and blink timing in Objectives.inl:183, Notice.inl:31 and ClassicHudJK2.cpp:330. History b760f1d608. |
| [sp/hud/Vehicle.h](../../src/game/jkx/sp/hud/Vehicle.h) | decision | — | EmplacedMaximumSP, VehicleFlashSP and VehicleArmorSP choose gauge source and flash timing in sp/hud/Vehicle.inl:10,33,44. History d6db5d2e4d. |
| [sp/script/CameraEvents.h](../../src/game/jkx/sp/script/CameraEvents.h) | declaration | — | EV_Thread_CameraGroup and follow event externs registered in script/Script_Thread.cpp:84,231 and consumed by AffectEvents.inl. History 5210ebdd0f. |
| [sp/script/CinematicSpawner.h](../../src/game/jkx/sp/script/CinematicSpawner.h) | declaration | — | jkxCinematicSpawner activation, retry and restore declarations for CinematicSpawner.cpp and Target.cpp:63. History 4c5c56d850. |
| [sp/script/Guilt.h](../../src/game/jkx/sp/script/Guilt.h) | decision | — | ArmGuiltSP, GuiltPoseSP and VulnerableAllySP control failure scheduling, zero-health title behavior and ally eligibility in Player.cpp:25396,25417,25453. History c0adaf10e0. |
| [sp/script/Relay.h](../../src/game/jkx/sp/script/Relay.h) | declaration | — | jkxRelay use, checkpoint and restore interface implemented by Relay.cpp:13 and referenced from ActorFields.inl:35. History 532f0830bb. |
| [sp/script/Score.h](../../src/game/jkx/sp/script/Score.h) | declaration | — | jkxScore controller state, cue and playback API for entity/CinematicMusic.cpp:109 and gamesys/SysCmds.cpp:7833. independent of combat scores. History ff9d92b274. |
| [sp/script/ScriptRunner.h](../../src/game/jkx/common/script/ScriptRunner.h) | declaration | — | jkxScriptRunner sender, activator, callback and restore declarations for Entity.cpp:6004,6021 and ScriptRunner.cpp. History d1d5b2c3b6. |
| [sp/vehicle/EmplacedBurst.h](../../src/game/jkx/sp/vehicle/EmplacedBurst.h) | decision | — | EmplacedReserve, EmplacedBurstCount and EmplacedShotDelay choose title ammo rules, difficulty and Reelo timing for vehicle/WeaponEmplaced.cpp:48,56,78. History 563dbde2c1. |
| [sp/weapon/Disarm.h](../../src/game/jkx/sp/weapon/Disarm.h) | decision | — | DisarmedWeaponsSP preserves thermal and invalid slots when clearing weapon ownership at Player.cpp:2378. History 2346e14bce. |
| [sp/weapon/SaberTarget.inl](../../src/game/jkx/sp/weapon/SaberTarget.inl) | decision | — | DownForCutSP gates knockdown/getup and Academy release windows in weapon/WeaponSaber.cpp:229,264 and ai/Jedi.cpp:2679. History 322128cf52. |
| [sp/weapon/SaberTrace.h](../../src/game/jkx/sp/weapon/SaberTrace.h) | decision | — | SaberTraceIntervalSP, SaberTraceKickSP and SaberParryFallSP choose speed-scaled sampling, kick and super-break rules for SaberTrace.inl:39,51 and dependent weapon traces. History a9bc9adc42. |

## vehicle

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [vehicle/Emplaced.h](../../src/game/jkx/sp/vehicle/Emplaced.h) | declaration | — | jkxEmplaced contract. Native registration in Emplaced.cpp:15 |
| [vehicle/Mount.h](../../src/game/jkx/vehicle/Mount.h) | support | vehicle.speeder | VehicleGaugesJK3MP and ShieldDeadlineJK3MP getters Gauges.inl:102 DamageHud.inl:20 |
| [vehicle/Spawner.h](../../src/game/jkx/jk3/vehicle/Spawner.h) | declaration | — | jkxVehicleSpawner contract. Native registration in Spawner.cpp:10 |
| [vehicle/WeaponEmplaced.h](../../src/game/jkx/sp/vehicle/WeaponEmplaced.h) | declaration | — | jkxWeaponEmplaced contract. Native registration in WeaponEmplaced.cpp:12 |

## weapon

| File | Primary role | Reverse IDs | Evidence and follow-up |
|---|---|---|---|
| [weapon/ArsenalPickup.h](../../src/game/jkx/weapon/ArsenalPickup.h) | declaration | — | jkxArsenalPickup contract. Native registration in ArsenalPickup.cpp:34 |
| [weapon/BoltProjectile.h](../../src/game/jkx/weapon/BoltProjectile.h) | support | — | ImpactRegion negative sentinel HL_NONE Pain.inl:37, Projectile.cpp:1651 clears |
| [weapon/DeployedCharge.h](../../src/game/jkx/weapon/DeployedCharge.h) | decision | — | DetPackBaseMP active/stuck trajectory base vs physics origin BotTraps.inl:25. |
| [weapon/Disruptor.inl](../../src/game/jkx/weapon/Disruptor.inl) | decision | — | DisruptorTarget separates Galak, actors and model hits. See Game_local.cpp:14038. |
| [weapon/DisruptorSmoke.h](../../src/game/jkx/weapon/DisruptorSmoke.h) | declaration | — | jkxDisruptorSmoke contract. Native registration in DisruptorSmoke.inl:7 |
| [weapon/ForcePuff.h](../../src/game/jkx/weapon/ForcePuff.h) | declaration | — | forcePuff_t stores mirrored launch samples Actor.h:9 |
| [weapon/HitLocation.h](../../src/game/jkx/weapon/HitLocation.h) | decision | combat.hit-region | HitWeight and HumanoidHitWeight resolve hit surfaces using marker proximity. See Actor.cpp:3762, NPC.cpp:560. |
| [weapon/ImpactMark.h](../../src/game/jkx/weapon/ImpactMark.h) | decision | — | PistolMark picks Bryar impact scale, including alternate charge bands. See WeaponFire.cpp:958. |
| [weapon/LooseSaber.h](../../src/game/jkx/weapon/LooseSaber.h) | declaration | — | jkxLooseSaber contract. Native registration in LooseSaber.cpp:8 |
| [weapon/PlayerSaber.inl](../../src/game/jkx/weapon/PlayerSaber.inl) | decision | saber.parry, saber.playback | idPlayer::TrySaberGuard, TrySaberMeleeParry Player.cpp:22820 include, WeaponSaber.cpp:1308. |
| [weapon/SaberBodyTrace.h](../../src/game/jkx/weapon/SaberBodyTrace.h) | decision | saber.accumulate, saber.clash, saber.depth | SaberClashForSweep and SaberDamageBeforeGuard gate body hits versus guard contact. See SaberMoveController.cpp:5120. |
| [weapon/SaberClash.h](../../src/game/jkx/weapon/SaberClash.h) | declaration | — | BladeClashEffect Jedi.cpp:4546 SeveredLimb.cpp:334 |
| [weapon/SaberForce.h](../../src/game/jkx/weapon/SaberForce.h) | decision | — | SaberRestrictsPower compares authored restrictions across SP and MP numbering. See Player.cpp:8685, Eligibility.h:119. |
| [weapon/SaberLength.h](../../src/game/jkx/weapon/SaberLength.h) | decision | — | BladeLengthJK2MP handles immediate retraction, review campaign timestamps separately. See WeaponSaber.cpp:2846. |
| [weapon/SaberMedia.h](../../src/game/jkx/weapon/SaberMedia.h) | decision | — | SaberWallChannel splits Academy arena blades, SaberWallDue throttles at 100 ms. See SaberMedia.inl:53. |
| [weapon/SaberMoveController.h](../../src/game/jkx/weapon/SaberMoveController.h) | decision | network.snapshot, saber.intercept, saber.lock-entry, saber.phase, saber.playback | jkxSaberMoveController::ReadBladeSample rejects bad index/stale history Jedi.cpp:3273 warm resolver verified. FlyingHiltMask lit adds guard at Jedi.cpp:6386. |
| [weapon/SaberMoveData.cpp](../../src/game/jkx/weapon/SaberMoveData.cpp) | decision | — | saberMoveData and transitionMove authored attack and transition lookup SaberMoveController.cpp:538 git 54dcd46e21 fc7afcd184, separate title participation. |
| [weapon/SaberPresentation.h](../../src/game/jkx/weapon/SaberPresentation.h) | support | saber.blade | jkxSaberPresentation IsVisible tests first blade handle, WeaponSaber.cpp:2011 |
| [weapon/SaberPulse.h](../../src/game/jkx/weapon/SaberPulse.h) | declaration | — | ClearSaberPulse and PresentSaberPulse ArenaRelic.cpp:33 WeaponSaber.cpp:2210 |
| [weapon/SaberSuperBreak.h](../../src/game/jkx/weapon/SaberSuperBreak.h) | decision | — | SaberSuperBreakWindowJK3 and SaberSuperBreakPowerJK3 select Academy pose windows. See SaberPresentation.cpp:90. |
| [weapon/SpecialContact.h](../../src/game/jkx/weapon/SpecialContact.h) | declaration | — | ContactThrowSP and UpdateSpecialContactJK3 SaberImpact.inl:10 Player.cpp:6382 |
| [weapon/ThermalProjectile.h](../../src/game/jkx/weapon/ThermalProjectile.h) | declaration | — | jkxThermalProjectile contract. Native registration in ThermalProjectile.cpp:21 |
| [weapon/ThermalShockwave.h](../../src/game/jkx/weapon/ThermalShockwave.h) | support | — | ShiftRingStart used DisruptorSmoke.inl:58 |
| [weapon/TripMine.h](../../src/game/jkx/sp/weapon/TripMine.h) | declaration | — | jkxTripMine contract. Native registration in TripMine.cpp:7 |
| [weapon/TurretBolt.h](../../src/game/jkx/weapon/TurretBolt.h) | declaration | — | jkxTurretBolt contract. Native registration in TurretBolt.cpp:7 |
| [weapon/Weapon.h](../../src/game/jkx/weapon/Weapon.h) | decision | network.command-replay, network.snapshot, weapon.trigger | jkxWeapon::ReplicatesShot slots 8..11 mp/Player.cpp:2719. ReconcileCharge gate same as WeaponBryar.h:14, distinct CancelTrigger. |
| [weapon/WeaponBaton.h](../../src/game/jkx/weapon/WeaponBaton.h) | declaration | — | jkxWeaponBaton contract. Native registration in WeaponBaton.cpp:9 |
| [weapon/WeaponBowcaster.h](../../src/game/jkx/weapon/WeaponBowcaster.h) | support | weapon.charge | ChargeStart delegates PresentedChargeStart, Weapon.cpp:2172 |
| [weapon/WeaponBryar.h](../../src/game/jkx/weapon/WeaponBryar.h) | decision | network.command-replay | jkxWeaponBryar::ReconcileCharge ignores commands before local start, cancels rejected prediction via CancelCharge vs jkxWeapon::CancelTrigger, mp/Player.cpp:3129 and jk2sp/vehicle/XWing.inl:74. |
| [weapon/WeaponDEMP2.h](../../src/game/jkx/weapon/WeaponDEMP2.h) | support | weapon.charge | ChargeStart delegates PresentedChargeStart, Weapon.cpp:2172 |
| [weapon/WeaponDetPack.h](../../src/game/jkx/weapon/WeaponDetPack.h) | declaration | — | jkxWeaponDetPack contract. Native registration in WeaponDetPack.cpp:12 |
| [weapon/WeaponDisruptor.h](../../src/game/jkx/weapon/WeaponDisruptor.h) | declaration | — | jkxWeaponDisruptor contract. Native registration in WeaponDisruptor.cpp:11 |
| [weapon/WeaponFire.h](../../src/game/jkx/weapon/WeaponFire.h) | declaration | — | jkxWeaponFire API WeaponFire.cpp:69 Game_local.cpp:85 |
| [weapon/WeaponMedia.h](../../src/game/jkx/weapon/WeaponMedia.h) | decision | — | ChargeMaterial selects charge art, PickupWeaponMediaSP binds pickups separately. See Weapon.cpp:5277, WeaponPresentation.cpp:117. |
| [weapon/WeaponMelee.h](../../src/game/jkx/weapon/WeaponMelee.h) | declaration | — | jkxWeaponMelee contract. Native registration in WeaponMelee.cpp:14 |
| [weapon/WeaponPresentation.h](../../src/game/jkx/weapon/WeaponPresentation.h) | support | presentation.bolt-flight, weapon.muzzle | jkxWeaponPresentation::HasCharge material or light handle Weapon.cpp:2116 |
| [weapon/WeaponRocket.h](../../src/game/jkx/weapon/WeaponRocket.h) | decision | presentation.rocket-lock | LockTarget and LockTime validate candidate RocketLock.inl:72, BotLockTimeMP uses elapsed deadline BotCombat.cpp:212. |
| [weapon/WeaponThermal.h](../../src/game/jkx/weapon/WeaponThermal.h) | support | weapon.thermal | ChargeAlternate getter BotCombat.cpp:208 Bot.cpp:418 |
| [weapon/WeaponTripMine.h](../../src/game/jkx/weapon/WeaponTripMine.h) | declaration | — | jkxWeaponTripMine contract. Native registration in WeaponTripMine.cpp:11 |

## CL2 liveness

CL2 checked two uncalled methods and eleven helpers referenced only by fixtures. The counts apply to the CL0 tree. Git history, declaration-excluding warm resolver references and checks of registrations, scripts, generated content and tests informed each verdict. Keep historical reviews in schema 6 and route tests through live consumers before deletion.

| Symbol | Verdict | Evidence and replacement |
|---|---|---|
| `HasForcePowersJK3MP` | Remove | H15 `d6db5d2e4d` removed the last caller. The Academy arena HUD always draws the viewed Force reserve. |
| `ArenaItemSlot` | Remove and rebind | `7cc99575c2` switched bot goals to `FindItemMP`. Both games use the typed definition for item predictions and pickup eligibility. |
| `FindItemForPowerupMP`, `ItemIndexByTagMP` | Retarget | Only arena item and bot goal fixtures use these adapters. Exercise `FindItemByTagMP` directly for both tables, including the first matching team item and absent types. Do not infer a runtime powerup fallback from a fixture. |
| `TraceSaberSweep` | Retarget | `bb5b7b5a86` replaced the generic twelve-ray sampler. Check consecutive frames, valid history and hilt translation at submission, then arc subdivision and termination at world or guard contact. |
| `SaberQuadrantName`, `SaberStrikeEnd` | Retarget | The sweep fixture still tests string labels and opposite directions. Check authored start and end quadrants through production move data instead. |
| `SpecialDamageWindow` | Retarget | `9fd2a07ac0` removed the player caller. The playing clip drives Outcast power. Check both flip boundaries and non-flip specials. |
| `CanDeflectCut`, `KnockAwayParry` | Retarget | S6 `0a6d3205f8` made `ResolveGuardSP` responsible for attack eligibility and the conditional defense draw. Check `AttackAgainstGuard` and `CanKnockAwaySP` including style five and both titles. |
| `ForwardSpecialMP` | Retarget | H15 separated gesture selection from the subsequent power rejection and local flash. Check gesture and energy separately. The actual flash still needs a local player. |
| `InfantryScoutJK3MP` | Retarget | `8a0fd2c28f` moved the order to squad state. Check last clear shot, arrival and transfer. Keep script and chase gates at the squad caller. |

The combat fixture also returned success on a failed Jedi aggression check in `main`. Correct its exit status before trusting subsequent checks.

## Spawn keys and vehicle dispatch

The 35 literal writes cover 28 distinct keys. Paths are relative to `src/game/jkx/` unless otherwise indicated. Test names are under `tools/tests/`. The checks below describe follow-up work.

The review covered case-insensitive key uses in gameplay, converter emitters, tracked content and tests, including inline Python scripts, formatted reads and prefix searches. No additional literal reader surfaced in staged loose JKX script, map, definition, GUI or config files. Generic script access (`src/game/Entity.cpp:364–370,7362–7432`), save dictionaries (:1038,1181) and `listSpawnArgs` (`src/game/gamesys/SysCmds.cpp:219–230`) expose these keys. That establishes observability but does not prove a gameplay consumer. External mods and arbitrary console scripts are outside this audit.

| Key | Verdict | Owner, evidence and next check |
|---|---|---|
| `turret_enabled` | retain | `ai/CeilingTurret.cpp:197` exposes the switch. `kejim_npc_runtime.py:1828` checks both receivers and `jkx_object_destruction.py:50` reads activation flags. Check off/on transitions. |
| `turret_shots` | retain | `ai/CeilingTurret.cpp:513` publishes the saved counter after successful fire. `kejim_npc_runtime.py:1807` parses the count. Check firing and restore. |
| `turret_last_muzzle`, `turret_last_direction` | retain | `ai/CeilingTurret.cpp:514–515` gives the last actual shot ray alongside the counter (5b239f0d8b). Diagnostic only. `TURRET_SHOT` logs direction but omits muzzle. Check successful shots via `listSpawnArgs` against projectile launch. |
| `uncloaking` | retain | `ai/Jedi.cpp:870` writes a 2 s deadline. `duelist_spawn_runtime.py:2077,3147,3171` reads and matches SHADOW_STATE. Check cloak break. |
| `sentry_phase` | retain | `ai/Sentry.cpp:96,148` publishes diagnostic phase. State machine reads the saved member (:62,72,250–269), projectile reflection reads `sentry_shielded`. Check exposed/shielded dumps on activation and reload. |
| `sentry_shots` | retain | `ai/Sentry.cpp:129` increments `++totalShots` on successful launch inside the write. Save/restore :65,75. Keep the counter, save layout and diagnostic. Check failure vs success after reload. |
| `enemyLaggedPos0` | retain | Live dynamic read in `ai/Stormtrooper.cpp:1425–1429`. `enemyLaggedPos%d` shifts slot zero when i=1 and samples it for zero lag. `jk3mp/ai/Sniper.inl:155,171` independently indexes the same family. Check target change and subsequent movement. |
| `crosshair_visible` | retain | `gamesys/Crosshair.inl:32,165–167,542` explicitly promises player debug state through `cg_crosshairDebug`. False before early exits, true for projection. Check hidden vs visible. |
| `crosshair_hit`, `crosshair_screen`, `crosshair_ray`, `crosshair_direction`, `crosshair_color` | retain | `gamesys/Crosshair.inl:543–547` publishes gated ray, endpoint, screen coordinates and RGB. Check debug-enabled player dump. `jkx_vehicle_course.py:288,298` uses the adjacent riderAim log, not these keys. The crosshair prefix scan at :52 reads a material definition, not the player. |
| `npc_holdable` | retain | `jk3mp/ai/Recovery.inl:130–136` mirrors OpenJK `codemp/game/g_items.c:2132–2136` Pickup_Holdable selected item index. Separate `npc_holdables` inventory bitmask uses tag and prevents duplicate pickup. Verify both on a pickup with index different from tag. No selected-item use proven. |
| `vehShieldTenths` | retain for compatibility | `jk3mp/vehicle/Seat.cpp:665–667` redundant derived snapshot cache (62ce3bd078). `jk3mp/hud/DamageHud.inl:24–28` recomputes ShieldTenthsJK3 from vehShields and capacity for enemies only. Remove only the cache write after verifying self continuous and enemy quantized HUD on a snapshot and demo seek. Preserve serialized ship data, helper and source charge. |
| `navgoal_tag_radius`, `navgoal_use_radius` | retain for compatibility | `movement/HullClearance.inl:97–101` redundant derived marker keys (f82e24ce9a). `ai/NPC.cpp:6271–6294` NavGoalOverlapsAt recomputes radius and guards by actor variant, width and authored radius. Do not consume the cache instead, particularly for narrow Academy goals. Verify `native/NavigationMarkerTest.inl:16–18`, JK2/JK3 width 4 vs 16 and live moving targets. Keep source angles, radius, raised origin and waypoint admission. |
| `chargeMeUp` | retain | `sp/force/Eligibility.h:57` mirrors the Rosh twin timer (451de65e22). OpenJK `code/game/AI_Jedi.cpp:7090` writes it, :7419–7428 comments out the only consumer. No passive power grant. Preserve the successful LOS-only RNG draw and early return. Check blocked vs clear LOS and next RNG value. |
| `legacy_crystal_scale` | retain | `sp/script/PropertyEvents.inl:607–625` stores the legacy integer scale separately from modelScale (befc7ea44f). `src/game/Entity.cpp:132,318` registers the event. `src/tools/q3converter/Q3Icarus.cpp:1325,2826` and `sp/script/AffectEvents.inl:546` invoke it. No renderer reader expected. Check `native/Q3BspTest.cpp:10137–10139` and `native/IcarusTaskTest.inl:1402`, integer state and property 1 visibility independently. |
| `music_threat` | retain | `sp/script/Score.cpp:621–625` publishes diagnostic threat with state and audibility. Gameplay owns the threat member. Check an encounter and override via controller dump, distinguish audible cues from hostile state. |
| `music_audible` | retain | `sp/script/Score.cpp:625` consumed by generated score probe in `jkx_yavin_score.py:17`. Verify muted override and resumed playback. |
| `emplaced_last_barrel`, `emplaced_last_muzzle` | retain | `vehicle/WeaponEmplaced.cpp:146–152` publishes last shot on gun. Driver `emplaced_barrel` holds next joint index, not last barrel. `jkx_script_seats.py:84` reads adjacent shot count only. Check last successful muzzle and alternate barrel with gun dump. |
| `saber_rendered` | retain | `weapon/WeaponSaber.cpp:946,2927,3467,3532,3561` reports presentation. `duelist_spawn_runtime.py:1803,2492` reads and asserts GUILT_STATE blade visibility. Verify death and resumed presentation. |
| `throw_blocked_since` | retain for compatibility | `weapon/WeaponSaber.cpp:1495` initializes only zero on launch. History 28023321c2, no update or reader. Preserve launch timestamp, drain deadline, flight state and bounces. Check throw/recall, collision and restore in `saber_contact_runtime.py`. Do not purge old saved keys. |
| `saber_length` | retain | `weapon/WeaponSaber.cpp:3468,3504–3507` exposes zero or measured base-to-tip length before display adjustment. No direct fixture reader. Check dump against measured endpoints on clipping and retraction, preserve debug observability. |
| `saber_base` | retain | `weapon/WeaponSaber.cpp:3504` consumed by `saber_contact_runtime.py:160,258` and `duelist_spawn_runtime.py:1831`. Adjacent `saber_tip` also used by the latter and WeaponSaber.cpp:3268. Check contact spawn and measured sweep. |

The four redundant writes remain observable through generic script queries, saved dictionaries and diagnostic dumps. Retain them under the cleanup compatibility policy. No ordinary gameplay read was found for these four keys.

| Test-only helper | Verdict | Owner, evidence and next check |
|---|---|---|
| `VehicleVariant` | retarget | `vehicle/Boarding.h:84`, introduced 4a05409d47. Warm jkx clangd 23.1.7 references and textual search find only `native/JK2CombatPolicyTest.cpp:989–991`. Runtime `src/game/Entity.cpp:1463` computes EffectiveTitle, then `vehicle/Mount.cpp:86–88` uses GameVariant with world and legacy guards. Retarget the three assertions to the active composition GameVariant(EffectiveTitle(...), multiplayer) and preserve the unset-world cases at :1619–1629. Check actual mount eligibility separately. Then remove only the wrapper, without changing production dispatch. |

## CL4 duplicate review

The four exact pairs, fifteen fragments and six renamed bodies below use the CL0 intake order. A match can justify a smaller shared operation while the enclosing callbacks still differ. The checks at CL10 should compare decisions and consumers even where the registered SDK entry points still look alike.

| Exact pair | Decision |
|---|---|
| Interrogator and Sentry flight | CL6 shares eligible campaign speed adjustment. Keep native flight fallback for MP, script and slide, plus actor-specific hover and friction (e30eaa4cad). |
| Weapon and Bryar raise | [Shared timing](jkx-weapon-source-inventory.md#cl4-weapon-phase-and-charge-decisions) keeps named state registrations and local playback. |
| Academy BeastPush and BeastThrowDirectionJK3MP | CL8 shares yaw then pitch vector construction after checking RNG order. Keep victim handling with the campaign and arena owners (60f881deae). |
| ArenaShaderState and UsesRoster | Retain separate eligibility. Shader remap delivery and bot registration happen at different points in the session and share only a variant test. |

| Fragment numbers | Decision and check |
|---|---|
| 1 | SaberPowerJK3MP and SaberPowerJK3 share a sequence of checks. CL8 must protect flip slash 550/900 versus 600/1000 windows and dual spin power 3 versus 2. |
| 2 | [Object contact](jkx-world-source-inventory.md#cl4-thrown-object-contacts) shares direction and water sampling only. |
| 3 | PreviewLight and AddHudLightMP share renderer setup. CL8 checks preview-specific placement and colors. |
| 4 | CallVote and Storage read the same authored rectangle and font fields. Keep vote group focus and storage foreground fallback independent. No common selection rule. |
| 5, 9, 10, 12, 13 | All three lower pairs and both Baton raise pairs now share stage policy. The three local state handlers retain their side effects. |
| 6 | CheckEnemySP and FindNearestEnemyJK3MP use the same bounds query. Keep campaign alert fallback and target eligibility separate from arena sensing. |
| 7 | Seat and corpse initial messages use the Q4 reliable envelope. Retain distinct recipients, payloads and event lifetimes. CL7 checks envelope reuse alongside drain and enhancement. |
| 8 | Boba and Creature sample origin then actor head through three panes. CL7 compares these local calls with TargetVisibleJK3MP before sharing. Preserve replacement and FOV gates. |
| 11 | ProjectShadow and DynamicScorch reject invalid and nonfragmenting geometry. Retain different projection loops and the shadow limit of 128 fragments. |
| 14 | Mark II GET_UP and RISE have common stance, pose and timer writes (AI_Mark2 and NPC_AI_Mark2). CL8 checks both campaigns and Academy MP for the same pose completion, shield ordering and one random draw before extraction. |
| 15 | Probe and Sentry share projectile creation and invalid entity cleanup. CL6 checks bolt launch arguments, skill selection and failure timing separately from flight. |

| Renamed pair | Decision |
|---|---|
| WriteInitialDrainMP and WriteInitialEnhancementMP | CL7 checks the common envelope against the other initial event writers. Keep enhancement before drain, idle baselines, event IDs and payload sizes (d89c0585ae). |
| PortableSentry, HallTrailPulse and LaserArm Save/Restore (three pairs) | Keep inverse SDK operations in original order. Preserve fields, pointer types and event clocks. |
| FastAimJK3SP and PowerIcons Duration | Weapon class membership and active power display duration have unrelated consumers. Retain both. |
| GalakCoverFire and BobaSuppressJK3MP | CL8 checks the squared distance predicate with the Infantry caller. Preserve the 5 and 10 second thresholds, shot type, visibility and caller-specific ages and origins (466ab006b6, be83d10d18). |

The CL1 charge lead yielded one shared [acknowledgement decision](jkx-weapon-source-inventory.md#cl4-weapon-phase-and-charge-decisions). The [ascent review](jkx-player-source-inventory.md#cl4-shared-ascent) also moved held prediction out of the Outcast folder. New files are common/entity/ObjectContact.h and common/movement/Ascent.h for the shared samples and weapon/WeaponPose.h for the three timing predicates. ChargeUpdate stays in the existing TriggerPolicy.h.

## CL5 cross-mode owners

The [five ICARUS includes](jkx-mission-source-inventory.md#cl5-shared-event-dispatch) preserve Entity.cpp registration and translation-unit order. The three planned files accounted for 69 crossing ranges. ActorFields and TargetEvents added eight along the same receiver path. ScriptReceiver now replaces the identical CanSetUseProperty check. Keep read-only Academy pose and ROFF consumers on both peers. [Placement](jkx-mission-source-inventory.md#cl5-placement-authority) now rejects an Academy actor trying to run commands in Outcast MP.

[EffectRunner](jkx-presentation-source-inventory.md#cl5-effect-runner-coverage) contributed twelve crossings and its presentation included four more. The ten relocated files had identical non-include bodies before the separate receiver edits. The two headers EffectPolicy and EffectRunner retain their original CL1 evidence under their current links.

[Mounted damage](jkx-vehicle-source-inventory.md#cl5-mounted-damage) moved from the legacy walker include into shared vehicle execution. Substituting DamageWalkerArmsSP back into Damage reproduced the previous operations in order, including DEMP before shield consumption and flag restoration before attribution. [Breakable callbacks](jkx-world-source-inventory.md#cl5-shared-breakable-callbacks) now have a common implementation and a declaration-only header. All three callback bodies match the original. The shared header replaces three campaign imports. Keep BreakableModel and BreakableBrush lifetimes with SP and Siege authority with the arena.

The include review retired seven old edges and identified 28 narrower imports from the shared event dispatch. These are existing actor, campaign, camera, equipment, spawner and MP dependencies exposed by correcting the caller location. CL9 should check the mixed-use leaves, particularly LookEnemy, TargetName and BehaviorFields, before moving any more code. Retain the original script checks, branch-specific field order and the three-way variant sets even when a file lives in common.

## CL6 campaign and shared NPC decisions

The [mouse camera](jkx-mission-source-inventory.md#cl6-campaign-view-ownership) moved intact to sp/camera. The Academy-only next-camera accessor remains on the shared security camera. The two MP titles do not enter campaign possession.

[Glass sight](jkx-npc-source-inventory.md#cl6-sight-through-glass) now has one campaign trace and a pane-limit predicate. Check the observer, the intended target and each caller's distinct target points in CL11. Keep the arena sight review with CL7.

[Flight adjustment and bolt launch](jkx-npc-source-inventory.md#cl6-droid-flight-and-fire) reuse the existing FlyingDroid include. Its direct NPC.h dependency lets clangd resolve the member outside any including translation unit. Keep Probe steering separate. Check hover, slides, scripted takeover and failed launches with the original actors.

[Response selection](jkx-npc-source-inventory.md#cl6-response-ownership) has three consumers by variant. The original CL1 path above links to the current selector. The new server helper keeps the direct chatter channel separate from speech events. CustomSound and campaign camera events stay under SP. Check Academy MP response delivery and both campaigns' interruption behavior in CL11.

## CL7 arena ownership

Seventeen files moved from jk2mp to mp. CL1 labels preserve intake identities. Current links follow the moved headers. The [route and bot review](jkx-bots-source-inventory.md#cl7-shared-arena-bots) covers all 32 flagged route ranges, including the shared FlagOrder scan reached from both title-specific CTF records. The Academy lift predicate stays in jk3mp. Check an authored lift and a dangerous mover side by side during CL11.

[Pickup and deployment](jkx-weapon-source-inventory.md#cl7-arena-pickup-and-deployment) includes all sixteen shield ranges, map items, and orbiting seekers. Academy retains the Siege NPC branch. [Motion replay](jkx-player-source-inventory.md#cl7-movement-and-replay) keeps the kick contact with Outcast. [Saber ownership](jkx-saber-source-inventory.md#cl7-contact-and-flight-ownership) includes the adjacent shared contact type, recovery and strike corrections, recoil, guard returns, thrown state, lock distance and disarm gate. Both games use the attack launcher. Only Outcast calls the active-cut jump predicate. The two corrected target reviews do not change gameplay credit.

[Initial delivery](jkx-network-source-inventory.md#cl7-initial-event-delivery) keeps enhancement before drain and separates sampled timestamps from live updates. CL11 should compare the received event IDs, bytes and destinations on late entry. Check other per-event writers individually before sharing more code, especially equipment and grapple. [Arena sight](jkx-npc-source-inventory.md#cl7-academy-arena-sight) preserves sampling and the Mark facing gate. The missing Mark dependencies and inactive Academy wall kick remain unchanged.

Five new files cover the two Academy leaves, Outcast kick, shared contact and reliable event helpers. The include audit retired sixteen edges and accepted five guarded imports for lift detection, wall kick, Siege restrictions on shield and seeker, and optional seeker substitution. Keep CL9 review of the remaining narrower imports. The extra moves retain Outcast-specific wound clocks and Force arbitration. No snapshot or save layout changed.

## CL8 cross-mode title decisions

Seven exact moves in 27296e96a1 place the [Academy concussion trigger](jkx-weapon-source-inventory.md#cl8-academy-concussion-trigger) and [character editor](jkx-presentation-source-inventory.md#cl8-academy-character-editor) with their title. The original filenames remain traceable before the symbol renames. No equivalent Outcast character editor or concussion path was inferred.

The [specialist review](jkx-npc-source-inventory.md#cl8-cross-mode-specialist-decisions) covers the beast vector, Mark II transitions and suppression thresholds. Preserve the existing personal sight clock for Fett. The NPC owner should check the five-second squad sight exception with a stale personal sighting and a fresh group report before correcting gameplay.

The [strike review](jkx-saber-source-inventory.md#cl8-academy-hilt-and-strike-ownership) compared SaberPowerJK3 and SaberPowerJK3MP against ffadf884e9 using every move from zero to LS_MOVE_MAX exclusive, styles 0 through 7 and both clocks at each cutoff and adjacent millisecond, plus 0, 1 and 2000 ms. All results agreed across 60 by 60 time pairs. Retain the separate [corpse handoff rules](jkx-combat-source-inventory.md#cl8-academy-corpse-pose).

The [menu review](jkx-presentation-source-inventory.md#cl8-academy-menu-dispatch-and-model-lighting) removes the arena draft selector from campaign evidence. The shared transition remains bound. Nine files added beyond the seven moves cover suppression, two model light files, ragdoll, beast direction, equipped hilt, command dispatch, move power and campaign character drawing. The include baseline retires two imports and records four guarded edges for the campaign viewport, hilt lookup, arena ragdoll and saber command. Keep the existing shared player setup host under review in CL9. CL11 checks campaign and arena confirmation, cancellation, preview lighting, hilt restoration, throws, Mark II interruptions, cover fire and corpse playback in the staged runtime.

## CL9 variant placement

Baseline e5656d78ee had 36 crossing ranges across 19 files and 2,255 broader ranges. Review the physical owner against all live consumers. The [runner](jkx-mission-source-inventory.md#cl9-arena-script-dispatch), [door](jkx-world-source-inventory.md#cl9-door-trigger-ownership), [HUD](jkx-presentation-source-inventory.md#cl9-hud-consumers), [rocket](jkx-weapon-source-inventory.md#cl9-rocket-indicator-and-filter), [trajectory](jkx-systems-source-inventory.md#cl9-trajectory-sampling) and [NPC](jkx-npc-source-inventory.md#cl9-shared-npc-execution) reviews explain wider callers. Shared script fields and activation can serve Siege without admitting campaign world scripts. Both campaigns report route updates, while only Academy owns [route decay](jkx-npc-source-inventory.md#cl9-route-updates).

The [bomb](jkx-world-source-inventory.md#cl9-academy-bomber), [replica](jkx-network-source-inventory.md#cl9-academy-npc-replication), [Grip](jkx-force-source-inventory.md#cl9-arena-grip-and-hilt-eligibility) and [arena](jkx-modes-source-inventory.md#cl9-shared-arena-entry-points) changes separate title policy from shared entry points. Both multiplayer titles consume spinning hilt state through WeaponSaber. Both Academy modes consume the beast grab class and roll command through campaign AI and Player, arena Beast and Knockdown. Galak Mech reaches the same monster joint sampling as Academy. Keep the two [NPC blade chains](jkx-saber-source-inventory.md#cl9-npc-blade-ownership), [capture phases](jkx-npc-source-inventory.md#cl9-capture-and-bolt-ownership) and [vehicle gates](jkx-vehicle-source-inventory.md#cl9-vehicle-policy-boundaries) separate where their consumers differ.

Of the broader ranges, 802 span 216 files whose combined callers fill the current owner. Another 733 span 112 files with irregular combinations such as campaign actors plus Academy arena replicas. Keep their common actor and mount dispatch. The crossing review also covers 67 broader ranges in eight files. The remaining 653 ranges gave 157 files with a narrower combined scope. The table counts those original files once. The relocated column includes files split entirely among new owners. Partial means a shared host remains after extraction.

| Caller group | Files | Ranges | Relocated | Partial | Retained |
|---|---:|---:|---:|---:|---:|
| SP | 52 | 367 | 29 | 0 | 23 |
| MP | 10 | 26 | 4 | 0 | 6 |
| JK3 | 47 | 156 | 35 | 7 | 5 |
| JK2SP | 4 | 11 | 4 | 0 | 0 |
| JK3SP | 19 | 34 | 8 | 1 | 10 |
| JK2MP | 2 | 6 | 1 | 0 | 1 |
| JK3MP | 23 | 53 | 10 | 0 | 13 |
| Total | 157 | 653 | 91 | 8 | 58 |

Keep Jedi.cpp with the shared actor bridge. Its 134 narrower ranges coexist with AreAllies in SaberMoveController, NPC_Saber attachment work and the WeaponSaber deflection path (6715f93d34, 40d29e49ed). GroundDroid also backs multiplayer MouseDroid. Mark contact and sound alerts include Academy arena callers. Shared script association, damage, movement, animation and weapon interfaces still expose both campaign and arena operations. SP reaction, allegiance, ragdoll and statistics retain both titles' branches.

In the reverse direction, hazard, station, shooter, slope and limb helpers retain campaign users. WeaponTripMine also backs DetPack (b1e1739403). Both arenas still use the common hilt, setup, jump and impulse contracts. Wrist sampling also feeds limb smoke (219847be2a). Preserve shared impact and damage execution, including the legacy walker. These checks cover file placement only. They confer no additional gameplay credit.

Schema 6 revision 664 (c940381) retains prior reviews. Targeted resolver queries covered 458 definitions and 375 mappings. The two static dependencies of RunSaberThrow and one of SpinningHiltMP moved to HiltFlight.inl without signature or guard changes. Keep responsibility exclusions separate from extra callers found through WeaponSaber and Galak Mech. All 129 affected dependency reviews retained their verdicts. The placement report now has zero crossing targets and no unresolved locations. Separating the route dispatcher from Academy decay added one distinct range.

Incremental Release linked. Fresh LLVM 23.1.7 diagnostics found no errors in 21 translation units. The include audit covers 3,233 imports and 706 reviewed pairs (111 added and 50 retired). Saber sweep, combat policy, Raven text, RBSP and multiplayer ranking fixtures passed. The ranking harness supplies the Duel feed services introduced in a27d7a8551. Its synthetic spawn IDs cover slot identity only. CL11 still needs both campaign and arena runs for scripted activation, NPC attachments and capture, flight, vehicle handoff, Classic HUD and Duel feedback, including reconnect and slot reuse.

## CL10 reconciliation

The CL0 register at ce03115c53 and source at cb3a3c446a reproduce the original 355 file rows and 5,812 ranges. Run `python tools/jkx/cleanup_delta.py` with the warm schema 6 service, the original submodule commit available locally and a clean source tree. It restores the historical checkpoint in an isolated temporary workspace, verifies the original path ledger, and follows block IDs and definitions across moves. The local `.tmp/sourcemap/cleanup-delta.json` retains both sides. Inspect ambiguous or changed definitions against Git and the active caller before accepting a correspondence. Matching a name does not verify behavior.

| Original queue | Exact now | Broader now | Crossing now |
|---|---:|---:|---:|
| Exact | 3,400 | 39 | 0 |
| Broader | 301 | 1,839 | 0 |
| Crossing | 131 | 102 | 0 |

All 10,071 original JKX target records have a destination. The 39 exact ranges that became broader comprise 30 script decisions, eight character or HUD decisions and one breakable callback. The shared hosts expose additional callers while the narrower branches keep their guards. Two source ranges split across owners, the Academy menu selection and the campaign route update. Three destinations combine previous bindings, the menu transition, item tag lookup and item definition lookup. This gives 5,810 distinct destinations plus 56 additional ranges. The additions cover the shared operations and separated leaves recorded in CL4 through CL10. Warm block queries found one matching nested statement each in Think (2315), AttackRanged (991) and FireVehicleWeapon (2313) at 79b50ddaec.

Of 355 CL1 paths, 351 remain without a direct mapping. The four newly bound paths are UseResponse (Respond), Perception (RetraceSightSP), EnhancementNetwork (WriteInitialEnhancementMP) and SaberThrow (SteeringSpeed). Keep those consumer checks with NPC responses, campaign visibility, initial arena events and steering deadlines respectively. Of 14 additional paths without a binding at CL9, three remain declaration-only. The shared Capture header declares joint access, BreakableCallbacks declares the shared event operations and Taunt defines the shared types. Retain all three with their consumers. The other eleven have these owners.

| Path under src/game/jkx | Caller and independent check |
|---|---|
| mp/SaberTarget.inl | [Controller trace](jkx-saber-source-inventory.md#cl10-arena-target-trace) replaces three wrapper bindings. Both arenas also reach SpinningHiltMP through PresentNetworkFlight. |
| jk2sp/ai/CombatPoint.h | Squad transfer checks CanTransferPointJK2SP. Keep Academy rejection in TransferMoveGoal. Exercise N6SPTest. |
| jk3sp/entity/TieBombPolicy.h | Academy flyby attack, bomb tick, impact, settling and scheduled trail pulses. Check FlybyTest and FlybyAttackTest. |
| jk3sp/vehicle/Camera.h | PullbackJK3SP follows turbo expiration and enemy tracking. Check H5SeatTest. |
| sp/vehicle/WalkerPose.h | Both legacy walker rigs use travel yaw, target step, turn clip and leg step. Check H13WalkerTest. |
| vehicle/Boarding.h | Mount and Emplaced share admission. Only nonlegacy Academy mounts enforce the reboard clock outside transfer. Check JK2CombatPolicyTest. |
| vehicle/Camera.h | SeatHeight serves the two legacy SP cameras and Academy arena pitch and ordnance tracing. Keep ordinary configured campaign pitch separate. |
| combat/BoltPolicy.h | HitMarkerPosition guards weighted markers for posed hit regions and Academy bolt ranges. Check zero, one, four and five weights in N5MPTest. |
| common/hud/HudColor.h | TextColorEscape reaches HudColorMP from all four Classic painters. Check H14MPTest. |
| jk3/ai/Capture.h | Both Academy modes validate joints and release clearance, Wampa poses and dead Rancor drops. Check N15CaptureTest. Galak Muzzle also reaches the shared bone and joint lookup in Outcast SP. |
| jk3mp/ai/Capture.h | RancorReplicaHolderJK3MP rejects missing or stale victim bindings before the camera follows the holder. Check X53SharedTest. |

Run `python tools/jkx/cleanup_clones.py` with the gameplay inventory parser dependencies. Every 80-token window is checked, including repeated seeds. The script reproduced 10,020 original definitions and 4 exact, 15 fragment and 6 renamed pairs. The current 10,025 definitions yield 2 exact, 5 fragment and 6 renamed pairs. The local report at `.tmp/sourcemap/cleanup-clones.json` lists individual symbols. These counts use the CL0 parser and differ from the full gameplay index.

* Retain the distinct shader and roster eligibility checks. Weapon and Bryar raise still match, with two matching Baton fragments. Keep SDK state hooks and weapon playback local around the shared phase timing.
* Keep campaign sensing and arena acquisition independent after the bounds query. Keep shadow and scorch projection limits separate. Vote and storage widgets share field reads but differ in focus and fallback.
* Retain three Save and Restore pairs, FastAim and Duration, and the initial drain and enhancement writers. The writers share the delivery envelope but have different payloads. The additional renamed pair is ReconcileCharge. ChargeUpdate already owns acceptance and cancellation, while CancelTrigger and CancelCharge have different effects.

All thirteen CL3 names including VehicleVariant are absent from production and native fixtures. The lexical sweep found zero single-mention leads under the original threshold and the same 35 literal writes across 28 reviewed keys. Retain the CL2 dynamic, diagnostic and script exceptions. No gameplay or runtime verification credit follows from these counts.

Revision 665 (0d5d78a) reviewed 23 mappings with changes, including 36 added endpoints. Eight dependency checks kept their existing verdicts. Fresh diagnostics for Player and SaberMoveController, the Release build, saber sweep, combat policy and JK2MP crosswalk passed. CL11 still owns live replay, save continuation and presentation checks.

## CL11 disposition

All 355 original paths and 5,812 original ranges retain their CL10 dispositions. All 233 initial crossing ranges have destinations within scope. The 2,140 initially broader ranges resolved to 301 exact and 1,839 broader placements. Keep the 39 formerly exact placements with broader shared hosts as explained above. No CL11 file moves or deletions changed the 354 current files without direct bindings. Retain the CL10 clone review (2 exact, 5 fragment and 6 renamed pairs), 13 removals and 28 reviewed keys. The include check reported 706 review pairs in 3,233 imports.

The [seat correction](jkx-vehicle-source-inventory.md#cl11-mounted-input-after-restore) is one additional shared SP binding in a common vehicle owner. This gives 5,867 JKX ranges, 3,873 exact, 1,994 broader and zero crossings. Revision 667 (18fd32a) refreshed the reverse digest and checked 17 affected dependency reviews. Only campaign seat input changed. MP collision, capabilities, presentation and damage verdicts stand. The [dashboard](jkx-sourcemap.md) combines the new LLVM descriptor with CL10 evidence. The broad validation was stopped at user request. The 13,990 mapped targets are a cached aggregate, without a fresh campaign-wide certification.

[Grouped checks](jkx-sourcemap-qualification.md#cl11-cleanup-qualification) passed in all four variants for the listed scenarios, including [campaign controls](jkx-vehicle-source-inventory.md#cl11-restore-results) and [saber contact](jkx-saber-source-inventory.md#cl11-two-client-contact). Preserve these boundaries when selecting subsequent work.

| Owner | Dependency and next observable check |
|---|---|
| Multiplayer lifecycle | [Open restart failure](jkx-sourcemap-qualification.md#cl11-restart-dependency). Zero-warmup dual restart overflows both reliable queues. Repeat the two-client case through GAMEON before closing it. |
| Movement and weapons | Exercise the Academy wall gravity boundary either side of 500 ms and switch, disarm and deploy during charge. Check audio separately with an audible setup. |
| Mission and world | Use a breakable with cleared pain and a nonactor hit, then compare submerged impacts, retry order and one-shot effect clocks on both peers. Late script restore and material replay cover different paths. |
| NPC and bot navigation | Use controlled glass stacks, Mark II interruption, an occupied lift and a dangerous mover. Observe CTF orders on a routed flag map. FFA activity cannot settle those choices. |
| Network and presentation | Join during active and expired powers, a corpse and an occupied seat. Compare visibility and receipt against the event fixture. Exercise menu cancellation with preview equipment. Keep the earlier remote foot-clearance failure open. |

Cleanup did not change retail scope or give new gameplay credit. The prior 58 blocked and 117 inactive outcomes retain their separate owners and checks.
