# Outcast and JKX weapon function and variable crosswalk

## L4 campaign ammunition

Both campaigns use sp/weapon/ArsenalPickup.h for placed versus dropped
quantities, reserve limits and acquisition at capacity. Loose rockets supply
ammo only. The arsenal entity rejects multiplayer on spawn. NPC and player
inventory consume the same signed deltas. Weapon identity, reserve accounting
and base cost checks remain available to arena callers in ArsenalPickupPolicy.h.

## Q6 reverse decision review

For `weapon.baton`, `51804b07f` changes the idle loop selected by
[`State_Raise`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::State_Raise").
All four variants retain the same JKX raise decision. Spawn and a
reversed drop enter `Raise`. Stage zero selects the owner's title bank
for `weapons/baton/idle.wav` and starts the viewmodel body-channel loop.
Timed switches still wait for the command deadline, untimed raises
wait for the animation, and lowering stops the loop.

## Q6 arsenal and equipment audio

The player and Imperial Bryar banks now bind their PK3 members.
The scene prerequisite checks accept either the verified installed
media member or the standalone wave. Outcast arsenal pickup and
weapon exports share the weapon pickup sound without claiming
ownership of a sample written by a different producer.

`Cmd_UseBacta_f` retains the four choices and the Academy gender
branch from `a928187bd`. The two title paths point to the original
force/heal members with the decoded WAV extension. Academy equipment
now emits both voice sets natively. See [audio ownership](jkx-presentation-source-inventory.md#q6-arsenal-and-equipment-audio).

## Q6 direct gameplay sounds

The [gameplay sound review](jkx-presentation-source-inventory.md#q6-gameplay-sound-bindings)
follows the baton loop, sentry placement, punch, deflection and impact
bindings. The `idProjectile::Collide` call still passes the impact point
and omits the optional `DamageAtContactMP` argument introduced in
`4e46339fc`. Its default remains a direct hit. The helper signature
changed independently of the sound selection.

## Optional HDR bolt presentation

JKX scales the existing E-11 and Bryar core, line and head in the floating-point scene. Charge overlays and other beams retain their original material inputs. Refresh `jk2-e11-effects` and `jk2-player-bryar` with the native converter. Zero brightness parameter selects the original material stage.

Vulkan comparison on Yavin1b and Pit2 used first-person sabers and side views of both bolts at 1920×1080. Compare `g_weaponBloom 0` and `1` with `r_hdrSceneTarget 1`, `r_hdrToneMap 1`, `r_bloom 1`, threshold 1.05, soft knee 0.18, intensity 0.5, radius 1.55 and four mip levels. The switch leaves global bloom active. Disabling bloom, setting its intensity to zero or bypassing post-processing restores the original weapon inputs.

## Classic Outcast multiplayer HUD

December 13 qualification. Two-client Pit MP FFA and impaired Duel rendered Classic and Stock, two scoreboard rows and scaled dials. The SP gauge fixture produced eight fresh Pit and Yavin1b captures. See [loopback evidence and open cases](jkx-mp-sourcemap.md#loopback-evidence-december-13-2026).

The Classic scoreboard reads the native ranked and unranked lists, local highlight, ping and minutes. Team grouping uses session teams and carrier labels use native flag state. The tournament bracket and retail awards remain unqualified.

Native Q4 HUD publications feed Classic clocks, score gaps, respawn, chat, vote and frag rows. Source integration is partial. No extra snapshot fields. The Release module linked before live qualification.

Player presentation is partial. JK2MP uses the shared Outcast dials, predicted Force and style, sighted player labels, holdable icons and lock feedback. Release linked with LLVM 23.1.7. Live visibility and input still require qualification.

JK2MP dispatch now bypasses the campaign gate only for Classic presentation. The viewed multiplayer actor supplies replicated Force and style. Campaign message lights, datapad and boss state stay out of multiplayer. LLVM 23 Release module linked. Live overlay qualification pending.

Source audit. The campaign gate excludes JK2MP. Outcast health, armor, ammo ticks, stance images, seven power icons, selector strips, zoom and crosshair assets already exist. Match text, status icons and scoreboard ownership require separate MP paths. Preserve native announcements, font localization and input. Check presentation independently of weapon and Force simulation.

[JK2MP function crosswalk](../../tools/jkx/jk2mp_crosswalk.txt)

## Impaired charge check

With two clients the owner and authority agreed on Bryar alternate, Bowcaster primary and DEMP2 alternate release costs of 2, 5 and 6 after stepped deductions. The server launched one, three and one projectiles respectively and the owner launched none. The fixture checks the shooter slot independently of the observer.

## JK2MP selectable reserves

PM_Weapon in CODE-mp/game/bg_pmove.c checks both base costs on idle and the selected mode at fire time. CG_WeaponSelectable in cgame/cg_weapons.c also accepts empty detonators with planted packs. ShotCost, MinimumAmmo and WeaponSelectable use these rules for JKX MP. The server and local owner now defer empty selection to the gameplay weapon after its cooldown. idPlayer::FireWeapon previously chose a Q4 replacement during the release interval. Single-player keeps its existing selection path. The native policy checks cover partial reserves, charged base costs, detonation, unlimited ammo and guided fire.

## JK2MP tossed weapons

TossClientWeapon follows g_combat.c and the bg_misc.c pickup quantities, with JKX slot mappings from player_outcast_mp. The server supplies DropItem with a 500-unit velocity toward the caster plus 64 vertical units. PickupDroppedWeapon observes the former owner's 1500 ms restriction and caps the transferred amount using the receiving reserve. Q4 owns rigid-body motion, item touch and snapshots. Policy checks distinguish regular weapons, remaining throwable stacks, planted packs and protected slots. Only the E-11 transfer has live two-client evidence.

## JK2MP empty explosive decisions

PM_Weapon defers empty selection through firing recovery and exempts a planted pack. CG_OutOfAmmoChange iterates down from detpacks with safe switching excluding explosives. JKX checks owned slots and the corresponding Q4 or custom reserve. Raven charge_stick leaves a pack in flight on contact with a player. JKX delegates the deflection to native particle physics. Exact bounce trajectories and non-player entity contacts remain separate.

## JK2MP thermal lifecycle

Raven WP_FireThermalDetonator leaves the missile immune to damage. The server owns the 3,000 ms fuse and 500 ms warning in jkxThermalProjectile. JK2MP synchronized projectiles retain their terminal state for two snapshot opportunities. Client confirmation skips local warning scheduling. The five-second automatic throw threshold has native boundary coverage. Direct-hit damage remains a separate balance difference.

## Predicted deployables

PM_Weapon uses hasDetPackPlanted to retain remote selection at zero reserve. JKX now predicts the owner flag, with the server checking actual live untriggered charges. The server applies the JK2MP BlowDetpacks delay of 100 to 300 ms. Q4 projectile creation stays authoritative. The shared jkxWeapon presentation path consumes one new remote deadline for rockets, thermals, mines and detpacks. Clients render the laser trace while only the server checks mine activation. A last-pack switch and mine lifetime limits still need qualification.

## JK2MP rocket acquisition and release

Raven PM_DoChargedWeapons holds alternate fire for a 2048-unit target trace. JKX uses the native player eye and Q4 hull trace. UpdateRocketLockMP retains the previous candidate for 500 ms and handles free-for-all team identity. CG_DrawRocketLocking reaches feedback at eight 75 ms steps. WP_FireRocket requires ten for guidance. ProcessTrigger launches on release and the server alone calls GuideTo. SP keeps its continuous acquisition and probabilistic partial guidance. The native fixture checks retention at 500 and 501 ms. The two-client fixture checks feedback events and assigned guidance on stationary targets. Moving-target tracking, lock graphics and audible playback remain unqualified.

## JK2MP fire profiles

jkxWeaponFire::Profile now selects FireRule for uncharged MP fire using Raven bg_weapons.c. The same profile supplies affordability, debit and cooldown. Charged Bowcaster, Disruptor and DEMP2 retain their charge-specific rules. JK2MP g_weapon.c fires five primary flechette projectiles, where SP fires six. The dedicated baseline spent 8/8 bolts for primary/alternate flechette and 1/2 for E-11. The corrected run spent 10/15 and 2/3 respectively. This supersedes the earlier one-cell E-11 prediction examples. Rocket release and lock timing require their own checks.

## Speculative E-11 fire

The rejection fixture correlates FireShot pose events with ammo debits, snapshot receipt and actual server projectile launches. At 150 ms latency the client fired at frames 741 and 763 before receiving the rejection. Both were fresh frames 352 ms apart. Ammo recovered from 298 to 300 and the deadline cleared before release. Only the retry at frame 956 launched a projectile.

## Disruptor scope replay

JK2MP PM_AdjustAttackStates maps to disruptorScope_t::Update. The JKX MP snapshot restores button history, activation, lock and timing. At 100 ms latency, 10 ms jitter and 2% loss, --scope produced one charged release at frame 710 on both peers. Moving on the second release cancelled it after ammunition drains. One local zoom-in and one zoom-out feedback request were recorded across replay, none on the dedicated server. Muted testing establishes event dispatch only. The largest observed player baseline was 2733 of 4096 bits.

## JK2MP charge deductions

PM_DoChargedWeapons maps to chargeRule_t::Hold and jkxMultiplayerPlayer::HoldCharge. The deadline travels with the JKX multiplayer weapon snapshot. The native fixture checks low ammunition, strict deadline comparison and the charge limit. Staged --charge with 50 ms latency, 10 ms jitter and 2% loss matched Bryar, Bowcaster and DEMP2 release frames 653, 865 and 1082, reserve totals and server launches. Largest observed baseline used 2666 of 4096 bits. Disruptor scope and damage scaling require separate checks.

## JK2MP charge clock reconciliation

The owner corrects a live weapon charge against the latest received command. Snapshots cannot restart a charge after release. Thermal and scoped Disruptor use the shared clock without enabling charge glow. A 100 ms Pit run matched Bryar alternate, Bowcaster primary and DEMP2 alternate release frames 704, 920 and 1135. Server launches numbered 1, 3 and 1, with zero predicted entities. This establishes matching release behavior on that run. Retail PM_DoChargedWeapons also subtracts ammo during the hold, which remains a separate correction.

## JK2MP ranged prediction

The MP loadout uses native weapon timing and Q4 inventory with five additional reserve pools and a slot-qualified attack deadline in the player snapshot. Loopback at 50 ms reached 297 rounds on both peers after three E-11 primary shots. Charge correction, alternate fire and deployment under loss still need qualification.

## Multiplayer prediction ownership

Separate local PM_Weapon timing, selection and charge from authoritative projectile and deployable creation. Academy weapon indices, ammo costs and additional weapons require title-specific mapping. Preserve native Q4 inventory transport for supported slots.

Behavior baseline: JKX `54a055351`. JKX names and links track the refactor below. Outcast reference: OpenJK `260c59c2` (Outcast single-player). The selectable roster has 13 entries, from saber through stun baton. The nine subsequent weapon IDs include NPC, emplacement and vehicle weapons. The tables identify who fires, who owns persistent state and where a shot takes effect. Retail comparisons come from source inspection. The qualification below compares JKX before and after the naming changes.

## Shared firing path

| ID | Responsibility | Outcast SP | JKX | How the paths correspond |
|---|---|---|---|---|
| W01 | Equipped weapon and dispatch | [`FireWeapon`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) | [`Equipped`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Equipped"), [`FromDefinition`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::FromDefinition"), [`FromAttack`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::FromAttack") | Retail switches on the weapon enum. JKX resolves a player inventory slot or an NPC attack name to that identity; the lookup itself fires nothing. |
| W02 | Trigger and cooldown | [`PM_Weapon`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L7956) | [`State_Idle`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::State_Idle"), [`ProcessTrigger`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::ProcessTrigger"), [`FireShot`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::FireShot") | The player state polls input, waits for the deadline, spends ammo and launches. Individual weapons can replace the trigger or the entire state. |
| W03 | NPC fire request | [`FireWeapon`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) | [`Attack`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::Attack"), [`AttackRanged`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::AttackRanged"), [`Profile`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Profile") | NPCs enter through a separate SDK attack path. They share mode parameters and projectile helpers with the player. |
| W04 | Muzzle and clearance | [`CalcMuzzlePoint`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L372), [`WP_TraceSetStart`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L48) | [`GetAttachedMuzzle`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::GetAttachedMuzzle"), [`InfantryMuzzle`](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::InfantryMuzzle"), [`TraceSetStart`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::TraceSetStart") | Attachment lookup supplies a world transform. A clearance trace can move the shot start back toward the shooter. |
| W05 | Launch and impact | [`CreateMissile`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L82), [`WP_Explode`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L141) | [`Launch`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Launch"), [`LocateBlasterImpact`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::LocateBlasterImpact"), [`BlasterDamage`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::BlasterDamage"), [`Explode`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Explode") | Native Q4 projectile and damage definitions own flight and collision. The bolt subclass adds model hit location, alerts and impact presentation. |
| W06 | Client effects | [`CG_MissileHitWall`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2749), [`CG_MissileHitPlayer`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2861) | [`PresentCharge`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::PresentCharge"), [`UpdateMuzzle`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::UpdateMuzzle"), [`Present`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Present@1"), [`Present`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Present@2"), [`Explode`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Explode") | The JKX firing presentation and projectile each own different effects. Charge lighting is a JKX enhancement. |

## Weapon families

| ID | Weapon | Outcast entry or decision | JKX implementation | Correspondence and limits |
|---|---|---|---|---|
| W07 | Saber | [`WP_SaberDamageTrace`](../../references/OpenJK/codeJK2/game/wp_saber.cpp#L2517) | [`jkxWeaponSaber`](../../src/game/jkx/weapon/WeaponSaber.h) | Held moves, contacts, locks, throw and Jedi decisions have a dedicated [function and variable crosswalk](jkx-saber-source-inventory.md). |
| W08 | Bryar | [`WP_FireBryarPistol`](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp#L36) | [`State_Idle`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::State_Idle"), [`FireBryarPistol`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::FireBryarPistol") | The player owns charge start, release and interruption. Damage charge and visual impact strength are separate arguments. |
| W09 | E-11 | [`WP_FireBlaster`](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L106), [`WP_FireBlasterMissile`](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L36) | [`FireProfile`](../../src/game/jkx/common/weapon/WeaponE11.cpp "jkxWeaponE11::FireProfile") | The leaf chooses the blaster profile. Spread, cadence and ammo are shared; hit location is resolved on the bolt. |
| W10 | Disruptor | [`WP_DisruptorMainFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L57), [`WP_DisruptorAltFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L167) | [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponDisruptor.cpp "jkxWeaponDisruptor::ProcessTrigger"), [`DisruptorAltFire`](../../src/game/jkx/weapon/WeaponDisruptor.cpp "jkxWeaponDisruptor::DisruptorAltFire") | A released scoped charge configures native hitscan penetration through PrepareHitscan. Beam and impact rendering have separate owners. |
| W11 | Bowcaster | [`WP_BowcasterMainFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L35), [`WP_BowcasterAltFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L131) | [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponBowcaster.cpp "jkxWeaponBowcaster::ProcessTrigger") | Both firing paths use BowcasterDirection. Primary bolts form an odd, centered fan with five degrees between bolts and one degree of pitch jitter. Alternate fire follows aim directly. |
| W12 | Heavy repeater | [`WP_RepeaterMainFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L36), [`WP_RepeaterAltFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L84) | [`FireProfile`](../../src/game/jkx/common/weapon/WeaponRepeater.cpp "jkxWeaponRepeater::FireProfile"), [`OnLaunchProjectile`](../../src/game/jkx/common/weapon/WeaponRepeater.cpp "jkxWeaponRepeater::OnLaunchProjectile") | The profile selects the mode. FinishProjectile adds the alternate projectile’s vertical launch component. |
| W13 | DEMP2 | [`WP_DEMP2_MainFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L36), [`WP_DEMP2_AltFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L196), [`DEMP2_AltRadiusDamage`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L88) | [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponDEMP2.cpp "jkxWeaponDEMP2::ProcessTrigger") | Retail alternate damage scales by 1 + count × (count − 1) and the shock front expands. JKX passes count as the shot power. End-to-end radius and victim effects need a separate comparison. |
| W14 | Flechette | [`WP_FlechetteMainFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L36), [`WP_FlechetteAltFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L253) | [`FireProfile`](../../src/game/jkx/common/weapon/WeaponFlechette.cpp "jkxWeaponFlechette::FireProfile") | Profile sets six pellets or two grenades. Direction and PrepareProjectile own pellet divergence, grenade pitch, speed and bounce setup. |
| W15 | Rocket launcher | [`WP_FireRocket`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L142), [`rocketThink`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L36) | [`UpdateLock`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::UpdateLock"), [`OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::OnLaunchProjectile") | Acquisition belongs to the held launcher. GuideRocket hands the acquired target to the native guided projectile; compare tracking there. |
| W16 | Thermal detonator | [`WP_FireThermalDetonator`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L269), [`WP_ThermalThink`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L218), [`thermalDetonatorExplode`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L36) | [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::ProcessTrigger"), [`FireThermalDetonator`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::FireThermalDetonator") | Player input owns hold and release. [`AimThermalAtEnemy`](../../src/game/jkx/weapon/WeaponFire.cpp "AimThermalAtEnemy") ports WP_LobFire candidate order, closest-impact retention and damageable obstruction priority using native Q4 hull traces. The --npc-lob fixture checks both the selected velocity and the actual collision. [`ThermalThink`](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::ThermalThink") owns bounced proximity checks and [`Explode`](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Explode") owns warning and detonation. |
| W17 | Trip mine | [`WP_PlaceLaserTrap`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L282), [`WP_RemoveOldTraps`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L220), [`laserTrapThink`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L134), [`WP_prox_mine_think`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L85) | [`Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Launch") | Both engines retire the oldest active mine belonging to the thrower when placing an eleventh. DetPacks have independent remote ownership. The projectile owns mounting and arming. [`CheckProximity`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::CheckProximity") checks the timeout, distance and line of sight; [`TraceLaserTrap`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::TraceLaserTrap") samples the swept beam. |
| W18 | DetPack | [`WP_DropDetPack`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L63), [`WP_FireDetPack`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L108), [`charge_stick`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L36) | [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponDetPack.cpp "jkxWeaponDetPack::ProcessTrigger") | Primary delegates to the placement path. Alternate calls DetonateDetPacks on existing projectiles. |
| W19 | Stun baton | [`WP_FireStunBaton`](../../references/OpenJK/codeJK2/game/wp_stun_baton.cpp#L32) | [`Strike`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::Strike") | Player Strike and NPC Attack delegate to FireStunBaton for a hull trace, damage and target reaction. |
| W20 | Weapon pickup and ammo | [`Pickup_Weapon`](../../references/OpenJK/codeJK2/game/g_items.cpp#L252), [`Add_Ammo2`](../../references/OpenJK/codeJK2/game/g_items.cpp#L132) | [`GiveToPlayer`](../../src/game/jkx/weapon/ArsenalPickup.cpp "jkxArsenalPickup::GiveToPlayer"), [`Pickup`](../../src/game/jkx/weapon/ArsenalPickup.cpp "jkxArsenalPickup::Pickup") | The retail item resolves an ammo enum through weaponData. JKX resolves a native inventory slot and ammo class through the pickup policy. |
| W21 | Selection after depletion | [`CG_OutOfAmmoChange`](../../references/OpenJK/codeJK2/cgame/cg_weapons.cpp#L2524) | [`SelectReplacement`](../../src/game/jkx/weapon/WeaponFire.cpp "SelectReplacement"), [`OutOfAmmoChange`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::OutOfAmmoChange") | JKX applies replacement policy centrally. DetPack alternate fire can detonate at zero reserve while the weapon stays selected. A deployed pack keeps the remote selectable at zero reserve. |

## NPC and mounted identities

These entries follow the [`weapon_t`](../../references/OpenJK/codeJK2/game/weapons.h#L84) and the [`FireWeapon`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) switch. A projectile shared with a player weapon does not establish that the NPC can equip it or select its alternate mode.

- **WP_MELEE**. [`WP_Melee`](../../references/OpenJK/codeJK2/game/wp_melee.cpp#L33). Generic melee has its own retail dispatcher. No corresponding entry in the JKX selectable weapon table.
- **WP_EMPLACED_GUN**. [`WP_EmplacedFire`](../../references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp#L33). [`Fire`](../../src/game/jkx/sp/vehicle/WeaponEmplaced.cpp "jkxWeaponEmplaced::Fire"), [`GetNominalShotRay`](../../src/game/jkx/sp/vehicle/WeaponEmplaced.cpp "jkxWeaponEmplaced::GetNominalShotRay") handle the mounted gun.
- **WP_BOT_LASER**. [`WP_BotLaser`](../../references/OpenJK/codeJK2/game/wp_bot_laser.cpp#L33). [`ProbeFire`](../../src/game/jkx/ai/ImperialProbe.cpp "jkx::ProbeFire") owns the probe attack, corresponding to [`ImperialProbe_FireBlaster`](../../references/OpenJK/codeJK2/game/AI_ImperialProbe.cpp#L288).
- **WP_TURRET**. [`WP_TURRET`](../../references/OpenJK/codeJK2/game/weapons.h#L63). [`GetMuzzle`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::GetMuzzle"), [`Fire`](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Fire") are actor operations. A turret enum alone cannot identify the mounted weapon or ceiling-turret implementation.
- **WP_ATST_MAIN / WP_ATST_SIDE**. [`WP_ATSTMainFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L33), [`WP_ATSTSideFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L125), [`WP_ATSTSideAltFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L68). No paired AT-ST firing owner identified in the JKX weapon and vehicle paths.
- **WP_TIE_FIGHTER / WP_RAPID_FIRE_CONC**. [`case WP_TIE_FIGHTER:`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L676). Retail dispatches TIE fire to the emplacement routine. Rapid-fire concussion selects emplacement or repeater alt. The shared projectile families do not demonstrate corresponding JKX vehicle dispatch.
- **WP_BLASTER_PISTOL**. [`case WP_BLASTER_PISTOL:`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L697). Retail forces Bryar primary. The [`WP_BLASTER_PISTOL`](../../src/tools/q3converter/Q3Convert.cpp) converter recognizes the officer’s distinct world model. Model identity alone does not establish the firing mode.

## Variable crosswalk

| Retail symbol and source | JKX symbol and source | Purpose, units and lifetime |
|---|---|---|
| [`weaponData_t::fireTime / altFireTime`](../../references/OpenJK/codeJK2/game/weapons.h#L123) | [`weaponFireProfile_t::fireTime`](../../src/game/jkx/weapon/WeaponFire.h) | Milliseconds between shots for a mode. Compare this duration to the profile field. |
| [`ps.weaponTime`](../../references/OpenJK/codeJK2/game/bg_pmove.cpp#L695) | [`nextAttackTime`](../../src/game/jkx/weapon/Weapon.cpp) | Retail tracks remaining time. JKX stores an absolute game-time deadline and saves it. |
| [`energyPerShot / altEnergyPerShot`](../../references/OpenJK/codeJK2/game/weapons.h#L122) | [`energyPerShot`](../../src/game/jkx/weapon/WeaponFire.h) | Ammo units spent on an accepted shot. Charge and multi-bolt modes can change the total. |
| [`ps.weaponChargeTime`](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp#L72) | [`weaponChargeTime`](../../src/game/jkx/weapon/WeaponBryar.cpp) | Charge-start timestamp. Profile accepts elapsed heldMsec instead; the two values have different lifetimes. |
| [`count (Bryar)`](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp#L72) | [`charge / impactCharge`](../../src/game/jkx/weapon/WeaponFire.cpp) | Discrete damage tier versus a continuous 0–1 presentation factor. The latter is specific to JKX. |
| [`count (Bowcaster)`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L63) | [`numProjectiles`](../../src/game/jkx/weapon/WeaponFire.cpp) | Bolts per discharge. With 12 cells, a fully held primary fired one on-heading bolt and left two cells. The reserve caps cost before the final odd projectile count. |
| [`g_rocketLockEntNum`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L190) | [`lockTarget`](../../src/game/jkx/weapon/WeaponRocket.h) | Lock candidate. JKX stores a checked entity reference on the weapon. |
| [`g_rocketLockTime`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L191) | [`lockMsec / lockSeenTime`](../../src/game/jkx/weapon/WeaponRocket.h) | Acquisition time feeds a duration and a separate last-seen timestamp on the launcher. |
| [`alt_fire`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) | [`altFire`](../../src/game/jkx/weapon/Weapon.cpp) | Mode of the current trigger request. This flag alone does not indicate a charged release. |
| [`muzzlePoint`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L372) | [`muzzle`](../../src/game/jkx/ai/NPC_Weapon.cpp) | World-space launch position. The attachment point and a clearance-adjusted start can differ. |
| [`trapcount`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L224) | [`Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Launch") | Transient derived count. Compare the class and owner filters as well as the cap. |
| [`splashDamage / splashRadius`](../../references/OpenJK/codeJK2/game/weapons.h#L156) | [`damagePower`](../../src/game/jkx/weapon/BoltProjectile.cpp) | The retail fields describe splash amount and distance. Native launch power scales damage; it does not encode radius. |
| [`fullCharge`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L177) | [`full`](../../src/game/jkx/weapon/WeaponFire.cpp) | The charge tier determines one, two or three trace hits. Full charge additionally enables kill presentation. |
| [`missile->bounceCount`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L96) | [`bounce_count`](../../src/game/jkx/weapon/WeaponFire.cpp) | Remaining allowed ricochets. Both primary pellet launch paths choose one or two. |
| [`chargeAmount`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L324) | [`throwTime`](../../src/game/jkx/weapon/WeaponThermal.cpp) | Elapsed hold time drives the continuous throw-speed fraction in both modes. |
| [`weaponData[].ammoIndex`](../../references/OpenJK/codeJK2/game/weapons.h#L119) | [`inventory.ammoIndices`](../../src/game/jkx/weapon/ArsenalPickup.cpp) | Retail weapon data identifies an ammo pool. JKX maps each acquired weapon slot to its native inventory ammo index. |

## Additional weapon rules

The NPC Repeater uses independent pitch and yaw error with an extra aim term for stormtroopers, swamptroopers and shadowtroopers. NPC Flechette pellets travel at 1,750 units/s and deal 11 direct damage. Bowcaster, Repeater and rocket NPC impacts select difficulty-specific damage definitions. The alternate Repeater and rocket retain their separate splash damage. NPC alternate rockets can acquire their live target without an authored lock-duration override.

Disruptor ammunition tiers use elapsed time in 150 ms units. The player’s beam uses the retail 50 ms offset for damage and penetration. NPC sniper fire uses full penetration and its difficulty damage. Player penetration tiers and NPC direct damage are source-matched. The shared firing fixture exercises both modes and roles.

## Evidence and naming decisions

DEMP2 tiers now set missile power to 1, 3 or 7. The retail alt impact bypasses ordinary direct damage. Its expanding shell applies base alternate damage once as each stationary target enters the shell. Existing Pit and Kejim evidence covers the [E-11](jkx-sp-sourcemap.md#e-11-rifle), [Bryar](jkx-sp-sourcemap.md#bryar-pistol), [stun baton](jkx-sp-sourcemap.md#stun-baton) and [Disruptor](jkx-sp-sourcemap.md#low-airborne-scoped-and-pass-through-disruptor-checks).

For a later naming pass, retain native state callbacks such as State_Idle, OnLaunchProjectile, Think and Collide. Use FireProfile for the parameter lookup and FireShot for the action that consumes ammo. Keep charge start time, elapsed hold, charge tier and visual intensity distinct. In retail the local name count can mean damage tiers, bolts per volley or live traps; JKX already has a separate owner and unit for each.

**Shared firing.** Both callers resolve a shot profile with `fireTime` (milliseconds), `energyPerShot` and `numProjectiles`. The cooldown deadline remains `nextAttackTime`. Empty-weapon selection uses `OutOfAmmoChange`, corresponding to the retail client action.

**Handheld weapons.** `FireBryarPistol`, `FireStunBaton`, `DisruptorAltFire` and `FireThermalDetonator` identify the shot owners. Each chargeable handheld stores its start timestamp as `weaponChargeTime`; elapsed milliseconds, damage tier and visual strength retain separate names.

**Projectiles and placed charges.** `TraceSetStart` clears the muzzle before launch. The deployed projectile delegates proximity and beam sensing to separate operations. The old combined CountOwnedCharges check was replaced by owner-specific mine retirement; `DetonateDetPacks` applies the remote action only to DetPacks. The probe now calls `FireBlaster`, matching the retail actor function. The mounted gun and ceiling turret keep `Fire` on their respective classes.

## Refactor qualification

- **Pit, shared firing.** Both modes of all 12 non-saber handheld weapons were exercised with player and NPC input before and after the rename. All 48 cases produced the expected weapon cue. The 33 cases reporting shot or remote diagnostics matched the baseline sequences for the values emitted, including charge, projectile count and ammo where present. The deploy-save fixture verifies normal reselection at zero reserve, independent planters and retirement of the oldest of eleven mines. The pulse-save fixture verifies matching DEMP2 damage, crossing time and shock deadline on reload. The suite also checked charged NPC effects and automatic Repeater fire. Random-draw order was checked in source; the runtime comparison excluded absolute timestamps.
- **DetPacks, two input cases.** After four normal placements, a 32 ms primary tap placed the fifth and reduced the reserve to zero. Alternate fire then reported five owned packs detonated at zero ammo. The 100 ms press originally switched to the rocket launcher. The updated [shared weapon fixture](../../tools/tests/shared_weapon_runtime.py) now verifies five remote detonations at zero reserve after the 100 ms press.
- **Kejim Post, Imperial probe.** The sight fixture acquired Kyle at 12,576 ms with a 505 ms attack delay and fired its first bolt at 13,136 ms. The encounter, lift, patrol, DEMP2 and restored-death checks also passed. [Probe fixture](../../tools/tests/kejim_npc_runtime.py)

## Definition indexes

Each entry links to a file-scope function body in the local reference or JKX source. Shared SDK, AI and client files are indexed above at their relevant entry points. Saber internals are indexed in the [saber report](jkx-saber-source-inventory.md); powers that affect weapons are indexed in the [Force report](jkx-force-source-inventory.md).

### Outcast weapon routines

- **wp_atst.cpp**. [`WP_ATSTMainFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L33), [`WP_ATSTSideAltFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L68), [`WP_ATSTSideFire`](../../references/OpenJK/codeJK2/game/wp_atst.cpp#L125).
- **wp_blaster_rifle.cpp**. [`WP_FireBlasterMissile`](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L36), [`WP_FireBlaster`](../../references/OpenJK/codeJK2/game/wp_blaster_rifle.cpp#L106).
- **wp_bot_laser.cpp**. [`WP_BotLaser`](../../references/OpenJK/codeJK2/game/wp_bot_laser.cpp#L33).
- **wp_bowcaster.cpp**. [`WP_BowcasterMainFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L35), [`WP_BowcasterAltFire`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L131), [`WP_FireBowcaster`](../../references/OpenJK/codeJK2/game/wp_bowcaster.cpp#L184).
- **wp_bryar_pistol.cpp**. [`WP_FireBryarPistol`](../../references/OpenJK/codeJK2/game/wp_bryar_pistol.cpp#L36).
- **wp_demp2.cpp**. [`WP_DEMP2_MainFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L36), [`DEMP2_AltRadiusDamage`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L88), [`DEMP2_AltDetonate`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L179), [`WP_DEMP2_AltFire`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L196), [`WP_FireDEMP2`](../../references/OpenJK/codeJK2/game/wp_demp2.cpp#L247).
- **wp_det_pack.cpp**. [`charge_stick`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L36), [`WP_DropDetPack`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L63), [`WP_FireDetPack`](../../references/OpenJK/codeJK2/game/wp_det_pack.cpp#L108).
- **wp_disruptor.cpp**. [`G_GetHitLocFromTrace`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L35), [`WP_DisruptorMainFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L57), [`WP_DisruptorAltFire`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L167), [`WP_FireDisruptor`](../../references/OpenJK/codeJK2/game/wp_disruptor.cpp#L349).
- **wp_emplaced_gun.cpp**. [`WP_EmplacedFire`](../../references/OpenJK/codeJK2/game/wp_emplaced_gun.cpp#L33).
- **wp_flechette.cpp**. [`WP_FlechetteMainFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L36), [`prox_mine_think`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L104), [`prox_mine_stick`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L144), [`WP_flechette_alt_blow`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L205), [`WP_CreateFlechetteBouncyThing`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L217), [`WP_FlechetteAltFire`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L253), [`WP_FireFlechette`](../../references/OpenJK/codeJK2/game/wp_flechette.cpp#L277).
- **wp_melee.cpp**. [`WP_Melee`](../../references/OpenJK/codeJK2/game/wp_melee.cpp#L33).
- **wp_repeater.cpp**. [`WP_RepeaterMainFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L36), [`WP_RepeaterAltFire`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L84), [`WP_FireRepeater`](../../references/OpenJK/codeJK2/game/wp_repeater.cpp#L149).
- **wp_rocket_launcher.cpp**. [`rocketThink`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L36), [`WP_FireRocket`](../../references/OpenJK/codeJK2/game/wp_rocket_launcher.cpp#L142).
- **wp_stun_baton.cpp**. [`WP_FireStunBaton`](../../references/OpenJK/codeJK2/game/wp_stun_baton.cpp#L32).
- **wp_thermal.cpp**. [`thermalDetonatorExplode`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L36), [`thermal_die`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L64), [`WP_LobFire`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L71), [`WP_ThermalThink`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L218), [`WP_FireThermalDetonator`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L269), [`WP_DropThermal`](../../references/OpenJK/codeJK2/game/wp_thermal.cpp#L408).
- **wp_trip_mine.cpp**. [`touchLaserTrap`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L39), [`WP_prox_mine_think`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L85), [`laserTrapThink`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L134), [`CreateLaserTrap`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L179), [`WP_RemoveOldTraps`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L220), [`WP_PlaceLaserTrap`](../../references/OpenJK/codeJK2/game/wp_trip_mine.cpp#L282).

### JKX weapon and projectile routines

- **ArsenalPickup.cpp**. [`Spawn`](../../src/game/jkx/weapon/ArsenalPickup.cpp "jkxArsenalPickup::Spawn"), [`GiveToPlayer`](../../src/game/jkx/weapon/ArsenalPickup.cpp "jkxArsenalPickup::GiveToPlayer"), [`Pickup`](../../src/game/jkx/weapon/ArsenalPickup.cpp "jkxArsenalPickup::Pickup").
- **BoltProjectile.cpp**. [`Think`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Think"), [`FlightAlerts`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::FlightAlerts"), [`Explode`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Explode"), [`Clear`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::presentation_t::Clear"), [`ReadLayers`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::presentation_t::ReadLayers"), [`Hide`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Hide"), [`TraceSetStart`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::TraceSetStart"), [`Launch`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Launch"), [`LocateBlasterImpact`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::LocateBlasterImpact"), [`BlasterDamage`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::BlasterDamage"), [`RestartBlasterTrail`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::RestartBlasterTrail"), [`Present`](../../src/game/jkx/weapon/BoltProjectile.cpp), [`AltRadiusDamage`](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::AltRadiusDamage").
- **DeployedCharge.cpp**. [`Save`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Save"), [`Restore`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Restore"), [`ActiveDeployment`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::ActiveDeployment"), [`Launch`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Launch"), [`DetonateDetPacks`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::DetonateDetPacks"), [`Collide`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Collide"), [`GetPhysicsToVisualTransform`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::GetPhysicsToVisualTransform"), [`ClearBeam`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::ClearBeam"), [`Hide`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Hide"), [`CheckProximity`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::CheckProximity"), [`TraceLaserTrap`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::TraceLaserTrap"), [`Think`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Think"), [`Present`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Present"), [`HasDetPacks`](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::HasDetPacks").
- **TripMine.cpp**. [`Spawn`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::Spawn"), [`Save`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::Save"), [`Restore`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::Restore"), [`Event_Mount`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::Event_Mount"), [`Event_Toggle`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::Event_Toggle"), [`SetArmed`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::SetArmed"), [`Think`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::Think"), [`Killed`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::Killed"), [`Detonate`](../../src/game/jkx/sp/weapon/TripMine.cpp "jkxTripMine::Detonate").
- **Weapon.cpp**. [`Spawn`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::Spawn"), [`Save`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::Save"), [`Restore`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::Restore"), [`FireShot`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::FireShot"), [`State_Raise`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::State_Raise"), [`State_Lower`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::State_Lower"), [`State_Idle`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::State_Idle"), [`ProcessTrigger`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::ProcessTrigger"), [`FireProfile`](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::FireProfile").
- **WeaponBaton.cpp**. [`Spawn`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::Spawn"), [`Save`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::Save"), [`Restore`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::Restore"), [`Strike`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::Strike"), [`State_Raise`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::State_Raise"), [`State_Lower`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::State_Lower"), [`State_Idle`](../../src/game/jkx/weapon/WeaponBaton.cpp "jkxWeaponBaton::State_Idle").
- **WeaponBowcaster.cpp**. [`CancelTrigger`](../../src/game/jkx/weapon/WeaponBowcaster.cpp "jkxWeaponBowcaster::CancelTrigger"), [`CleanupWeapon`](../../src/game/jkx/weapon/WeaponBowcaster.cpp "jkxWeaponBowcaster::CleanupWeapon"), [`Save`](../../src/game/jkx/weapon/WeaponBowcaster.cpp "jkxWeaponBowcaster::Save"), [`Restore`](../../src/game/jkx/weapon/WeaponBowcaster.cpp "jkxWeaponBowcaster::Restore"), [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponBowcaster.cpp "jkxWeaponBowcaster::ProcessTrigger"), [`OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponBowcaster.cpp "jkxWeaponBowcaster::OnLaunchProjectile").
- **WeaponBryar.cpp**. [`Spawn`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::Spawn"), [`CancelCharge`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::CancelCharge"), [`CleanupWeapon`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::CleanupWeapon"), [`Save`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::Save"), [`Restore`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::Restore"), [`FireBryarPistol`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::FireBryarPistol"), [`State_Raise`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::State_Raise"), [`State_Lower`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::State_Lower"), [`State_Idle`](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::State_Idle").
- **WeaponDEMP2.cpp**. [`Save`](../../src/game/jkx/weapon/WeaponDEMP2.cpp "jkxWeaponDEMP2::Save"), [`Restore`](../../src/game/jkx/weapon/WeaponDEMP2.cpp "jkxWeaponDEMP2::Restore"), [`FireProfile`](../../src/game/jkx/weapon/WeaponDEMP2.cpp "jkxWeaponDEMP2::FireProfile"), [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponDEMP2.cpp "jkxWeaponDEMP2::ProcessTrigger"), [`CancelTrigger`](../../src/game/jkx/weapon/WeaponDEMP2.cpp "jkxWeaponDEMP2::CancelTrigger"), [`OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponDEMP2.cpp "jkxWeaponDEMP2::OnLaunchProjectile").
- **WeaponDetPack.cpp**. [`Save`](../../src/game/jkx/weapon/WeaponDetPack.cpp "jkxWeaponDetPack::Save"), [`Restore`](../../src/game/jkx/weapon/WeaponDetPack.cpp "jkxWeaponDetPack::Restore"), [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponDetPack.cpp "jkxWeaponDetPack::ProcessTrigger").
- **WeaponDisruptor.cpp**. [`Save`](../../src/game/jkx/weapon/WeaponDisruptor.cpp "jkxWeaponDisruptor::Save"), [`Restore`](../../src/game/jkx/weapon/WeaponDisruptor.cpp "jkxWeaponDisruptor::Restore"), [`FireProfile`](../../src/game/jkx/weapon/WeaponDisruptor.cpp "jkxWeaponDisruptor::FireProfile"), [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponDisruptor.cpp "jkxWeaponDisruptor::ProcessTrigger"), [`DisruptorAltFire`](../../src/game/jkx/weapon/WeaponDisruptor.cpp "jkxWeaponDisruptor::DisruptorAltFire"), [`CancelTrigger`](../../src/game/jkx/weapon/WeaponDisruptor.cpp "jkxWeaponDisruptor::CancelTrigger").
- **WeaponE11.cpp**. [`FireProfile`](../../src/game/jkx/common/weapon/WeaponE11.cpp "jkxWeaponE11::FireProfile"), [`ProcessTrigger`](../../src/game/jkx/common/weapon/WeaponE11.cpp "jkxWeaponE11::ProcessTrigger"), [`Spawn`](../../src/game/jkx/common/weapon/WeaponE11.cpp "jkxWeaponE11::Spawn").
- **WeaponFire.cpp**. [`FromClass`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::FromClass"), [`Equipped`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Equipped"), [`FromDefinition`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::FromDefinition"), [`AttackName`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::AttackName"), [`FromAttack`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::FromAttack"), [`DefinitionName`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::DefinitionName"), [`Definition`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Definition"), [`Charges`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Charges"), [`Profile`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Profile"), [`BowcasterDirection`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::BowcasterDirection"), [`Direction`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Direction"), [`PrepareProjectile`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::PrepareProjectile"), [`FinishProjectile`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::FinishProjectile"), [`PrepareHitscan`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::PrepareHitscan"), [`FireStunBaton`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::FireStunBaton"), [`GuideRocket`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::GuideRocket"), [`ShotShaderParms`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::ShotShaderParms"), [`SelectReplacement`](../../src/game/jkx/weapon/WeaponFire.cpp "SelectReplacement"), [`OutOfAmmoChange`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::OutOfAmmoChange").
- **WeaponFlechette.cpp**. [`FireProfile`](../../src/game/jkx/common/weapon/WeaponFlechette.cpp "jkxWeaponFlechette::FireProfile"), [`OnLaunchProjectile`](../../src/game/jkx/common/weapon/WeaponFlechette.cpp "jkxWeaponFlechette::OnLaunchProjectile").
- **WeaponPresentation.cpp**. [`Clear`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::Clear"), [`LightId`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::LightId"), [`MoveDrawnCharge`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::MoveDrawnCharge"), [`ClearChargeLight`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::ClearChargeLight"), [`ClearChargePresentation`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::ClearChargePresentation"), [`PresentChargeLight`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::PresentChargeLight"), [`PresentCharge`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::PresentCharge"), [`Fired`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::Fired"), [`UpdateMuzzle`](../../src/game/jkx/weapon/WeaponPresentation.cpp "jkxWeaponPresentation::UpdateMuzzle").
- **WeaponRepeater.cpp**. [`FireProfile`](../../src/game/jkx/common/weapon/WeaponRepeater.cpp "jkxWeaponRepeater::FireProfile"), [`OnLaunchProjectile`](../../src/game/jkx/common/weapon/WeaponRepeater.cpp "jkxWeaponRepeater::OnLaunchProjectile").
- **WeaponRocket.cpp**. [`FireProfile`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::FireProfile"), [`Save`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::Save"), [`Restore`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::Restore"), [`IsLockCandidate`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::IsLockCandidate"), [`ClearLock`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::ClearLock"), [`UpdateLock`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::UpdateLock"), [`Think`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::Think"), [`OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::OnLaunchProjectile").
- **ThermalProjectile.cpp**. [`Launch`](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Launch"), [`Collide`](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Collide"), [`ThermalThink`](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::ThermalThink"), [`Killed`](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Killed"), [`Explode`](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Explode").
- **WeaponThermal.cpp**. [`Save`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::Save"), [`Restore`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::Restore"), [`FireProfile`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::FireProfile"), [`ProcessTrigger`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::ProcessTrigger"), [`FireThermalDetonator`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::FireThermalDetonator"), [`CancelTrigger`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::CancelTrigger"), [`OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponThermal.cpp "jkxWeaponThermal::OnLaunchProjectile").
- **WeaponTripMine.cpp**. [`FireProfile`](../../src/game/jkx/weapon/WeaponTripMine.cpp "jkxWeaponTripMine::FireProfile"), [`OnLaunchProjectile`](../../src/game/jkx/weapon/WeaponTripMine.cpp "jkxWeaponTripMine::OnLaunchProjectile").

The NPC Bowcaster uses Outcast currentAim after RangedAttackAxis resolves the target. Its generic accuracy term is zero for this weapon. The Pit --npc-bow fixture measures launch velocity relative to the authored target across three aim ratings.

WeaponFire.cpp now owns both SDK adapters for reserve selection and hit presentation. ReserveKey returns a dictionary key and a round cap, never the number of rounds left. Tripmine and DetPack precede thermal, bolts and cells. WeaponImpactEffect keeps the ordinary Q4 fallback and separates actor effects from world projection. Mark projection uses the world-space contact normal. The SDK callers and native render queries are unchanged.

## Additional responsibility checks

These are source comparisons. An entry naming a native service identifies where execution occurs. It does not qualify every caller or asset.

| ID | Outcast | JKX or SDK | Decision and limits |
|---|---|---|---|
| WX01 | [`FX_BlasterWeaponHitWall`](../../references/OpenJK/codeJK2/cgame/FX_Blaster.cpp#L86), [`FX_BryarAltHitWall`](../../references/OpenJK/codeJK2/cgame/FX_BryarPistol.cpp#L146), [`FX_BowcasterHitWall`](../../references/OpenJK/codeJK2/cgame/FX_Bowcaster.cpp#L71), [`FX_RepeaterHitWall`](../../references/OpenJK/codeJK2/cgame/FX_HeavyRepeater.cpp#L52) | [`idGameLocal::WeaponImpactEffect`](../../src/game/jkx/weapon/WeaponFire.cpp "idGameLocal::WeaponImpactEffect"), [`ProjectWeaponMark`](../../src/game/jkx/weapon/WeaponFire.cpp "ProjectWeaponMark") | For eligible surfaces, classify hit and weapon before projecting. The native mark projects along the collision normal. Attack impact_charge is a fraction, not milliseconds. Actor hits do not enter wall projection. |
| WX02 | [`FX_FlechetteWeaponHitWall`](../../references/OpenJK/codeJK2/cgame/FX_Flechette.cpp#L54), [`FX_RocketHitWall`](../../references/OpenJK/codeJK2/cgame/FX_RocketLauncher.cpp#L53), [`FX_DEMP2_AltDetonate`](../../references/OpenJK/codeJK2/cgame/FX_DEMP2.cpp#L91), [`FX_DisruptorAltShot`](../../references/OpenJK/codeJK2/cgame/FX_Disruptor.cpp#L52) | [`idProjectile::Explode`](../../src/game/Projectile.cpp "idProjectile::Explode"), [`jkxWeaponFire::PrepareHitscan`](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::PrepareHitscan") | Separate native owners for detonations and instant shots. These are execution boundaries only. In particular, a direct hit does not verify the alt detonation wave or beam lifetime. |
| WX03 | [`FX_ATSTMainProjectileThink`](../../references/OpenJK/codeJK2/cgame/FX_ATSTMain.cpp#L35), [`FX_EmplacedProjectileThink`](../../references/OpenJK/codeJK2/cgame/FX_Emplaced.cpp#L35) | [`rvVehicleController::Drive`](../../src/game/vehicle/VehicleController.cpp "rvVehicleController::Drive"), [`EmplacedMuzzleRay`](../../src/game/vehicle/VehicleStatic.cpp "EmplacedMuzzleRay") | A mounted gun can derive its muzzle from the Q4 vehicle. This does not supply a playable AT-ST or its separate side weapons. |
| WX04 | [`CG_CheckAmmo`](../../references/OpenJK/codeJK2/cgame/cg_playerstate.cpp#L39) | [`rvWeapon::ReserveKey`](../../src/game/jkx/weapon/WeaponFire.cpp "rvWeapon::ReserveKey"), [`idPlayer::ResetWeaponWheel`](../../src/game/gamesys/WeaponWheel.inl "idPlayer::ResetWeaponWheel") | Reserve source depends on the equipped weapon. Wheel state has an independent UI lifetime. Low-ammo warning cadence remains unverified. |

## Kejim Post weapon qualification, December 12

The last map restart in `tools/tests/kejim_npc_runtime.py --weapons` assigned the shuttle guard a hidden player. The script returned zero. The same probe showed player1 hidden at the first sample and visible by 5424 ms. Approaching from behind also let a different trooper fire while the intended guard turned. Place the visible player in front of guard 349, require a successful assignment and keep all three shooter-specific launch checks.

The staged JKX run passed. Guard launches measured 1150 units/s with 6 and 12 damage on easy and medium, then 1610 with 16 on hard. A single player E-11 shot took a 30-health trooper to -10 at the head and 10 at the torso. Bryar charges 1–5 passed and three primary launches were 400 ms apart. Jan completed the door burst. This fixture verifies execution after explicit targeting. The separate shuttle encounter checks autonomous acquisition.

## Academy comparison

Outcast [`FireWeapon`](../../references/OpenJK/codeJK2/game/g_weapon.cpp#L470) and Academy [`FireWeapon`](../../references/OpenJK/code/game/g_weapon.cpp#L1187). Specialized. Weapon slot 2 denotes the Bryar in Outcast and blaster pistol in Academy. Import by semantic name. Source review only.

### Title-specific numeric grants · 2026-12-12

The two SP wp_* tables expose different weapon numbers. SysCmds resolves give weaponnum through jkx::WeaponFromRetail using the effective player title. The shared jkx::weapon_t identifies supported behavior, independently of the public numbers. Outcast 2 and 13 are Bryar and baton. Academy uses these numbers for the blaster pistol and concussion rifle, which are unsupported here. Academy 17 and 18 give the baton and Bryar. Native policy checks cover both mappings. In the staged switch test, rejecting 2 and 13 preserved inventory 5. Granting 17 and 18 produced 4101. Pit and Pit2 returned to 5 with armor 0 and 100. No Academy-only weapon behavior is inferred from this check.

### Outcast FFA floor weapons

ClientSpawn, BG_CanItemBeGrabbed and Pickup_Weapon map to the multiplayer player's SpawnToPoint and PickupArenaItem. A static weapon grants its ownership bit once. Ammunition uses the existing blaster, bolt and power cell reserves. Dropped weapon reclamation stays separate. Verify equipment through the dedicated FFA fixture independently of prediction tests.

## Four-way source candidates

Generate the [local source and ownership tables](jkx-sourcemap.md#reproduction) for this subsystem. Name matches require semantic review.

### Academy character bindings

The character fixture checks the common 54-joint layout including the right and left hand tags across all 25 staged humanoid meshes. The existing single saber keeps its binding. Animated dual and staff attachment behavior is outside this check.

## Academy arsenal baseline

The four retail enums assign different meanings even to a valid integer. At 260a5df78 the SP command path rejected Academy 2 and 13, and the JKX weapon table ended at the baton. The table below records source observations. No additional gameplay credit follows from matching an enum.

| Responsibility | JK2SP | JK3SP | JK2MP | JK3MP |
|---|---|---|---|---|
| Saber, standard pistol, baton | 1, 2, 13 | 1, 2, 17 | 2, 3, 1 | 3, 4, 1 |
| Weapon 13 | Baton | Concussion | Det pack | Trip mine |
| Old pistol | Bryar 2 | Bryar 18 | Bryar 3 | Bryar old 16 |
| Melee | 14 | 14 | No separate ID | 2 |
| Concussion | Absent | 13 | Absent | 15 |
| Species attacks | No matching IDs | 24 through 28 | Absent | No matching IDs |

Academy FireWeapon sends both pistols to WP_FireBryarPistol. The projectile carries its own weapon identity. Jawa forces primary. Tusken rifle primary calls WP_Melee, alternate calls WP_FireTuskenRifle. Tusken staff damage runs from attack animation windows. Noghri primary leaves a gas cloud and its melee trace belongs to the animation. WP_FireScepter is distinct from Tavion_ScepterDamage and Tavion_ScepterSlam. These branches require independent execution evidence.

The SP equipment commands select binoculars, bacta, seeker, goggles and sentry. A deployed seeker needs independent ownership and lifetime checks. The MP SeekerDroneUpdate pairing concerns a different implementation.

Structural extraction. [WeaponIdentity.h](../../src/game/jkx/weapon/WeaponIdentity.h) owns the semantic enum, SP number adapter and definition lookup. Existing ordinals and unsupported results are unchanged. The native policy fixture passed before extraction.

Campaign identities. Slots 0 through 12 keep Outcast ordering. Academy slots 13, 14 and 15 hold the blaster pistol, concussion rifle and melee respectively. Retail IDs 24 through 28 resolve only to actor weapons. The native policy fixture checks all sixteen mappings. A recognized ID does not imply installed assets or a runnable attack. Missing definitions leave ownership unchanged.

Native Academy table import. The arsenal step of convert_yavin.py invokes jkxQ3Convert on both retail tables. The [staged data check](../../tools/tests/jkx_academy_arsenal.py) inspects 29 weapon records including WP_NONE, 10 ammunition records and 59 item records. Duplicate Tusken fire times resolve in file order to 600 ms. Explicit zero cost on alternate detonation is significant. These declarations describe source data. They do not provide converted models or effects.

The shared Profile takes the wielder explicitly. Academy SP resolves data by semantic name in [WeaponData.h](../../src/game/jkx/sp/WeaponData.h). Imported firing intervals and ammunition costs feed ordinary shots and charge accounting. JK2MP still resolves FireRule. The [campaign firing fixture](../../tools/tests/jkx_campaign_fire.py) observed E-11 primary and secondary costs of 1 and 2 in Yavin1b and Pit. Matching ammo deltas do not qualify projectile damage, appearance or NPC behavior.

## Academy weapon cycling

[Selection.h](../../src/game/jkx/jk3sp/weapon/Selection.h) follows CG_NextWeapon_f and CG_PrevWeapon_f. Concussion sits between flechette and rocket in both directions. Forward wraps from det pack to saber. Reverse from saber tries baton, skips vehicle slots, tries melee then det pack. The pistol key uses the owned Academy pistol when available. The [live fixture](../../tools/tests/jkx_campaign_fire.py) observed slots 2, 1, 9, 10, 11, 2 in Yavin1b after previous, next, three explosive requests and next. This checks equipped slots. Exact 200 and 500 ms debounce windows remain open.

### Academy first-person model conversion

The native tagged MD3 exporter now imports both Academy pistol and concussion views. The latter binds an independent barrel. One-sided lit alpha stages with depth writes use native perforated coverage, retaining culling and sacrificing fractional edge alpha. The staged arsenal fixture checks the muzzle, barrel and five bindings per model. These are asset checks only.

### Academy campaign pistol

Academy g_weapon.cpp sends WP_BLASTER_PISTOL and WP_BRYAR_PISTOL to WP_FireBryarPistol. The equipped definition chooses timing and cost while the implementation class shares the Bryar presentation and recoil. The new player definition binds Academy's tagged view and the companion conversion's pistol world model. Convert both weapon-views and companion before use. The original Bryar assets still supply sound, effects and projectile definitions. Independent Academy installation and distinct missile identity remain open.

On staged Yavin1b, grant 2 and impulse 0 selected slot 13. Primary and 700 ms secondary produced distinct weapon_blaster_pistol cues and consumed 300 → 299 → 296 blaster rounds. The E-11 control on Yavin1b and Pit consumed 300 → 299 → 297. This verifies selection and ammo, without establishing visual or impact equivalence.

### Academy specialist requests

Academy FireWeapon routes the Jawa to primary even on alternate input. Tusken rifle primary calls WP_Melee, alternate calls WP_FireTuskenRifle. Noghri only shoots on primary. Tusken staff damage belongs to AI_Tusken.cpp animation windows. The Scepter calls WP_FireScepter, using the ordinary disruptor tracer with one point of base damage. Boss powers are separate.

A controlled Yavin1b run with tools/tests/jkx_academy_npc_fire.py sent attack events through the existing companion. The log recorded exactly one Jawa primary, Tusken secondary, Scepter hitscan and Noghri primary. The gas event ran 27 times from 112 to 3024 ms with the last nonzero radius request at 2464 ms. This observes dispatch and expiry, not actual damage to a victim. Native Q4 events quantize the 100 ms delay to the simulation tick.

Specialist media, Force Sight accuracy, staff and stick contacts, gas visuals, hit reactions, and individual damage on live targets remain unqualified or missing. Ranged traces used existing projectile presentation. No species AI was added. None of the five NPC identities is a player grant.

### Academy inventory command order

Cmd_UseSentry_f delegates placement to the existing shared portable sentry. In the staged Yavin1b fixture, invuse appended the selected command behind later inputs and quit, leaving all four samples unchanged. Inserting the use command immediately after selection produced binocular activation, healing from 50 to 75, goggles replacing binoculars, rejection on an unsuitable surface (5 sentries), deployment on flat ground (4), and rejection on the occupied spot (4). The fixture uses give inventory. Authored pickup supply and campaign carryover are separate checks. The SP seeker needs its own mobile NPC lifecycle, distinct from the JK2MP timed orbit.

### Academy concussion rifle

The native converter supplies the view, world mesh, primary and alternate sounds, selection and explosion sounds. The Academy definition uses metal bolts with the shared trigger and a specialized recoil request. Q4 runs the primary projectile and penetrating alternate trace. The latter opts into segmented bounds queries to keep the 8192-unit endpoint beyond the native 4096-unit hull trace limit. Unrelated traces retain their old path.

The staged Yavin1b grant and firing fixture reached slot 14. Primary left 360 of 400 with an 800 ms deadline. Alternate left 310 with 1200 ms. The original run warned about range clamping. The rerun passed the range-warning assertion. This does not measure a hit past 4096 or a three-target pass. Native projectile and tracer materials still use shared presentation, dedicated retail effects, hit reactions, NPC damage, pickup and recoil feel remain unqualified.

### Academy unarmed attacks

Academy wp_melee.cpp WP_Melee maps to [Melee](../../src/game/jkx/weapon/WeaponMelee.cpp "jkxWeaponMelee::Melee"), shared by player input and the Tusken rifle primary request. The equipped library supplies the cooldown and PlayerAnimation owns the two body channels. The staged Yavin1b equipment fixture sampled BOTH_MELEE2 on both channels standing and BOTH_MELEE1 above BOTH_LAND1 during forward input. Both channels returned to BOTH_SABERSLOW_STANCE. Both traces missed, leaving contact damage, alternate damage distribution and NPC animation unqualified.

### Academy campaign seeker

Cmd_UseSeeker_f and PickSeekerSpawnPoint map to jkxSeeker::Use. The first clear swept hull in front, right, left, rear order consumes one unit and sets a one-second reuse deadline. The source writes maxs twice. JKX uses the intended lower and upper extents for its native bounds query. Native conversion reads the remote_sp lower MD3, hiss, HUD icon and localized item name. The model uses a shared texture.

AI_Seeker.cpp maps to FindEnemy, Think and Fire for hostile sight, a 500 ms scan, a 30-shot supply, 250 to 2500 ms fire delay and 5 damage projectiles. Owner, enemy, count, deadlines and orbit phase serialize with this SP entity. Direct swept pursuit and orbit remain partial. NPC path recovery, strafing, pain and death effects, non-default difficulties and mid-flight restore still need comparison. The JK2MP timed drone is unchanged.

The staged Yavin1b fixture granted inventory, selected the seeker after the portable sentry and deployed one drone. A repeat at 200 ms consumed no additional unit. Against a spawned Academy Reborn the log showed 29, 28 and 27 remaining shots. Projectile creation does not establish health loss.

### Campaign depletion

Both CG_OutOfAmmoChange implementations search downward from the rocket to the saber. The shared loop previously cast the number to an Outcast enum. It now resolves number 2 to the Academy blaster pistol or the Outcast Bryar according to the wielder. The manual cycle places concussion before rocket, but the retail depletion loop omits it. CheckWeaponNumbers tests the nine candidates for both titles. Live depletion, remote selection and the 200/500 ms selection guards need separate qualification.

### Academy selection timing

CG_WeaponSelectable rejects selections below 200 ms, or 500 ms when leaving the saber. SetWeaponSelectTime adds 130 ms when replacing either live inventory or Force selector and clears both. JKX stores the selector epoch with the existing Q4 HUD delay and checks elapsed time independently of lowering. The native policy fixture checks both edges and exact expiry. Normal key and cycle input passed on Yavin1b, with E-11 ammo controls on Pit. Frame-exact boundaries were tested in policy only.

### Specialist contact assets

The native skeletal-skin contact-tag option reads the unique rigid *weapon surface and rotates its origin and positive Y into MD5 mesh space. The weapon-views stage published the Tusken staff and Noghri stick GLMs, their material bindings, four impact and four swing cues and three rifle cues. The converted origins in model units were (-15.8764, 0.3811, 0.025) and (-0.1234, 0.1542, -0.0632). The contact direction and distance remain gameplay decisions.

### Animated staff and stick contacts

G_TuskenAttackAnimDamage is shared by AI_Tusken and AI_Stormtrooper. JKX samples the bound hand at -25, 0 and +25 ms within each open window and stops after the first damageable hit per decision. The native policy checks the strict boundaries for cuts 1 to 3 and the lunge. The campaign fixture uses Academy humanoids on a temporary Yavin1b platform. It does not supply species AI.

On medium, a Tusken lunge changed 500 to 486. Noghri contacts dealt 16, 17, 15 and 20 to opposing actors. The initial friendly fixture halved damage through the native teamScale rule. Separate unobstructed swings missed. A concussion alternate shot through four opponents at 120-unit spacing left 775, 775, 775 and 1000 from 1000 each. This checks the three-hit cap, not maximum range. Secondary knockdown reactions remain open.

### Seeker navigation and restore

The campaign seeker uses the original 80-unit horizontal orbit threshold. Farther away it pursues the owner, asking Q4 FlyPathToGoal for an intermediate goal if the swept path is blocked. Native hull sweeps and plane sliding constrain the next step. No routes are serialized. A blocked AAS route was not observed in the initial open clearing.

The Yavin1b save after the first shot retained both actor handles, 29 shots, attack and scan deadlines and the orbit phase (4.290161). The restored seeker fired with 28 remaining and continued to 25. This qualifies live reload with a hostile target.

### Academy specialist effects and follow qualification

The Jawa shares Bryar presentation. WP_FireScepter selects the disruptor beam. Tusken and Noghri shots use separate bolt definitions, muzzle cues and impacts. NoghriGasCloudThink requests another cloud after the strict 250 ms deadline independently of damage. The native converter imports the cloud image and audio. Q4 BSE approximates the retail effect layers.

Yavin1b recorded nine follow-up cloud requests from 336 through 3024 ms. This checks scheduling, not pixel or audio equivalence. After the equipment fixture restored the seeker, removing its target and relocating the owner exercised native flight routing. The final run logged 16 route samples and closed from 1423.2 to 56 units in three seconds. The fixture checks distance because the orbital phase can permit direct pursuit. This covers one obstruction. General obstacle recovery and gas damage to a stationary victim remain unqualified.

### Secondary melee knockdown

Academy AI_Tusken and Noghri_StickTrace request G_Knockdown at strength 300 after a surviving hit. The original damage roll must exceed 19 or 17 respectively. Tusken also draws a coin flip on a Jawa. The posed contact axis selects front or back, with a separate crouching fall. No additional damage or impulse is applied. Native fixtures cover thresholds, the Jawa exception, direction and levitation timing.

Yavin1b controlled humanoids showed a 19-point stick hit followed by fall 3 and rise 3 after 1536 ms, and a 20-point staff hit followed by fall 2 and rise 2 after 1648 ms. A protected player with a ranged weapon held the fall, entered a different recovery pose and released the override without attacking. This supersedes the earlier open contact finding. The six playable families, Jaden, Rosh and Reborn have the converted clips. Jedi use their existing duel recovery phase. Special Jedi avoidance, roll-away choices and boss exceptions remain outside these measurements.

Academy SP PM_Weapon applies Rage after weapon-specific delay selection. jkxWeaponFire::Profile supplies the adjusted delay for ordinary firing. Reload, charge thresholds and MP prediction deadlines remain separate. The 401 ms native example resolves to 300 and 601 ms during Rage and recovery.

NPC fire arbitration - 2026-12-14. See N02 in the [NPC inventory](jkx-npc-source-inventory.md). ProtectedOpponent checks the live target at action selection and delivery. The Jan fixture covers surrender, forced march and resumed fire. Academy uses the same allied rule with source evidence only.

See [mobile vehicle ownership and outstanding dependencies](jkx-vehicle-source-inventory.md#state-and-consumers).

### Academy mobile profiles

[Vehicle course evidence](jkx-vehicle-source-inventory.md#academy-mounted-shots) covers unlinked launch, alternating animated origins and recharge. The mounted owner reads converted equipment data, leaving stationary emplacements and portable weapon selection separate.

[Academy vehicle impacts](jkx-vehicle-source-inventory.md#posed-impact-and-ramp-traversal) measure target health and primary reserve separately.

### Academy arsenal outcomes

[Profile selection](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Profile") applies Academy costs and delays separately from projectile counts. The six primary flechette pellets and two alternate grenades survive that override. Academy's `wp_bowcaster.cpp` offsets yaw by five degrees per bolt about the volley center. [BowcasterDirection](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::BowcasterDirection") has zero player yaw offset for one bolt and preserves pitch variation. NPC spread is separate.

[OutOfAmmoChange](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::OutOfAmmoChange") decodes the campaign pistol by title. The shared replacement check accepts an owned remote with deployed packs even at zero reserve. Selector timing checks above do not establish all interruption windows.

The four-target concussion trace supersedes the earlier pending penetration check. The later staff knockdown and seeker reload results qualify those specific requests. The specialist beam here is the direct attack, separate from Tavion’s AI sequence. Gas scheduling still lacks a stationary victim damage check. Distinct pistol presentation remains partial. The additional shared firing outcomes are source comparisons only.

## Academy multiplayer pistol

The two campaign paths retain their existing scripted ammo and charge rules. JK2MP pays two on release and drains on charge ticks. Academy codemp bg_weapons.c WP_BRYAR_PISTOL costs zero with an 800 ms interval for either trigger. Its PM_DoChargedWeapons still holds alternate fire. [Release](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::FireBryarPistol") retains the shared 200 ms steps and five-level cap. [Launch](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Launch") uses 1600 speed, 10 base damage, 15 at alternate level one and 17 times the higher levels. Native assertions cover requested damage. Victim damage, impact bounds and the separate WP_BRYAR_OLD remain unqualified.

The FFA2 baseline at latency 100 drained blaster ammo down to 94 before release. After correcting that rule, the client expired all three previews before authoritative frames arrived 17 to 19 ticks later. [Preview expiry](../../src/game/jkx/mp/BoltPrediction.cpp "jkxBoltPrediction::Update") now waits for Q4's snapshot clock to reach launch, bounded by the native prediction limit. A repeat matched server and owner frames 1352, 1402 and 1529 with 100 ammo throughout, three previews, three handoffs and three rendered server entities. Charge levels were 1, 1 and 3. Remote spectator presentation and damage remain separate checks.
The JK2MP Pit two-client regression at latency 100 rendered the close shot on both clients and matched target and authority at 89 HP.

A model-selection trial on FFA2 placed the second shooter 30 units behind the first. All three shots lacked a flight snapshot. At 100 ms in the two-client Academy contact fixture on 0a64288cf, the server launched and impacted on frames 1373 and 1423. Both previews rendered, both hits removed 10 armor, and neither reached the owner handoff. [Explode](../../src/game/Projectile.cpp "idProjectile::Explode") used immediate removal for non-predicted unsynchronized entities. The Academy bolt path now retains an early terminal state across two snapshot opportunities. [ReadFromSnapshot](../../src/game/Projectile.cpp "idProjectile::ReadFromSnapshot") confirms the launch without recreating a completed flight or replaying the impact. This uses the native snapshot fields. The staged 100 ms rerun with `--contact --clients 2 --pistol-contact` matched both command frames (1593 and 1643), both 10-armor hits and both preview handoffs. Both clients received the two terminal IDs with no late flight. FFA2 at 100 ms still rendered all three longer flights. Outcast Pit passed at 100 ms. A second FFA2 run with two configured models confirmed all three slot 1 handoffs but failed the timing check. The client began its saber windup 48 ms early and released the charged shot on frame 3023 versus 3042 on the server. Prediction timing remains open.

The subsequent two-client Academy combat check at latency 100 matched three server launches from slot 1 to the remote client's render records. Spawn IDs 944039, 948135 and 952231 drew three, three and seven layers respectively.

### Multiplayer shot and charge costs

The two MP bg_weapons tables agree on disruptor, bowcaster and DEMP2 charge drain, caps and release costs. Both PM_DoChargedWeapons implementations reserve the release payment before a drain and require a strictly elapsed subtraction deadline. The [charge owner](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::HoldCharge") uses the shared [rules](../../src/game/jkx/mp/Charge.h). Pistol timings and repeater alternate costs differ. Rocket tracking and thermal fuse policy remain in jk2mp. Neither campaign charges through the MP player. Moving the declarations preserved their exact bodies and did not enable new Academy calls.

2026-12-16 Academy now applies the MP weaponData costs, intervals and projectile counts in [Profile](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Profile"). The starting pistol stays free at 800 ms. Repeater alternate costs 15 in Academy and eight in Outcast. [FireShot](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::FireShot") uses the MP release cost independently of the campaign charge multiplier.

At 100 ms in the staged Academy stores fixture, the disruptor primary left 195 of 200 cells instead of 197. DEMP2 primary left 187. Both peers drained three at 20240, 20496 and 20752 ms, then paid six on release at frame 1302, leaving 172. This checks ammunition, not damage scaling, charge cancellation, remote pose timing or scoped precision. The remaining Academy DEMP2 hit behavior needs its own comparison with WP_DEMP2_AltFire.

### Arena equipment restrictions

Outcast MP FinishSpawningItem checks the weapon mask before the saber-only supply check. Academy MP does the first check in G_SpawnItem and the second in FinishSpawningItem. Both use the duel mask in duels. Neither campaign has this filtering pass. [InhibitArenaPickup](../../src/game/jkx/mp/Player.cpp "jkx::InhibitArenaPickup") translates the supported placed weapon slots to title-specific bits before Q4 creates the entity. The shared saber-only test includes emplacement and turret bits, excludes none and saber, and suppresses ammunition, seeker, portable shield and sentry while retaining health and instant shields. Arena restriction checks do not cover dropped weapons, unconverted items or the deferred Jedi Master exceptions.

2026-12-16. On staged FFA2 at 100 ms the selective mask initially left both disabled weapons visible. After filtering, the client sampled 14 types instead of 16, retaining all ammo types and excluding exactly the disruptor and rocket launcher. A saber-only server granted inventory mask 4 and the client sampled just the medpak and two instant shield sizes. Both jumps matched the authoritative apex. The unrestricted FFA Raven observer sampled all 15 types. Restricted Outcast and Duel sessions remain unverified.

### Multiplayer placed weapons

2026-12-16 At 100 ms in the Academy Pit stores fixture, walking through six FFA2 pickups granted 200 power cells, six rockets, three mines and four thermals. The five primary shots produced identical server and client reserves of 197, 189, 5, 2 and 3. This exposed the campaign disruptor cost of three instead of five.

Both MP versions of `Pickup_Weapon` grant full ammo in GT_TEAM, honor a negative count as zero ammo and add through the weapon's ammo class. Both bg_weapons.c tables cap metal bolts at 300. Campaign [ArsenalPickup](../../src/game/jkx/weapon/ArsenalPickup.cpp "jkxArsenalPickup::GiveToPlayer") keeps its independent capacities, including 400 bolts.

[PickupArenaItem](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PickupArenaItem") covers blaster, bowcaster, repeater, flechette, disruptor, DEMP2 and launcher grants. Both retail MP implementations read ammo by weapon tag for top-up, then add through the ammo class. The Academy blaster comparison consequently reads rockets and Outcast reads metal bolts. [PickupDroppedWeapon](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PickupDroppedWeapon") also uses MP reserve limits. Loose explosive ammo grants its corresponding weapon except rockets. The MP caps are 25 rockets and ten of each deployable or thermal. Academy concussion and old pistol pickups remain open. Team weapon respawn time and adaptive timing are separate outstanding rules.

2026-12-15 Team DM, staged Academy Pit pickup fixture at 100 ms. Before the fix the first rifle shot on both peers had 149 remaining. After the fix the server and client both recorded frame 860, cost one, 199 remaining. Native tests cover the 300-bolt ceiling, negative count and odd quantities. The Outcast FFA Raven observer recorded three pickups and 15 rendered pickup types in 25 seconds, with no combat in that sample.

### Multiplayer thermal countdown

Outcast and Academy g_weapon.c agree on WP_FireThermalDetonator, thermalThinkStandard and thermalDetonatorExplode. Both wait three seconds before warning and another half second before a timed burst. An alternate impact can resolve first. Both campaigns separately use WP_ThermalThink. The [shared MP charge policy](../../src/game/jkx/mp/Charge.h) owns the countdown constants. The five-second maximum hold still applies only in Outcast MP. Academy PM_Weapon explicitly exempts WP_THERMAL. This initial extraction changes no callers' conditions.

[Launch](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Launch") now keeps Academy MP out of the four-second campaign proximity test. It sets direct damage to 70 while retaining the 90-point splash definition. The existing Outcast direct damage declaration still needs a separate review. [Explode](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Explode") consumes remote terminal snapshots without starting another warning. JKX schedules native events at the deadlines. Retail checks the deadline on a subsequent think. The Academy stores fixture checks both releases and holds alternate beyond five seconds. On 223fe50fb the Academy stores test at 100 ms initially supplied 4,992 ms of actual hold from a 5,200 ms console interval, so it never tested the five-second boundary. A 6,200 ms interval produced a 5,952 ms hold. Both peers had one alternate release after five seconds with two remaining. Primary warning and termination followed launch by 3,008 and 3,520 ms. Alternate impact took 416 ms. Damage verification remains open.

### Multiplayer rocket lock ownership

Outcast PM_DoChargedWeapons and Academy PM_RocketLock retain an eligible target for 500 ms. For ordinary on-foot matches both CG_DrawRocketLocking implementations signal eight intervals of 75 ms and WP_FireRocket requires ten. Academy Siege doubles the interval. The two campaign versions use separate target and partial-lock decisions. [RocketLock.h](../../src/game/jkx/mp/RocketLock.h) now holds the ordinary MP constants. Moving that header preserves all dispatch and HUD decisions.

[ProcessTrigger](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::ProcessTrigger") now selects the held MP path for Academy as well. Previously the alternate command fired immediately through campaign execution. [UpdateRocketLockMP](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::UpdateRocketLockMP") uses the native eye trace and excludes friendly seats through the player team decision. Cloaking, retail muzzle offset and Siege timing remain open. Remote actors present the authoritative shot cue for slots 8–11 instead of processing the held command again. Existing snapshot bits are unchanged. The Academy stores check observes both local and authoritative ammo, hold duration and animation intent. Live acquisition still needs a second player.

### Academy multiplayer depletion

CG_WeaponSelectable accepts an owned slot when either trigger is affordable, except an empty remote needs a planted charge. PM_Weapon tests the requested trigger separately. [ShotCost](../../src/game/jkx/mp/Charge.h) reads the selected MP cost table. An Academy player can keep the starting pistol with zero reserve, while the repeater alternate requires 15. [OutOfAmmoChange](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::OutOfAmmoChange") uses the multiplayer descending search and safe-mode exclusions for both variants. Academy tries unarmed melee after the saber. Neither SP search is used. Academy's two highest retail entries, WP_BRYAR_OLD and WP_CONCUSSION, still need independent MP slots. Native fixtures cover cost and planted-state boundaries. Remote selection during live deployment remains open.

### Academy multiplayer deployments

Both MP references count devices by owner and kind. Academy WP_DropDetPack permits extra packs with cheats enabled. [Launch](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Launch") retires older deployments in native spawn order. Server contact and the authoritative mounting axis use the existing Outcast MP snapshot extension, one presence bit and 128 further bits when mounted. Academy peers now need matching modules. There is no change to the Outcast payload or campaign saves. The MP remote delay spans 100–300 ms versus the existing campaign 100–200 ms path.

Academy laserTrapStick arms a beam after one second and a proximity device after two, with five health. [CheckProximity](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::CheckProximity") checks active players strictly within 128 units regardless of visibility, excluding self and protected teammates. Owner loss or more than 30 seconds from mounting triggers the next tick. Outcast retains its existing visibility test and timeout. The [native policies](../../src/game/jkx/jk3mp/Deployment.h) have threshold checks. Full peer compatibility negotiation, repeated deployments, interactions with movers and live trigger timing remain open.

The Academy stores fixture now checks one mounted device against the authoritative spawn ID, arming deadline, origin and rotation. Outcast retains its three-device assertion.

### Academy multiplayer punches

Outcast campaign melee and its multiplayer baton do not select Academy's WP_MELEE. Academy SP picks a random clip and may use both channels. In MP, ClientSpawn grants melee without Saber Offense. PM_Weapon calls PM_StartTorsoAnim without setting an animation hold, then adds the 400 ms weaponData interval on either trigger. WP_FireMelee uses the second animation for 12 damage and the first for 10, ignoring armor. The optional debugMelee grapple and kicks use separate branches.

[FireMeleeJK3MP](../../src/game/jkx/jk3mp/WeaponMelee.inl "jkxWeaponMelee::FireMeleeJK3MP") predicts the alternating requests and traces only on the server. Academy MP slot 12 adds two bits for the active punch next to the existing attack deadline. Clients and servers must match. Campaign saves and Outcast MP payloads stay unchanged. Heavy class scaling, broken limbs, private challenge checks, contact audio and Rage timing require further work.

On f28190481, 95 slot-12 trigger samples left the deadline at zero. With the new handler, --academy-melee --academy-models at 100 ms on FFA2 passed for one and two clients. Server and owners agreed on all five requests per actor. The first four alternated 1, 2, 1, 2 every 25 ticks, followed by a fresh 1 on alternate. Both bodies kept independent standing legs. The receiving peer saw the second player's five torso requests. The largest slot-12 baseline was 3,051 of 4,096 bits. The JK2MP Pit regression passed with 3,084 bits. The first --punch-contact trial failed because the second client telefragged the target before the first swing.

On c107afe83 both opposite starting orientations produced the correct two punches but neither damaged the opponent. At a separation of roughly 30 units the initial six-unit hull already overlaps the target. Native Q4 Translation calls ContentsTrm for a stationary test. Testing the initial hull before sweeping the eight-unit segment preserved the retail reach. On the staged build the two-client Academy Pit fixture at 100 ms matched frames 1642 and 1667. Owner, server and remote observed BOTH_MELEE1 then BOTH_MELEE2. Server damage was 10 then 12 with zero armor spent on both contacts.

The staged Yavin1b equipment regression on 0a64288cf retained BOTH_MELEE2 on both channels when stationary, BOTH_MELEE1 over BOTH_LAND1 in motion and BOTH_STAND2 after the switch. Seeker restore and inventory checks passed in the same run.

## Multiplayer holdable execution

[Holdable.h](../../src/game/jkx/mp/Holdable.h) now owns the common multiplayer use impulses, eligibility and capped heal calculation. No campaign inventory enters the MP command path. Both retail g_active.c implementations consume commands through holdable eligibility and g_items.c item use. The move preserves the previous 100 point cap for comparison. Academy instead uses MedPackGive with 25 for HI_MEDPAC and 50 for HI_MEDPAC_BIG. These are separate from item_medpak_instant. Both bot policies request the normal pack at health 50 or less.

The first two-client JK2MP Pit run reached the first use at 110 health during spawn decay. The server and owner retained the canister, then restored 14 from 86. The fixture expected exactly 100 on the first attempt. Gating on full health in the pickup life exposed a second issue. A joining spectator occupied the other start and the server telefragged the waiting player. Neither result qualifies the three-use assertion.

Both multiplayer player definitions now queue holdable requests through [QueueHoldable](../../src/game/gamesys/SysCmds.cpp "QueueHoldable") for bacta, sentry, binoculars, portable shields and seeker drones. Previously the Academy use_bacta command fell into campaign inventory lookup. In the two-client Academy Pit fixture it produced no medpac events after seven pistol hits reduced health from 100 to 10. Normal [UseMedPack](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::UseMedPack") now follows Academy G_ItemUsable and MedPackGive with a 25 point cap, retaining 100 for Outcast. Both predict consumption only. The server applies healing and sound. Native fixtures cover absent items, death, full health, a short deficit and a deficit above both caps. Separate large bacta, non-bacta runtime qualification and full equipment selection remain open.

Two-client Pit, 100 ms. The initial long burst killed the target at -10 before the second use. All subsequent requests were denied with possession intact. A shorter burst left 50 health. The server retained the full-health item, applied exactly 25 once and rejected reuse at 75. Prediction consumed locally at 50, then reconciled to 75. The observer executed no commands and both clients acknowledged all three decisions. The Outcast run retained at 100, restored 21 from 79 and rejected empty use. Largest observed baselines were 3,171 and 2,963 bits respectively. The same staged HUD build passed the Yavin1b and Pit saber configuration fixtures before the inventory change.

Academy MP removes Outcast's saber exclusion in both ItemUse_Binoculars and PM_Weapon. [UseBinoculars](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::UseBinoculars") and [ScopeZoom](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ScopeZoom") now agree on that distinction. PM_BeginWeaponChange still cancels the view. The isolated Academy Pit pickup fixture previously rejected the saber use on the server while accepting both pistol toggles. These checks cover gameplay zoom only. The fixture uses the existing item definition and leaves Academy optic artwork and audio unqualified.

At 100 ms the Academy server and owner accepted the saber toggle, cleared it on the pistol switch and accepted both pistol toggles. Two zoom intervals settled at 40 degrees and all three acknowledgements matched. Outcast's old optics map lacked predictionArsenal. After recompilation the owner predicted a Disruptor lock absent from the server log and the last request succeeded unexpectedly. An unchanged repeat matched all five decisions, including both rejections, and both zoom intervals. The intermittent scope divergence remains open. Largest player baselines were 3,171 and 3,084 of 4,096 bits respectively.

The Pit harness now correlates local scope inputs with CountLateUsercmds before evaluating the original optics assertions. Of three Outcast repeats at 100 ms, one failed with two predicted scope starts. Its first local input at frame 1151 fell inside the server's 1143–1192 repeated-command interval. First authoritative input was 1194. The other two passed with coincident first inputs at 1167 and 1127 and no overlap. This isolates an input delivery divergence. The cause of the stall remains unresolved.

### Academy arena outcome reconciliation

[Launch](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Launch") retires the oldest matching deployment when ten earlier mines exist, matching WP_PlaceLaserTrap for ordinary placement. This does not qualify every mounting surface. In [Explode](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::Explode") only a fuse without a collision starts the warning. Receiving a terminal snapshot bypasses that warning. These are source findings.

The [punch fixture](#academy-multiplayer-punches) covers torso alternation and cadence. Ordinary contact and armor bypass were observed, with class exceptions still open.

## Outcast multiplayer reconciliation

Outcast MP selection passes through the weapon profile, [multiplayer overrides](../../src/game/jkx/mp/Charge.h "FireRule") and [FireShot](../../src/game/jkx/weapon/Weapon.cpp "jkxWeapon::FireShot"). The counts below follow the last override. They do not measure damage.

| Retail decision | Active path and limit |
|---|---|
| WP_FireBlaster | Primary and alternate consume 2 and 3 at 350 and 150 ms respectively. The shared profile alone does not establish MP spread. |
| WP_BowcasterMainFire | [BowcasterDirection](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::BowcasterDirection") centers the odd volley with five-degree yaw spacing. Pitch varies even on the center bolt. |
| WP_RepeaterAltFire | FinishProjectile adds 40 vertical units per second. Native physics integrates the arc. |
| WP_FlechetteMainFire and WP_FlechetteAltFire | Both campaigns define six primary pellets. Both MP g_weapon.c files define five. MP FireRule selects five and two. |
| WP_DisruptorAltFire and WP_DEMP2_AltFire | Scoped release enters native hitscan. DEMP2 translates elapsed time into charge and power before dispatching its expanding shell. Penetration and radius coverage remain partial. |
| WP_FireStunBaton | The MP reference sweeps eight units with six-unit half-extents. The shared strike sweeps 25 with five-unit half-extents. Hits near the boundary can differ. |
| WP_PlaceLaserTrap | Active same-owner mines are retired in spawn order above ten. The earlier mounting test did not exercise this limit. |
| SeekerDroneUpdate | The [personal seeker](../../src/game/jkx/mp/SeekerDrone.cpp "jkxSeekerDrone::Think") follows the owner for a 30-second lifetime and stops firing in the last five seconds. The [historical record](jkx-mp-sourcemap.md#ffa-seeker-deployment) supersedes the missing classification. |

[GetAttackMuzzle](../../src/game/Weapon.cpp "rvWeapon::GetAttackMuzzle") resolves the launch point. The supported bolt branch corrects obstruction before native launch. Engine collision resolves travel impacts independently of campaign and multiplayer overrides. The [shared presenter](jkx-presentation-source-inventory.md#academy-multiplayer-bolt-layers) serves both MP titles. Outcast observer charge levels still require a dedicated check.

## Outcast single-player reconciliation

Source comparison. [Weapon_Combat](../../src/game/Player.cpp "idPlayer::Weapon_Combat") calls PutAway, waits for holstering and raises the requested weapon. PM_BeginWeaponChange adds 200 ms to the retail weapon timer. The native holster wait does not establish that delay or every interrupt window.

W13 splits charge selection from [AltRadiusDamage](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::AltRadiusDamage"). Both implementations use elapsed milliseconds divided by 1300, cubed and scaled by 200 units. The previous shell radius excludes old hits on 50 ms updates. Native projectile collision includes a JKX saber guard decision before ordinary damage. Redirection and detonation ordering across all projectile types remains partial. W08 reaches world presentation independently of the shooter view, as described in the presentation inventory.

## Four-way firing decisions

Raven SP keeps these decisions in game/g_weapon.cpp at Jedi-Outcast 85f5846 and Academy d71d53e. The wp_* filenames in the register follow OpenJK 260c59c2 after its file split. MP uses game/g_weapon.c. Line pairs below refer to Outcast and Academy respectively. JKX history follows the mapped ranges with git log -L. No gameplay results were added.

### Weapon bolt-launch

Mapped blocks `weapon.bolt-launch.sp.1`, `weapon.bolt-launch.mp.1`.

**JK2SP, JK3SP** CreateMissile assigns the owner, expiry and alternate state before travel. In JKX the caller already owns the projectile and the declaration supplies its fuse. Launch records birth, resolves the shot profile and corrects the muzzle before native flight. Ordinary player E-11 bolts use 2300 speed and zero inherited velocity. Compare spawn and expiry independently from hit damage.

**JK2MP, JK3MP** The client does not execute the server projectile loop. Launch reconstructs charge from the definition on clients and accepts damage power on the server. Check a remote launch separately from a predicted tracer. Academy pistol speed 1600 is not a general MP bolt speed.

W05. Raven SP 259/331, MP 275/291. JKX 0f32588b4 separates charge reconstruction from the simulation input.

### Weapon academy-pistol

Mapped blocks `weapon.academy-pistol.sp.1`.

**JK3SP** Raven SP 775 keeps WP_BLASTER_PISTOL or WP_JAWA on the missile and otherwise uses WP_BRYAR_PISTOL. JKX reads the equipped identity before sharing the Bryar release path. Check the projectile and impact independently of the view model. The shared bolt name cannot prove distinct impact selection. OpenJK reads Bryar primary and alternate damage from weaponData.

### Weapon bryar

Mapped blocks `weapon.bryar.sp.1`, `weapon.bryar.mp.1`, `weapon.bryar.mp.2`.

**JK2SP, JK3SP** Raven multiplies damage by the clamped count and keeps count for rendering. JKX samples held milliseconds before cancelling the charge and limits the level by available ammo. A release must produce one shot. Compare a partial charge with low ammunition and the continuous impact fraction separately from stepped damage.

**JK2MP** Raven puts the count in generic1. JKX selects a numbered alternate definition on the server. Client launch reads bryar_charge. Check charge levels one and five on a remote observer. The Outcast path passes the level as power without the Academy damage override. Retail MP scales alternate damage by 1.5 at level one and 1.7 times count thereafter.

**JK3MP** Raven uses generic1 to expose the charge. JKX 0f32588b4 selects a numbered declaration and rescales server damage against its base. Compare primary 10, minimum alternate 15 and maximum alternate 85 with remote bolt intensity. The historical observer evidence applies to Academy MP only.

W08. Raven SP 476/775, MP 167/234. OpenJK SP reads weaponData damage. The numbered definitions in content/jkx/def/blaster.def carry levels two through five.

### Weapon blaster

Mapped blocks `weapon.blaster.sp.1`, `weapon.blaster.sp.2`, `weapon.blaster.mp.1`, `weapon.blaster.mp.2`.

**JK2SP** Raven selects separate primary and alternate spread. The E-11 leaf passes the mode to Profile and the player launch loop draws pitch and yaw. Compare primary 0.5 and alternate 1.5 degrees independently of NPC aim and projectile damage.

**JK3SP** Raven exempts vehicles and active Sight at rank two or higher from normal spread. JKX shares the player spread selection and Academy cost and delay overrides. Compare the same shot with Sight ranks one and two. The shared player launch branch still draws both offsets at rank two.

**JK2MP, JK3MP** Both Raven MP callers perturb alternate shots only. OpenJK Academy changes the random helper. JKX FireRule overrides price and cadence while retaining SP spread. A primary shot still draws pitch and yaw at 0.5 degrees. Compare repeated shots with a fixed aim and inspect the next random draw.

W09. Raven SP 628/993, MP 375/449. JKX 53e84cda1 supplies the leaf and 689cbb15a the mode overrides. The profile outcome records selection, independently of spread accuracy.

### Weapon bowcaster

Mapped blocks `weapon.bowcaster.sp.1`, `weapon.bowcaster.sp.2`, `weapon.bowcaster.mp.1`, `weapon.bowcaster.mp.2`, `weapon.bowcaster.mp.3`.

**JK2SP, JK3SP** Primary release rounds the charge down to an odd count, limits ammunition and restores oddness. The launch loop supplies a zero NPC spread to the player helper. One bolt keeps yaw despite independent pitch jitter. Three and five straddle aim at five-degree steps. Alternate fire goes straight.

**JK2MP, JK3MP** Both MP releases also center the odd fan. JKX HoldCharge handles MP resource limits before ProcessTrigger delegates the volley to the shared direction helper. Check one, three and five at fixed aim. MP damage per bolt and random speed are separate decisions.

W11. Raven SP 1006/1392, MP 787/939. JKX d916b5160 owns the yaw calculation. OpenJK changes the SP source of damage and random speed without changing the centering rule.

### Weapon baton

Mapped blocks `weapon.baton.sp.1`, `weapon.baton.mp.1`.

**JK2SP, JK3SP** Raven traces a short hull and gives a client 1500 ms of shock. JKX starts at the tag or eye, checks clearance, then sweeps a five-unit hull over 25 units. Glass and grates take a separate damage path. Compare an actor and a breakable at the same reach. Academy OpenJK replaces the SP actor damage constant with weaponData.

**JK2MP, JK3MP** Raven MP offsets the muzzle and uses a six-unit hull. Ordinary clients receive 700 ms of shock. JKX Strike delegates authoritative contact to the SP helper. Check an edge hit and the target deadline. The shared path writes 1500 ms. Academy also distinguishes vehicle targets in retail.

W19. Raven SP 3025/3858, MP 2497/3241. JKX e4998693f retains a shared hit path. An implemented shock request does not verify its visible duration.

### Weapon disruptor

Mapped blocks `weapon.disruptor.sp.1`, `weapon.disruptor.sp.2`, `weapon.disruptor.mp.1`, `weapon.disruptor.mp.2`, `weapon.disruptor.mp.3`.

**JK2SP, JK3SP** Raven SP 803/1177 subtracts 50 ms then counts 150 ms steps. JKX resolves the held time before cancellation, sets the trace budget and passes power through FireShot. Charges 3 and 6 permit a second and third trace. Native continuation considers damageable hits where Raven has explicit mover stops. Check a breakable mover before an actor at both thresholds.

**JK2MP, JK3MP** Retail checks zoom and doubles a 50 ms count, with trace thresholds 10 and 20. JKX waits for scope lock, cancels on lost zoom and prepares the same charge profile as SP. Compare at 250 ms with ample ammo. Retail can take two traces but the campaign thresholds still permit one. Academy Siege also raises the count cap. Check glass and damageable movers separately.

W10. MP 522/638. OpenJK Academy reads level.gametype for Siege. JKX 689cbb15a owns release conditions. The nested HitScan block follows the merged SDK branch through 588b468d6.

### Weapon repeater

Mapped blocks `weapon.repeater.sp.1`, `weapon.repeater.sp.2`, `weapon.repeater.mp.1`, `weapon.repeater.mp.2`, `weapon.repeater.mp.3`.

**JK2SP, JK3SP** Primary selects spread while alternate requests a gravity shot. Raven adds 40 to world vertical velocity. JKX OnLaunchProjectile delegates this adjustment to FinishProjectile. Compare launch velocity before and after the callback. Only alternate gets the increment. Damage and blast radius are separate.

**JK2MP, JK3MP** Both MP callers retain the vertical increment. JKX overlays the MP fire interval and price on the selected profile before the same callback. Check an alternate at fixed aim. Both must add 40 once, with Outcast charging 8 units and Academy 15 in the current FireRule.

W12. Raven SP 1174/1568, MP 893/1050. OpenJK Academy SP reads alternate damage and splash from weaponData. JKX e4b731e63 shares launch finalization with NPCs.

### Weapon flechette

Mapped blocks `weapon.flechette.sp.1`, `weapon.flechette.mp.1`, `weapon.flechette.mp.2`, `weapon.flechette.mp.3`.

**JK2SP, JK3SP** Both SP profiles select six primary pellets or two grenades. LaunchProjectiles takes the flechette branch and Direction keeps the first pellet centered. Count projectiles from a single accepted shot. Check grenade speed and bounce separately from the count.

**JK2MP, JK3MP** MP FireRule replaces six with five and retains the pair on alternate. The server creates the projectiles, independently of local firing feedback. Check five primary directions with the first on aim, then two grenades. No inference about fuse timing follows from those counts.

W14. Raven SP 1559/1964, MP 1246/1424. JKX acad23cd7 and 689cbb15a distinguish the profile from the mode override. Native projectile setup retains speed and bounce selection.

### Weapon demp

Mapped blocks `weapon.demp.sp.1`, `weapon.demp.sp.2`, `weapon.demp.sp.3`, `weapon.demp.mp.1`, `weapon.demp.mp.2`, `weapon.demp.mp.3`, `weapon.demp.mp.4`, `weapon.demp.mp.5`.

**JK2SP, JK3SP** Alternate release uses 500 ms charge steps. Server explosion suppresses ordinary splash and schedules the expanding shell at 50 ms intervals. Both SP sources halve vertical distance and retain the prior radius. Compare the ellipsoidal edge against a stationary target and a moving target crossing the shell. Charge power alone does not establish pulse damage.

**JK2MP** Outcast MP overrides the SP charge step with 700 ms in ProcessTrigger. Raven expands over 800 ms with charge scaling. JKX schedules the SP shell. Compare one and three units at 800 ms. The shared 1300 ms pulse is still expanding, so hit timing and reach differ.

**JK3MP** Academy MP uses 700 ms steps, then scales its 800 ms wave by charge. JKX checks JK2MP alone before the 700 ms override and otherwise keeps 500 ms. With ample ammo at 1000 ms, JKX requests level two while retail is still at one. Compare the subsequent wave independently. AltRadiusDamage ignores the MP radius factor and swept-edge tolerance.

W13. Raven SP 1489/1894, MP 1148/1330. JKX b4158f463 supplies the MP charge path. The charge override remains title specific after 53e84cda1.

### Weapon rocket

Mapped blocks `weapon.rocket.sp.1`, `weapon.rocket.sp.2`, `weapon.rocket.mp.1`, `weapon.rocket.mp.2`.

**JK2SP, JK3SP** SP updates a held lock on new frames and evaluates partial acquisition separately from a full eight-wedge lock. Successful requests hand the target to a native guided projectile. Compare partial and complete locks with controlled random draws. Loss near the target is subject to Q4 steering and angle cancellation.

**JK2MP** The MP trigger retains its target through synchronous launch, then cancels. Feedback begins at eight 75 ms wedges and guidance requires ten. Check releases at 600 and 750 ms separately. A feedback cue alone must not grant guidance.

**JK3MP** Academy computes each wedge from 1200 ms divided by sixteen or twice that in Siege. JKX uses a fixed 75 ms wedge in both cases. At 750 ms an eligible Siege target can already receive guidance instead of waiting until 1500 ms. Compare a non-Siege release before checking native steering.

W15. Raven SP 1923/2363, MP 1573/1788. JKX 75dedcc61 controls MP release and c54fdfc3e supplies native steering. OpenJK SP weaponData splash changes are independent of acquisition.

### Weapon thermal

Mapped blocks `weapon.thermal.sp.1`, `weapon.thermal.sp.2`, `weapon.thermal.sp.3`, `weapon.thermal.mp.1`, `weapon.thermal.mp.2`, `weapon.thermal.mp.3`.

**JK2SP** Raven SP checks proximity only after a bounce. JKX polls player primary throws every 300 ms, checks expiry before proximity and gives the owner veto priority over nearby enemies. Force a bounce with the owner and an enemy inside the radius in either enumeration order. The deadline still causes an 800 ms warning. Impact bypasses it.

**JK3SP** Academy adds an early held-by-sand-creature branch before the bounce test and excludes sand creatures from nearby clients. JKX uses the same primary poll as Outcast. No held-victim delay or special exclusion occurs here. Check capture through the end of the creature animation before crediting that branch. OpenJK keeps it and changes the null touch assignment.

**JK2MP, JK3MP** Server launch cancels the native fuse and schedules a 3000 ms deadline. Collision bypasses the 500 ms warning, while clients consume terminal state directly. Separate a bouncing primary, an impact alternate and an alternate that never hits. Client receipt must never schedule a second warning.

W16. SP WP_ThermalThink 2644/3423 and MP thermalThinkStandard 1716/1934. JKX b2ea4eeb6 supplies SP polling and 6610c63fc isolates the MP fuse.

### Weapon mine

Mapped blocks `weapon.mine.sp.1`, `weapon.mine.sp.2`, `weapon.mine.sp.3`, `weapon.mine.sp.4`, `weapon.mine.mp.1`, `weapon.mine.mp.2`, `weapon.mine.mp.3`, `weapon.mine.mp.4`, `weapon.mine.mp.5`, `weapon.mine.mp.6`, `weapon.mine.mp.7`, `weapon.mine.mp.8`, `weapon.mine.mp.9`.

**JK2SP, JK3SP** Raven removes older traps to leave nine. JKX excludes the incoming mine, filters active deployments by owner and kind and removes excess entries in spawn order. Contact binds the mine before the beam or proximity query. Check placement eleven with another owner interleaved. Test armed beam obstruction separately from the 200 ms delay after a proximity trigger.

**JK2MP** Outcast MP laserTrapStick schedules laserTrapExplode after 2000 ms for alternate fire. JKX tripmine_proximity_projectile enters the common 1000 ms arm and proximity scan. With no nearby actors the alternate can survive beyond two seconds. Retail also explodes on another entity to avoid floating mines on moving doors. JKX can bind to the mover.

**JK3MP** Academy MP laserTrapStick arms a beam after one second or selects proxMineThink after two. JKX checks owners, teams, expiry and distance before scheduling the next tick. Compare owner departure and friendly fire with a nearby teammate. Check a moving door separately. Native Stick follows it where retail touchLaserTrap schedules an explosion.

W17. SP placement 2415/3184 and MP 2073/2495. Academy MP d71d53e line 2282 and OpenJK proxMineThink are distinct from the beam callback. JKX e5ec60178 handles deployment, 799a5af2e traces the beam and a0accac6b supplies native attachment. A shot mine also needs the retail delayed damage reduction checked.

### Weapon detpack

Mapped blocks `weapon.detpack.sp.1`, `weapon.detpack.sp.2`, `weapon.detpack.sp.3`, `weapon.detpack.mp.1`, `weapon.detpack.mp.2`, `weapon.detpack.mp.3`, `weapon.detpack.mp.4`.

**JK2SP, JK3SP** Primary throws a pack. Secondary enumerates active packs for this owner, marks each once and schedules explosion after 100 to 200 ms. The trigger checks its deadline independently of remaining ammo. Compare two owners with zero reserve. An already primed pack must not receive a second timer.

**JK2MP** MP contact with a player leaves the pack in flight. Alternate requests use a server event delayed 100 to 300 ms. The client predicts inventory only. Compare a falling pack and a mounted one through one remote request. Each should explode once.

**JK3MP** Raven charge_stick can overwrite a pending detonation when the pack lands. OpenJK preserves the pending callback. JKX native Stick binds without replacing the queued remote event. Prime a falling pack, land before 100 ms and count terminal events. Separately check the ten-pack limit with cheats off and on.

W18. Raven SP charge_stick 2050/2799, MP 2185/2607. OpenJK credits Sil for preserving a primed charge on landing. JKX 53e84cda1 dispatches the request and e5ec60178 owns the server deadline. No fresh landing or suicide run is claimed.

### Weapon medpac

Mapped blocks `weapon.medpac.mp.1`, `weapon.medpac.mp.2`, `weapon.medpac.mp.3`.

**JK2MP, JK3MP** The impulse reaches UseMedPack. MedPackHeal excludes empty stock, dead and full players before clamping to maximum. Prediction spends the item on acceptance. Only the server adds health and starts sound. At 10 of 100 health Outcast restores 90 and Academy restores 25. Reject a second use at full health without spending inventory. Academy large medpacs fall outside this outcome.

Raven MP g_items.c constants at 31/42. Academy delegates to MedPackGive. JKX 64f56bcdb keeps the two amounts in one helper.

### Weapon binoculars

Mapped blocks `weapon.binoculars.mp.1`, `weapon.binoculars.mp.2`.

**JK2MP, JK3MP** ItemUse_Binoculars rejects a change in progress. JKX also checks charging and the attack deadline. ScopeZoom clears stale use during a switch before updating disruptor zoom. Try activation before and after the saber is ready. Outcast blocks saber use. Academy comments out that veto but keeps the ready requirement. Verify a switch cannot reactivate the old view.

Raven MP 439/472 and JKX 819742df6. The native FOV interpolation consumes the state independently of the item check.

### Weapon sentry

Mapped blocks `weapon.sentry.mp.1`.

**JK2MP, JK3MP** The sentry impulse checks carried and deployed state before clearance. PlaceMP creates pas_mp only on the server and records owner, instance and team. Consumption follows acceptance. Compare a successful use, a second attempt before deletion and a failed spawn. A predicting client cannot create another sentry.

Raven MP ItemUse_Sentry 982/1014. JKX 8222b613e and 87ca3c616 separate acceptance and placement. These outcomes exclude turret targeting.

### Weapon usability

Mapped blocks `weapon.usability.mp.1`.

**JK2MP, JK3MP** PM_ItemUsable checks the deployed flag before testing the approach. JKX traces a 16 by 16 by 24 hull in yaw space to 16 units beyond the 64-unit placement point. Block only the last 16 units and confirm inventory survives. The sentry check does not supply every other holdable restriction or the retail failure events.

Raven MP 3034/6025. Academy G_ItemUsable repeats the server check. JKX 8222b613e delegates collision to Q4.

### Weapon seeker

Mapped blocks `weapon.seeker.mp.1`.

**JK2MP, JK3MP** Server deployment starts a 30-second owner timer and a 1500 ms first-shot delay. The drone retains a visible eligible opponent, checks line of fire and launches owner-attributed shots on a 400 to 700 ms interval. Compare an occluded opponent and the final five seconds. JKX stops firing there. The retail genericEnemyIndex countdown and warning cadence are separate from targeting.

Raven MP w_force.c 4002/4709. OpenJK Academy clears EF_SEEKERDRONE with a mask instead of subtraction. JKX 5c635126c uses entity lifetime. Despite its jk2mp path the player impulse reaches this owner in both modes.

### Weapon seeker-sp

Mapped blocks `weapon.seeker-sp.sp.1`.

**JK3SP** Cmd_UseSeeker_f delegates spawn clearance before consuming inventory. JKX tries four offsets with the native seeker hull and retains ownership on the spawned Academy actor. Block all offsets and check stock remains. After successful deployment compare the one-second reuse deadline and restored drone state independently from MP ownership.

Academy SP g_cmds.cpp 875. JKX c17f6d932 owns use and 49bea8c3e adds persistence. Save and Restore are native continuation dependencies.

### Weapon switch

Mapped blocks `weapon.switch.sp.1`, `weapon.switch.sp.2`, `weapon.switch.sp.3`, `weapon.switch.mp.1`, `weapon.switch.mp.2`.

**All four variants** use the [player switch clock](#a2-weapon-switch-clock) for ordinary changes. A0 and the earlier 86b38d529 firing gate still inform admission. Previously ordinary weapons waited for native holstering and the saber holstered immediately.

**JK3SP** cycles through CycleWeaponSP and CycleWeaponJK3. Manual selector deadlines remain independent. Compare switching in both directions across concussion and rocket, then retarget during raise. OpenJK changes the SP player selection check in PM_BeginWeaponChange.

**JK2MP, JK3MP** allow the empty remote with a planted pack. Compare predicted and accepted selections against direct SDK catch-up, including a rejected selection that returns to the weapon still in hand.

SP begin 5481/8893, MP 2729/5604. The former JK2MP candidate ScheduleWeaponSwitch is inside _XENON, inherited from c54fdfc3e. The active branch at the same revision survives in upstream 9453fe45b. JKX 95a149c8e adds Academy SP selection guards. The historical multiplayer reserve check is preserved.

### Weapon trigger

Mapped blocks `weapon.trigger.sp.1`, `weapon.trigger.mp.1`.

**JK2SP, JK3SP** Weapon_Combat drives native attack input. GetHeldWeaponInput reads alternate input and rejects dead, bound, rolling, camera-controlled and switching players. State_Idle consumes accepted input through the weapon-specific trigger. Compare an interrupted charge with an ordinary ready shot. Specialized baton and Bryar states also call the shared input gate.

**JK2MP, JK3MP** An observer consumes shot deadlines instead of simulating input. Local and server idle paths can check both costs even before a requested shot and distinguish scoped input and a planted remote. Compare release at an empty reserve with a live detpack, then without one. A holdable action can still need its own veto.

W02. Raven PM_Weapon SP 7936/13232 and MP 3149/6427. JKX 819bcbb43 gates held input. The MP branch in ac18a329b owns the cost check independently of Q4 weapon raising.

### Weapon charge

Mapped blocks `weapon.charge.mp.1`.

**JK2MP, JK3MP** PM_DoChargedWeapons reasserts the firing button on release. JKX uses explicit trigger branches such as the bowcaster. HoldCharge skips repeated client frames and applies due costs to the native or custom reserve. At a drain boundary compare the strict deadline, remaining shot cost and release after a rejected tick. A single input must not spend twice. Academy pistol uses its own rule. The DEMP2 damage step is separate from the drain.

Raven MP 2789/5757. OpenJK Academy removes debug prints on charge transitions. JKX 730aba246 owns the timer and 689cbb15a the rule table.

### Weapon arena-filter

Mapped blocks `weapon.arena-filter.mp.1`, `weapon.arena-filter.mp.2`.

**JK2MP, JK3MP** InhibitEntitySpawn consults the arena hook before entity placement. The mask excludes none and the saber when checking all other slots. Saber-only suppresses ammo, seeker, shield and sentry. Compare saber bits two and three in the 16 and 19 bit masks. Verify disabled placed weapons separately from Duel medpacs and Siege powerups. Those extra retail mode branches are outside the mask check.

JKX d706eb333 translates arena slots to title-specific bits. Raven MP HasSetSaberOnly 2845/9006. The active caller handles arena_pickup only.

### Weapon pickup

Mapped blocks `weapon.pickup.sp.1`, `weapon.pickup.mp.1`.

**JK2SP, JK3SP** Pickup_Weapon and Add_Ammo2 feed a slot policy. JKX distinguishes native rocket ammo from custom reserves and rolls back a failed weapon grant. The campaign-only extra slot requires an Academy actor. Check loose rockets independently from explosive ammo that also grants a weapon. OpenJK changes Academy saber raising on pickup outside this ammo decision.

**JK2MP, JK3MP** For placed weapons Raven compares ammo at giTag but credits the weapon ammoIndex. ArenaComparisonSlot reproduces this split. Team deathmatch grants the full amount. JKX rejects an already owned weapon in the server pickup path. Check a second touch with low reserves against retail eligibility before changing the rejection. A dropped weapon is a separate route.

W20. SP 231/276, MP 1219/2193. JKX e4f2461e4 owns campaign grants and 2820bcb9d handles MP quantity.

### Weapon depletion

Mapped blocks `weapon.depletion.sp.1`, `weapon.depletion.mp.1`.

**JK2SP, JK3SP** The empty event asks CG_OutOfAmmoChange to search down from the rocket launcher. JKX decodes 9 through 1 by title before optional explosives and baton. Explicit selection separately admits an owned planted remote. Test an empty pack on automatic replacement and manual reselection independently. An alternate detonation is not a request to equip a new weapon.

**JK2MP, JK3MP** The multiplayer search starts at detpack. Safe switching omits explosives. JKX checks reserve minima and makes a separate Academy melee attempt before baton. Confirm the highest admitted affordable weapon wins, then repeat with a remote and zero reserve. Academy upper-slot coverage remains partial.

W21. Raven SP 2465/2572 and MP 1506/1850. JKX ac18a329b and 5d31eb15b own the search and remote exception. Former candidate cgame/cg_playerstate CG_CheckAmmo (SP 20, MP 17) does not select replacements. Its SP low-ammo warning follows a disabled aggregate estimate. The MP warning body is compiled out. Keep WX04 as a separate presentation comparison.

### Weapon npc-fire

Mapped blocks `weapon.npc-fire.sp.1`, `weapon.npc-fire.sp.2`, `weapon.npc-fire.mp.1`.

**JK2SP, JK3SP** WeaponThink requests fire and FireWeapon dispatches it. Attack resolves the attack dictionary before AttackRanged obtains the profile. UpdateFollowerAim maintains currentAim for companions. A companion can accumulate accuracy independently of the weapon profile. Compare non-follower aim changes separately. Academy also rejects pose contacts at ranged dispatch.

**JK2MP** Outcast MP bots issue player commands through the weapon idle gate. FireWeapon is a shared player path here. No independent SP aim accumulator follows the bot trigger. Compare attacks by the same equipped human and bot.

**JK3MP** Academy MP includes NPC_combat.c alongside the player FireWeapon path. No matching autonomous MP NPC aim and fire controller was established. Player bot input cannot demonstrate the NPC WeaponThink path. Check an armed Siege NPC independently.

W03. JKX 7358ae987 owns companion aim, 95d93b942 the attack dispatch. Raven NPC_combat WeaponThink starts at SP 986/1197 and Academy MP 1035. OpenJK edits to those bodies do not establish equivalence with a player command.

### Weapon muzzle

Mapped blocks `weapon.muzzle.sp.1`, `weapon.muzzle.sp.2`, `weapon.muzzle.mp.1`, `weapon.muzzle.mp.2`.

**JK2SP, JK3SP** NPC attachment lookup resolves a world transform. TraceSetStart checks the segment from shooter center at muzzle Z for selected bolts. An intermediate obstruction clips the origin. Initial overlap retains the requested point. Audit per-weapon hulls against the fixed five-unit native extent.

**JK2MP, JK3MP** CalcMuzzlePoint becomes a barrel joint or view offset. Selected projectile launches repeat clearance before integration. Raven passes shot bounds and preserves startsolid or allsolid. Compare view offsets and non-bolt consumers separately.

W04. JKX 6521766f1, f419fe56a and 799a5af2e separate attachment, barrel and clip decisions. OpenJK SP trace signature changes retain the early solid rejection.

### Weapon jawa

Mapped blocks `weapon.jawa.sp.1`.

**JK3SP** FireWeapon forces the Jawa pistol down the primary path. AttackRanged normalizes alternate before profile lookup. Both buttons must select the Jawa primary without accumulating a charged shot.

Raven Academy FireWeapon WP_JAWA, retained in OpenJK. JKX f9408c8f3 and 95d93b942.

### Weapon tusken-rifle

Mapped blocks `weapon.tusken-rifle.sp.1`.

**JK3SP** Primary routes to melee in Attack. Only alternate reaches the rifle shot. The ranged gate excludes melee and animation requests. Raven WP_FireTuskenRifle checks Sight 2 before spread. Compare that exception independently of the trigger split.

Academy g_weapon.cpp 3954, subsequently split in OpenJK. JKX f9408c8f3 defines the request and 95d93b942 consumes it.

### Weapon tusken-staff

Mapped blocks `weapon.tusken-staff.sp.1`, `weapon.tusken-staff.sp.2`.

**JK3SP** StaffTrace filters animation progress before sampling the posed shaft. StaffKnockdown owns the victim response. Keep the third strike and lunge windows separate from ordinary swings. Check repeat hits on the same victim and immune targets.

Academy G_TuskenAttackAnimDamage 457 and Noghri_StickTrace 2195. JKX 0c5485b48 resolves contact, e67bfe263 owns recovery.

### Weapon scepter

Mapped blocks `weapon.scepter.sp.1`.

**JK3SP** The direct weapon request aims along the forward axis and dispatches a hitscan. The boss beam and slam have separate owners. Raven always emits the shot but suppresses impact on SURF_NOIMPACT. Compare flesh, wall and sky independently of boss phases.

Academy g_weapon.cpp 4798 uses the disruptor shot event and extra knockback. JKX 95d93b942 selects direction. Check event equivalence separately from the OpenJK weapon split.

### Weapon noghri

Mapped blocks `weapon.noghri.sp.1`.

**JK3SP** An impact starts 100 ms cloud events. The skill roll gates radius damage through 2500 ms. Effects continue until removal after 3000 ms. The owner supplies the alert and damage attribution. Compare owner loss during the tail and posed stick contact separately under weapon.tusken-staff.

Raven NoghriGasCloudThink 472. OpenJK whitespace edits retain the random damage draw. JKX 95aef4d58 schedules native events.

### Weapon concussion-sp

Mapped blocks `weapon.concussion-sp.sp.1`.

**JK3SP** Raven FireWeapon selects WP_FireConcussion or WP_FireConcussionAlt. OpenJK wraps this in WP_Concussion. ProcessTrigger applies recoil only on a changed deadline. HitScan advances through eligible targets. Alternate recoil pushes back 200 units per second and locks movement for 100 ms crouched or 250 standing. Compare hit caps, damageable cover and the primary blast separately.

Raven d71d53e code/game/g_weapon.cpp 2501 and 2724 predate the wrapper. JKX e4f2461e4 owns the trigger. The native penetration branch at Game_local.cpp 13247 also limits MP hits.

### Weapon academy-mp-punch

Mapped blocks `weapon.academy-mp-punch.mp.1`.

**JK3MP** State_Idle enters FireMeleeJK3MP for either trigger. Torso requests precede the client return. The server tests initial overlap before the short sweep. A timely second punch changes 10 damage to 12 with armor bypass. Siege heavy melee doubling is absent here.

Raven WP_FireMelee 3322. OpenJK updates the trace interface. JKX 39664b0c2 owns prediction and 0a64288cf adds the initial overlap check. The included .inl supplied no stable resolver block, so the tracked block is its compiled caller. See [prior contact evidence](#academy-multiplayer-punches).

### Weapon missile-impact

Mapped blocks `weapon.missile-impact.sp.1`, `weapon.missile-impact.sp.2`, `weapon.missile-impact.sp.3`, `weapon.missile-impact.mp.1`, `weapon.missile-impact.mp.2`, `weapon.missile-impact.mp.3`.

**JK2SP, JK3SP** RunPhysics supplies contact to Collide. A held guard can terminate or redirect before body damage. Explode unlinks flight and handles splash, including a victim still within radius. Compare a pulse on guard with a reflected direct bolt. Stuck, rolling and timed missile ordering remains partial.

**JK2MP** Outcast MP G_RunMissile becomes a native sweep. Authoritative contact, client feedback suppression and terminal removal are separate. The ordinary moving hit has a native path. Audit reflected and stuck missiles separately from the trajectory owner.

**JK3MP** Academy MP dispatches native contact before explosion. OpenJK restricts the flechette alternate callback to its blow function to avoid invalidating the entity before the event. Check a second impact and immediate flag drop for stale removal. The OpenJK entity reuse fix is not evidence that Q4 queues the same event.

Raven G_MissileImpact SP 526/655 and MP 314/353. OpenJK codemp g_missile.c explicitly relates freeAfterEvent reuse to lost flags. JKX block history ec2171a44 orders pulse contact, 6c1c89705 retains repeated redirects and e4998693f resolves weapon identity. The existing JK2MP Q4 ownership covers ordinary swept hits only.

### Weapon terminal-fx

Mapped blocks `weapon.terminal-fx.sp.1`, `weapon.terminal-fx.sp.2`, `weapon.terminal-fx.sp.3`, `weapon.terminal-fx.mp.1`, `weapon.terminal-fx.mp.2`, `weapon.terminal-fx.mp.3`.

**JK2SP, JK3SP** Wall effects resolve through material impact and detonation. The disruptor line uses the traced endpoint. DEMP2 selects its own terminal path. Raven fades a scaled sphere for 1300 ms. Compare shell, wall mark and disruptor trail separately. A radius damage event cannot establish shell playback.

**JK2MP, JK3MP** Native impact handling checks predicted feedback before presenting another effect. The line uses HitScan drawShotEffects. Both MP clients request an 800 ms shell. OpenJK Academy keeps the duration across the client state change. Compare effect life independently of damage cadence.

WX02. Raven FX_DEMP2_AltDetonate SP 72 and MP 240. JKX 22159d559 retains path rendering at the unified call site and d62cb71b5 carries the impact routing. Separate inherited lighting in PlayDetonateEffect from weapon selection.

### Weapon mounted-fx

Mapped blocks `weapon.mounted-fx.sp.1`, `weapon.mounted-fx.sp.2`.

**JK2SP, JK3SP** LaunchShot creates the walker projectile. WeaponEmplaced Fire creates a distinct gun projectile. The converter gives emplaced_retail_projectile the bolt_emplaced layers evaluated in Present. Raven shortens tails after launch or bounce to avoid clipping. The AT-ST main shot uses 30 ms and the gun 75 ms. The converted gun path has a 75 ms ramp. No corresponding 30 ms walker presentation was established.

**JK2MP, JK3MP** WP_FireEmplacedMissile creates a blaster-speed shot. No active JKX multiplayer mounted dispatch was identified. The SP gun cannot establish a mounted MP projectile or its remote effects.

WX03. Retire the Drive candidate at 9b939d7c6. Controller ownership does not draw the shot. Compare 67f1b6ad9 for launch, 654019771 for the gun and c4dc5fdc2 for bolt layers. Both SP callbacks start at line 16 and remain unchanged in OpenJK. Academy also distinguishes E-Web and operator profiles.

## Equipment utility discovery

The SP and MP references distribute equipment decisions across weapon, movement, inventory and spawn code. These source reviews establish scope only. The inherited openQ4 `9453fe45b` joint binding and projectile services cannot establish retail equipment policy.

- Both SP versions check the goodie count in `INV_GoodieKeyCheck` before the mover consumes a key, plays the acceptance sound and clears its lock. Check the entire use path independently of pickup grants or converter sound keys. Both rewrite command angles in `PM_AdjustAnglesToGripper` while reserving direct view changes for actors without a valid remote view. Academy also accepts Drain.
- Both SP versions freeze the alternate DEMP2 projectile and schedule the first pulse after 50 ms. JKX separates trigger handling from [impact](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Explode"), which suppresses ordinary splash before inherited explosion processing. In both MP versions `G_PreDefSound` encodes a transient sound event. Academy also returns the carrier for caller changes.
- In Academy SP, `G_OkayToLean` lets callers decide whether a dodge may be interrupted. The sole `PM_IKUpdate` call in `bg_pangles.cpp` lies under `#if 0`. Keep that inactive path out of implementation totals. Compare `G_UpdateEmplacedWeaponData` chair and E-Web updates separately from [driver binding](../../src/game/jkx/sp/vehicle/Emplaced.cpp "jkxEmplaced::AddDriver"). Likewise [mission selection](../../src/game/jkx/jk3sp/script/Campaign.cpp "jkxCampaign::Open") records the exit but does not establish every statistic written by `set_mission_stats_cvars`.
- Academy SP parses named hilt blocks and preserves colors conditionally. Compare the native converter's `SaberCatalog` and runtime overrides together. `WP_BreakSaber` can replace an eligible NPC weapon after a saber hit outside attack, start and transition moves. Track this separately from parry breaks. Compare [hand mounting](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::UpdateHandMount") with the thrown-primary and vehicle restrictions. Healing cleanup stops chest effects. Missile defense queries Absorb and Protect leg poses and the Rage torso pose on the supplied entity, returning false without a client.
- Academy MP checks forbidden styles using active hilts and repairs invalid choices at spawn. Render bolt sampling and the duel-loss disarm check support hit regions and recent saber motion respectively. `ClientSpawn` uses `WP_HasForcePowers` for Jedi versus mercenary team placement and loadout. Rank-one levitation alone does not qualify. Review this independently of native team membership.

## Consolidated discovery scope

### Scope weapon-detpack-cleanup

**Remove owned detpacks without detonation** · `weapon.detpack-cleanup`

Silent removal has different consequences for nearby actors from arming a death detonation.

- **JK2SP** · excluded · Campaign charge handling lacks the Academy MP owner cleanup rule.
- **JK2MP** · excluded · Outcast MP death calls BlowDetpacks to detonate planted charges.
- **JK3SP** · excluded · Campaign charge handling lacks the Academy MP owner cleanup rule.
- **JK3MP** · applies · Discard deployed charges by owner without scheduling a detonation. `game/g_weapon.c:RemoveDetpacks`

Discovery evidence in [weapon statistics discovery](jkx-combat-source-inventory.md#weapon-statistics-discovery).

### Scope weapon-large-medpack

**Apply the large medpack heal with a maximum-health cap** · `weapon.large-medpack`

The large pack uses a separate inventory bit and use event from the standard heal.

- **JK2SP** · excluded · This variant lacks the Academy MP large medpack use event.
- **JK2MP** · excluded · This variant lacks the Academy MP large medpack use event.
- **JK3SP** · excluded · This variant lacks the Academy MP large medpack use event.
- **JK3MP** · applies · The Academy large medpack requests 50 health. Compare the separate 25-health standard MP medpack and cap both at maximum health. `game/g_items.c:ItemUse_MedPack_Big`

Discovery evidence in [native active equipment discovery](jkx-player-source-inventory.md#native-active-equipment-discovery).

### Scope weapon-mp-eweb

**Admit player E-Web deployment and retrieval** · `weapon.mp-eweb`

A player places and reclaims this device through inventory commands.

- **JK2SP** · excluded · This variant lacks the Academy MP portable E-Web holdable.
- **JK2MP** · excluded · This variant lacks the Academy MP portable E-Web holdable.
- **JK3SP** · excluded · This variant lacks the Academy MP portable E-Web holdable.
- **JK3MP** · applies · Deployment and retrieval depend on E-Web cooldown, weapon time and Force hand state. Existing map emplacements cannot qualify the holdable. `game/g_items.c:ItemUse_UseEWeb`

Discovery evidence in [native active equipment discovery](jkx-player-source-inventory.md#native-active-equipment-discovery).

### Scope weapon-mp-jetpack

**Toggle and force off a player jetpack** · `weapon.mp-jetpack`

Player flight depends on holdable state and fuel independently of NPC jetpack tactics.

- **JK2SP** · excluded · This variant lacks the Academy MP player jetpack holdable.
- **JK2MP** · excluded · This variant lacks the Academy MP player jetpack holdable.
- **JK3SP** · excluded · This variant lacks the Academy MP player jetpack holdable.
- **JK3MP** · applies · Toggle and force off jetpack flight with command deadlines, health and resource checks. NPC flight cannot establish player holdable support. `game/g_items.c:Jetpack_Off`, `game/g_items.c:ItemUse_Jetpack`

Discovery evidence in [native active equipment discovery](jkx-player-source-inventory.md#native-active-equipment-discovery).

### Scope weapon-portable-shield

**Place a portable shield and resolve unsuccessful use** · `weapon.portable-shield`

A blocked deployment can affect whether the inventory item is consumed.

- **JK2SP** · excluded · Campaign inventory supports sentry deployment and shield replenishment. There is no portable barrier item with a placement trace or failed-use refund.
- **JK2MP** · applies · Delegate shield placement to the deployment path. Compare blocked placement and retention on failure. `game/g_items.c:ItemUse_Shield`
- **JK3SP** · excluded · Campaign inventory supports sentry deployment and shield replenishment. There is no portable barrier item with a placement trace or failed-use refund.
- **JK3MP** · applies · Delegate shield placement to the deployment path. Compare blocked placement and retention on failure. `game/g_items.c:ItemUse_Shield`

Discovery evidence in [native active equipment discovery](jkx-player-source-inventory.md#native-active-equipment-discovery).

### Scope weapon-ricochet-fx

**Emit the appropriate bounce or reflection event** · `weapon.ricochet-fx`

Ricochet feedback can recur without terminal impact or damage.

- **JK2SP** · applies · Weapon-specific bounce and reflection effects can fire before termination. Distinguish wall and blade impacts. `game/g_missile.cpp:G_MissileBounceEffect`, `game/g_missile.cpp:G_MissileReflectEffect`
- **JK2MP** · applies · G_MissileImpact emits EV_GRENADE_BOUNCE and EV_SABER_BLOCK in distinct contact branches. `game/g_missile.c:G_MissileImpact`
- **JK3SP** · applies · Weapon-specific bounce and reflection effects can fire before termination. Distinguish wall and blade impacts. `game/g_missile.cpp:G_MissileBounceEffect`, `game/g_missile.cpp:G_MissileReflectEffect`
- **JK3MP** · applies · Weapon-specific bounce and reflection effects can fire before termination. Distinguish wall and blade impacts. `game/g_missile.c:G_MissileBounceEffect`

Discovery evidence in [native mover and object discovery](jkx-player-source-inventory.md#native-mover-and-object-discovery).

### Scope weapon-rolling-missile

**Continue missile motion along supporting planes** · `weapon.rolling-missile`

Rolling can change direction at successive surface contacts in one update.

- **JK2SP** · applies · Rolling contact projects velocity onto multiple planes. Check slopes and corners separately from free flight. `game/g_missile.cpp:G_RollMissile`
- **JK2MP** · excluded · MP missile bounce handling lacks the dedicated campaign rolling solver.
- **JK3SP** · applies · Rolling contact projects velocity onto multiple planes. Check slopes and corners separately from free flight. `game/g_missile.cpp:G_RollMissile`
- **JK3MP** · excluded · MP missile bounce handling lacks the dedicated campaign rolling solver.

Discovery evidence in [native mover and object discovery](jkx-player-source-inventory.md#native-mover-and-object-discovery).

### Scope weapon-stuck-support

**Respond to motion of a missile support** · `weapon.stuck-support`

A change to the supporting entity can destroy a stuck missile without another projectile impact.

- **JK2SP** · applies · A damageable embedded missile can be destroyed by translating or rotating support. Compare a moving door and a stationary wall. `game/g_missile.cpp:G_RunStuckMissile`
- **JK2MP** · applies · A damageable embedded missile can be destroyed by translating or rotating support. Compare a moving door and a stationary wall. `game/g_missile.c:G_RunStuckMissile`
- **JK3SP** · applies · A damageable embedded missile can be destroyed by translating or rotating support. Compare a moving door and a stationary wall. `game/g_missile.cpp:G_RunStuckMissile`
- **JK3MP** · applies · A damageable embedded missile can be destroyed by translating or rotating support. Compare a moving door and a stationary wall. `game/g_missile.c:G_RunStuckMissile`

Discovery evidence in [native mover and object discovery](jkx-player-source-inventory.md#native-mover-and-object-discovery).

## JKX reverse scope

### Reverse weapon-academy-melee

**Trace a campaign melee strike at actor-dependent reach** · `weapon.academy-melee`

jkxWeaponMelee::Melee implements shared campaign reach through the Academy action. Save and Restore retain its pending clock. weapon.academy-mp-punch separately covers MP alternating arms and armor.

- **JK2SP** · applies · FireWeapon dispatches WP_MELEE to WP_Melee with player reach 32 and NPC reach 64. The Academy target does not prove Outcast dispatch in JKX. `game/g_weapon.cpp:FireWeapon`, `game/wp_melee.cpp:WP_Melee`
- **JK2MP** · excluded · Outcast MP stun baton attacks do not dispatch the campaign WP_Melee routine.
- **JK3SP** · applies · WP_Melee retains 32 and 64 reach, adds world impacts and checks NPCAI_HEAVY_MELEE. FireWeapon also uses it for the Tusken fallback. `game/g_weapon.cpp:FireWeapon`, `game/wp_melee.cpp:WP_Melee`
- **JK3MP** · excluded · WP_FireMelee checks the animated punch arm and broken limbs, already scoped by weapon.academy-mp-punch.

JKX caller evidence in `reverseDiscovery` under `weapon.academy-melee` covers `jk3sp`.

### Reverse weapon-mp-holdable-grant

**Grant an unowned multiplayer holdable on pickup** · `weapon.mp-holdable-grant`

PickupArenaItem and idItem::GiveToPlayer reach the authoritative medpac, binocular and sentry grants. weapon.pickup maps ammunition and weapon.usability checks later deployment, neither defines duplicate possession.

- **JK2SP** · excluded · Outcast campaign Pickup_Holdable increments inventory counts rather than checking MP possession bits.
- **JK2MP** · applies · BG_CanItemBeGrabbed rejects duplicate holdable bits and Pickup_Holdable selects and grants the item. `game/bg_misc.c:BG_CanItemBeGrabbed`, `game/g_items.c:Pickup_Holdable`
- **JK3SP** · excluded · Academy campaign Pickup_Holdable updates a counted inventory and selection rather than the MP mask.
- **JK3MP** · applies · Academy also checks the item tag bit before updating STAT_HOLDABLE_ITEMS and current selection. JKX possession checks do not prove every selection effect. `game/bg_misc.c:BG_CanItemBeGrabbed`, `game/g_items.c:Pickup_Holdable`

JKX caller evidence in `reverseDiscovery` under `weapon.mp-holdable-grant` covers `jk2mp`, `jk3mp`.

### Reverse weapon-npc-charge

**Cancel interrupted NPC charges and reject stale releases** · `weapon.npc-charge`

CancelWeaponCharge removes the pending native event and presentation. Event_WeaponChargeFire checks attack identity. This is the Q4 scheduling counterpart of NPC weapon state transitions, separate from MP charge accounting.

- **JK2SP** · applies · PM_DoChargedWeapons checks NPC SCF_ALT_FIRE before release and CG_Player consumes charging state. Retail progression is per command rather than a delayed Q4 event. `game/bg_pmove.cpp:PM_DoChargedWeapons`, `game/bg_pmove.cpp:PM_Weapon`, `cgame/cg_players.cpp:CG_Player`
- **JK2MP** · excluded · Outcast MP bots submit client fire buttons without the independent campaign NPC attack scheduler.
- **JK3SP** · applies · PM_DoChargedWeapons also tests NPC script flags and CG_Player draws charge presentation from current weapon state. `game/bg_pmove.cpp:PM_DoChargedWeapons`, `game/bg_pmove.cpp:PM_Weapon`, `cgame/cg_players.cpp:CG_Player`
- **JK3MP** · excluded · PM_Weapon calls PM_DoChargedWeapons. On release the shared command path reasserts the attack bit without the SP NPC script-flag check. MP charging belongs to weapon.charge.

JKX caller evidence in `reverseDiscovery` under `weapon.npc-charge` covers `jk2sp`, `jk3sp`.

### Reverse weapon-pull-disarm

**Remove and launch a carried weapon when Force Pull disarms its owner** · `weapon.pull-disarm`

TossQuantity controls the MP ammunition taken by TossClientWeapon. The ownership loss precedes world pickup and differs from force.throw moving an already loose item or combat.death-drops.

- **JK2SP** · applies · ForceThrow reaches WP_DropWeapon and TossClientItems on a living actor. `game/wp_saber.cpp:ForceThrow`, `game/wp_saber.cpp:WP_DropWeapon`, `game/g_combat.cpp:TossClientItems`
- **JK2MP** · applies · ForceThrow passes a launch vector to TossClientWeapon, which uses the item quantity and reserves. `game/w_force.c:ForceThrow`, `game/g_combat.c:TossClientWeapon`
- **JK3SP** · applies · ForceThrow reaches WP_DropWeapon, including the thermal NPC melee fallback and model removal. `game/wp_saber.cpp:ForceThrow`, `game/wp_saber.cpp:WP_DropWeapon`, `game/g_combat.cpp:TossClientItems`
- **JK3MP** · applies · TossClientWeapon removes ammo and sets the launched count after ForceThrow selects a disarm. `game/w_force.c:ForceThrow`, `game/g_combat.c:TossClientWeapon`

JKX caller evidence in `reverseDiscovery` under `weapon.pull-disarm` covers `jk2mp`, `jk3mp`.

## Retail-first discovery

### Retail first equipment

Separate weapon eligibility, attack arbitration and the effects of a confirmed hit. A shared animator or projectile owner supplies only part of those decisions.

- new `vehicle.mounted-aim` · JK3MP × 4, JK3SP × 2 · `G_EstimateCamPos`, `WP_GetVehicleCamPos`, `WP_VehCheckTraceFromCamPos`, `WP_VehLeadCrosshairVeh`. Trace from the chase camera and compensate for mounted muzzle or target motion before firing.
- supporting `weapon.rocket` · JK3SP × 1 · `WP_RocketLock`. Update acquisition and lock timing during the charged shot.
- new `weapon.ammo-grant` · JK2MP × 2, JK2SP × 2, JK3MP × 2, JK3SP × 2 · `Add_Ammo`, `Pickup_Ammo`. Add item quantity to the bounded ammunition pool used by the weapon.
- supporting `npc.weapon-recovery` · JK2SP × 1, JK3MP × 1, JK3SP × 2 · `CheckItemCanBePickedUpByNPC`, `G_CanPickUpWeapons`. Filter NPC eligibility for loose items or replacement weapons before accepting Touch_Item.
- new `weapon.item-definitions` · JK2SP × 3, JK3SP × 3 · `ClearRegisteredItems`, `RegisterItem`, `SaveRegisteredItems`. Populate and publish the campaign item registration set including carried equipment from the previous mission.
- supporting `weapon.arena-filter` · JK2MP × 2, JK3MP × 1 · `G_ItemDisabled`, `G_SpawnItem`. Check arena item eligibility during spawn.
- supporting `weapon.portable-shield` · JK2MP × 2, JK3MP × 2 · `CreateShield`, `PlaceShield`. Place and create a portable barrier from the item-use request.
- supporting `weapon.mp-eweb` · JK3MP × 3 · `EWebDisattach`, `EWebPrecache`, `EWeb_Create`. Precache, create and disattach the usable mounted weapon.
- supporting `world.dropped-item-motion` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `G_BounceItem`. Resolve dropped item bounce from the impact plane.
- supporting `modes.ctf` · JK2MP × 1, JK3MP × 1 · `G_CheckTeamItems`. Initialize flag state and verify that the team item set includes both flags.
- new `weapon.dispenser` · JK3MP × 4 · `G_PrecacheDispensers`, `G_SpecialSpawnItem`, `ItemUse_UseDisp`, `SpecialItemThink`. Spawn temporary supplies from the selected dispenser and expire them on the tossed-item deadline.
- new `weapon.sentry-expiry` · JK2MP × 1, JK3MP × 2 · `sentryExpire`, `turret_free`. Expire the deployed unit and free its turret state.
- new `weapon.cloak` · JK3MP × 1 · `ItemUse_UseCloak`. Toggle the Academy cloaking device during ClientEvents.
- supporting `weapon.mp-jetpack` · JK3MP × 1 · `Jetpack_On`. ItemUse_Jetpack requests activation of the flight equipment.
- supporting `world.item-launch` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `LaunchItem`. Launch a pickup with the supplied trajectory and ownership flags.
- new `weapon.armor-grant` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `ITM_AddArmor`, `Pickup_Armor`. Accept an armor item and restrict the resulting armor total to the pickup cap.
- new `weapon.health-grant` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `ITM_AddHealth`, `Pickup_Health`. Apply instantaneous pickup healing subject to item type and health cap. Carried bacta is separate.
- new `weapon.powerup-expiry` · JK2MP × 1, JK3MP × 1 · `Pickup_Powerup`. Extend the timed powerup from the current or existing expiry on successful pickup.
- new `weapon.pickup-respawn` · JK2MP × 3, JK2SP × 3, JK3MP × 3, JK3SP × 3 · `RespawnItem`, `Use_Item`, `adjustRespawnTime`, `item_spawn_use`. Activate dormant items or restore a consumed item according to respawn timing and map-use rules.
- new `weapon.pickup-touch` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `Touch_Item`. Check touch eligibility, dispatch by item type and hide, remove or reschedule only after successful pickup.
- excluded · JK2MP × 1, JK3MP × 1 · `G_BounceProjectile`. G_BounceProjectile is a standalone reflection helper without a game-source call. Active missile bounce dispatch uses a different routine.
- supporting `weapon.muzzle` · JK2MP × 2, JK2SP × 3, JK3MP × 1, JK3SP × 3 · `AddLeanOfs`, `SubtractLeanOfs`, `W_TraceSetStart`. Adjust source position for posture or obstruction before tracing and launching.
- excluded · JK2MP × 1, JK3MP × 1 · `CheatsOn`. Server cheat configuration query outside ordinary weapon execution.
- new `weapon.detpack-damage` · JK2MP × 2, JK3MP × 2 · `DetPackDie`, `DetPackPain`. React to incoming damage and destroy the planted pack through its own callback.
- new `vehicle.mounted-fire` · JK3MP × 6, JK3SP × 2 · `FireVehicleWeapon`, `WP_FireVehicleWeapon`, `WP_VehWeapSetSolidToOwner`. Compute the configured muzzle, dispatch the mounted shot and set missile ownership or impact behavior.
- supporting `weapon.disruptor` · JK3MP × 1 · `G_CanDisruptify`. Filter eligible disintegration targets, including the Academy vehicle exception.
- new `weapon.rocket-interception` · JK3MP × 1 · `RocketDie`. Handle destruction of a damageable rocket before ordinary impact.
- supporting `world.emplacement` · JK2MP × 3, JK2SP × 1, JK3MP × 3 · `SP_emplaced_gun`, `emplaced_gun_realuse`, `emplaced_gun_update`. Initialize an emplaced gun and maintain the active operator while mounted.
- new `weapon.thermal-drop` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `WP_DropThermal`. Release a thermal with the dropped-projectile rules.
- new `weapon.explosive-destruction` · JK2MP × 1, JK2SP × 2, JK3MP × 1, JK3SP × 2 · `WP_ExplosiveDie`, `thermal_die`. Handle destruction of an explosive entity before applying its blast.
- new `weapon.mp-concussion` · JK3MP × 2 · `WP_FireConcussion`, `WP_FireConcussionAlt`. Dispatch Academy concussion primary projectile or alternate trace and resolve mode-specific impact.
- supporting `weapon.bolt-launch` · JK2MP × 1, JK3MP × 1 · `WP_FireGenericBlasterMissile`. Initialize the generic blaster missile with owner, direction, speed and damage.
- new `weapon.missile-speed` · JK3MP × 1, JK3SP × 1 · `WP_SpeedOfMissileForWeapon`. Jedi lead uses the primary or alternate weapon speed table in SP. Academy MP instead returns a constant speed of 500.
- supporting `weapon.flechette` · JK2SP × 2, JK3SP × 2 · `WP_CreateFlechetteBouncyThing`, `WP_FireFlechette`. Create the primary flechette volley or the alternate bouncing projectile.
- excluded · JK2MP × 1, JK3MP × 1 · `touch_NULL`. Dummy touch callback with no independent contact response.
- new `weapon.detpack-rebound` · JK2MP × 1, JK3MP × 1 · `VectorNPos`. charge_stick scales velocity components on a rejected attachment to a non-stickable entity.
- new `world.goodie-key-use` · JK2SP × 1, JK3SP × 1 · `INV_GoodieKeyTake`. Remove the consumed goodie key from player inventory separately from the grant.
- new `world.security-key-grant` · JK2SP × 1, JK3SP × 1 · `INV_SecurityKeyGive`. Store a named security key for later use. The grant neither checks the target panel nor consumes a key.
- new `weapon.item-definitions` · JK2SP × 14, JK3SP × 14 · `IT_ClassName`, `IT_ParseParms`, `IT_WorldModel`. IT_LoadItemParms supplies descriptor defaults, identity, type, quantity and presentation dependencies for pickup lookup. This is independent of granting an item.
- supporting `world.battery` · JK2SP × 1, JK3SP × 1 · `Add_Batteries`. Add a battery grant up to capacity and report whether it was accepted.
- new `weapon.pickup-touch` · JK2SP × 1, JK3SP × 1 · `FinishSpawningItem`. Finish the campaign item placement and trigger setup before it becomes touchable.
- new `saber.hilt-pickup` · JK3SP × 3 · `G_CopySaberItemValues`, `G_DropSaberItem`, `Pickup_Saber`. Preserve the dropped saber properties and equip the selected hilt on weapon pickup. This differs from recalling a thrown saber.
- new `weapon.campaign-holdable-grant` · JK2SP × 2, JK3SP × 2 · `G_InventorySelectable`, `Pickup_Holdable`. Count the carried item and move the inventory selection when the old choice is invalid.
- new `weapon.bacta` · JK2SP × 1, JK3SP × 1 · `ItemUse_Bacta`. ItemUse_Bacta handles campaign healing after use dispatch.
- new `force.holocron-grant` · JK2SP × 1, JK3SP × 1 · `Pickup_Holocron`. Apply an authored power rank on campaign holocron pickup separately from the MP Holocron mode.
- excluded · JK2SP × 1, JK3SP × 1 · `G_BounceRollMissile`. The old G_BounceRollMissile invocation is commented out. G_RollMissile owns active rolling contact.
- supporting `weapon.rolling-missile` · JK2SP × 1, JK3SP × 2 · `G_ClipVelocity`, `G_GroundTrace`. G_RollMissile obtains the supporting plane and clips velocity for continued travel.
- supporting `weapon.noghri` · JK3SP × 1 · `G_SpawnNoghriGasCloud`. Spawn the poison cloud when the Noghri projectile impacts.
- supporting `combat.hit-region` · JK2SP × 1, JK3SP × 1 · `G_GetHitLocFromTrace`. Translate a traced model surface into a hit location for weapon damage.
- new `world.weapon-shooter` · JK3SP × 4 · `SP_misc_weapon_shooter`, `misc_weapon_shooter_aim`, `misc_weapon_shooter_fire`, `misc_weapon_shooter_use`. An authored shooter acquires its target and fires on activation or its scheduled repeat.
- excluded · JK3SP × 1 · `WP_MissileTargetHint`. WP_MissileTargetHint explicitly returns false. Callers cannot establish an active target correction.
- supporting `weapon.stuck-support` · JK2SP × 1, JK3SP × 1 · `WP_Stick`. Save the contacted support when a placed charge or proximity mine attaches.
- new `weapon.ammo-definitions` · JK2SP × 7, JK3SP × 7 · `WPN_AltEnergyPerShot`, `WPN_AmmoLowCnt`, `WPN_EnergyPerShot`. WP_LoadWeaponParms parses ammunition capacity, low alerts and primary and alternate shot costs for later consumption.
- new `weapon.fire-definitions` · JK2SP × 10, JK3SP × 10 · `WPN_AltDamage`, `WPN_Damage`, `WPN_SplashRadius`. WP_ParseWeaponParms supplies direct and splash damage, range and fire cadence independently of weapon state execution.
- excluded · JK2SP × 1, JK3SP × 1 · `WPN_FuncSkip`. Explicitly skipped legacy configuration entry with no gameplay value.
- new `weapon.presentation-definitions` · JK2SP × 28, JK3SP × 28 · `WPN_AltChargeSnd`, `WPN_MissileLight`, `WP_ParseWeaponParms`. Parse weapon model, barrel, sound, effect and missile presentation fields through the named weapon and alternate-fire table.
- new `vehicle.walker-fire` · JK2SP × 3, JK3SP × 3 · `WP_ATSTMainFire`, `WP_ATSTSideAltFire`, `WP_ATSTSideFire`. FireWeapon dispatches the main AT-ST weapon and the side weapon primary or alternate shot.
- new `weapon.bot-laser` · JK2SP × 1, JK3SP × 1 · `WP_BotLaser`. FireWeapon selects the campaign bot laser path independently of ordinary player blaster selection.
- supporting `weapon.bowcaster` · JK2SP × 1, JK3SP × 1 · `WP_FireBowcaster`. Dispatch the bowcaster fire mode from FireWeapon.
- supporting `weapon.demp` · JK2SP × 1, JK3SP × 1 · `WP_FireDEMP2`. Dispatch primary or charged alternate DEMP fire from FireWeapon.
- supporting `weapon.disruptor` · JK2SP × 1, JK3SP × 1 · `WP_FireDisruptor`. Route the active disruptor shot mode to the applicable trace.
- supporting `weapon.repeater` · JK2SP × 1, JK3SP × 1 · `WP_FireRepeater`. Route repeater mode selection from FireWeapon.
- supporting `weapon.mine` · JK2SP × 2, JK3SP × 2 · `CreateLaserTrap`, `touchLaserTrap`. Install a laser trap and handle its contact callback for placed or authored mines.
- supporting `weapon.concussion-sp` · JK3SP × 2 · `WP_FireConcussion`, `WP_FireConcussionAlt`. FireWeapon dispatches the campaign concussion projectile and alternate trace separately.
- supporting `weapon.noghri` · JK3SP × 1 · `WP_FireNoghriStick`. FireWeapon dispatches the specialist Noghri weapon attack.
- new `weapon.shield-solidity` · JK2MP × 3, JK3MP × 3 · `ShieldGoNotSolid`, `ShieldGoSolid`, `ShieldTouch`. The deployed barrier reacts to contact and alternates solid and passable states after placement.
- new `weapon.shield-life` · JK2MP × 4, JK3MP × 4 · `ShieldDie`, `ShieldPain`, `ShieldRemove`, `ShieldThink`. Shield think, pain, death and removal resolve barrier lifetime and destruction after placement.
- new `weapon.eweb-fire` · JK3MP × 6 · `EWebFire`, `EWebUpdateBoneAngles`, `EWeb_SetBoneAnim`. EWebThink updates mounted aim, operator positioning and weapon discharge after deployment.
- new `weapon.eweb-damage` · JK3MP × 2 · `EWebDie`, `EWebPain`. Mounted damage and death callbacks release the user on destruction.
- new `weapon.sentry-target` · JK2MP × 3, JK3MP × 2 · `G_SetEnemy`, `SentryTouch`, `pas_adjust_enemy`. On contact or hostility changes, adjust the sentry target after deployment.
- new `weapon.turret-missile` · JK2MP × 1, JK3MP × 2, JK3SP × 1 · `WP_FireTurboLaserMissile`, `WP_FireTurretMissile`. Emit turret and turbo laser projectiles through their own weapon-specific launch paths.
- new `weapon.lob-solution` · JK2SP × 1, JK3MP × 1, JK3SP × 1 · `WP_LobFire`. Choose a ballistic launch path and check its clearance before accepting the lob.
- new `weapon.flechette-proximity` · JK2MP × 2, JK2SP × 3, JK3MP × 2, JK3SP × 3 · `WP_flechette_alt_blow`, `prox_mine_stick`, `prox_mine_think`. Attach a proximity mine and handle its delayed detonation separately from grenade launch.
- new `weapon.item-precache` · JK2MP × 3, JK3MP × 3 · `ClearRegisteredItems`, `RegisterItem`, `SaveRegisteredItems`. Register items and publish the set for client precaching independently from whether arena rules disable a pickup.
- new `weapon.emplaced-damage` · JK2MP × 2, JK2SP × 3, JK3MP × 2 · `emplaced_blow`, `emplaced_gun_die`, `emplaced_gun_pain`. Resolve stationary gun pain and destruction through its own callbacks.
- new `weapon.emplaced-fire` · JK2MP × 1, JK2SP × 1, JK3MP × 1, JK3SP × 1 · `WP_EmplacedFire`, `WP_FireEmplaced`. Fire the stationary blaster through its mounted weapon path.

## Retail-first scope review

### Scope weapon-ammo-definitions

**Load ammunition caps and shot costs** · `weapon.ammo-definitions`

JKX weapon reserve consumption needs authored costs and capacities independently of firing timing.

- **JK2SP** · applies · WPN_AltEnergyPerShot - WP_LoadWeaponParms parses ammunition capacity, low alerts and primary and alternate shot costs for later consumption. `game/g_weaponLoad.cpp:WPN_AltEnergyPerShot`, `game/g_weaponLoad.cpp:WPN_Ammo`, `game/g_weaponLoad.cpp:WPN_AmmoIcon`, `game/g_weaponLoad.cpp:WPN_AmmoLowCnt`, `game/g_weaponLoad.cpp:WPN_AmmoMax`, `game/g_weaponLoad.cpp:WPN_AmmoType`, `game/g_weaponLoad.cpp:WPN_EnergyPerShot`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · WPN_AltEnergyPerShot - WP_LoadWeaponParms parses ammunition capacity, low alerts and primary and alternate shot costs for later consumption. `game/g_weaponLoad.cpp:WPN_AltEnergyPerShot`, `game/g_weaponLoad.cpp:WPN_Ammo`, `game/g_weaponLoad.cpp:WPN_AmmoIcon`, `game/g_weaponLoad.cpp:WPN_AmmoLowCnt`, `game/g_weaponLoad.cpp:WPN_AmmoMax`, `game/g_weaponLoad.cpp:WPN_AmmoType`, `game/g_weaponLoad.cpp:WPN_EnergyPerShot`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-ammo-grant

**Grant ammunition within capacity** · `weapon.ammo-grant`

PickupArenaItem checks caps after the ammo class is known. weapon.pickup only covers class selection.

- **JK2SP** · applies · Add_Ammo - Add item quantity to the bounded ammunition pool used by the weapon. `game/g_items.cpp:Add_Ammo`, `game/g_items.cpp:Pickup_Ammo`
- **JK2MP** · applies · Add_Ammo - Add item quantity to the bounded ammunition pool used by the weapon. `game/g_items.c:Add_Ammo`, `game/g_items.c:Pickup_Ammo`
- **JK3SP** · applies · Add_Ammo - Add item quantity to the bounded ammunition pool used by the weapon. `game/g_items.cpp:Add_Ammo`, `game/g_items.cpp:Pickup_Ammo`
- **JK3MP** · applies · Add_Ammo - Add item quantity to the bounded ammunition pool used by the weapon. `game/g_items.c:Add_Ammo`, `game/g_items.c:Pickup_Ammo`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-armor-grant

**Apply armor pickup caps** · `weapon.armor-grant`

GiveToPlayer and PickupArenaItem grant resources. Absorbing later damage belongs to combat.shields.

- **JK2SP** · applies · ITM_AddArmor - Accept an armor item and restrict the resulting armor total to the pickup cap. `game/g_items.cpp:ITM_AddArmor`, `game/g_items.cpp:Pickup_Armor`
- **JK2MP** · applies · Pickup_Armor - Accept an armor item and restrict the resulting armor total to the pickup cap. `game/g_items.c:Pickup_Armor`
- **JK3SP** · applies · ITM_AddArmor - Accept an armor item and restrict the resulting armor total to the pickup cap. `game/g_items.cpp:ITM_AddArmor`, `game/g_items.cpp:Pickup_Armor`
- **JK3MP** · applies · Pickup_Armor - Accept an armor item and restrict the resulting armor total to the pickup cap. `game/g_items.c:Pickup_Armor`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-bacta

**Consume campaign bacta** · `weapon.bacta`

Campaign item use differs from multiplayer UseMedPack and from instant healing on touch.

- **JK2SP** · applies · Cmd_UseBacta_f - Campaign item use checks and consumes the carried healing item. `game/g_cmds.cpp:Cmd_UseBacta_f`, `game/g_items.cpp:ItemUse_Bacta`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · Cmd_UseBacta_f - Campaign item use checks and consumes the carried healing item. `game/g_cmds.cpp:Cmd_UseBacta_f`, `game/g_items.cpp:ItemUse_Bacta`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay), [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-bot-laser

**Dispatch the campaign bot laser** · `weapon.bot-laser`

BoltProjectile movement follows the NPC-specific choice of projectile.

- **JK2SP** · applies · WP_BotLaser - FireWeapon selects the campaign bot laser path independently of ordinary player blaster selection. `game/wp_bot_laser.cpp:WP_BotLaser`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · WP_BotLaser - FireWeapon selects the campaign bot laser path independently of ordinary player blaster selection. `game/wp_bot_laser.cpp:WP_BotLaser`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-campaign-binoculars

**Toggle campaign electrobinoculars** · `weapon.campaign-binoculars`

The campaign command uses its own inventory, separate from multiplayer UseBinoculars.

- **JK2SP** · applies · Cmd_UseElectrobinoculars_f - Enter or leave the active electrobinocular view from player input. `game/g_cmds.cpp:Cmd_UseElectrobinoculars_f`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · Cmd_UseElectrobinoculars_f - Enter or leave the active electrobinocular view from player input. `game/g_cmds.cpp:Cmd_UseElectrobinoculars_f`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope weapon-campaign-holdable-grant

**Count campaign holdables on pickup** · `weapon.campaign-holdable-grant`

GiveToPlayer changes inventory before cycling the current selection. MP holdable ownership is distinct.

- **JK2SP** · applies · G_InventorySelectable - Count the carried item and move the inventory selection when the old choice is invalid. `game/g_items.cpp:G_InventorySelectable`, `game/g_items.cpp:Pickup_Holdable`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · G_InventorySelectable - Count the carried item and move the inventory selection when the old choice is invalid. `game/g_items.cpp:G_InventorySelectable`, `game/g_items.cpp:Pickup_Holdable`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-campaign-sentry

**Request a campaign sentry deployment** · `weapon.campaign-sentry`

The player issues the request before the sentry NPC is initialized, separate from MP UseSentry.

- **JK2SP** · applies · Cmd_UseSentry_f - Admit the campaign sentry request before creating the deployable NPC. `game/g_cmds.cpp:Cmd_UseSentry_f`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · Cmd_UseSentry_f - Admit the campaign sentry request before creating the deployable NPC. `game/g_cmds.cpp:Cmd_UseSentry_f`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope weapon-cloak

**Toggle the multiplayer cloak** · `weapon.cloak`

ApplyImpulseCommand handles item requests. Cloak state differs from Force mind trick concealment.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · the Outcast weapon table lacks this Academy equipment or actor.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · ItemUse_UseCloak - Toggle the Academy cloaking device during ClientEvents. `game/g_items.c:ItemUse_UseCloak`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-detpack-damage

**Destroy a planted detpack on damage** · `weapon.detpack-damage`

DeployedCharge receives damage separately from a manual detonation request.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · DetPackDie - React to incoming damage and destroy the planted pack through its own callback. `game/g_weapon.c:DetPackDie`, `game/g_weapon.c:DetPackPain`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · DetPackDie - React to incoming damage and destroy the planted pack through its own callback. `game/g_weapon.c:DetPackDie`, `game/g_weapon.c:DetPackPain`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-detpack-rebound

**Rebound from a rejected detpack attachment** · `weapon.detpack-rebound`

This velocity change occurs before a charge sticks. Support motion applies later.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · VectorNPos - charge_stick scales velocity components on a rejected attachment to a non-stickable entity. `game/g_weapon.c:VectorNPos`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · VectorNPos - charge_stick scales velocity components on a rejected attachment to a non-stickable entity. `game/g_weapon.c:VectorNPos`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-dispenser

**Spawn temporary dispenser supplies** · `weapon.dispenser`

An item world spawn and timed cleanup differ from granting supplies directly to a teammate.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · the Outcast weapon table lacks this Academy equipment or actor.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · G_PrecacheDispensers - Spawn temporary supplies from the selected dispenser and expire them on the tossed-item deadline. `game/g_items.c:G_PrecacheDispensers`, `game/g_items.c:G_SpecialSpawnItem`, `game/g_items.c:ItemUse_UseDisp`, `game/g_items.c:SpecialItemThink`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-droid-melee

**Apply droid melee timing** · `weapon.droid-melee`

WeaponMelee executes contact after actor-specific delay and class checks.

- **JK2SP** · applies · PM_DroidMelee - Distinguish droid melee classes when applying weapon delay and melee modifiers. `game/bg_pmove.cpp:PM_DroidMelee`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · PM_DroidMelee - Distinguish droid melee classes when applying weapon delay and melee modifiers. `game/bg_pmove.cpp:PM_DroidMelee`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope weapon-emplaced-damage

**Damage or destroy an emplaced gun** · `weapon.emplaced-damage`

jkxEmplaced::Damage handles stationary gun damage. E-Web operator release is separately scoped.

- **JK2SP** · applies · emplaced_blow - Resolve stationary gun pain and destruction through its own callbacks. `game/g_weapon.cpp:emplaced_blow`, `game/g_weapon.cpp:emplaced_gun_die`, `game/g_weapon.cpp:emplaced_gun_pain`
- **JK2MP** · applies · emplaced_gun_die - Resolve stationary gun pain and destruction through its own callbacks. `game/g_weapon.c:emplaced_gun_die`, `game/g_weapon.c:emplaced_gun_pain`
- **JK3SP** · uncertain · See world.emplacement-damage for the Academy campaign callbacks joined here.
- **JK3MP** · applies · emplaced_gun_die - Resolve stationary gun pain and destruction through its own callbacks. `game/g_weapon.c:emplaced_gun_die`, `game/g_weapon.c:emplaced_gun_pain`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-emplaced-fire

**Fire a stationary gun** · `weapon.emplaced-fire`

WeaponEmplaced handles a mounted trigger separately from the driver transfer or mobile mount shot.

- **JK2SP** · applies · WP_EmplacedFire - Fire the stationary blaster through its mounted weapon path. `game/wp_emplaced_gun.cpp:WP_EmplacedFire`
- **JK2MP** · applies · WP_FireEmplaced - Fire the stationary blaster through its mounted weapon path. `game/g_weapon.c:WP_FireEmplaced`
- **JK3SP** · applies · WP_EmplacedFire - Fire the stationary blaster through its mounted weapon path. `game/wp_emplaced_gun.cpp:WP_EmplacedFire`
- **JK3MP** · applies · WP_FireEmplaced - Fire the stationary blaster through its mounted weapon path. `game/g_weapon.c:WP_FireEmplaced`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-eweb-damage

**Respond to E-Web pain and destruction** · `weapon.eweb-damage`

E-Web operator release on destruction needs both Academy campaign and multiplayer callbacks, separate from ordinary emplaced guns.

- **JK2SP** · excluded · the Outcast weapon table lacks this Academy equipment or actor.
- **JK2MP** · excluded · the Outcast weapon table lacks this Academy equipment or actor.
- **JK3SP** · applies · g_emplaced.cpp installs eweb_pain and eweb_die on the deployable gun. `game/g_emplaced.cpp:eweb_die`, `game/g_emplaced.cpp:eweb_pain`
- **JK3MP** · applies · EWebDie - Mounted damage and death callbacks release the user on destruction. `game/g_items.c:EWebDie`, `game/g_items.c:EWebPain`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment), [retail first entities](jkx-world-source-inventory.md#retail-first-entities).

### Scope weapon-eweb-fire

**Aim and fire a deployed E-Web** · `weapon.eweb-fire`

The weapon update follows successful placement and maintains user positioning and aim.

- **JK2SP** · excluded · the Outcast weapon table lacks this Academy equipment or actor.
- **JK2MP** · excluded · the Outcast weapon table lacks this Academy equipment or actor.
- **JK3SP** · applies · g_emplaced positions the E-Web operator with EWebPositionUser and maintains aiming via the mounted path. `game/g_emplaced.cpp:EWebPositionUser`
- **JK3MP** · applies · EWebFire - EWebThink updates mounted aim, operator positioning and weapon discharge after deployment. `game/g_items.c:EWebFire`, `game/g_items.c:EWebPositionUser`, `game/g_items.c:EWebThink`, `game/g_items.c:EWebUpdateBoneAngles`, `game/g_items.c:EWeb_SetBoneAngles`, `game/g_items.c:EWeb_SetBoneAnim`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-explosive-destruction

**Detonate damaged explosives** · `weapon.explosive-destruction`

Projectile destruction initiates a blast before combat.radius computes exposure and falloff.

- **JK2SP** · applies · WP_ExplosiveDie - Handle destruction of an explosive entity before applying its blast. `game/g_weapon.cpp:WP_ExplosiveDie`, `game/wp_thermal.cpp:thermal_die`
- **JK2MP** · applies · WP_ExplosiveDie delegates to laserTrapExplode before blast evaluation. `game/g_weapon.c:WP_ExplosiveDie`
- **JK3SP** · applies · WP_ExplosiveDie - Handle destruction of an explosive entity before applying its blast. `game/g_weapon.cpp:WP_ExplosiveDie`, `game/wp_thermal.cpp:thermal_die`
- **JK3MP** · applies · WP_ExplosiveDie delegates to laserTrapExplode. Destruction triggers the explosion outside timed activation. `game/g_weapon.c:WP_ExplosiveDie`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-fire-definitions

**Load firing and damage profiles** · `weapon.fire-definitions`

WeaponFire consumes shot settings. Per-mode timing, direct and splash damage need separate source validation.

- **JK2SP** · applies · WPN_AltDamage - WP_ParseWeaponParms supplies direct and splash damage, range and fire cadence independently of weapon state execution. `game/g_weaponLoad.cpp:WPN_AltDamage`, `game/g_weaponLoad.cpp:WPN_AltFireTime`, `game/g_weaponLoad.cpp:WPN_AltRange`, `game/g_weaponLoad.cpp:WPN_AltSplashDamage`, `game/g_weaponLoad.cpp:WPN_AltSplashRadius`, `game/g_weaponLoad.cpp:WPN_Damage`, `game/g_weaponLoad.cpp:WPN_FireTime`, `game/g_weaponLoad.cpp:WPN_Range`, `game/g_weaponLoad.cpp:WPN_SplashDamage`, `game/g_weaponLoad.cpp:WPN_SplashRadius`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · WPN_AltDamage - WP_ParseWeaponParms supplies direct and splash damage, range and fire cadence independently of weapon state execution. `game/g_weaponLoad.cpp:WPN_AltDamage`, `game/g_weaponLoad.cpp:WPN_AltFireTime`, `game/g_weaponLoad.cpp:WPN_AltRange`, `game/g_weaponLoad.cpp:WPN_AltSplashDamage`, `game/g_weaponLoad.cpp:WPN_AltSplashRadius`, `game/g_weaponLoad.cpp:WPN_Damage`, `game/g_weaponLoad.cpp:WPN_FireTime`, `game/g_weaponLoad.cpp:WPN_Range`, `game/g_weaponLoad.cpp:WPN_SplashDamage`, `game/g_weaponLoad.cpp:WPN_SplashRadius`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-flechette-proximity

**Resolve flechette charge proximity and explosion** · `weapon.flechette-proximity`

WeaponFlechette launches charges before their stick, proximity and explosion callbacks.

- **JK2SP** · applies · WP_flechette_alt_blow - Attach a proximity mine and handle its delayed detonation separately from grenade launch. `game/wp_flechette.cpp:WP_flechette_alt_blow`, `game/wp_flechette.cpp:prox_mine_stick`, `game/wp_flechette.cpp:prox_mine_think`
- **JK2MP** · applies · WP_flechette_alt_blow - Attach a proximity mine and handle its delayed detonation separately from grenade launch. `game/g_weapon.c:WP_flechette_alt_blow`, `game/g_weapon.c:prox_mine_think`
- **JK3SP** · applies · WP_flechette_alt_blow - Attach a proximity mine and handle its delayed detonation separately from grenade launch. `game/wp_flechette.cpp:WP_flechette_alt_blow`, `game/wp_flechette.cpp:prox_mine_stick`, `game/wp_flechette.cpp:prox_mine_think`
- **JK3MP** · applies · WP_flechette_alt_blow - Attach a proximity mine and handle its delayed detonation separately from grenade launch. `game/g_weapon.c:WP_flechette_alt_blow`, `game/g_weapon.c:prox_mine_think`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-health-grant

**Apply instant health pickup limits** · `weapon.health-grant`

GiveToPlayer and PickupArenaItem grant immediate health. Carried medical item use is a separate interaction.

- **JK2SP** · applies · ITM_AddHealth - Apply instantaneous pickup healing subject to item type and health cap. `game/g_items.cpp:ITM_AddHealth`, `game/g_items.cpp:Pickup_Health`
- **JK2MP** · applies · Pickup_Health - Apply instantaneous pickup healing subject to item type and health cap. `game/g_items.c:Pickup_Health`
- **JK3SP** · applies · ITM_AddHealth - Apply instantaneous pickup healing subject to item type and health cap. `game/g_items.cpp:ITM_AddHealth`, `game/g_items.cpp:Pickup_Health`
- **JK3MP** · applies · Pickup_Health - Apply instantaneous pickup healing subject to item type and health cap. `game/g_items.c:Pickup_Health`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-immediate-fire

**Dispatch immediate server fire events** · `weapon.immediate-fire`

Ordinary predicted fire does not establish the direct event bypass in server movement.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · ClientEvents dispatches predictable primary and alternate fire. No vehicle PM_Weapon shortcut invokes G_CheapWeaponFire directly on the server.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · G_CheapWeaponFire - PM_Weapon forwards a fire event to immediate server weapon execution where the ordinary event path is bypassed. `game/g_active.c:G_CheapWeaponFire`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope weapon-item-definitions

**Resolve item definitions by class or tag** · `weapon.item-definitions`

ArsenalPickupPolicy grants an identified item. Source table lookup determines which definition enters that path.

- **JK2SP** · applies · FindItem and FindItemForWeapon resolve a campaign item for grants. `game/bg_misc.cpp:FindItem`, `game/bg_misc.cpp:FindItemForInventory`, `game/bg_misc.cpp:FindItemForWeapon`, `game/g_itemLoad.cpp:IT_ClassName`, `game/g_itemLoad.cpp:IT_Count`, `game/g_itemLoad.cpp:IT_Icon`, `game/g_itemLoad.cpp:IT_LoadItemParms`, `game/g_itemLoad.cpp:IT_Max`, `game/g_itemLoad.cpp:IT_Min`, `game/g_itemLoad.cpp:IT_Name`, `game/g_itemLoad.cpp:IT_ParseParms`, `game/g_itemLoad.cpp:IT_ParseWeaponParms`, `game/g_itemLoad.cpp:IT_PickupSound`, `game/g_itemLoad.cpp:IT_SetDefaults`, `game/g_itemLoad.cpp:IT_Tag`, `game/g_itemLoad.cpp:IT_Type`, `game/g_itemLoad.cpp:IT_WorldModel`, `game/g_items.cpp:ClearRegisteredItems`, `game/g_items.cpp:RegisterItem`, `game/g_items.cpp:SaveRegisteredItems`
- **JK2MP** · applies · BG_FindItemForWeapon and BG_FindItemForPowerup select shared multiplayer definitions. `game/bg_misc.c:BG_FindItem`, `game/bg_misc.c:BG_FindItemForHoldable`, `game/bg_misc.c:BG_FindItemForPowerup`, `game/bg_misc.c:BG_FindItemForWeapon`, `game/bg_misc.c:BG_GetItemIndexByTag`
- **JK3SP** · applies · IT_LoadItemParms supplies descriptor defaults before item lookup and registration. `game/bg_misc.cpp:FindItem`, `game/bg_misc.cpp:FindItemForInventory`, `game/bg_misc.cpp:FindItemForWeapon`, `game/g_itemLoad.cpp:IT_ClassName`, `game/g_itemLoad.cpp:IT_Count`, `game/g_itemLoad.cpp:IT_Icon`, `game/g_itemLoad.cpp:IT_LoadItemParms`, `game/g_itemLoad.cpp:IT_Max`, `game/g_itemLoad.cpp:IT_Min`, `game/g_itemLoad.cpp:IT_Name`, `game/g_itemLoad.cpp:IT_ParseParms`, `game/g_itemLoad.cpp:IT_ParseWeaponParms`, `game/g_itemLoad.cpp:IT_PickupSound`, `game/g_itemLoad.cpp:IT_SetDefaults`, `game/g_itemLoad.cpp:IT_Tag`, `game/g_itemLoad.cpp:IT_Type`, `game/g_itemLoad.cpp:IT_WorldModel`, `game/g_items.cpp:ClearRegisteredItems`, `game/g_items.cpp:RegisterItem`, `game/g_items.cpp:SaveRegisteredItems`
- **JK3MP** · applies · BG_FindItemForHoldable and BG_FindItemForWeapon resolve tags in shared item tables. `game/bg_misc.c:BG_FindItem`, `game/bg_misc.c:BG_FindItemForAmmo`, `game/bg_misc.c:BG_FindItemForHoldable`, `game/bg_misc.c:BG_FindItemForPowerup`, `game/bg_misc.c:BG_FindItemForWeapon`, `game/bg_misc.c:BG_GetItemIndexByTag`

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-item-precache

**Precache the server item set** · `weapon.item-precache`

Arena item filtering does not determine the published set of required models and media.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · ClearRegisteredItems - Register items and publish the set for client precaching independently from whether arena rules disable a pickup. `game/g_items.c:ClearRegisteredItems`, `game/g_items.c:RegisterItem`, `game/g_items.c:SaveRegisteredItems`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · ClearRegisteredItems - Register items and publish the set for client precaching independently from whether arena rules disable a pickup. `game/g_items.c:ClearRegisteredItems`, `game/g_items.c:RegisterItem`, `game/g_items.c:SaveRegisteredItems`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-lob-solution

**Select a clear ballistic arc** · `weapon.lob-solution`

Projectile execution follows NPC launch planning. An ordinary muzzle trace checks only initial clearance.

- **JK2SP** · applies · WP_LobFire - Choose a ballistic launch path and check its clearance before accepting the lob. `game/wp_thermal.cpp:WP_LobFire`
- **JK2MP** · excluded · Thermal launch uses charge and gravity. It does not iterate candidate velocities and collision sweeps to choose an unobstructed ballistic arc.
- **JK3SP** · applies · WP_LobFire - Choose a ballistic launch path and check its clearance before accepting the lob. `game/wp_thermal.cpp:WP_LobFire`
- **JK3MP** · applies · WP_LobFire - Choose a ballistic launch path and check its clearance before accepting the lob. `game/g_weapon.c:WP_LobFire`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-missile-speed

**Choose missile speed for target leading** · `weapon.missile-speed`

AI lead must distinguish SP weapon speed tables from the Academy MP fixed 500 result.

- **JK2SP** · excluded · Individual weapon launchers select velocities. The campaign has no WP_SpeedOfMissileForWeapon lookup feeding a common target-leading decision.
- **JK2MP** · applies · BotWeaponCanLead chooses a per-weapon lead factor consumed by BotAimLeading. This substitutes empirical factors for a projectile-speed lookup. `game/ai_main.c:BotAimLeading`
- **JK3SP** · applies · AI_Jedi consults WP_SpeedOfMissileForWeapon using the primary or alternate weaponSpeed cell. `game/g_weapon.cpp:WP_SpeedOfMissileForWeapon`
- **JK3MP** · applies · NPC_AI_Jedi requests WP_SpeedOfMissileForWeapon which returns 500 for every weapon. `game/g_weapon.c:WP_SpeedOfMissileForWeapon`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-mp-concussion

**Fire the multiplayer concussion weapon** · `weapon.mp-concussion`

The campaign concussion path cannot establish MP alternate hitscan or impact rules.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · excluded · the Outcast weapon table lacks this Academy equipment or actor.
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · WP_FireConcussion - Dispatch Academy concussion primary projectile or alternate trace and resolve mode-specific impact. `game/g_weapon.c:WP_FireConcussion`, `game/g_weapon.c:WP_FireConcussionAlt`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-outcast-seeker

**Deploy an Outcast campaign seeker** · `weapon.outcast-seeker`

Spawn clearance belongs to the Outcast command. weapon.seeker-sp currently scopes only Academy.

- **JK2SP** · applies · Cmd_UseSeeker_f - Choose a viable spawn point before deploying the personal seeker. `game/g_cmds.cpp:Cmd_UseSeeker_f`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · excluded · the Academy seeker command is apart scoped by weapon.seeker-sp.
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay).

### Scope weapon-pickup-respawn

**Respawn or activate map pickups** · `weapon.pickup-respawn`

ArsenalPickup handles collection before any map activation or respawn delay.

- **JK2SP** · applies · RespawnItem is empty. Use_Item can trigger pickup or reveal a hidden item and item_spawn_use schedules initial placement. `game/g_items.cpp:RespawnItem`, `game/g_items.cpp:Use_Item`, `game/g_items.cpp:item_spawn_use`
- **JK2MP** · applies · Use_Item invokes RespawnItem to restore a pickup, with adjustRespawnTime handling timing. `game/g_items.c:RespawnItem`, `game/g_items.c:Use_Item`, `game/g_items.c:adjustRespawnTime`
- **JK3SP** · applies · RespawnItem is empty. Use_Item can trigger pickup or reveal a hidden item and item_spawn_use schedules initial placement. Academy also tests overlap for ITMSF_USEPICKUP. `game/g_items.cpp:RespawnItem`, `game/g_items.cpp:Use_Item`, `game/g_items.cpp:item_spawn_use`
- **JK3MP** · applies · Use_Item invokes RespawnItem to restore a pickup, with adjustRespawnTime handling timing. `game/g_items.c:RespawnItem`, `game/g_items.c:Use_Item`, `game/g_items.c:adjustRespawnTime`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-pickup-touch

**Admit pickup contact and dispatch the grant** · `weapon.pickup-touch`

GiveToPlayer and PickupArenaItem depend on touch eligibility. Grant amount and subsequent respawn remain distinct.

- **JK2SP** · applies · CG_TouchItem - Gate client-side pickup through distance and item eligibility before reporting the predicted event. `cgame/cg_predict.cpp:CG_TouchItem`, `game/bg_misc.cpp:BG_CanItemBeGrabbed`, `game/bg_misc.cpp:BG_PlayerTouchesItem`, `game/g_items.cpp:FinishSpawningItem`, `game/g_items.cpp:Touch_Item`
- **JK2MP** · applies · Touch_Item - Check touch eligibility, dispatch by item type and hide, remove or reschedule only after successful pickup. `game/g_items.c:Touch_Item`
- **JK3SP** · applies · CG_TouchItem - Gate client-side pickup through distance and item eligibility before reporting the predicted event. `cgame/cg_predict.cpp:CG_TouchItem`, `game/bg_misc.cpp:BG_CanItemBeGrabbed`, `game/bg_misc.cpp:BG_PlayerTouchesItem`, `game/g_items.cpp:FinishSpawningItem`, `game/g_items.cpp:Touch_Item`
- **JK3MP** · applies · Touch_Item - Check touch eligibility, dispatch by item type and hide, remove or reschedule only after successful pickup. `game/g_items.c:Touch_Item`

Discovery evidence in [retail first netplay](jkx-network-source-inventory.md#retail-first-netplay), [retail first motion](jkx-player-source-inventory.md#retail-first-motion), [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-powerup-expiry

**Extend a timed powerup on collection** · `weapon.powerup-expiry`

A successful pickup affects a running expiry separately from map item respawn.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · Pickup_Powerup - Extend the timed powerup from the current or existing expiry on successful pickup. `game/g_items.c:Pickup_Powerup`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · Pickup_Powerup - Extend the timed powerup from the current or existing expiry on successful pickup. `game/g_items.c:Pickup_Powerup`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-presentation-definitions

**Load weapon presentation bindings** · `weapon.presentation-definitions`

WeaponPresentation consumes declarations. Asset selection is upstream of firing effects.

- **JK2SP** · applies · WPN_AltChargeSnd - Parse weapon model, barrel, sound, effect and missile presentation fields through the named weapon and alternate-fire table. `game/g_weaponLoad.cpp:WPN_AltChargeSnd`, `game/g_weaponLoad.cpp:WPN_AltFiringSnd`, `game/g_weaponLoad.cpp:WPN_AltFuncName`, `game/g_weaponLoad.cpp:WPN_AltMissileHitSound`, `game/g_weaponLoad.cpp:WPN_AltMissileLight`, `game/g_weaponLoad.cpp:WPN_AltMissileLightColor`, `game/g_weaponLoad.cpp:WPN_AltMissileName`, `game/g_weaponLoad.cpp:WPN_AltMissileSound`, `game/g_weaponLoad.cpp:WPN_AltMuzzleEffect`, `game/g_weaponLoad.cpp:WPN_BarrelCount`, `game/g_weaponLoad.cpp:WPN_ChargeSnd`, `game/g_weaponLoad.cpp:WPN_FiringSnd`, `game/g_weaponLoad.cpp:WPN_FuncName`, `game/g_weaponLoad.cpp:WPN_MissileHitSound`, `game/g_weaponLoad.cpp:WPN_MissileLight`, `game/g_weaponLoad.cpp:WPN_MissileLightColor`, `game/g_weaponLoad.cpp:WPN_MissileName`, `game/g_weaponLoad.cpp:WPN_MissileSound`, `game/g_weaponLoad.cpp:WPN_MuzzleEffect`, `game/g_weaponLoad.cpp:WPN_SelectSnd`, `game/g_weaponLoad.cpp:WPN_StopSnd`, `game/g_weaponLoad.cpp:WPN_WeaponClass`, `game/g_weaponLoad.cpp:WPN_WeaponIcon`, `game/g_weaponLoad.cpp:WPN_WeaponModel`, `game/g_weaponLoad.cpp:WPN_WeaponType`, `game/g_weaponLoad.cpp:WP_LoadWeaponParms`, `game/g_weaponLoad.cpp:WP_ParseParms`, `game/g_weaponLoad.cpp:WP_ParseWeaponParms`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · WPN_AltChargeSnd - Parse weapon model, barrel, sound, effect and missile presentation fields through the named weapon and alternate-fire table. `game/g_weaponLoad.cpp:WPN_AltChargeSnd`, `game/g_weaponLoad.cpp:WPN_AltFiringSnd`, `game/g_weaponLoad.cpp:WPN_AltFuncName`, `game/g_weaponLoad.cpp:WPN_AltMissileHitSound`, `game/g_weaponLoad.cpp:WPN_AltMissileLight`, `game/g_weaponLoad.cpp:WPN_AltMissileLightColor`, `game/g_weaponLoad.cpp:WPN_AltMissileName`, `game/g_weaponLoad.cpp:WPN_AltMissileSound`, `game/g_weaponLoad.cpp:WPN_AltMuzzleEffect`, `game/g_weaponLoad.cpp:WPN_BarrelCount`, `game/g_weaponLoad.cpp:WPN_ChargeSnd`, `game/g_weaponLoad.cpp:WPN_FiringSnd`, `game/g_weaponLoad.cpp:WPN_FuncName`, `game/g_weaponLoad.cpp:WPN_MissileHitSound`, `game/g_weaponLoad.cpp:WPN_MissileLight`, `game/g_weaponLoad.cpp:WPN_MissileLightColor`, `game/g_weaponLoad.cpp:WPN_MissileName`, `game/g_weaponLoad.cpp:WPN_MissileSound`, `game/g_weaponLoad.cpp:WPN_MuzzleEffect`, `game/g_weaponLoad.cpp:WPN_SelectSnd`, `game/g_weaponLoad.cpp:WPN_StopSnd`, `game/g_weaponLoad.cpp:WPN_WeaponClass`, `game/g_weaponLoad.cpp:WPN_WeaponIcon`, `game/g_weaponLoad.cpp:WPN_WeaponModel`, `game/g_weaponLoad.cpp:WPN_WeaponType`, `game/g_weaponLoad.cpp:WP_LoadWeaponParms`, `game/g_weaponLoad.cpp:WP_ParseParms`, `game/g_weaponLoad.cpp:WP_ParseWeaponParms`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-rocket-interception

**Explode an intercepted rocket** · `weapon.rocket-interception`

A damage callback can terminate a guided missile before arrival. weapon.rocket concerns target acquisition and launch.

- **JK2SP** · excluded · WP_FireRocket configures direct and splash damage on collision without making the rocket a damageable target with a RocketDie callback.
- **JK2MP** · excluded · WP_FireRocket configures direct and splash damage on collision without making the rocket a damageable target with a RocketDie callback.
- **JK3SP** · excluded · WP_FireRocket configures direct and splash damage on collision without making the rocket a damageable target with a RocketDie callback.
- **JK3MP** · applies · RocketDie - Handle destruction of a damageable rocket before ordinary impact. `game/g_weapon.c:RocketDie`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-sentry-expiry

**Expire a deployed sentry** · `weapon.sentry-expiry`

SentryRemoved clears deployed state. Timed cleanup occurs after placement and targeting.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · sentryExpire - Expire the deployed unit and free its turret state. `game/g_items.c:sentryExpire`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · sentryExpire - Expire the deployed unit and free its turret state. `game/g_items.c:sentryExpire`, `game/g_items.c:turret_free`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-sentry-target

**Retarget an active sentry** · `weapon.sentry-target`

UseSentry creates the deployable before enemy retention checks. The registered contact callback does nothing.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · pas_adjust_enemy tests whether to retain the target. SentryTouch immediately returns and cannot select a target. `game/g_items.c:G_SetEnemy`, `game/g_items.c:SentryTouch`, `game/g_items.c:pas_adjust_enemy`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · pas_adjust_enemy tests whether to retain the target. SentryTouch immediately returns and cannot select a target. `game/g_items.c:SentryTouch`, `game/g_items.c:pas_adjust_enemy`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-shield-life

**Resolve portable barrier damage and expiry** · `weapon.shield-life`

Barrier placement is a distinct earlier action. Damage and time can independently remove an active shield.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · ShieldDie - Shield think, pain, death and removal resolve barrier lifetime and destruction after placement. `game/g_items.c:ShieldDie`, `game/g_items.c:ShieldPain`, `game/g_items.c:ShieldRemove`, `game/g_items.c:ShieldThink`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · ShieldDie - Shield think, pain, death and removal resolve barrier lifetime and destruction after placement. `game/g_items.c:ShieldDie`, `game/g_items.c:ShieldPain`, `game/g_items.c:ShieldRemove`, `game/g_items.c:ShieldThink`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-shield-solidity

**Change shield solidity for passage** · `weapon.shield-solidity`

Portable shield placement does not determine temporary passage and restoration.

- **JK2SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK2MP** · applies · ShieldGoNotSolid - The deployed barrier reacts to contact and alternates solid and passable states after placement. `game/g_items.c:ShieldGoNotSolid`, `game/g_items.c:ShieldGoSolid`, `game/g_items.c:ShieldTouch`
- **JK3SP** · excluded · campaign actions use local actors and inventory outside the multiplayer command contract.
- **JK3MP** · applies · ShieldGoNotSolid - The deployed barrier reacts to contact and alternates solid and passable states after placement. `game/g_items.c:ShieldGoNotSolid`, `game/g_items.c:ShieldGoSolid`, `game/g_items.c:ShieldTouch`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-slot-eligibility

**Filter direct and cycling weapon requests** · `weapon.slot-eligibility`

UpdateWeapon consumes selection. The player can reject a slot before lowering the current weapon.

- **JK2SP** · applies · CG_NextWeapon_f - Filter unavailable slots and honor equipped, followed or mounted restrictions in direct and cycling commands. `cgame/cg_weapons.cpp:CG_NextWeapon_f`, `cgame/cg_weapons.cpp:CG_PrevWeapon_f`, `cgame/cg_weapons.cpp:CG_WeaponCheck`, `cgame/cg_weapons.cpp:CG_WeaponSelectable`, `cgame/cg_weapons.cpp:CG_Weapon_f`
- **JK2MP** · applies · CG_NextWeapon_f - Filter unavailable slots and honor equipped, followed or mounted restrictions in direct and cycling commands. `cgame/cg_weapons.c:CG_NextWeapon_f`, `cgame/cg_weapons.c:CG_PrevWeapon_f`, `cgame/cg_weapons.c:CG_WeaponCheck`, `cgame/cg_weapons.c:CG_WeaponSelectable`, `cgame/cg_weapons.c:CG_Weapon_f`
- **JK3SP** · applies · CG_WeaponCheck - Filter unavailable slots and honor equipped, followed or mounted restrictions in direct and cycling commands. `cgame/cg_weapons.cpp:CG_WeaponCheck`, `cgame/cg_weapons.cpp:CG_WeaponSelectable`, `cgame/cg_weapons.cpp:CG_Weapon_f`
- **JK3MP** · applies · CG_NextWeapon_f - Filter unavailable slots and honor equipped, followed or mounted restrictions in direct and cycling commands. `cgame/cg_weapons.c:CG_NextWeapon_f`, `cgame/cg_weapons.c:CG_PrevWeapon_f`, `cgame/cg_weapons.c:CG_WeaponCheck`, `cgame/cg_weapons.c:CG_WeaponClean_f`, `cgame/cg_weapons.c:CG_WeaponSelectable`, `cgame/cg_weapons.c:CG_Weapon_f`

Discovery evidence in [retail first presentation](jkx-presentation-source-inventory.md#retail-first-presentation).

### Scope weapon-sp-charge

**Consume ammunition at campaign charge thresholds** · `weapon.sp-charge`

MP HoldCharge uses its own prediction state. Campaign charging requires a separate cost schedule.

- **JK2SP** · applies · PM_DoChargingAmmoUsage - PM_Weapon deducts campaign ammunition as the charged shot crosses weapon-specific thresholds. `game/bg_pmove.cpp:PM_DoChargingAmmoUsage`
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · PM_DoChargingAmmoUsage - PM_Weapon deducts campaign ammunition as the charged shot crosses weapon-specific thresholds. `game/bg_pmove.cpp:PM_DoChargingAmmoUsage`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

### Scope weapon-thermal-drop

**Release a held thermal as a dropped projectile** · `weapon.thermal-drop`

ThermalProjectile lifetime begins after selecting the dropped launch path.

- **JK2SP** · applies · WP_DropThermal - Release a thermal with the dropped-projectile rules. `game/wp_thermal.cpp:WP_DropThermal`
- **JK2MP** · applies · WP_DropThermal - Release a thermal with the dropped-projectile rules. `game/g_weapon.c:WP_DropThermal`
- **JK3SP** · applies · WP_DropThermal - Release a thermal with the dropped-projectile rules. `game/wp_thermal.cpp:WP_DropThermal`
- **JK3MP** · applies · WP_DropThermal - Release a thermal with the dropped-projectile rules. `game/g_weapon.c:WP_DropThermal`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-turret-missile

**Launch turret and turbo laser bolts** · `weapon.turret-missile`

BoltProjectile provides travel. Turret ownership, speed and damage differ from player blaster selection.

- **JK2SP** · applies · turret_fire builds a linear WP_BLASTER bolt while panel_turret_shoot calls CreateMissile with the panel speed and sets WP_EMPLACED_GUN. `game/g_turret.cpp:turret_fire`, `game/g_turret.cpp:panel_turret_shoot`
- **JK2MP** · applies · WP_FireTurretMissile - Emit turret and turbo laser projectiles through their own weapon-specific launch paths. `game/g_weapon.c:WP_FireTurretMissile`
- **JK3SP** · applies · WP_FireTurboLaserMissile - Emit turret and turbo laser projectiles through their own weapon-specific launch paths. `game/wp_emplaced_gun.cpp:WP_FireTurboLaserMissile`
- **JK3MP** · applies · WP_FireTurboLaserMissile - Emit turret and turbo laser projectiles through their own weapon-specific launch paths. `game/g_weapon.c:WP_FireTurboLaserMissile`, `game/g_weapon.c:WP_FireTurretMissile`

Discovery evidence in [retail first equipment](jkx-weapon-source-inventory.md#retail-first-equipment).

### Scope weapon-wampa-timing

**Apply Wampa weapon timing** · `weapon.wampa-timing`

Wampa AI selects an attack before its movement-layer weapon timer executes.

- **JK2SP** · excluded · the Outcast weapon table lacks this Academy equipment or actor.
- **JK2MP** · excluded · multiplayer uses a separate command and inventory path from SP.
- **JK3SP** · applies · PM_WeaponWampa - PM_Weapon dispatches Wampa-specific weapon timing. `game/bg_pmove.cpp:PM_WeaponWampa`
- **JK3MP** · excluded · multiplayer uses a separate command and inventory path from SP.

Discovery evidence in [retail first motion](jkx-player-source-inventory.md#retail-first-motion).

## Retail-first implementation review

Source comparison against `3f31f11e2`. Each block names the primary implementation under review. The linked scope lists the retail functions and variant exclusions. A primary owner does not establish a one-to-one binding for every helper. Runtime tests and unconfirmed axes remain separate.

### Implementation weapon-ammo-definitions

[Load ammunition caps and shot costs](#scope-weapon-ammo-definitions)

- **JK2SP** · implemented · `weapon.ammo-definitions.sp.owner1` · `src/game/jkx/weapon/WeaponFire.cpp:jkxWeaponFire::Profile`. [Reserve bindings](#a0-campaign-reserve-bindings) cover class and actor limits, warning thresholds, costs and the ammo icon import.
- **JK3SP** · implemented · `weapon.ammo-definitions.sp.owner1` · `src/game/jkx/weapon/WeaponFire.cpp:jkxWeaponFire::Profile`. [Reserve bindings](#a0-campaign-reserve-bindings) cover class and actor limits, warning thresholds, costs and the ammo icon import.

### Implementation weapon-ammo-grant

[Grant ammunition within capacity](#scope-weapon-ammo-grant)

- **JK2SP, JK3SP** · partial · `weapon.ammo-grant.sp.owner1` · `src/game/jkx/weapon/ArsenalPickup.cpp:jkxArsenalPickup::GiveToPlayer`. GiveToPlayer runs PlanArsenalPickup against owned slots and reserves, granting deployable weapons with ammo but only replenishing rockets. See [campaign supplies and activation](#a1-campaign-supplies-and-activation).
- **JK2MP, JK3MP** · partial · `weapon.ammo-grant.mp.owner2` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::PickupArenaItem`. See [arena shields and ammunition](#a1-arena-shields-and-ammunition).

### Implementation weapon-armor-grant

[Apply armor pickup caps](#scope-weapon-armor-grant)

- **JK2SP, JK3SP** · implemented · `weapon.armor-grant.sp.owner1` · `src/game/Player.cpp:idPlayer::Give`. See [campaign supplies and activation](#a1-campaign-supplies-and-activation).
- **JK2MP, JK3MP** · implemented · `weapon.armor-grant.mp.owner2` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::PickupArenaItem`. See [arena shields and ammunition](#a1-arena-shields-and-ammunition).

### Implementation weapon-bacta

[Consume campaign bacta](#scope-weapon-bacta)

- **JK2SP, JK3SP** · partial · `weapon.bacta.sp.owner1` · `src/game/gamesys/SysCmds.cpp:Cmd_UseBacta_f`. use_bacta rejects dead or cinematic players, consumes an inv_bacta item only after a successful 25-health grant and plays a healing sample. Full restriction parity unverified.

### Implementation weapon-bot-laser

[Dispatch the campaign bot laser](#scope-weapon-bot-laser)

- **JK2SP, JK3SP** · missing. NPC_spawn assigns WP_BOT_LASER to remote, probe, seeker and Mark droids. WeaponIdentity and NPC_Weapon omit its FireWeapon dispatch. FireBlaster on the Outcast probe maps to separate ImperialProbe_FireBlaster behavior.

### Implementation weapon-campaign-binoculars

[Toggle campaign electrobinoculars](#scope-weapon-campaign-binoculars)

- **JK2SP, JK3SP** · partial · `weapon.campaign-binoculars.sp.owner1` · `src/game/gamesys/SysCmds.cpp:Cmd_AdjustOptics_f`. use_electrobinoculars reaches Cmd_AdjustOptics_f. Saber-flight and camera checks gate toggling and battery gates zoom. Full inventory restrictions remain unverified.

### Implementation weapon-campaign-holdable-grant

[Count campaign holdables on pickup](#scope-weapon-campaign-holdable-grant)

- **JK2SP, JK3SP** · partial · `weapon.campaign-holdable-grant.sp.owner1` · `src/game/Player.cpp:idPlayer::GiveInventoryItem`. idItem::GiveToPlayer sends inv_carry pickups such as bacta to GiveInventoryItem. This does not establish all holdable stack limits or selectable slots.

### Implementation weapon-campaign-sentry

[Request a campaign sentry deployment](#scope-weapon-campaign-sentry)

- **JK2SP, JK3SP** · partial · `weapon.campaign-sentry.sp.owner1` · `src/game/gamesys/SysCmds.cpp:Cmd_UseSentry_f`. use_sentry checks living campaign player and cameras, consuming sentry_count only after successful Place. Full placement equivalence unverified.

### Implementation weapon-cloak

[Toggle the multiplayer cloak](#scope-weapon-cloak)

- **JK3MP** · missing. PickupArenaItem and MP holdable impulse handlers have no cloak toggle or cloak drain state. Mind Trick concealment is separate.

### Implementation weapon-detpack-damage

[Destroy a planted detpack on damage](#scope-weapon-detpack-damage)

- **JK2MP, JK3MP** · partial · `weapon.detpack-damage.mp.owner1` · `src/game/jkx/weapon/DeployedCharge.cpp:jkxDeployedCharge::Collide`. Collide enables damage after sticking. Converted detonate_on_death drives idProjectile::Killed to Explode. Retail nonlethal DetPackPain and timing remain unverified.

### Implementation weapon-detpack-rebound

[Rebound from a rejected detpack attachment](#scope-weapon-detpack-rebound)

- **JK2MP, JK3MP** · partial · `weapon.detpack-rebound.mp.owner1` · `src/game/jkx/weapon/DeployedCharge.cpp:jkxDeployedCharge::Collide`. Authoritative deployed pack contact with a player declines direct damage and leaves the pack in flight. VectorNPos rebound velocity is not reproduced explicitly.

### Implementation weapon-dispenser

[Spawn temporary dispenser supplies](#scope-weapon-dispenser)

- **JK3MP** · missing. The arena grant and use dispatch cover portable equipment but lack the health and ammo dispenser placement and SpecialItemThink supply loop.

### Implementation weapon-droid-melee

[Apply droid melee timing](#scope-weapon-droid-melee)

- **JK2SP** · missing. PM_DroidMelee admits Probe, Seeker, Interrogator, Sentry and Remote. Only the Academy NPC attack dispatcher enters WeaponMelee for WP_MELEE and no Outcast class-to-melee predicate is present.
- **JK3SP** · missing. The Academy NPC WP_MELEE branch reaches WeaponMelee::Melee, but droid_melee has no corresponding converted profile writer. Retail infers the exclusion from five droid classes.

### Implementation weapon-emplaced-damage

[Damage or destroy an emplaced gun](#scope-weapon-emplaced-damage)

- **JK2SP** · partial · `weapon.emplaced-damage.sp.owner1` · `src/game/jkx/sp/vehicle/Emplaced.cpp:jkxEmplaced::Damage`. Damage suppresses fire from the seated team. Killed disables damage and forces player exit before stock destruction. Retail delayed blow timing unverified.
- **JK3MP** · missing. jkxEmplaced::Spawn (7c0f2a830) posts removal outside Outcast SP, before installing a gunner or weapon. No separate JK3MP emplacement takes over damage.
- **JK3SP** · missing. jkxEmplaced::Spawn (7c0f2a830) posts removal outside Outcast SP, before installing a gunner or weapon. No separate JK3SP emplacement takes over damage.
- **JK2MP** · missing. jkxEmplaced::Spawn (7c0f2a830) posts removal outside Outcast SP, before installing a gunner or weapon. No separate JK2MP emplacement takes over damage.

### Implementation weapon-emplaced-fire

[Fire a stationary gun](#scope-weapon-emplaced-fire)

- **JK2SP** · partial · `weapon.emplaced-fire.sp.owner1` · `src/game/jkx/sp/vehicle/WeaponEmplaced.cpp:jkxWeaponEmplaced::Fire`. RunPostPhysics gates driver input and cadence, then Fire checks ammo, active gun and barrel joint before launching. Alternate-fire equivalence unverified.
- **JK3MP** · missing. jkxEmplaced::Spawn (7c0f2a830) posts removal outside Outcast SP, before installing a gunner or weapon. No separate JK3MP emplacement takes over fire.
- **JK3SP** · missing. jkxEmplaced::Spawn (7c0f2a830) posts removal outside Outcast SP, before installing a gunner or weapon. No separate JK3SP emplacement takes over fire.
- **JK2MP** · missing. jkxEmplaced::Spawn (7c0f2a830) posts removal outside Outcast SP, before installing a gunner or weapon. No separate JK2MP emplacement takes over fire.

### Implementation weapon-eweb-damage

[Respond to E-Web pain and destruction](#scope-weapon-eweb-damage)

- **JK3MP** · missing. ItemUse_UseEWeb installs an owner and updates the deployable through EWebThink. The JKX stationary mount rejects this variant at spawn and the portable sentry has no E-Web gunner. No damage callback is reachable.
- **JK3SP** · missing. Academy g_emplaced.cpp positions the user at the chair through EWebPositionUser. The JKX stationary mount rejects this variant at spawn and the portable sentry has no E-Web gunner. No damage callback is reachable.

### Implementation weapon-eweb-fire

[Aim and fire a deployed E-Web](#scope-weapon-eweb-fire)

- **JK3MP** · missing. ItemUse_UseEWeb installs an owner and updates the deployable through EWebThink. The JKX stationary mount rejects this variant at spawn and the portable sentry has no E-Web gunner. No fire callback is reachable.
- **JK3SP** · missing. Academy g_emplaced.cpp positions the user at the chair through EWebPositionUser. The JKX stationary mount rejects this variant at spawn and the portable sentry has no E-Web gunner. No fire callback is reachable.

### Implementation weapon-explosive-destruction

[Detonate damaged explosives](#scope-weapon-explosive-destruction)

- **JK2SP, JK3SP** · partial · `weapon.explosive-destruction.sp.owner1` · `src/game/jkx/weapon/ThermalProjectile.cpp:jkxThermalProjectile::Killed`. Converted SP thermals have health 15. Killed sends a lethal hit to Explode. Retail attacker attribution and warning timing unconfirmed.
- **JK3MP** · inactive. WP_ExplosiveDie has only its definition in the pinned MP game sources. There is no invocation or callback assignment. The SP call sites and live MP trap detonation callbacks do not establish this wrapper as an active decision.
- **JK2MP** · inactive. WP_ExplosiveDie has only its definition in the pinned MP game sources. There is no invocation or callback assignment. The SP call sites and live MP trap detonation callbacks do not establish this wrapper as an active decision.

### Implementation weapon-fire-definitions

[Load firing and damage profiles](#scope-weapon-fire-definitions)

- **JK2SP** · implemented · `weapon.fire-definitions.sp.owner1` · `src/game/jkx/weapon/WeaponFire.cpp:jkxWeaponFire::Profile`. [Fire and missile declarations](#a0-fire-and-missile-declarations) covers timing and range. [Campaign damage profiles](#a0-campaign-damage-profiles) covers the OpenJK extension.
- **JK3SP** · implemented · `weapon.fire-definitions.sp.owner1` · `src/game/jkx/weapon/WeaponFire.cpp:jkxWeaponFire::Profile`. [Fire and missile declarations](#a0-fire-and-missile-declarations) covers timing and range. [Campaign damage profiles](#a0-campaign-damage-profiles) covers the OpenJK extension.

### Implementation weapon-flechette-proximity

[Resolve flechette charge proximity and explosion](#scope-weapon-flechette-proximity)

- **JK2SP, JK3SP** · partial · `weapon.flechette-proximity.sp.owner1` · `src/game/Projectile.cpp:idProjectile::Launch`. Flechette alternate grenades use idProjectile::Launch randomized fuse and EV_Explode. WP_flechette_alt_blow is active, but the SP proximity touch assignment is commented out. Splash parity unverified.
- **JK2MP, JK3MP** · partial · `weapon.flechette-proximity.mp.owner2` · `src/game/Projectile.cpp:idProjectile::Launch`. Flechette grenade definitions schedule the timed blow via Launch fuse events. MP assigns WP_flechette_alt_blow, with no active prox_mine_think assignment found. Damage parity unverified.

### Implementation weapon-health-grant

[Apply instant health pickup limits](#scope-weapon-health-grant)

[W8 conversion, touch order and fixtures](jkx-world-source-inventory.md#w8-instant-health-pickups)

- **JK2SP, JK3SP** · implemented · `weapon.health-grant.sp.owner1` · `src/game/Player.cpp:idPlayer::Give`. See [campaign supplies and activation](#a1-campaign-supplies-and-activation).
- **JK2MP, JK3MP** · implemented · `weapon.health-grant.mp.owner2` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::PickupArenaItem`. See [multiplayer grant pools](#a1-multiplayer-grant-pools).

### Implementation weapon-immediate-fire

[Dispatch immediate server fire events](#scope-weapon-immediate-fire)

- **JK3MP** · missing. The server PM_Weapon branch for a piloted CLASS_VEHICLE calls G_CheapWeaponFire instead of waiting for a predicted fire event. The MP campaign mount veto eliminates that command producer.

### Implementation weapon-item-definitions

[Resolve item definitions by class or tag](#scope-weapon-item-definitions)

- **JK2SP** · implemented · `weapon.item-definitions.sp.owner1` · `src/tools/q3converter/Q3ArsenalPickups.h:JK2ArsenalPickup@2`. [Campaign and arena items](#a0-campaign-and-arena-items) covers the typed runtime lookup and campaign quantities.
- **JK2MP, JK3MP** · implemented · `weapon.item-definitions.mp.owner2` · [FindItemMP and FindItemByTagMP](#cl3-arena-lookup-consumers). [Typed arena lookup](#a0-arena-item-identities) resolves class, item index, category, tag and quantity in both games.
- **JK3SP** · implemented · `weapon.item-definitions.sp.owner3` · `src/tools/q3converter/Q3Academy.cpp:ArsenalTable`. [Campaign and arena items](#a0-campaign-and-arena-items) covers the typed runtime lookup and campaign quantities.

### Implementation weapon-item-precache

[Precache the server item set](#scope-weapon-item-precache)

- **JK2MP, JK3MP** · implemented · `weapon.item-precache.mp.owner1` · `src/game/Game_local.cpp:idGameLocal::CacheDictionaryMedia`. [Campaign and arena items](#a0-campaign-and-arena-items) covers deferred registration on both peers.

### Implementation weapon-lob-solution

[Select a clear ballistic arc](#scope-weapon-lob-solution)

- **JK2SP, JK3SP** · partial · `weapon.lob-solution.sp.owner1` · `src/game/jkx/weapon/WeaponFire.cpp:AimThermalAtEnemy`. FinishProjectile sends live NPC thermals to AimThermalAtEnemy to search launch speeds with obstruction tests. Full fallback order and blocker criteria remain unverified.
- **JK3MP** · missing. NPC_AI_GalakMech requests WP_LobFire to validate the ballistic path. The arena has no active server Galak shooter and the SP throw trace is not reachable by that actor.

### Implementation weapon-missile-speed

[Choose missile speed for target leading](#scope-weapon-missile-speed)

- **JK3SP** · missing. Low-health Boba leads eligible enemy shots using missile speed by weapon and fire mode. BobaFett tactical selection and NPC_Weapon launch do not perform that pre-fire speed lookup.
- **JK3MP** · missing. NPC_AI_Jedi calls the constant 500 speed helper before leading its shot. No server NPC shooter enters that decision. The MP bot aim path serves player commands.

Additional variants reviewed against `2909bd671`

- **JK2MP** · implemented · `weapon.missile-speed.mp.owner1` · `src/game/jkx/mp/ai/BotAim.inl:BotAimLeading`. StandardBotAI passes the current weapon slot to BotWeaponCanLead at accuracy divided by skill at most eight. BotAimLeading uses normalized enemy velocity, summed absolute components capped at 400 and the retail integer distance factor. All seven weapon coefficients agree (32e5ce342).

### Implementation weapon-mp-concussion

[Fire the multiplayer concussion weapon](#scope-weapon-mp-concussion)

- **JK3MP** · partial. [Academy arena arsenal](#a0-academy-arena-arsenal) adds primary and alternate firing in 905e8b73f. Impact exceptions remain open.

### Implementation weapon-outcast-seeker

[Deploy an Outcast campaign seeker](#scope-weapon-outcast-seeker)

- **JK2SP** · missing. Cmd_UseSeeker_f calls jkxSeeker::Use after declining the MP queue. Its JK3SP guard rejects Outcast before placement.

### Implementation weapon-pickup-respawn

[Respawn or activate map pickups](#scope-weapon-pickup-respawn)

- **JK2SP, JK3SP** · implemented · `weapon.pickup-respawn.sp.owner1` · `src/game/Item.cpp:idItem::Event_Trigger`. See [campaign supplies and activation](#a1-campaign-supplies-and-activation).
- **JK2MP, JK3MP** · implemented · `weapon.pickup-respawn.mp.owner2` · `src/game/Item.cpp:idItem::Pickup`. Successful idItem::Pickup posts EV_RespawnItem from respawn unless dropped or disabled. [Multiplayer map respawn](#a1-multiplayer-map-respawn) covers timing and release.

### Implementation weapon-pickup-touch

[Admit pickup contact and dispatch the grant](#scope-weapon-pickup-touch)

- **JK2SP, JK3SP** · implemented · `weapon.pickup-touch.sp.owner1` · See [pickup contact and admission](#a1-pickup-contact-and-admission) for placement, actor eligibility and the unreachable client prediction path.
- **JK2MP, JK3MP** · partial · `weapon.pickup-touch.mp.owner2` · `src/game/jkx/mp/ArenaPickup.cpp:jkxArenaPickup::GiveToPlayer`. See [pickup contact and admission](#a1-pickup-contact-and-admission) for server contact, eligibility and prediction dependencies.

### Implementation weapon-powerup-expiry

[Extend a timed powerup on collection](#scope-weapon-powerup-expiry)

- **JK2MP, JK3MP** · partial · `weapon.powerup-expiry.mp.owner1` · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::PickupArenaItem`. PickupArenaItem extends boonUntil from the later of current time and prior expiry, using count seconds or 25. Other timed powerups remain unverified.

### Implementation weapon-presentation-definitions

[Load weapon presentation bindings](#scope-weapon-presentation-definitions)

- **JK2SP** · partial · `weapon.presentation-definitions.sp.owner2` · `src/tools/q3converter/Q3Convert.cpp:ExportJK2PlayerBryar`. [Fire and missile declarations](#a0-fire-and-missile-declarations) covers callback selection at import. [Campaign missile trails](#a0-campaign-missile-trails) covers 12 callbacks.
- **JK3SP** · partial · `weapon.presentation-definitions.sp.owner1` · `src/tools/q3converter/Q3Academy.cpp:ArsenalTable`. [Fire and missile declarations](#a0-fire-and-missile-declarations) covers callback selection at import. [Campaign missile trails](#a0-campaign-missile-trails) covers 12 callbacks.

### Implementation weapon-rocket-interception

[Explode an intercepted rocket](#scope-weapon-rocket-interception)

- **JK3MP** · missing. Retail rockets set health 10, shot contents and RocketDie. Generated rocket_projectile and guided overrides set no health, inherit detonate_on_death 0 from q4base pak015 blaster.def, and lack an interception callback.

### Implementation weapon-sentry-expiry

[Expire a deployed sentry](#scope-weapon-sentry-expiry)

- **JK2MP, JK3MP** · partial · `weapon.sentry-expiry.mp.owner1` · `src/game/jkx/ai/PortableSentry.cpp:jkxPortableSentry::ThinkMP`. ThinkMP shuts down on exhausted rounds or deadline, then RemoveMP clears the deployment. Compare exact removal cases beyond earlier JK2MP work 87ca3c616.

### Implementation weapon-sentry-target

[Retarget an active sentry](#scope-weapon-sentry-target)

- **JK2MP, JK3MP** · partial · `weapon.sentry-target.mp.owner1` · `src/game/jkx/ai/PortableSentry.cpp:jkxPortableSentry::FindEnemy`. ThinkMP acquires nearest visible eligible actor through FindEnemy with PVS and team filters. SentryTouch returns immediately in retail. Retarget timing remains unverified.

### Implementation weapon-shield-life

[Resolve portable barrier damage and expiry](#scope-weapon-shield-life)

- **JK2MP, JK3MP** · partial · `weapon.shield-life.mp.owner1` · `src/game/jkx/mp/PortableShield.cpp:jkxPortableShield::Think`. Server Think spends ten health per visible second or one per hidden retry, then Killed disables collision and schedules removal. Shield pain behavior remains unverified.

### Implementation weapon-shield-solidity

[Change shield solidity for passage](#scope-weapon-shield-solidity)

- **JK2MP, JK3MP** · partial · `weapon.shield-solidity.mp.owner1` · `src/game/jkx/mp/PortableShield.cpp:jkxPortableShield::Think`. Server Think drops solidity on owner overlap, then retries a body trace every 200 ms before restoration. Other actor passage rules remain unverified.

### Implementation weapon-slot-eligibility

[Filter direct and cycling weapon requests](#scope-weapon-slot-eligibility)

- **JK2SP** · implemented · `weapon.slot-eligibility.sp.owner1` · `src/game/Player.cpp:idPlayer::NextWeapon`. Campaign cycles check ammunition except for the det pack. Direct requests can select an owned empty weapon. See [campaign switch timing](#a0-campaign-switch-timing).
- **JK2MP, JK3MP** · implemented · `weapon.slot-eligibility.mp.owner2` · `src/game/Player.cpp:idPlayer::NextWeapon`. [Arena cycle validation](#a0-arena-cycle-validation) covers both complete rings and directed commands. Network verification remains separate.
- **JK3SP** · implemented · `weapon.slot-eligibility.sp.owner3` · `src/game/jkx/weapon/WeaponFire.cpp:jkxWeaponFire::CycleWeaponSP`. Wheel and direct input use shared campaign selection with Academy ordering and final ammunition checks. See [campaign switch timing](#a0-campaign-switch-timing). [Exposed seats](#a0-visible-academy-seats) add the mounted selection ring.

### Implementation weapon-sp-charge

[Consume ammunition at campaign charge thresholds](#scope-weapon-sp-charge)

- **JK2SP, JK3SP** · implemented · `weapon.sp-charge.sp.owner1` · `src/game/jkx/weapon/WeaponBowcaster.cpp:jkxWeaponBowcaster::ProcessTrigger`. [Campaign charge units](#a0-campaign-charge-units) extends the bowcaster release review (24d109cfc) to pistols, DEMP2 and scoped disruptor.

### Implementation weapon-thermal-drop

[Release a held thermal as a dropped projectile](#scope-weapon-thermal-drop)

- **JK2SP, JK3SP** · missing. Retail TossClientItems can drop a primed thermal. ProcessTrigger fires on release, CancelTrigger clears the latch, and no death-triggered low-speed throw was found.
- **JK3MP** · inactive. WP_DropThermal has only its definition in the pinned MP game sources. There is no invocation or callback assignment. The SP call sites and live MP trap detonation callbacks do not establish this wrapper as an active decision.
- **JK2MP** · inactive. WP_DropThermal has only its definition in the pinned MP game sources. There is no invocation or callback assignment. The SP call sites and live MP trap detonation callbacks do not establish this wrapper as an active decision.

### Implementation weapon-turret-missile

[Launch turret and turbo laser bolts](#scope-weapon-turret-missile)

- **JK2MP, JK3MP** · partial · `weapon.turret-missile.mp.owner1` · `src/game/jkx/ai/PortableSentry.cpp:jkxPortableSentry::Fire`. ThinkMP calls Fire for sentry bolts credited to the deployer. Missile ignore rules and any independent turbolaser path remain unverified.
- **JK3SP** · missing. The Academy turbo-laser missile originates in g_turret.cpp. The campaign ceiling turret rejects Academy at spawn, before configuring the muzzle or launch timer.

Additional variants reviewed against `2909bd671`

- **JK2SP** · partial · `weapon.turret-missile.sp.owner1` · `src/game/jkx/sp/ai/CeilingTurret.cpp:jkxCeilingTurret::Fire`. jkxCeilingTurret::Think takes the transformed muzzle and calls Fire after the shot deadline. Fire spawns and launches the configured projectile with turret damage scaling. The panel turret emplaced-gun launch is not covered.

### Implementation weapon-wampa-timing

[Apply Wampa weapon timing](#scope-weapon-wampa-timing)

- **JK3SP** · missing. PM_Weapon dispatches by CLASS_WAMPA. The JKX humanoid melee handler has no Wampa attack clock and the actor conversion supplies no Wampa weapon dispatch.

## Open outcome review at d4b7b7584

These findings trace the remaining open outcomes to active callers or missing dependencies. Each block identifies the primary owner for comparison. Source findings do not establish runtime verification.

### Review weapon-trigger

- **JK2SP** · Match all mode and holdable restrictions · partial · `src/game/jkx/weapon/Weapon.cpp:jkxWeapon::State_Idle` · `weapon.trigger.sp.1`. State_Idle receives GetHeldWeaponInput gates for rolls, death, cameras, GUI, script locks and pending switches. The common gate does not enumerate every holdable and mode interruption across specialized states. [Prior evidence](#weapon-trigger)

### Review weapon-detpack-cleanup

[Current cleanup implementation](#w8-siege-detpack-cleanup). Earlier finding follows.

- **JK3MP** · Remove owned detpacks without detonation · missing. DeployedCharge queues detonation on alternate fire and limits old deployments. The retail RemoveDetpacks owner sweep for silent cleanup is absent from the MP player lifecycle. [Prior evidence](#scope-weapon-detpack-cleanup)

### Review weapon-large-medpack

- **JK3MP** · Apply the large medpack heal with a maximum-health cap · missing. PickupArenaItem grants only item_medpac. UseMedPack caps the normal Academy 25-point heal but has no large medpack identity or MAX_MEDPACK_BIG_HEAL_AMOUNT branch. [Prior evidence](#scope-weapon-large-medpack)

### Review weapon-mp-eweb

- **JK3MP** · Admit player E-Web deployment and retrieval · missing. MP ApplyImpulseCommand has no E-Web holdable, placement or retrieval path. Campaign emplacements do not implement ItemUse_UseEWeb. [Prior evidence](#scope-weapon-mp-eweb)

### Review weapon-mp-jetpack

- **JK3MP** · Toggle and force off a player jetpack · missing. MP holdable impulses and prediction state have no jetpack toggle or forced shutdown. Campaign rocket trooper flight cannot supply the player item. [Prior evidence](#scope-weapon-mp-jetpack)

### Review weapon-portable-shield

- **JK2MP, JK3MP** · Place a portable shield and resolve unsuccessful use · partial · `src/game/jkx/mp/PortableShield.cpp:jkxPortableShield::Place` · `weapon.portable-shield.mp.review1`. ApplyImpulseCommand spends a held shield only if Place succeeds after the 64-unit forward and 4096-unit down traces. Failed placement keeps the item. Start-solid and failure feedback differences remain to check. [Prior evidence](#scope-weapon-portable-shield)

### Review weapon-ricochet-fx

- **JK2SP, JK3SP** · Emit the appropriate bounce or reflection event · partial · `src/game/Projectile.cpp:idProjectile::Collide@2` · `weapon.ricochet-fx.sp.review1`. Collide starts snd_ricochet and material fx_bounce above the native threshold. JKX special bolt guards can redirect or consume before that branch. Raven weapon-specific reflection events are not reproduced for every missile. [Prior evidence](#scope-weapon-ricochet-fx)
- **JK2MP, JK3MP** · Emit the appropriate bounce or reflection event · partial · `src/game/Projectile.cpp:idProjectile::Collide@2` · `weapon.ricochet-fx.mp.review2`. Collide starts snd_ricochet and material fx_bounce above the native threshold. JKX special bolt guards can redirect or consume before that branch. Raven weapon-specific reflection events are not reproduced for every missile. [Prior evidence](#scope-weapon-ricochet-fx)

### Review weapon-rolling-missile

- **JK2SP, JK3SP** · Continue missile motion along supporting planes · partial · `src/game/Projectile.cpp:idProjectile::Launch` · `weapon.rolling-missile.sp.review1`. ThermalProjectile delegates contact to idProjectile then records hasBounced. Rigid-body friction and bounce continue motion rather than the explicit G_RollMissile support-plane clipping and stop tests. [Prior evidence](#scope-weapon-rolling-missile)

### Review weapon-stuck-support

- **JK2SP, JK2MP, JK3SP, JK3MP** · Respond to motion of a missile support · missing. DeployedCharge calls Stick and BindToStruck to ride the support. No G_RunStuckMissile crush response to linear or angular support movement is applied to a damageable charge. [Prior evidence](#scope-weapon-stuck-support)

### Review weapon-academy-melee

- **JK2SP** · Trace a campaign melee strike at actor-dependent reach · missing. Outcast FireWeapon dispatches WP_MELEE. WeaponMelee State_Idle requires GAME_JK3 and the NPC WP_MELEE branch requires AcademyBehavior, leaving Outcast without that attack path. [Prior evidence](#reverse-weapon-academy-melee)
- **JK3SP** · Trace a campaign melee strike at actor-dependent reach · implemented · `src/game/jkx/weapon/WeaponMelee.cpp:jkxWeaponMelee::Melee` · `weapon.academy-melee.sp.review1`. State_Idle and NPC weapon firing call Melee. The campaign trace uses a six-unit box and reach 32 for the player or 64 for other actors, matching WP_Melee. Secondary knockdown is separate. [Prior evidence](#reverse-weapon-academy-melee)

### Review weapon-mp-holdable-grant

- **JK2MP, JK3MP** · Grant an unowned multiplayer holdable on pickup · partial · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::PickupArenaItem` · `weapon.mp-holdable-grant.mp.review1`. Server PickupArenaItem checks mode and player eligibility, rejects duplicates and grants medpac, sentry, shield and seeker through separate state. The code does not reproduce the full retail bitset and current selection behavior. [Prior evidence](#reverse-weapon-mp-holdable-grant)

### Review weapon-npc-charge

- **JK2SP, JK3SP** · Cancel interrupted NPC charges and reject stale releases · partial · `src/game/jkx/ai/NPC_Weapon.cpp:jkxNPC::Event_WeaponChargeFire` · `weapon.npc-charge.sp.review1`. Event_WeaponChargeFire rejects stale attack names, death, hidden actors and changed target spawn IDs unless forced. CancelWeaponCharge cancels queued events and clears presentation. The delayed-event gates do not establish every PM_Weapon interruption. [Prior evidence](#reverse-weapon-npc-charge)

### Review weapon-pull-disarm

The findings below describe the earlier review. [A9 weapon transfer](#a9-weapon-transfer) supersedes these implementation states.

- **JK2SP, JK3SP** · Remove and launch a carried weapon when Force Pull disarms its owner · missing. ApplyForceThrow handles loose pickups and target reactions. No campaign pull path calls Disarm and launches the equipped weapon. Surrender drops are a separate caller. [Prior evidence](#reverse-weapon-pull-disarm)
- **JK2MP** · Remove and launch a carried weapon when Force Pull disarms its owner · partial · `src/game/jkx/mp/Player.cpp:jkxMultiplayerPlayer::TossClientWeapon` · `weapon.pull-disarm.mp.review1`. ApplyThrow tests rank, counter and distance up to 256 before TossClientWeapon launches a def_toss pickup at 500. Ammo and RemoveOnToss determine loss. Eligibility for every retail slot remains unverified. [Prior evidence](#reverse-weapon-pull-disarm)
- **JK3MP** · Remove and launch a carried weapon when Force Pull disarms its owner · missing. ApplyThrow can request TossClientWeapon, but it returns before DropItem when def_toss is empty. The slot declarations belong to player_outcast_mp and are absent from player_academy_mp and player_jaden. [Prior evidence](#reverse-weapon-pull-disarm)

### W6 campaign launch paths

The [campaign turret review](jkx-world-source-inventory.md#w6-campaign-turret-control) supersedes the earlier missing panel path. Panels and ordinary automated guns keep separate firing profiles. Academy turbo fire uses the Imperial ship bolt in SP, matching FX_EmplacedProjectileThink. The A campaign still needs to check missile ignores and mounted gun damage independently.

### W6 gun operator timing

See [campaign operators](jkx-world-source-inventory.md#w6-campaign-operators) and [mounted bursts](jkx-world-source-inventory.md#w6-mounted-bursts). The shared chair and E-Web consume their own barrel and cooldown. Player control, NPC supply and script admission have separate checks. A8 owns final impact and ammo comparison.

### W6 arena operator weapons

The mounted MP chair alternates barrels on a 100 ms server deadline. Damage starts the warning before detonation and eligible guns use the authored respawn delay. The Academy Siege E-Web independently tracks health on packing and removes the held item on destruction. See [arena control and pending checks](jkx-world-source-inventory.md#w6-arena-operators).

### W8 campaign cannon contacts

A launched charge contacting a shielded campaign cannon delegates to the projectile collision path before the stick decision. The shield reflects explosive as well as light missiles and skips the ordinary reflection count limit. DEMP2 still starts a shield flash but passes the bounce gate. The original mine, detpack, sentry and force-field decisions remain in force for other contacts. Check reflection versus attachment and bolt trail restart in the W9 batch. See [campaign machinery](jkx-world-source-inventory.md#w8-campaign-machinery).

### W8 Siege weapon grants

Raven d71d53e Add_Ammo leaves overcharged pools intact on second weapon pickup and still caps new additions at base. OpenJK b319c52f later doubles that addition cap. JKX follows the release here. ReserveKey allows spending the full doubled balance before any shot clamp. The Academy concussion trigger at e4f2461e4 is SP-only. The MP arsenal owner must add a selectable slot, predicted firing and recoil, then check the Desert Merc Assault Specialist. See [class fixture results](jkx-world-source-inventory.md#w8-siege-starting-weapons).

### W8 Detpack rebound

Both multiplayer versions of Raven's `VectorNPos` take the absolute value of each incoming velocity component. `charge_stick` draws a factor from 0.1 to 1.0 separately for each axis and uses the Y normal again for Z. OpenJK retains that quirk. JKX now supplies this velocity once, disabling the second reflection in native particle movement. See [contact selection and qualification](jkx-world-source-inventory.md#w8-multiplayer-explosive-contacts). Campaign charges keep their prior response.

### W8 Multiplayer trip mines

See [arena flight](jkx-world-source-inventory.md#w8-arena-mine-flight) and [contact](jkx-world-source-inventory.md#w8-arena-mine-contact) for the shared object clock, damage order and mounted beam. The alternate deployment uses a timed fuse in JK2MP and an armed proximity sensor in JK3MP. The previous network run predates this correction. Repeat placement, shooting and observer checks at W9.

### W8 Campaign NPC ammunition

[Pickup and firing decisions](jkx-world-source-inventory.md#w8-campaign-npc-ammunition) link NPC weapon ownership to the equipped reserve. Shared shots pay once per salvo. Automatic top-up follows the actor’s campaign rules. Native assertions passed. Scripted and controlled firing, grants and restoration remain pending live checks.

### W8 Arena detpack lifetime

[Item flight and damage order](jkx-world-source-inventory.md#w8-arena-detpack-contacts) covers both arena releases and the retained OpenJK primed landing correction. Killed and Pain share the single-shot fuse. A pack that sticks after being shot stays invulnerable during its short delay. The original owner flag survives silent volume removal until a detonation request. Historical five-health captures predate this change. Repeat the Lightning owner exclusion check at one health alongside deployment and death tests at W9.

### W8 Siege detpack cleanup

Academy OpenJK SetTeam (g_cmds.c:795–825) uses MOD_TEAM_CHANGE for a living Siege participant switching sides. Its player_die selects RemoveDetpacks (g_weapon.c:2965) only on that path. The earlier Raven sources detonate on death. JKX follows the OpenJK correction. [ReleaseDetPacks](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ReleaseDetPacks") checks the planted bit before [RemoveDetPacks](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::RemoveDetPacks") cancels active owned packs, including pending blasts. The common path primes packs on actual spectator entry or a regular side change. Client prediction still consumes the existing planted bit on snapshot correction.

JK2CombatPolicyTest covers the exit decisions. Owner filtering, no second blast after nested spectator entry and remote disappearance await W9 live qualification.

### W8 Thermal support after missile travel

Both MP primary grenades now run the [settled-object check](jkx-world-source-inventory.md#w8-settled-arena-thermals) after native projectile movement, including during the warning. Alternate impact, ordinary flight, SP proximity timers and blast authority keep their existing owners. Release compilation and JK2CombatPolicyTest passed. W9 still needs server and observer traces for an interrupted rest and a single terminal blast.

### Weapons campaign intake at 08102e0e3

All 92 registered responsibilities retain their IDs. The 305 outcomes include 127 implemented, 140 partial, 34 missing and four inactive. The table assigns all 174 unfinished outcomes once by responsibility suffix under `weapon.`. Keep implemented siblings as controls. Reuse W9's authority, release and restoration checks at A1 and A9.

| Batch | Partial | Missing | Responsibility suffixes |
|---|---:|---:|---|
| A0 | 16 | 0 | `item-definitions`, `ammo-definitions`, `fire-definitions`, `slot-eligibility`, `item-precache`, `presentation-definitions` |
| A1 | 22 | 0 | `pickup`, `pickup-touch`, `pickup-respawn`, `ammo-grant`, `armor-grant`, `health-grant` |
| A2 | 16 | 1 | `trigger`, `depletion`, `switch`, `charge`, `usability`, `sp-charge`, `immediate-fire` |
| A3 | 19 | 8 | `bolt-launch`, `muzzle`, `terminal-fx`, `missile-impact`, `ricochet-fx`, `rolling-missile`, `stuck-support`, `missile-speed`, `lob-solution`, `rocket-interception` |
| A4 | 10 | 0 | `bryar`, `disruptor`, `demp` |
| A5 | 11 | 2 | `mine`, `detpack`, `rocket`, `explosive-destruction`, `flechette-proximity`, `thermal-drop` |
| A6 | 5 | 5 | `academy-mp-punch`, `academy-pistol`, `noghri`, `baton`, `academy-melee`, `mp-concussion`, `droid-melee`, `wampa-timing` |
| A7 | 24 | 5 | `seeker`, `large-medpack`, `mp-eweb`, `mp-jetpack`, `portable-shield`, `mp-holdable-grant`, `bacta`, `campaign-binoculars`, `campaign-holdable-grant`, `campaign-sentry`, `cloak`, `dispenser`, `outcast-seeker`, `powerup-expiry`, `sentry-expiry`, `sentry-target`, `shield-life`, `shield-solidity` |
| A8 | 16 | 10 | `npc-fire`, `mounted-fx`, `npc-charge`, `bot-laser`, `emplaced-damage`, `emplaced-fire`, `eweb-damage`, `eweb-fire`, `turret-missile` |
| A9 | 1 | 3 | `pull-disarm` |

### A0 arena slots and weapon definitions

* Outcast 85f5846 and Academy d71d53e CG_WeaponSelectable check weapon ownership and the cheaper initial attack, with a special case for a planted det pack. OpenJK codemp retains the Academy rule. JKX previously admitted direct and cycled choices using Q4 HasAmmo alone, even for reserves stored outside the SDK inventory. NextWeapon, PrevWeapon and manual SelectWeapon now consult CanSelectArenaWeapon before changing the predicted slot. The native acknowledgement and forced equipment paths stay in place. A bounded pass avoids looping forever on an unusable inventory. ArenaWeapon maps slot zero to the sidearm and slot 12 to baton or melee. The dispenser shares the slot map. Check both directions, a dry rifle, a planted pack, spectator follow and emplacements in A9. Numeric command translation, explosive group cycling and Academy-only slots still need separate coverage.
* Both MP bg_weapons tables set explosives to 800/400 ms and remote detonation costs zero. Academy bg_pmove doubles primary det pack placement in Siege before Rage. The inherited trip mine profile previously hid the actual weapon identity. The launcher now delegates to the common class-based profile. The campaign remote already bypassed ammunition spending, so correcting the fallback cost does not refund any ammunition.
* Both MP CG_RegisterItemVisuals paths use the second world model for explosive weapons. ExportArenaItems retains distinct weapon and ammo names, including authored counts, with the 40 second explosive return. ArenaItemSlot resolves the three additional weapon names and the server applies the title-specific disable mask. BG_CanItemBeGrabbed exempts these weapons from weapon stay. Academy still rejects a full base pool. Check FFA Imperial and Academy FFA5 conversion and contested pickups at A1. No existing arena has been rebaked.
* Both NPC_SetWeapons paths use the power-cell pool for equipped melee even though strikes cost zero. NPCAmmo now identifies that reserve without granting a weapon to unarmed NPCs. Check a melee spawn followed by a disruptor grant.
* Release compilation includes the CampaignInventoryTest and JK2CombatPolicyTest assertions. Live checks remain queued. This batch does not complete the SP item and fire data import or MP item registration.

### A0 Academy declaration import

Academy d71d53e code/game/g_itemLoad.cpp IT_SetDefaults initializes minimum bounds (-16, -16, -2), maximum bounds (16, 16, 16) and sound/weapons/w_pkup.wav before record overrides. IT_Min and IT_Max read three signed values. The previous importer discarded all but the first token of a property, including the remaining components after a leading minus. ArsenalTable now consumes complete vectors for bounds and missile light colors. Source material names, callbacks, ranges and alternate-fire parameters remain data, without executing arbitrary callbacks or overriding the shared presentation path. OpenJK retains both range readers and adds damage fields. Neither range key alone establishes weapon reach in gameplay. Outcast uses its own campaign import. The two MP tables remain compiled rules.

The native arsenal export from GameData/base passed jkx_academy_arsenal.py with 29 weapon, 10 ammo and 59 item records including the saber minimum, pistol bounds, default pickup sound and both range keys. JK2CombatPolicyTest and Q3BspTest passed on the A0 build. Existing maps and saves were untouched. Validate runtime cap consumption and presentation routing separately.

### A0 campaign and arena selection

The two SP versions of `cg_weapons.cpp` (Raven 85f5846 and d71d53e) give a newly selected saber 500 ms and other weapons 200 ms. Inventory or Force overlap adds 130 ms. Cycling through the only available slot still refreshes selection. Outcast accepts an owned empty weapon on the final directed check. Academy retests selectability. OpenJK 260c59c2 moves Academy's saber fallback ahead of the failed ownership check and restores explosive cycling. JKX follows those changes. An emplaced gun blocks switching. The walker consumes wheel input at the seat and numbered input switches its guns.

Both MP `cg_weapons.c` implementations map player numbers separately from native impulses. Outcast enters explosives at the requested weapon, Academy starts with thermals. Both advance from an equipped explosive. Academy's `weaponclean 3` selects a saber without the repeated first-key toggle. The resolved slot travels through the existing reliable impulse event. Q4 owns acknowledgement, lowering and raising. Registering these commands leaves the existing SDK registrations in place.

Before 905e8b73f the source review covered native slots 0–12 in MP. Academy then lacked independent concussion, old Bryar and baton bindings. See [the subsequent arena changes](#a0-academy-arena-arsenal). FFA1 contains a concussion pickup. Check the converter, player definition, ammo and prediction together before crediting those slots. The policy fixture compiles assertions for both directions, missing weapons, timing, turbo and explosive fallback. Gameplay checks remain pending for selection during a raise, mounted control, lock feedback and remote acknowledgement. Inspect direct and cycling inputs separately on both titles.

### A0 arena item registration

Raven 85f5846 and d71d53e clear the set before population and publish CS_ITEMS after team checks. Both seed the pistol, baton and saber. Academy adds melee. Outcast registers a weapon before FinishSpawningItem checks the mask. Academy G_SpawnItem checks that mask first. Both can register supplies that saber-only rules remove later. OpenJK retains that ordering. Outcast's client also loads sounds outside the marked visual set.

Q4 already reads the selected player definition and its weapon dependencies in PrecacheMultiplayerSpawn. Both peers load map overrides through SpawnMapEntities. The new RegisterInhibitedItem rule preserves the eligible overrides for inhibited pickups, using Q4's existing media cache for duplicate references. This adds no protocol field. Academy G_PrecacheDispensers needs ammo_all and item_medpak_instant even in the absence of map pickups. Native conversion now exports both dependencies and their pickup sounds through worldspawn. Existing maps require a later conversion refresh.

The policy fixture covers both mask orders and unset titles. Still partial pending a client media comparison of late join, both Siege class sets, E-Web, shooter-only dependencies and item-specific sounds. Check duplicate pickups and a map with no placed supplies during A9.

### A0 ammunition and selection delivery

Both SP loaders (85f5846 and d71d53e, g_weaponLoad.cpp) initialize weapon rows to zero. WPN_EnergyPerShot and WPN_AmmoMax admit 0 through 1000. Academy's imported alternate costs therefore stay zero when omitted from a present row. Bowcaster, disruptor and DEMP2 charge limits avoid division by zero. At cfb078d99 Outcast still used its fixed cost table, with two units for the enemy blaster pistol, one for the player's Bryar and none for melee.

The equipped actor's variant governs Academy's seven handheld reserve limits. The native rocket name maps to AMMO_ROCKETS. MaxAmmoForAmmoClass handles native inventory. ReserveKey and WeaponSelectableSP use the same converted limits for dictionary pools. MP keeps its own firing policy and Siege limits. Station grants, NPC refill limits, icons, low-ammo thresholds and an Outcast data import still need review.

Both arena titles use reliable impulses for retail weapon requests. Console selection can arrive between prediction passes. ClientSendRequestEvent handles it once, while replays skip resending ordinary weapon impulses. The server acknowledges before choosing between equip, rejection and saber toggle. Both peers count a saber request even if they disagree about the current weapon. No wire fields changed.

Release compilation includes the parameter boundary assertions. Run the existing arsenal fixture again with `--arsenal --retail-selection` at the batch boundary. Compare the same shot sequence, reserve changes, predicted poses and server launches and reject unexpected acknowledgements. Recheck a refused selection and Academy clean selection separately under latency.

### A0 shared campaign data

The two SP loaders in 85f5846 and d71d53e initialize weapon rows before overriding named fields. Both IT_SetDefaults implementations supply the same bounds and pickup sound. The shared native reader distinguishes the first Outcast AMMOTYPE AMMO_NONE row by its leading field. A later AMMOTYPE describes a weapon's pool. Names remain qualified by title. The installer uses `jk2-arsenal-data` in the arsenal phase. For isolated refresh use `convert_yavin.py --title jk2` or `--title jk3` with the corresponding retail base and the `arsenal` step.

[WeaponDataSP](../../src/game/jkx/sp/WeaponData.h "WeaponDataSP") resolves the actor's campaign and semantic weapon. Profile reads costs and intervals, including explicit and default zeroes. AmmoMaximumSP reads all seven carried pools. Native inventory keeps its rocket key. Both MP variants bypass campaign lookup. The existing per-weapon firing code still handles charge scaling and special shots. Low ammunition feedback, NPC and station limits, item tag consumers, damage, effects and callbacks require separate checks.

Vulkan conversion in the isolated charge-light profile produced 23 Outcast weapons, 10 ammunition records and 53 items. Academy produced 29, 10 and 59 respectively. Its output SHA-256 remained `22040D9219D9C50B58B9E860B8931B1F0FB513994DBDD8159B0CD5322AEFBDE4`. Both staged declaration checks and all four campaign closure tests passed. Recheck shot timing and reserve exhaustion during grouped gameplay qualification.

### A0 ammunition consumers

Both campaigns resolve the receiving actor’s reserve cap through AmmoMaximumSP at arsenal pickup, floor station use, NPC target grants and NPC pre-shot refill. The native rocket pool maps to AMMO_ROCKETS. A station debits one packet across all receiving pools and skips infinite blaster ammo. Both BG_CanItemBeGrabbed implementations grant a missing thermal, trip mine or det pack before the IT_AMMO capacity test. Loose rockets have no such grant.

Outcast WeaponThink replenishes below ten. Academy compares primary then alternate cost. Add_Ammo2 clamps a scripted surplus only when a refill occurs. The JK2MP and JK3MP station, prediction and pickup branches remain independent. Direct dropped-weapon recovery still needs separate review. Both campaigns load ammo icons, with no SP ammoData.icon read found in the compared client trees.

Q3BspTest covers missing versus owned equipment at full and zero capacity. CampaignInventoryTest and NPCFireTest cover capped NPC grants, over-cap scripted reserves and both refill predicates. Execution and live pickup checks remain queued for batch qualification.

### A0 selected ammunition feedback audit

WX04 remains open. In both campaigns CG_CheckAmmo reads the selected weapon’s ammoIndex and ammoLow after respawn handling. No selection leaves the prior warning alone. Above the threshold it clears silently. Entering either low or empty plays the local noammo sound, including an empty-to-low refill. CG_DrawAmmoWarning separately gates the empty message on the equipped weapon’s ammoIndex and cg_drawAmmoWarning. The two MP clients compile out this warning. Q4’s low-ammo crosshair threshold cannot establish either SP transition.

Check with an E-11 reserve sequence of 16, 15, 14, 0, 1 and 16. Expect sounds at 15, 0 and 1 only, with the caption at zero. Repeat with the equipped and selected weapons differing and verify no SP warnings in arena play. Retail inventory icons require their own affordability decision separate from slot selection. No gameplay credit for this audit.

### A0 ammunition feedback

Both Classic selectors and campaign datapads now evaluate CG_WeaponCheck using the viewed actor’s two base costs. The pinned Outcast SP comparison checks a positive minimum without actually testing stock. JKX follows the corrected OpenJK reserve comparison and keeps saber and baton available. Academy SP uses its weapon table. Both MP clients use ShotCost without the det pack override in MinimumAmmo. An empty detonator still has a free alternate action for icon purposes. The independent switching policy still checks deployed charges.

WX04 now evaluates selected ammo in local campaign Think. Each distinct entry into low or empty requests the title’s global noammo shader. DrawHUD checks the equipped weapon, health, Classic mode and cg_drawAmmoWarning for the localized empty message. The SDK unlimited sentinel suppresses depletion. The native movement-media export supplies the original warning sound and missing unavailable icons. Campaign and arena interfaces use the same weapon image decision without inheriting campaign warnings. No protocol or save changes.

JK2CombatPolicyTest compiles checks for equality, cheaper alternate fire, a free trigger, unlimited reserves, both threshold ranges, silent recovery, empty-to-low sound and the display gate. Live warning and selector verification remains pending.

### A0 Academy arena arsenal

Academy MP now uses slot 0 for the free blaster pistol, 12 for melee, 13 for the old Bryar, 14 for concussion and 15 for the baton. The normal spawn mask stays at 5. The full inventory fixture uses all 16 bits. Native reload and cycling retain impulses 13–15. Extended reliable selection uses 64–66 with server-side validation. Check weapon 13 and weaponclean 15 for concussion, weapon 14 and weaponclean 16 for old Bryar, and cycling for baton. Repeat with empty reserves, switch rejection and a planted detpack. Outcast retains its existing slots.

The converter admits Academy pickups independently of SP. Check authored concussion pickup on FFA1 when available. FFA2, CTF1 and Duel8 have no such pickup. Death drops and Siege supply use the selected identity. Bot tactical preferences for added slots remain open.

WP_FireConcussion and WP_FireConcussionAlt dispatch through the existing trigger. Primary uses the MP projectile and alternate uses native hitscan with living-player impulse. Verify push at the distance clamp, friendly fire and knockdown. Private duels, non-player exceptions and movement lock timing remain partial. WP_FireStunBaton uses the melee trace with 20 damage and 700 ms player shock. Vehicle and NPC exceptions still need review. The previous pistol observations predate the two distinct pistol slots. Recheck both with two clients.

Release compilation and policy fixture compilation passed. Runtime and deterministic execution remain queued for batched qualification.

### A0 arena cycle validation

Both multiplayer CG_WeaponSelectable paths depend on a real weapon record. Native CycleWeapon assigns idealWeapon directly, so CanSelectArenaWeapon now rejects absent, defaulted and mismatched definitions before reserve lookup. The regular and clean command tables and both cycle directions match the original JK2MP and JK3MP cgame orders. The Academy ring puts concussion before rockets and old Bryar after detpack. Outcast number 13 wraps to explosives. Selection eligibility is source implemented for both arenas. ArenaCycleOrder and ArenaCommandOrder check every ordinal, boundary and wrap. Live reliable rejection and prediction remain separate checks.

### A0 campaign charge units

PM_DoChargedWeapons admits positive reserves before the final cost is known. Both SP PM_DoChargingAmmoUsage paths shorten the requested charge on release. The bowcaster rounds to odd before limiting by ammo, then recomputes its odd projectile count. Bowcaster and pistol pay full units at 200 ms. Academy also charges its blaster pistol. DEMP2 and scoped disruptor consume a final partial unit at 500 and 150 ms respectively. The former gates incorrectly required 10 or 3 before entry. Native shot payment stays with AttackWithAmmoCost. Existing MP drain, timing and replication remain independent.

LastChargeTest.inl covers zero, partial, unlimited and non-unit costs. Verify scoped release with 1–2 and DEMP2 with 1–9, then a short bowcaster reserve, both Academy pistols and restore during charge in the gameplay batch. No live qualification claimed.

The staged data audit found the active authored fields in all 86 Outcast and 98 Academy campaign rows. The two keys omit count and default to zero. Immersion-only force-feedback keys are skipped by OpenJK. Damage and splash parser overrides are later additions, absent from the pinned SP weapon tables. Table presence alone does not establish consumer coverage.

### CL3 arena lookup consumers

Both player pickup and bot goals consume the typed FindItemMP definition. The bot stopped calling ArenaItemSlot in 7cc99575c2. The old powerup fallback and tag-to-index convenience functions were fixture-only. Test the live FindItemByTagMP for explicit categories, missing tags and first-match cube placeholders in both tables. This review does not establish a generic runtime fallback between categories.

### A0 arena item identities

The retail bg_itemlist comparison covered all 41 Outcast and 50 Academy entries, checking class, item index, type, tag and quantity. A missing class returns no slot. Zero is a valid pistol slot in both games. BG_FindItemForPowerup also accepts team items, both cube placeholders share tag zero and BG_GetItemIndexByTag returns the first match. Academy alone has the all-ammo tag −1. Items without a handheld equivalent retain their identity without acquiring a slot.

The same lookup feeds weapon masks, bot ownership, authoritative pickup, top-up comparison and drop quantities. ArenaItemsTest checks complete ordinal coverage, typed reverse lookup, alias precedence, mask bits and quantity boundaries. This closes identification only. Holdable execution, missing media, spawn availability and network pickup checks remain independent. Check the two pistols and explosive ammo with an occupied reserve in loopback.

### A0 selection, charge and item fixture batch

Release compilation and the native combat policy, Q3 BSP and Raven text executables passed. The staged game module matches the linked DLL (SHA-256 `803D694C25E144AD69F558F460C70A1D5662F3FA90B4C7FF0FB2DF98FFCD9728`). The compiled assertions cover both MP orders, SP charge payment boundaries and both retail item tables. This batch does not establish in-game animation, pickup delivery or network acknowledgement.

### A0 campaign item index

Raven 85f5846 and d71d53e8 and both OpenJK campaign loaders populate ordinal slots. FindItem, FindItemForWeapon and FindItemForInventory scan from ordinal 1. The native converter now builds separate classname and typed tag keys in that order. Academy puts the blaster pistol before the old Bryar. Its bacta and medpak share a health tag, so the first match is bacta and the class item_medpak_instant still returns the medpak. Arena item lookups stay separate.

The isolated Vulkan arsenal steps refreshed only the two declaration files. The staged checker verified every key across 53 Outcast and 59 Academy rows (106 and 117 keys). Q3RavenTextTest passed the duplicate, case and excluded sentinel fixture. Gameplay consumers are separate from conversion.

### A0 campaign and arena items

Both campaigns resolve FindItem by the source classname and FindItemForWeapon / FindItemForInventory by typed tag. FinishSpawningItem sets ammunition and battery counts before scripted adjustments. Pickup_Weapon preserves dropped quantities, including GunRackAddItem. Academy item_bacta is instant health, while Outcast stores a canister. Player and NPC pickup use the same source quantities.

Both MP peers build the registered set during SpawnMapEntities and use native CacheDictionaryMedia for deferred entities. This replaces SaveRegisteredItems transport. Academy registers both active Siege themes and unconditional dispenser and E-Web media. OpenJK restores the weapon shooter disabled in d71d53e g_misc.c. JKX registers its actual weapon even without a placed pickup. Registration does not verify each sound or effect.

Release compiled. Campaign inventory and arena registration fixtures and live pickup checks await batch qualification.

### A0 campaign switch timing

PM_Weapon in 85f5846 bg_pmove.cpp lines 8241–8256 and d71d53e lines 13801–13816 waits for committed firing, including dry recovery. A charge can still be cancelled under the release rules. Weapon_Combat uses the existing attack deadline, with saber transitions left to the controller. A held trigger cannot overwrite a pending choice.

Both CG_ToggleATSTWeapon paths now consume one seat impulse and stamp the selection time. Only directed input checks the 200 ms delay. Ordinary Academy rider selection between unarmed, E11 and saber still depends on mounted handheld weapon support. Live checks await campaign qualification.

The three native executables for JK2 combat policy, Q3 BSP and Raven text passed with the selection change. The staged Release DLL matched the linked module (SHA-256 prefix CD0AE13775B2). The SP and MP switch mappings track the same native handoff branch. MP bypasses the new deadline guard. Live switch and pickup scenarios remain pending.

### A0 campaign reserve bindings

Raven 85f5846 and OpenJK codeJK2 keep weaponNum between WP_ParseWeaponParms blocks. The trailing AMMOTYPE AMMO_NONE converts to integer zero on the last weapon. The native exporter retains the authored six separately. Academy uses AMMO AMMO_NONE and keeps the turret on pool six.

In both campaigns the selected weapon supplies the warning threshold, with blaster and rockets in native inventory, power cells, bolts, explosives and emplaced rounds in actor state. Force crystals supply forcePower through Add_Ammo2. Player and NPC grant rules now read the receiving campaign maximum, as does gun loading. Full charge grants 25, partial charge stops at maximum plus 25 and the final ceiling is twice the maximum. Multiplayer grant and prediction rules remain separate.

Both campaign exports passed the table checks (106 and 117 item keys). CampaignInventoryTest and EmplacedSPTest passed zero capacity, reduced maxima and overcharge boundaries on Release F30B48DC5179. Live pickup and seat checks remain pending.

### A0 fire and missile declarations

Both campaign parsers reject invalid integer assignments before replacing earlier values. This includes the 10000 limit for range and fire time and Academy’s larger low-ammo threshold. Both OpenJK game trees only write range and altRange. Damage and splash keys came with OpenJK 03965b67 and 12078085. Neither original campaign asset table sets them. Confirm default damage consumers independently before closing fire definitions.

The native importer resolves 18 common labels and three Academy-only labels, separately for primary and alternate fire. Unknown labels emit a diagnostic without replacing an earlier valid callback. The original token and canonical function identity remain available. Raven CG_Missile selects by fire mode. JKX retains native projectile presentation. Callback metadata alone cannot establish that every native effect consumes the equivalent binding.

Q3RavenTextTest passed parser limits and callback gating. Re-exporting the two arsenals in the staged Vulkan runtime passed per-weapon checks for both fire modes across 23 Outcast and 29 Academy weapon records. No map changes.

### A0 visible Academy seats

Academy d71d53e g_vehicles.c Board, cg_weapons.cpp cycle and selection, g_active.cpp and bg_pmove.cpp PM_Weapon restrict exposed riders to unarmed, saber and E11. The native seat consumes the edge once. The rider keeps inventory on dismount and uses a separate unarmed choice. The gun uses the held world muzzle and existing primary ammunition transaction. g_weapon.cpp follows the current forward or flank attack with a one-in-three target correction. Animal and speeder boost holstering differ. Both respect the strict half-second delay.

Outcast has no corresponding exposed seat. Legacy walkers and emplacements keep their own selection behavior. MP remains separate. CampaignSelectionTest covers the cycle, side choice and deadlines. Check both vehicle course families with --rider-blaster --restore and --saber --restore at qualification. Empty E11 automatic selection belongs to A2.

The Release build and the three native policy, BSP and Raven text executables passed. Rider firing takes the active seat permission each frame. On-foot CanFire can retain a stale focus lock because the mounted Think path returns before UpdateWeapon. No live claim for mounted effects, ammunition or restore.

### A1 arena shields and ammunition

JK2MP and JK3MP Pickup_Armor ignore the entity count. Small and large shields add 25 and 100. At 100 health and 99 armor, a large shield reaches 199. Academy BG_CanItemBeGrabbed rejects the same item at 100 armor, while Outcast allows a second grant up to 200. Native inventory retains the authoritative result.

ArenaAmmoLimit follows both bg_weapons tables for the carried pools. At pickup, Academy checks base limits before Add_Ammo. JKX follows the OpenJK double-ammo correction inside Add_Ammo and preserves surplus. Outcast clamps excess. Siege does not receive GT_TEAM weapon top-ups. The all-ammo item includes owned explosives in Siege only. Check signed map counts separately. No MP state layout changes.

The use-brush cadence fixture uses one blaster round per grant. Late join checks use 25-point shields to keep both grants below the cap. Regenerate those fixture maps with --compile at grouped qualification. Campaign items follow their own quantity and cap rules.

Release 165CE9138EAC matched the staged DLL. JK2CombatPolicyTest, Q3BspTest and Q3RavenTextTest passed. Both multiplayer Python harnesses compiled. The modified fixture maps and live authority/replication checks are pending.

### A0 campaign damage profiles

Raven used constants in both campaigns. OpenJK moved six independently overridable fields into the loader in 03965b67 and 12078085. The native [importer](../../src/tools/q3converter/Q3Academy.cpp "ArsenalTable") applies [defaults](../../src/tools/q3converter/Q3WeaponDamage.h "ApplyWeaponDamageDefaults") by weapon identity after reading overrides. Zero is a value, including for the alternate splash radius. The loader keeps fractional radii. The campaign tables are independent of MP.

This outcome measures loading. Actual contact, splash, charge and NPC skill scaling belong to A3–A8. No runtime damage parity is implied. Check both stock exports with the arsenal fixture and independent overrides with the Raven text fixture.

Release compilation and the native override fixture passed. The staged converter re-exported both arsenals. The archive checks matched all six values for each of 23 Outcast and 29 Academy weapons.

### A0 campaign missile trails

CG_Missile checks alt_fire at 85f5846 lines 1035/1054 and d71d53e lines 1090/1109 in code/cgame/cg_ents.cpp. OpenJK retains both branches. Players, NPCs and point shooters now pass the firing mode to [PrepareProjectile](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::PrepareProjectile"). [BindMissileTrail](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::BindMissileTrail") captures the firing actor's campaign callback before launch. The projectile owns that label after a weapon change. Reflection resets the layer cache. Existing MP effects and impact decisions are unchanged.

The native RBSP fixture checked 12 [callback mappings](../../src/game/jkx/sp/weapon/MissileTrail.h "MissileTrailSP"), including NPC, charge, title exclusion and missing callbacks. Separate model, sound and light owners still need comparison for rockets, alternate flechettes, concussion and scene weapons in A3–A8. Live flight and reflection remain for A9.

### A1 multiplayer map respawn

Both g_items.c implementations apply adjustRespawnTime before Touch_Item handles wait and random. GT_TEAM weapons use 30 seconds, explosives use ammo time, and mega health and powerups skip population adjustment. [PickupDelayMP](../../src/game/jkx/mp/ArenaRespawn.inl "PickupDelayMP") counts active non-spectators in the instance. [AdjustRespawnTimeMP](../../src/game/jkx/mp/ArenaRespawn.h "AdjustRespawnTimeMP") keeps Raven's discontinuities at 13 and 33. Native fixtures cover both titles, 4/12/13/32/33 players, disabled adjustment, separate truncations, negative waits and reverse team chain order.

[ExportArenaItems](../../src/tools/q3converter/Q3Convert.cpp "ExportArenaItems") retains wait, random, target and team. Older exports flatten an explicit wait equal to the default and need re-export to distinguish it. The server activates targets after grant. Use_Item and scheduled respawn converge on [Event_Respawn](../../src/game/Item.cpp "idItem::Event_Respawn"), selecting one pickup and using the existing ready bit. Neither campaign gains timed respawn. Only pickup groups participate here. Cross-class teams, pickup placeholder art and respawn audio need separate world or presentation review. A9 should verify contested collection, release and remote visibility in both MP games.

Release compilation and all three native suites (combat policy, RBSP and Raven text) passed after staged formatting. The staged game module matched the linked module at SHA-256 3EF7B25E8F50BB6C01D21A30E1E37D0A5D5C3C6085ED3A36A4D58539E8AA8B4B. This checks timer decisions and team ordering. Server lifecycle and client visibility remain unverified in play.

### A1 multiplayer grant pools

Both MP Pickup_Weapon implementations compare ammo at giTag before crediting weaponData[giTag].ammoIndex. Ordinal six compares the station reserve for Outcast bowcaster and Academy disruptor. [PickupArenaItem](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PickupArenaItem") and [PickupDroppedWeapon](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PickupDroppedWeapon") now require an equippable declaration. Team DM and drops take the whole quantity, negative weapon counts give ownership only. Loose rockets do not grant the launcher. The server resets the station pool on spawn.

Pickup_Health chooses double capacity for quantities 5 and 100 before applying an override. The shipped instant pack uses 25. The separate touch veto for active Rage in both BG_CanItemBeGrabbed implementations requires the F campaign to produce replicated active Rage. Test before and after interruption. Signed ammo deductions stop at zero because the native nine-bit reserve cannot represent debt and minus one means unlimited. No wire change. Mounted-only weapon tags and unused AMMO_FORCE have no placed on-foot recipient.

Release and combat policy fixtures passed for both tag orders, placed versus dropped counts, health boundaries, deductions, Siege excess and the unlimited sentinel. Live contested pickups and death drops remain for A9.

### A1 campaign supplies and activation

Both G_SpawnItem implementations wait for movers. Named items wait for a use event and finish 50 ms later. Unnamed items finish after 250 ms. [ItemUseSP](../../src/game/jkx/sp/ItemActivation.h "ItemUseSP") handles repeated activation, reveal and behavior invocation. A saved event and item_stage retain that ordering. Event_Respawn only finishes pending placement. The retail SP RespawnItem bodies are empty. OpenJK 14cea156 adds Academy use-only overlap to the original behavior. A player using an item directly goes through CampaignUse. A relay carrying the same player invokes the imported use callback.

The [native importer](../../src/tools/q3converter/Q3CampaignInventory.inl "ReadCampaignKeys") resolves previously unassigned small and large shields, blaster cells, power cells, metallic bolts, rockets, thermal, tripmine, detpack and Force ammo. The title-specific small shield bounds come from items.dat. Already assigned racks and weapons retain their own models. Re-export is necessary for previously omitted entities or callbacks.

Raven SP g_items.cpp 85f5846 and d71d53e8 and both bg_misc.cpp checks agree on maximum health as the armor ceiling and the authored quantity as the shield grant. Pickup_Health honors nonzero signed count. Academy alone checks active Rage. ITM_AddArmor and ITM_AddHealth station callers have distinct transfer rules tracked under World. [GiveLooseAmmoSP](../../src/game/Player.cpp "GiveLooseAmmoSP") shares reserve limits with arsenal pickups. A missing deployable may be granted even at capacity. Rockets never grant the launcher. Signed ammo stops at empty to preserve Q4 unlimited reserves. The unused emplaced pool has no ordinary SP player recipient.

Release and combat policy, Raven text and native RBSP fixtures passed, including 20 supply and title combinations, delayed use and signed bounds. Runtime placement, save/load, Academy overlap and script callbacks remain for A9. A native start-solid placement currently rests with a warning instead of Raven removal.

### A1 pickup contact and admission

The original SP clients at 85f5846 and d71d53e8 and both OpenJK campaigns return after interpolation in CG_PredictPlayerState. Their CG_TouchItem calls are unreachable. Both server G_TouchTriggers paths comment out the broader item test and use entity contact. [PlaceCampaignItem](../../src/game/Item.cpp "PlaceCampaignItem") sweeps the same item bounds as touch after the spawn delay. Reject an embedded start before enabling pickups, skip suspended or bound items and retain mover contacts. Segment the descent to respect Q4 trace length. This supersedes the earlier start-solid finding.

[TouchCampaignItemSP](../../src/game/jkx/ai/NPC.cpp "jkx::TouchCampaignItemSP") uses the same class, control, faction and drop checks as scripted grants. Only a successful NPC grant hides and removes a physical item. Academy requires a matching recovery goal for eligible drops. Legacy walker pilots cannot pick up items. The OpenJK Academy use-only extension remains separate from original touch rules. Ordinary holdables cap at five per type, keys use independent slots. Selection and consumption remain A7.

Both MP G_TouchTriggers implementations query a 40-unit horizontal box. [PlayerTouchesItemMP](../../src/game/jkx/mp/ItemTouch.h "PlayerTouchesItemMP") accounts for the placed eight-unit hull and one unit of link padding, or the larger launched hull. X spans minus 49 through 44 for placed items and minus 50 through 44 for drops. Y and Z allow 36 units in either direction from the retail player origin. Preserve actual hull contacts for other triggers. [ExcludeArenaItem](../../src/game/jkx/mp/ItemEligibility.h "ExcludeArenaItem") applies notteam or notfree before registration. Duel, Power Duel, Siege and disabled Force masks filter supplies after registration. A deployed seeker does not occupy a carried slot. Duplicate contacts reject hidden items and placeholders.

MP CG_TouchItem is live and belongs to command replay. Pending checks include contested grants, rejected prediction, active Rage from Force, restricted-mode equipment, dynamic `disable_<classname>` replication and A7 holdable selection. Native combat policy fixtures passed for contact edges, floor segments, suspension, team and mode gating, walker exclusion and carried counts. A9 checks physical floors, moving supports, contested pickups, NPC recovery and activation after reload. No live evidence claimed.

### A1 local arena pickup prediction

JK2MP 85f5846 and JK3MP d71d53e8 cg_predict.c both predict item events after movement. OpenJK codemp retains the Academy dropped-item exclusion. The commented-out armor, health and ammo exclusions do not run. Both clients use the weapon tag for the temporary one-unit ammo hint, even when the authoritative ammo index differs. Only existing playable JKX pools receive the hint.

[PredictPickupMP](../../src/game/jkx/mp/ItemPrediction.inl "jkxMultiplayerPlayer::PredictPickupMP") shares [admission](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::CanGrabArenaItem") with the server. An unacknowledged contact hides the local model while preserving the trigger and snapshot readiness. Replayed commands may restore weapon intent. A single fresh frame issues local feedback. Matching owner notifications are suppressed while pending. Other takers keep their sound. [ReconcilePickupsMP](../../src/game/jkx/mp/ItemPrediction.inl "jkxMultiplayerPlayer::ReconcilePickupsMP") checks spawn identity, life, instance, availability and the processed command watermark. A still-ready item reappears after denial even if its own snapshot was unchanged. No wire fields changed.

Use `cg_predictItems 0` for the authoritative control. The local prediction defaults to enabled. Shields, seekers and E-Web ownership are server-only pending A7 replication review. CTF flags use their separate owner. The arena declarations still need name and icon bindings for the complete Classic pickup notice. Frame-local feedback cannot undo audio already played for a rejected request.

Release and combat policy fixture passed, including disabled prediction, both drop rules, repeated contacts, snapshot reapplication and the acknowledgement boundary. Linked and staged game DLL SHA-256 `9E82BCB8B5C5161AAE546C4EDF4F681D3F60A5D51B7F8F5B0C4E73C5486C7B59`. At A9 use two players racing for a weapon and compare `JKX_PICKUP_PREDICT`, `JKX_PICKUP_RESTORE`, authoritative grants and remote feedback under latency. Also check that a denied item stays visible until separation and a fresh touch. Live verification pending.

### A2 shield clearance and seeker deadlines

Raven JK2MP 85f5846 and JK3MP d71d53e distinguish PM_ItemUsable and G_ItemUsable from PlaceShield. Both arena commands now [check clearance](../../src/game/jkx/mp/Player.cpp "ShieldUsableMP") with an eight-unit half-width before spending the item. Looking up shortens the 64-unit horizontal reach. A fraction of exactly 0.9 fails. [Placement](../../src/game/jkx/mp/PortableShield.cpp "jkxPortableShield::Place") repeats with four units. Native contents checks supply start-solid information. An unobstructed 4096-unit drop is legal. Failure after admission does not refund the shield.

In both w_force.c implementations the seeker survives the exact 30-second deadline. [Orbit and fire](../../src/game/jkx/mp/SeekerDrone.cpp "jkxSeekerDrone::Think") now agree with the owner and bots. The last shot needs a passed firing deadline and at least five seconds left. Release and ArenaItemsTest boundary assertions passed. A9 still needs live placement, inventory and remote expiry checks. A7 owns moving support, replicated inventory and warning feedback. Selected-item holds, private duel restrictions and failure events remain partial.

### A2 trigger interruption and release

W02 compares the two Raven campaign PM_Weapon paths (85f5846 and d71d53e) with both arena PM_DoChargedWeapons implementations. [Input polling](../../src/game/Player.cpp "idPlayer::GetHeldWeaponInput") now separates a temporary campaign pause from loss of ownership, death or a switch. A roll or knockdown leaves a held charge armed. Academy also checks close Drain and drops a single held melee button on a ready frame. The ranged Drain pulse has no grab target. Creature capture without a player state producer remains outside this check.

Bowcaster primary wins a simultaneous press. Thermal alternate wins and a changed throw starts a new charge. Only Outcast MP times out the held thermal button. The Academy arena starter pistol releases after five seconds even without drain. The [rocket launcher](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::ProcessTrigger") holds alternate fire in both campaigns, passing its lock into synchronous launch before cleanup. Generic campaign weapons are recreated unarmed on load. No new save or wire fields.

Release compilation, fresh diagnostics and native combat policy passed including CampaignWeaponTriggerTest and TriggerTest. A9 needs held inputs through interruption, save, switch, respawn, lock and release under replay. Selected-item holds and Academy vehicle commands are separate input dependencies.

### A2 replacement after depletion

W21 revisits 0250bd75e, ac18a329b and 905e8b73f against both pinned cgame CG_OutOfAmmoChange implementations and OpenJK. In campaign play the first selection resets the 200 ms debounce, making subsequent searches fail. [Candidate selection](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::OutOfAmmoChange") stops at that first choice and now uses the same ammunition and mount check as cycling. Safe selection skips the three thrown or placed explosives. Otherwise the search omits the original explosive and an empty remote, even when a pack is planted. The baton remains last. [Player acceptance](../../src/game/Player.cpp "idPlayer::SelectReplacementSP") preserves the 500 ms saber delay, selector handoff and AT-ST weapon toggle without a second directed explosive cycle.

Both MP releases search descending ordinals, exclude four explosives in safe mode and accept an empty remote only with a planted pack. The Academy search starts at the old Bryar, then concussion. The native player checks ownership, definition, reserve and deployment before switching. This closes the two Academy MP decision rows by source trace and policy checks. A9 still needs actual local and remote replacement following deployment, detonation, depletion and replay. No new gameplay verification credit.

LLVM 23.1.7 Release and the combat policy fixture passed. WeaponReplacementTest covers all 13 and 16 arena ordinals, safe filtering, planted and absent packs, both campaign orders and the original explosive exclusion. The staged game module matches the linked DLL (SHA-256 C4F8B627E21CD0E40BA10583DC71B160376636E344900DCFC3E731AEEC9FC686).

At 9fbb98217, Weapon_Combat and the weapon states still awaited the [A2 weapon switch clock](#a2-weapon-switch-clock). Arena replay needs a separate repeated generic-command check. Academy pilot immediate fire requires the absent MP vehicle command producer. Verify the piloted CLASS_VEHICLE path directly when that producer exists.

### A2 weapon switch clock

Raven 85f5846 and d71d53e share PM_BeginWeaponChange and PM_FinishWeaponChange ordering across the four player paths. Upstream 9453fe45b supplies the view weapon, states and snapshot transport. The previous 86b38d529 cooldown check guarded campaign lowering only. [UpdateWeaponSwitch](../../src/game/jkx/weapon/Switch.inl "idPlayer::UpdateWeaponSwitch") now accepts the request after a committed shot or saber move, clears zoom and runs [Begin](../../src/game/jkx/weapon/Switch.h "Begin") once. A second request during the 200 ms drop changes only the desired slot. [FinishDrop](../../src/game/jkx/weapon/Switch.h "FinishDrop") checks the deadline. The player checks ownership again before switching and spending 250 ms raising, even when reselecting the original slot. An intervening request during raise adds 200 ms to the remaining time. The ready command consumes no attack.

Both arena PM_Weapon implementations and Outcast SP ordinary weapons subtract frame time without clamping. The first 8 ms overdue frame therefore leaves 242 ms of raise. Outcast SP saber and Academy SP clamp the same frame and start a full 250 ms raise. The native view and torso states still play. Initial equips, forced grants and network catch-up keep their direct paths.

The player dictionary persists campaign phase and absolute deadline independently of the current, ideal and previous slots. A rebuilt ordinary weapon resumes the old slot during a drop. The saber retains its saved thread. Arena matching snapshots keep a live clock. A rejected local drop back to the current slot clears the pending lower request. Player lifetime, spectator and entity changes reset the clock. Existing packets cannot tell a late observer the exact age of a missed switch.

Release and fresh LLVM 23.1.7 diagnostics passed. WeaponSwitchTest in the native combat policy suite checks firing rejection, drop, reselect, retarget, frame overshoot, pause and copied state. The staged DLL matched the linked CADD4B4C7E363212E02366A73881329BBCB54508552E33BF26C48C99FC92EE3C build. A9 still needs actual save restoration, held fire at both deadlines, saber interruption and delayed or rejected multiplayer changes on Vulkan.

### A2 Academy generic commands

Raven JK3MP d71d53e8 `codemp/game/g_active.c` ClientThink_real and OpenJK both write the identity before item admission. The code sets 300 ms despite the older 100 ms comment. At equality the repeated request still fails. Push and pull replace the identity but retain the last deadline. JK2MP 85f5846 has no such gate.

[Admit](../../src/game/jkx/jk3mp/GenericCommand.h "Admit") tracks that per-life decision for Academy, including failed attempts, saber toggles, team powers and gestures. [PredictImpulse](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PredictImpulse") counts rejected inputs for acknowledgment. Replay uses the original admission bit and leaves the clock alone. Server arrival time remains authoritative under jitter. Native emote flood protection precedes gesture admission. No packet fields changed.

GenericCommandTest covers the equality boundary, intervening commands, push/pull and reset. Release compilation passed. Pending A9 checks include replay under packet loss, a denied item followed by another attempt and reconnect. Generic impulse admission does not supply the separate held-item button, large bacta slot or denial feedback.

### A2 campaign weapon interruptions

Raven JK2SP 85f5846 and JK3SP d71d53e8 PM_Weapon both leave the selected weapon pending during knockdown and rolls, even while the weapon timer runs down. Academy close Drain returns before the decrement. PM_WeaponLightsaber gives the Academy spawn lock precedence over recovery. [WeaponPauseSP](../../src/game/jkx/sp/weapon/Trigger.h "WeaponPauseSP") separates the two clocks.

[Weapon_Combat](../../src/game/Player.cpp "idPlayer::Weapon_Combat") now stops stale attacks before changing slots and carries the deadline forward only for frozen time. [LaunchSaber](../../src/game/jkx/weapon/WeaponSaber.cpp "jkxWeaponSaber::LaunchSaber") checks the same gate on direct alternate input. Disarm and forced drop remain separate. CampaignWeaponTriggerTest covers overlapping gates and expiry at a frame boundary. Release compiled. A9 should hold a charged shot through knockdown, change the selected slot during recovery and attempt a throw during Drain.

Outstanding Academy branches include the saber controller's forward roll-stab request in the last 250 ms, specialist Wampa victim ownership and the delayed thermal release in A5. Check each restriction against an actual capture or animation request before closing the aggregate.

### A2 arena charge and release

Both pinned PM_DoChargedWeapons implementations (85f5846 and d71d53e8) require enough ammo for the next debit plus release. [Hold](../../src/game/jkx/mp/Charge.h "Hold") checks that reserve even after the last scheduled debit. Equality does not spend. The old pistol costs two plus one per eligible tick, bowcaster five plus five, scope and DEMP2 six plus three. Academy's free sidearm and thermal timeout rules remain separate. [Profile](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::Profile") selects the release cost and cooldown before modifiers. FireShot consumes that profile once. A forced bowcaster release with alternate still pressed uses alternate.

The arena scope counts two steps per 50 ms independently of reserve. [PrepareHitscan](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::PrepareHitscan") requests two traces at 250 ms and three at 500 ms. Full charge takes 1500 ms or 5000 ms in Academy Siege. DEMP2 counts 700 ms units. These changes cover the charge and debit rule. A4 still owns target-specific penetration, disintegration and the DEMP2 pulse. Both retail g_weapon.c implementations trace the pulse instantly, apply one damage on a tap and otherwise scale damage by charge. JKX still launches a traveling bolt and AltRadiusDamage uses a fixed scale. Check tap, 700, 1400 and 2100 ms against a stationary target. Active MP Rage belongs to the Force campaign.

ArenaChargeTest checks reserve, exact deadlines, trace thresholds, Siege and DEMP2 steps. Release compilation passed. A9 should compare fresh commands and replay through scope cancellation, forced release, weapon replacement and remote presentation. No new snapshot fields.

### A2 arena hand ownership

Raven JK2MP 85f5846 and JK3MP d71d53e8 PM_Weapon both return while forceHandExtend owns the torso. HANDEXTEND_WEAPONREADY adds 250 ms before ticking that command even when saber animation has its own owner. [PauseWeaponHand](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::PauseWeaponHand") saves remaining time on the first frame and reuses the native drop and raise path. [GetHeldWeaponInput](../../src/game/Player.cpp "idPlayer::GetHeldWeaponInput") distinguishes suppression from release. Academy w_force.c clears weapon time on knockdown and exits directly on a successful roll getup. The local timing cache does not extend either snapshot.

ArenaTriggerTest covers exact expiry, knockdown, retained time, a queued switch and single recovery. A9 must compare hand interruption and corrected commands in FFA Raven and FFA2, including a rejected power during a charged shot, a skipped raise and death during a drop.

The two MP inventory selectors still emit discrete impulses. All 16 usercmd button positions already have users. Academy cl_input.cpp also remaps combined Force and Use to the held item. A7 needs a selected-item input producer and replicated ownership before testing PMF_USE_ITEM_HELD through a failed placement, release, repeat and private duel. Preserve ordinary world use. The JK3MP immediate server fire branch additionally requires a piloted CLASS_VEHICLE and its MP command owner. Test one accepted event with no second predicted shot when that vehicle path exists. Neither a campaign mount nor an emplacement exercises this path.

The Academy roll-getup branch was rebound to the same AdjustClientSpeed condition after adding the direct hand reset. Generic command acknowledgment now also drops an unconfirmed pending hand pause when the server rejects an impulse. A correction arriving after the local raise has started still depends on Q4 catchup. Exercise that late case separately under network impairment.

The A2 Release combat-policy executable passed with GenericCommandTest, CampaignWeaponTriggerTest, ArenaChargeTest and ArenaTriggerTest. Fresh clangd diagnostics reported no errors in the changed translation units. The staged game DLL matches the linked module at SHA-256 `3DA17C8153B75902B928E8EB61AC0A195EB011274E24FB81429846B43D85486E`. Live verification remains scheduled for A9.

Rechecked `player.channel-holds` for A2. SP scripted holds and arena roll ownership remain independent of trigger polling. JK3MP SaberAttackEvent excludes the individual airborne kick tags, and KickFlipContact accepts only Outcast wall flips. Neither supplies the missing Academy aerial kick contact and recovery. Keep that outcome partial and verify an accepted airborne kick against a target before granting credit.

### A3 Academy rocket interception

Academy MP d71d53e8 g_weapon.c WP_FireRocket arms both launcher rounds at ten health. RocketDie disables its own callback and shot contents before G_ExplodeMissile. OpenJK retains that ordering. JK2MP 85f5846 and both campaign paths lack this shoot-down rule.

[ArmRocketJK3MP](../../src/game/jkx/weapon/WeaponRocket.cpp "jkx::ArmRocketJK3MP") selects the generated rocket_projectile and rocket_guided definitions. The existing guided death callback releases its target. [Killed](../../src/game/Projectile.cpp "idProjectile::Killed") delegates to Explode with no direct victim. No impact plane exists, so interception keeps the missile origin for splash. Contents and damageability clear before radial damage, with credit retained by the launcher. Q4 owns cleanup and networking. Vehicle-specific health remains separate.

RocketInterceptTest covers variant and projectile admission. Release compilation and fresh diagnostics passed. At A9 intercept guided and unguided rounds just below and at ten damage, verify one explosion and launcher attribution, then repeat against Outcast as a negative control.

### A3 missile speed for target leading

Academy SP d71d53e8 g_weapon.cpp weaponSpeed and AI_Jedi.cpp Jedi_FaceEnemy agree with OpenJK on the low-health test, fire-mode exclusions and random lead. [BobaFaceEnemy](../../src/game/jkx/jk3sp/ai/BobaFett.inl "jkxStormtrooper::BobaFaceEnemy") checks the current enemy and equipped weapon before [BobaLeadSpeed](../../src/game/jkx/jk3sp/weapon/MissileSpeed.h "BobaLeadSpeed") selects the primary or alternate coefficient. These are aim values, including hitscan ranges. They do not change projectile physics.

JKX samples the eye-to-eye lead at prefire in AttackRanged, then passes that direction through the usual cone and spread without applying a second prediction. Retail samples during Jedi facing. Between shots JKX keeps its existing tactical facing. Scripted and cover shots retain their own aim. MissileSpeedTest covers the mode table and half-health boundary. Release compiled. A9 should compare a moving enemy at and below half health, then switch to flame, sniper and guided rocket.

JK2SP lacks this decision. JK2MP bot lead remains independent. Academy MP NPC_AI_Jedi uses the constant 500 from g_weapon.c. An MP server NPC owner is still required to exercise that facing decision. Check a moving target at a known distance once that owner can dispatch, without modifying player bot commands.

### A3 muzzle clearance and arena bolt launch

Raven 85f5846 and d71d53e8, SP g_weapon.cpp WP_TraceSetStart and MP g_weapon.c CalcMuzzlePoint, W_TraceSetStart, WP_TraceSetStart and WP_FireBryarPistol. OpenJK codemp retains the distinction between the thermal eye sweep and the origin trace. The arena muzzle uses snapped forward/right offsets and world Z. Rocket height is 0 in Outcast and −4 in Academy. A map shooter supplies zero view height.

- [CalcMuzzlePointMP](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::CalcMuzzlePointMP") feeds the arena player, nominal ray and map shooter. [TraceSetStart](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::TraceSetStart") selects a five-unit SP muzzle-plane sweep, three-unit MP thermal eye sweep or point from MP body height for flechette secondary and Academy concussion. Preserve solid starts. Q4 owns collision queries, hand-tracked VR clearance and the SP attachment. The shot origin can change independently of the visible flash.
- [Launch](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Launch") uses the effective shooter's Academy SP exception for Boba Fett's E-11. Both arenas share 1600-unit/s Bryar shots, 10 primary damage, 15 at one alternate charge and 17 per charge above one. Alternate half-width is half the charge count. Keep the charge distinct from damage multipliers. [Prediction](../../src/game/jkx/mp/BoltPrediction.cpp "jkxBoltPrediction::Update") sweeps that hull before snapshot handoff. Predicted Bowcaster fans leave random pitch to the server.
- Release compilation and the combat policy fixture passed, including muzzle policy, rocket offsets, charge radii and damage steps. Staged game SHA-256 D4A71FD7A697C65318E6482C565D308B9410FABB79CA50030D9E3A108DBDC75A. A9 still needs near-cover shots, thin-edge charged hits, remote handoff and NPC shots at obstructed attachments. Vehicle fire, VR and deployable placement are separate paths.

### A3 campaign rolling and sticky contact

Raven 85f5846 and d71d53e8 g_missile.cpp G_BounceMissile, G_GroundTrace, G_RollMissile and G_MissileStick retain these decisions in OpenJK. Compare the earlier JKX thermal support work in 4c39915ca and object scheduling in c3dc00027. Those arena owners remain separate.

- [RunProjectilePhysics](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::RunProjectilePhysics") samples gravity at impact and reflects at half speed. A floor with normal Z above 0.7 and rebound Z below 40 enters [RollMissileSP](../../src/game/jkx/weapon/ThermalProjectile.cpp "jkxThermalProjectile::RollMissileSP"). The 0.25-unit probe, support damping, four sweeps, five planes, crease and final chord preserve the order of the campaign decisions. Roll ignores the missile itself, so a live thrower is eligible again. Q4 owns collision results, scheduled events, push triggers and liquid crossing. An all-solid contact with no native normal preserves lateral motion and drops vertical speed. The timed warning remains separate from collision. Academy uses a different danger threshold for NPC throws because only the player arms the proximity delay.
- [Collide](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Collide") emits the alert before testing a sticky rebound. NPCs and misc_model_breakable reject the mount. The incoming normal component determines the impulse and the next step takes the ten millisecond lead once. Ordinary brush attachment switches the retail entity out of missile dispatch. G_RunStuckMissile alone does not justify crushing a mounted charge whenever its support moves.
- ThermalRollTest and StickyImpactTest cover strict thresholds, mode dispatch, support loss, damping and rebound impulse. Pending A9 checks include primary throws down a slope and across a corner, return to thrower, mid-roll and rebound saves, water, NPC and breakable contacts, a brush mount control, secondary impact and both MP fuse paths. Guard reflection, pulse handling and terminal splash ordering remain separate from the rolling result.

### A3 turret projectile ownership

This supersedes the earlier missing Academy ceiling-turret entry and the unresolved Outcast panel launch. The scope here is projectile creation and ownership. Aim, activation and the rest of the map controller remain in W6.

- Campaigns, 85f5846 and d71d53e8 g_turret.cpp, Academy wp_emplaced_gun.cpp and OpenJK. The W6 implementations in f9f9da267 and 7519b87c1 already connect [Shoot](../../src/game/jkx/sp/camera/PanelTurret.cpp "jkxPanelTurret::Shoot") to player input and [Fire](../../src/game/jkx/sp/ai/CeilingTurret.cpp "jkxCeilingTurret::Fire") to animated mounts. The panel configures speed, damage and an independent muzzle. Academy turbo uses a point hull and a ten-second lifetime. The mount supplies speed, damage and blast values. [Explode](../../src/game/jkx/weapon/TurretBolt.cpp "jkxTurretBolt::Explode") applies copied splash settings only on the first terminal contact.
- Both MP g_items.c sentries call WP_FireTurretMissile. [Fire](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::Fire") keeps the deployer as owner while Q4 excludes the mount throughout the sweep. Raven continued past a mount hit. The portable shot has its own point hull, leaving the seeker's inherited size intact. [LaunchTurretMP](../../src/game/jkx/weapon/TurretBolt.cpp "jkx::LaunchTurretMP") truncates scaled velocity and passes the residual through native launch. Portable and turbo shots snap the origin and use eight as the reflection limit without enabling world bounce. Direct Hoth and G2 shots retain their muzzle. Native remote trajectories still use the network direction and class speed.
- Academy MP g_turret_G2.c passes a separate impact ID into WP_FireTurboLaserMissile. [ExportTurboImpact](../../src/tools/q3converter/Q3TurretShots.inl "ExportTurboImpact") imports the original sound, green glow and six 17 Hz frames for future conversions. Native BSE uses the midpoint size envelope and a single oriented burst. The optional second burst and randomized size remain presentation differences. No staged map has this generated shot. Qualify impact playback on a converted turbo fixture before claiming visual equivalence.
- TurretLaunchTest checks lifetime, snapping and bounce policy. A9 still needs owner credit and self-clearance on both MP sentries, a player panel shot, a scripted SP turbo shot and a server/client MP turbo hit and timeout.

### A3 bolt contact and feedback

This review covers the flight and impact decisions. A4 and A5 own weapon balance and alternate-fire timing. A9 owns live qualification.

- Both MP releases in game/g_missile.c truncate origin and scaled velocity in CreateMissile. [Launch](../../src/game/Projectile.cpp "idProjectile::Launch") and [Update](../../src/game/jkx/mp/BoltPrediction.cpp "jkxBoltPrediction::Update") share the velocity rule. A redirected projectile publishes a new flight leg in the existing snapshot fields. Remote reconstruction still uses the nominal speed and quantized direction.
- Both campaigns test the horizontal cone on a blade hit. Academy first draws against defense squared, then uses a separate reflection draw with active Speed. Outcast keeps its two reflection draws. A failed guard retries the sweep excluding only that blade, leaving the body solid. Academy gas detonates on blade contact. No extra OpenJK forced-animation predicate on the saber entity.
- Both MP G_MissileImpact paths use [MissileDefenseMP](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::MissileDefenseMP") for rank reduction, absorption, scatter and recovery. Academy can directly select a free quadrant on blade contact. The separate heavy brush and maglock branches use the actual converted damage filter and target type. Future Academy MP shielded NPCs still require those actors to publish their shield state.
- G_BounceMissile and [Collide](../../src/game/Projectile.cpp "idProjectile::Collide@2") use a single response. SP shrapnel includes its zero-count contact. MP starts at five to eight. Bowcaster alternate fire has three undamped bounces. Arena half-bounce checks total rebound speed on shallower planes. SP compares vertical speed and keeps thermal rolling separate. Native particle collision and saved rest state remain in Q4.
- Both arena flechette grenade contacts invoke the armed pulse first, then ordinary splash excluding the victim. Timeout invokes only the armed pulse. JKX marks it spent before callbacks, cancels the fuse and keeps native exploded-state rejection. This implements the lifecycle intent of the OpenJK double-think fix without reusing a freed missile. The existing grenade damage definition supplies the radius and damage classification.
- [PlayRicochet](../../src/game/jkx/common/weapon/Ricochet.inl "PlayRicochet") separates campaign contact material, Academy world bowcaster hits, MP saber events and ordinary silent MP bounces. Native BSE approximates the particle envelopes and restitution. Nested smoke, haptics and exact distance culling remain presentation differences.
- Release compilation and the combat-policy fixture passed. At A9 check blade miss then body hit, return fire credit, a weak bolt against a heavy brush and a maglock, bowcaster rebound speed, a final shrapnel contact, same-frame fuse/contact, removal and the next flag drop. Compare server and observer cues and count one guard effect. No live result is claimed here.

### A3 lob selection and support dispatch

- Both SP versions of WP_LobFire feed a seven-attempt thermal arc search. [AimThermalAtEnemy](../../src/game/jkx/weapon/WeaponFire.cpp "AimThermalAtEnemy") uses actor origin, the pinned aim draws, integer millisecond endpoints and 500 ms sweeps. Reject initial overlap before testing the enemy or close ground. A damageable obstruction can replace the fallback without narrowing the nearest-distance threshold. Q4 supplies contents and hull queries. OpenJK floating draw differences do not replace the pinned draw convention.
- The separate must-hit repeater request in Outcast AI_GalakMech and the only Academy MP caller in NPC_AI_GalakMech need a Galak attack controller. Check direct versus alternate fire after blocking a 1500-speed arc when that NPC decision exists. Academy MP gets no implementation credit for an SP thermal throw. The other Academy MP dependency is a server-side Boba projectile-speed request.
- This replaces the earlier missing support-motion finding. In both pinned SP g_weapon.cpp files charge_stick and touchLaserTrap switch to ET_GENERAL before WP_Stick. Thrown sabers clear the stick flag before restoring ET_MISSILE. In both MP g_weapon.c files traps become ET_GENERAL and TrapThink calls G_RunObject. Detpacks never combine both prerequisites. OpenJK retains this dispatch. G_RunStuckMissile cannot crush those deployed weapons just because support moves. All four entries are inactive. Broken support and blocked movers remain separate world checks.
- Updated the saber crosswalk for the A3 guard split. Held MP projectiles reach MissileDefenseMP through BlockMissileMP. The off-hand flight comparison remains independent.
- Release compilation and LobTest passed in the combat-policy fixture. Check open, start-solid and breakable throws in Pit at A9. Compare a moving door carrying a charge against an obstruction and destroyed support.

### A3 terminal effects and remote shot identity

The A3 register covers 37 outcomes across four variants. 31 now have implementations, four are inactive after the support-dispatch review and two lack Academy MP NPC callers. The Galak Mech server AI owns the missing lob request and the Boba Fett server AI owns the missing missile-speed lookup. Check a blocked repeater arc and a moving target respectively once those actors can issue commands. Campaign helpers cannot establish arena coverage.

- Both cgame FX_DEMP2_AltDetonate paths attach a cubic, half-height shell to the detonation location. Campaign lifetime is 1300 ms and arena lifetime is 800 ms. [OnLaunchProjectile](../../src/game/jkx/weapon/WeaponDEMP2.cpp "jkxWeaponDEMP2::OnLaunchProjectile") stores the charge independently of damage. [Explode](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::Explode") sends the effect once. This supersedes the older thermal grenade mapping. Existing radial damage timing is separate.
- FX_DisruptorAltShot gets a second line at full charge. [HitScan](../../src/game/Game_local.cpp "idGameLocal::HitScan") draws to both miss and hit endpoints, including actor contacts. [Hitscan](../../src/game/Weapon.cpp "rvWeapon::Hitscan") uses the existing declaration index for the alternate penetration limit and full stripe. Prediction and observer replay use the same identity without adding wire fields.
- [PelletWallEffect](../../src/game/jkx/common/weapon/TerminalWall.inl "PelletWallEffect") selects the flechette wall graph and range gates. [PlayRocketBlast](../../src/game/jkx/common/weapon/TerminalWall.inl "PlayRocketBlast") serves guided and unguided rockets. Native BSE approximates randomized envelopes, flash and sound layering. The rocket retains one native explosion sound.
- The converter exports one graph per effect file. Run jk2-weapon-presentation against the Outcast base in an isolated profile, then stage_weapon_effects on the generated game directory. Reruns check all destination identities before adding missing files. Maps, grids and saves are untouched.
- A9 still needs actual hits, misses and same-frame confirmation under Vulkan. Check observer charge stripes, duration at each charge, pellet marks, rocket flashes and suppression of duplicate predicted feedback. Source and declaration checks alone cannot validate those visuals.

A3 boundary checks passed on the Release build. The staged game DLL (SHA-256 prefix `E38511D59855`) matched the linked module, and the staged client, dedicated server and PK4 matched their build outputs. Combat policy, Q3 BSP, Raven text and five asset closure checks passed. The isolated Vulkan session resolved all 16 effect names after separating the graphs. The final stage checked 17 affected sourcemap groups. Visual and network qualification remains pending for A9.

### A4 direct fire and penetration

The comparison uses Raven 85f5846 and d71d53e8 alongside the OpenJK branches. The prior launch and charge reviews (3bd167763, af771ea29 and 78fa565b4) established transport, payment and beam selection. This pass follows those values into the actual shooter, observer and target paths. The original MP block ordering is retained. OpenJK's Academy map shooter additionally exercises the same declarations.

- W08 and the Academy pistol. [FireBryarPistol](../../src/game/jkx/weapon/WeaponBryar.cpp "jkxWeaponBryar::FireBryarPistol") carries the charge separately from the damage multiplier. [BindMissileTrail](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::BindMissileTrail") keeps the actual callback when Academy reads Bryar damage for both pistols. The arena observer uses the numbered projectile and a separate read-only charge clock from the existing snapshot. Only the local firing thread can release it. Compare a level-one and level-five shot on a spectator, including a switch, interrupted hold and respawn.
- W09 and W11. Both arena g_weapon.c paths draw no E-11 primary spread and use 1.6 degrees on alternate. This supersedes the earlier 0.5-degree MP finding. Campaign baselines stay at 0.5 and 1.5. [BowcasterShot](../../src/game/jkx/weapon/WeaponFire.cpp "jkxWeaponFire::BowcasterShot") draws velocity before angular offsets. Academy SP active Sight 2 removes even the charged fan. Both MP games reduce damage per bolt to 50, 40 and 30 on one, three and five shots. The client previews yaw and leaves random draws to the server.
- W10. [HitScan](../../src/game/Game_local.cpp "idGameLocal::HitScan") consumes scoped trace slots, preserving the previous contact as the ignored entity. Both SP games pass breakable models. Outcast passes movers including glass and Academy stops at them. Galak stops the beam. A scoped hit retains joint information without regional scaling. MP stops on props, uses 30 primary damage (50 in Siege) and 70 plus charge for scoped hits. Rank-three saber blocks terminate the beam. On a lethal full charge the existing body event dissolves the current life and suppresses corpse copying. Q4 owns lag compensation, hit feedback and the fade.
- W13. The campaign shot travels up to 4096 units before a 1300 ms pulse with the imported base alternate damage. Academy interrupts Saboteur cloak. Both MP releases trace immediately and apply 800 ms pulses in overlapping bands. A tap below 700 ms deals one, followed by 8, 12 and 19 damage for charge steps one through three. MP excludes the shooter. The Academy shock deadline is shared by direct hits and the pulse. Verify swept edges, vertical distance, cover, owner exclusion and mixed-title targets.
- Remaining MP penetration dependencies stay partial. Force needs a timed dodge action with pose and speed recovery, including a Seeing producer for JK2MP. Check rank-three Seeing against an eligible shot and a busy defender without colliding with the existing meditation exit state. Game modes must expose private duel membership to the trace. Academy MP NPC and vehicle owners must identify shielded sentries and non-animal mounts before their immunity branches can be qualified. Check with an unrelated duelist, shielded sentry and mounted target. Existing snapshot and save formats are unchanged.

Release compilation, fresh diagnostics for 15 translation units and the combat-policy fixture passed. The staged game module matches the linked DLL at SHA-256 prefix A5C797219160. Client, dedicated binary and PK4 hashes also match. These are source and fixture results. A9 retains the live observer, contact and shot timing checks.

### A5 deployment definitions

The native [deployable exporter](../../src/tools/q3converter/Q3Convert.cpp "PlayerDeployableDecl") binds the existing warning cues, the trip mine hum and the arena splash selector on trip mines. A clean bundle and `jkxQ3Convert jk2-deployable-definitions` use the same generator. The latter emits only the two definitions under `generated/def/` for review before staging. The Release client regenerated both in the isolated Vulkan profile. Comparison with the installed pair found exactly those four added keys. This verifies asset binding inputs only. No scored outcome changes until the gameplay consumers are checked.

### A5 explosive lifecycle

The comparisons below use Raven 85f5846 and d71d53e8, OpenJK 260c59c2 and JKX through 83990a7e4. They supersede the earlier missing death throw, placement limits and MP muzzle findings.

- In both campaigns, g_combat TossClientItems checks BOTH_ATTACK10. [Event_Attack](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::Event_Attack") requests the NPC windup for 700 ms unless a continuing burst or explicit delay owns it. A different pose interrupts the delayed attack. [DropThermal](../../src/game/jkx/sp/DeathDrops.inl "DropThermal") uses the last aim, weapon point, muzzle clearance and one frame of charge. A player charging in BOTH_THERMAL_READY drops ammunition. The earlier C8 player charge check conflated holding with throwing.
- WP_RemoveOldTraps and WP_FireDetPack feed [placement limits](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::LimitDeployments"). The SP mine cap is ten in Outcast and five in Academy, per owner and attached only. Original Academy also checks for exactly five packs globally and invokes ObjectDie. OpenJK later uses ten mines and removes this pack limit. Both MP games count ten per owner including airborne charges. Cheats exempt packs. Manual remote fire checks the limit before detonation. Death bypasses that check.
- [Mounting](../../src/game/jkx/weapon/DeployedCharge.cpp "jkxDeployedCharge::Collide") replaces the flight hull, binds the contact normal and starts the warning deadline. SP beams check every 100 ms. Alternate traps poll nearest hull points every 500 ms within 190 units, expire 40 seconds after launch and wait 200 ms after detection. Outcast MP uses a timed alternate. Academy MP checks eligible players and friendly fire. Native collision, server object movement, queued events and snapshot layout stay with Q4.
- WP_ExplosiveDie and laserTrapDelayedExplode test attacker slot zero. [DeployedBlast](../../src/game/jkx/weapon/Explosive.h "DeployedBlast") divides damage and radius as integers. Placer credit survives interception. Only Outcast SP ignores the placer. MP mines wait 100 ms and MP packs retain DetPackBlow. Both campaign thermal deaths enter the thermal warning path.
- WP_flechette_alt_blow uses the bouncing pair's trajectory point. The dormant prox_mine callbacks have no active launcher in any variant. The corresponding outcome covers the reachable fuse and blast. No sticky mode is selectable. Campaign grenades exclude corpses.
- [UpdateRocketLockMP](../../src/game/jkx/weapon/WeaponRocket.cpp "jkxWeaponRocket::UpdateRocketLockMP") traces 2048 from WP_MuzzlePoint using player-solid contents. PM_RocketLock retains the same client and accepts a replacement after 500 ms. A miss can freeze feedback while release still measures from acquisition. Normal feedback and guidance take 600 and 750 ms. Siege takes 1200 and 1500 ms. Both original MP releases give lost guidance another ten seconds. Later OpenJK's longer lifetime is separate.
- Remaining Academy MP acquisition dependency belongs to the MP entity-state producer. Raven tests the PW_CLOAKED enum value against the packed powerup mask during acquisition, then tests actual cloak during guidance. JKX can cancel guidance on native invisibility. Exact mask behavior and ET_NPC acquisition require replicated Raven powerup state and client-backed arena NPCs. Check pull versus cloak during dwell, cloak after launch and NPC acquisition independently.

Release client, dedicated server, module and combat policy fixture passed. The staged module matches the linked DLL at SHA-256 `46BBA435471D781167E388736DD3B58B128F991B7B0E59D5A6DCDC7AE8432753`. Fresh resolver diagnostics found no errors in affected translation units. At A9 run jkx_campaign_drops with command and damage in both campaigns, the shared weapon NPC lob and pack sequences, mount and restore a live tripwire, shoot it from slots zero and one, check in-flight remote fire and compare the normal and Siege lock boundaries under Vulkan. These live checks remain pending.

### A6 Academy impact and class import

The native converter reads effects/melee/punch_impact.efx through the same particle parser as the two kick effects. The punch has one spherical burst and four sound choices. The kick graphs keep four stages and five samples. The Yavin weapon-views step stages the punch separately so existing specialist receipts stay valid. Release conversion through `jkxQ3Convert --title jk3 jk3-punch` produced eight files including the steam material, sprite graph and decoded samples. The generated BSE uses generatedNormal for axisFromSphere. Actual playback remains an A9 check.

The arena reader passes an explicit CFL_HEAVYMELEE flag through the editable class declaration. The only occurrence in the shipped Wookiee profile is commented out. The native Raven text fixture checks an authored grant and reset on the next class. This stage verifies import only.

### A6 melee and specialist weapons

The campaign [strike](../../src/game/jkx/weapon/WeaponMelee.cpp "jkxWeaponMelee::Melee") follows Raven 85f5846 and d71d53e8 WP_Melee. Both sweep a six-unit box over 32 units for players or 64 for NPCs. Both use primary damage on the ordinary fire event. Academy adds the non-Chewie heavy multiplier from NPC_SetMiscDefaultData and the OpenJK world impact. The native contact event preserves the attacker's authority. [NPC windup](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::StartMeleeSP") skips 300 ms for PM_DroidMelee's five classes and repeat swings. Animation duration counts all frames in Outcast and one fewer in Academy. This does not grant equipment.

Both MP titles use a six-unit baton box, eight-unit reach, 20 damage and 700 ms of shock. Campaigns retain 5, 25, 22 and 1500 ms respectively. Academy MP punch cadence precedes arm rejection. Contact sounds play on the attacker and the Siege grant doubles 10/12 damage. JK3MP baton vehicle electrification and dead NPC handling need MP actor support. Check an occupied speeder and dead droid after those producers land.

Academy [gas pulses](../../src/game/jkx/weapon/BoltProjectile.cpp "jkxBoltProjectile::NoghriGasCloudThink") filter the current stick carrier, mechanical and protected classes before bypassing armor. The separate direct hit remains intact. Compare a disarmed Noghri with a new stick carrier. Academy MP concussion bursts on a raised saber. Alternate fire clears support, sets 100/250 ms recoil and permits three traces with mover and solid stops. Galak Mech's 10 damage exception needs an MP Galak actor and a paired ordinary target.

Correction to the earlier Wampa review. Academy bg_pmove.cpp PM_WeaponWampa runs on the captive. AI_Wampa.cpp owns EF_HELD_BY_WAMPA acquisition and release. JKX lacks that owner. Check BOTH_HANG_IDLE to BOTH_HANG_ATTACK, 150 ms saber trail, switch countdown, idle reset and release once capture exists.

Release compilation, the combat policy fixture and native class parser passed. Converted punch media were staged. A9 still owes live contact, interruption, gas, brush and client feedback checks. No gameplay verification credit here.

### A7 equipment media and definitions

Native jkxQ3Convert imports Outcast and Academy deployable materials, sparks, nested smoke, sound stages, shield damage overlays and the Academy cloak reflection cube. Run tools/build/stage_jk2_bots.py with the matching --title, --q4, --retail-base, --x and --deployables-only to refresh an existing roster. The arena exporter carries the scene stem for E-Web placement and title-specific dropped powerup definitions. Maps need a new arena-item export for those attributes. No existing campaign geometry changed.

Use tools/build/convert_yavin.py with --title, --q4 and --retail-base for equipment and hud-holdables. The shared campaign seeker selects the Outcast remote mesh and hiss or the Academy media. Academy bacta uses the four male and four female healing variants. Separate selector tables retain the retail item names and material bindings.

Release converter and LLVM diagnostics passed. Native imports in the isolated Vulkan profile published 23 Outcast and 32 Academy deployable files. Academy check_media validated 25 rectangles, 102 base keys, 98 materials and the five supplementary names in the four retail languages. Full check_languages still fails on missing Brazilian entries from the existing 91000100 and 91200094 series. Check all 15 language tables independently of this media pass. In-match playback remains for A9.

### A7 holdable ownership and expiry

This review supersedes the earlier missing and partial assessments for the equipment paths below. It covers the command and resource decisions separately from Force effects, NPC behavior and selector presentation.

- Both campaigns route inventory cycling and pickup limits through [Inventory](../../src/game/jkx/sp/Inventory.inl). First input opens the selector. The next steps through binoculars, bacta, seeker, goggles and sentry without changing persisted IDs. Outcast gives implicit optics. Academy checks ownership and skips bacta for generic use. Explicit bacta restores up to 25 health and selects the player voice. Sentry and [Seeker placement](../../src/game/jkx/sp/ai/Seeker.cpp "jkxSeeker::Use") consume inventory only on success. Both games probe front, right, left and back with a defined native hull and retain a one-second seeker lockout.
- Both arenas check unowned equipment before selecting the acquired item. [Reliable equipment state](../../src/game/jkx/mp/Equipment.inl) follows life and impulse sequence, including late join. Selection serials keep later manual choices across fuel corrections. The payload is 35 bytes for Outcast and 65 for Academy within the 128-byte entity limit. Existing snapshot fields stay intact. Test matching builds together. Check rejection, death, late join and selector correction under latency at A9.
- Academy [jetpack](../../src/game/jkx/jk3mp/Jetpack.h) activation checks possession, fuel of at least five, debounce, grip and falling. Active thrust, coast and recharge use independent deadlines. Depletion, death and DEMP cut thrust. Check held jump, fuel exhaustion and reacquisition through native movement and [directional poses](jkx-player-source-inventory.md#a7-jetpack-pose-and-supply-audio).
- Academy routes direct and selected cloak requests separately, including the selected-use fuel and debounce gate. DEMP and lightning force reveal. Native cloak skin supports the fallback appearance and Sight. Refraction and dual-pass transitions remain presentation differences. Large medpacks restore up to 50, ordinary Academy packs 25. E-Web class grants feed placement and retrieval. Dispenser command events alone give no supplies. [TryUse](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::TryUse") checks standing use, independent supply clocks and the ammunition toss fallback. Check timed pickup removal and loop interruption.
- Both arenas align the first timed pickup to the second and extend subsequent grants. Power eligibility and expiry are separate from F-series Force suppression and restoration. Regenerate arena item declarations for additional dropped powerup models. No arena geometry changes.
- [Shield](../../src/game/jkx/mp/PortableShield.cpp) creation, passage and decay use side, owner and occupant traces. Normal strength and visible decay are 250 and 10, Academy Siege 2000 and 80. Check 400 ms pain, 200 ms retries and hidden cost of one. Remote reconstruction may round odd extents down one unit. Server collision decides passage.
- Both arenas track personal seeker targets ahead of shot deadlines, warn on timeout and discharge on death. The optional Academy Siege NPC setting still requires an MP NPC spawn and control path. Check d_siegeSeekerNPC separately. [Placed sentries](../../src/game/jkx/ai/PortableSentry.cpp "jkxPortableSentry::ThinkMP") track opponents through visibility and turn checks, then expire on ammunition, time or trapped support. Remote seeker aim and sentry overlap are reconstructed locally. Check against server damage and placement during A9.

Release compiled. The native combat-policy executable passed the campaign inventory, deployable, timed grant, fuel and Siege equipment fixtures. Staged game SHA-256 49AC6CCD77B8F257718264C30EEA5312E2101B1187BB1F0FD40015AD18F57DD4 matches the linked module. Live A9 checks remain pending.

### A8 mounted weapon media

The Academy multiplayer chair mesh in assets1.pk3 supplies both flash tags and Bone02. Its GLA has four frames. [EmplacedRig](../../src/tools/q3converter/Q3Emplaced.inl "EmplacedRig") exports muzzle1 and muzzle2 for the standing MP operator and an Academy fire clip covering frames 1 through 3. SP still requires the seat. Outcast custom MP chairs use the turret flash and require the map-supplied rig. Existing arena maps need fresh entity and rig export to gain these bindings. No campaign geometry was rebuilt.

The native vehicle-actors export supplies Academy AT-ST core and glow textures separately from the Outcast turret bundle. Release compilation and fresh converter diagnostics passed. The isolated Vulkan run published both textures and the material via the vehicle-actors receipt. The MP chair check here is source and archive inspection only.

### A8 operator and weapon dispatch

This review updates all nine A8 groups. Earlier missing-gun assessments predate W6. The current [campaign mount](../../src/game/jkx/sp/vehicle/Emplaced.cpp "jkxEmplaced::Spawn") admits both titles and Academy E-Web. The four portable, scripted and panel turret missile outcomes already mapped remain with their current owners.

- **Bot laser.** Raven 85f5846 and d71d53e8 define WP_BotLaser in g_weapon.cpp. OpenJK moved it to wp_bot_laser.cpp and reads weaponData damage in Outcast. [Campaign firing](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::AttackRanged") uses the live head spot, a muzzle fallback 16 units below origin, a straight 1800-unit/s Bryar shot and ten-second lifetime. Academy keeps 14 damage. The NPC-only identity decodes 16 and 20 respectively. The typed inventory, script command and map shooter admit it independently of the handheld pistol. The specialized probe burst and personal seeker retain their own execution. Check control and scripted use with a moving opponent.
- **NPC charge.** Both PM_DoChargedWeapons paths suppress primary charge audio on NPCs. [ControlWeapon](../../src/game/jkx/ai/NPC_Weapon.cpp "jkxNPC::ControlWeapon") separates button-down, held time and release. Academy waits 300 ms to throw a controlled thermal. Outcast releases immediately. Delayed AI requests validate the enemy spawn ID, life, current weapon, mode and forced-fire ownership, and wait through animation or drain restrictions. Check disarm, target replacement, control transfer and reload during a charge. A controlled scope zoom producer and the autonomous sniper watch and duck timing from AI_Sniper remain outside the charge-cancellation decision.
- **Campaign guns.** WP_EmplacedFire and the two G_Damage paths retain non-client damage even from the seated team. The disabled team check in the released source does not protect the gun. [Fire](../../src/game/jkx/sp/vehicle/WeaponEmplaced.cpp "jkxWeaponEmplaced::Fire") scales NPC rounds to 2400 units/s and 15 damage on ordinary targets. The chair gives the driver three seconds before the blast. The Academy E-Web seats at the pivot and explodes immediately. Recheck pain targets that remove a driver and lethal hits during fire. FX_ATSTMainProjectileThink and FX_EmplacedProjectileThink restart the tail ramp after reflection. Inspect at 0, 15, 30 and 75 ms. The walker outer glow uses the midpoint of the source color range.
- **Arena guns.** [Fire](../../src/game/jkx/mp/vehicle/ArenaEmplaced.cpp "jkxArenaEmplaced::Fire") offsets authoritative point shots by barrel and preserves shooter, instance and team attribution. Animated flash tags and Academy recoil are separate presentation events. Check the strict delayed blast with damage 80 and radius 128, and primary-only portable E-Web fire and explosion recursion. Use matching builds for recoil. Separate flesh and mechanical impact media still need conversion. Existing maps lacking the binding require a new entity export for animated flashes.
- **MP shooters.** Outcast bot CombatBotAI submits attack buttons through the same State_Idle gates as humans. Compare identical held commands from both at A9. The Academy MP NPC branch is blocked on a non-client armed actor producer for NPC_AimAdjust and WeaponThink. The current Siege spawners for creatures and vehicles do not supply one. Test independent aim adjustment and delayed fire on an armed server NPC when available.

The Release client, dedicated server and native combat-policy fixture built. The fixture passed the added laser identity, damage, charge, mounted tail, barrel, blast and E-Web checks. Fresh translation-unit diagnostics reported no errors. Staged game SHA-256 DFF2BE004A99F34C69FFBFFF333E14AAB92C9E3FA93AB55B8153D0D9907728C1 matches the linked module. A9 retains grouped live qualification and the full source check.

### A9 weapon transfer

The four `weapon.pull-disarm` outcomes cover removal and launch after an accepted Pull. They exclude general target selection, scripted saber theft and other Force effects. The earlier Academy MP assessment predates the drop definitions in 905e8b73f. C8 death handling (2b3f02ef6) and A7 inventory work (1c76e015d) supply the existing transfer paths.

- Both campaign references use the facing test in `ForceThrow` before `WP_DropWeapon` and `TossClientItems`. [CanPullWeapon](../../src/game/jkx/ai/NPC.cpp "jkxNPC::CanPullWeapon") checks the live receiver and caster title. Academy additionally protects no-flee actors and specialist equipment. Rank one and a target facing away keep the weapon. [ApplyThrowVelocity](../../src/game/jkx/ai/NPC.cpp "jkxNPC::ApplyThrowVelocity") launches the item with three times the displacement toward the caster and at least 150 units/s upward before normalizing the actor impulse. Snapshotting the receivers prevents a second impulse on the new pickup. Ordinary death retains its own launch.
- [DisarmSP](../../src/game/Player.cpp "idPlayer::DisarmSP") releases the active player weapon and keeps shared reserves. [Disarm](../../src/game/jkx/ai/NPC.cpp "jkxNPC::Disarm") cancels queued fire and clears the NPC ownership bit so the existing recovery path can accept the weapon again. The native item keeps its pose and fires pickup targets before deferred removal.
- Both MP references separate `w_force.c` counter, range and probability decisions from `g_combat.c` weapon transfer. [ApplyThrow](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::ApplyThrow") shares those decisions with Academy charge and Siege exceptions. [TossClientWeapon](../../src/game/jkx/mp/Player.cpp "jkxMultiplayerPlayer::TossClientWeapon") requires a living unmounted server player, cancels charging and uses the existing replacement order. The server keeps the 1500 ms owner delay across match pause. Clients lacking owner metadata wait for confirmation. The pickup event retires the remote model before the server frees the entity. No save or network layout change.

The campaign and multiplayer policy fixtures cover rejection, launch, reserve and timing boundaries. Live evidence is recorded separately below.

### A9 inventory fixture

The mixed-title Pit probe first sent the localization key as two console tokens. Both doors failed to spawn, and trailing spaces on the echo markers hid valid panel counters. Quoting the key, delimiting whole marker lines and giving each process log a new name allow repeated runs in the isolated profile. On game revision 79a5f386d, both title runs produced six accepted keys, two refusals and two distinct door unlocks. Battery charge clamped at 2500 and the unconsumed pickup gave 1000 on retry. The probe still requires both doors and the exact counter values.

### A9 live qualification

The A0 intake at 08102e0e3 had 127 implemented weapon outcomes. After 79a5f386d, the same 92 responsibilities contain 272 implemented, 20 partial, three missing, two blocked and eight inactive outcomes. The 145 additional implementations include reconciled existing behavior. The four added at A9 measure disarm and launch. The other rows below are regression evidence. The register records observations against the tested revision, separate from approved baseline passes.

Release used LLVM 23.1.7 and the existing .install runtime with isolated profiles, muted Vulkan windows on the secondary monitor and FPS and light counters. The initial linked and staged game SHA-256 was F75C9E64192AF15AED26DBE3D071FB31C4AE4702CA659C2A32C9A32B1B3982B7. Rebuilding after final formatting and the implementation commit produced 2D032347772E0C3F8444EAE44F24348999FA2DC450285D7592F3C24E19701050, also verified against builddir/content/jkx/jkx-game_x64.dll. The disarm tests ran on both builds. Both builds passed the combat-policy and saber-sweep executables.

| Block or responsibility | Variants | Input and observation |
|---|---|---|
| weapon.pull-disarm.sp.1 | JK2SP, JK3SP | jkx_campaign_disarm on Kejim Post and Yavin1b. At 164 units the front-facing rank-two case launched one E-11 with count 15 at (−492, 0, 150). The receivers survived. All casts spent 15. Rank one, the rear approach and Academy no-flee retained the rifle. |
| weapon.pull-disarm.mp.review1 and weapon.pickup | JK2MP, JK3MP | Two Pit clients, --disarm with and without --academy-contact. Rank three against defense two removed one rifle. Only the server launched it at 500 with a 1500 ms owner delay. The other player collected it once. Client and server agreed on reserves and replacement fire, slot 7 in Outcast and slot 14 in Academy. |
| weapon.thermal-drop.sp.1 | JK2SP, JK3SP | jkx_campaign_drops on Pit and Yavin1b observed one primed projectile at speed 135, E-11 count 15, DEMP2 count 10, thermal count four and the title-specific thermal pickup. The Imperial pistol produced no extra drop. |
| world.dropped-item-motion | JK2SP, JK3SP | jkx_world_restore saved a moving item in Pit. Both title variants reproduced the airborne and resting samples and moving platform phases on reload. This covers loose item motion. Mid-cast restoration and NPC recovery under combat pressure remain untested. |
| weapon.trigger and weapon.blaster | JK2SP, JK3SP | jkx_campaign_fire on Pit and Yavin1b consumed one primary and two alternate E-11 rounds. Academy pistol counts fell from 300 to 299 and 296. Concussion primary and alternate used 800 and 1200 ms windows. |
| weapon.trigger, weapon.charge and weapon.bolt-launch | JK2MP, JK3MP | FFA Raven team smoke agreed on both players’ bodies and voices. Academy FFA2 drew 16 pickup types, a saber attack and pistol projectiles. Outcast --charge --clients 2 matched server and observer release frames for slots 0, 4 and 6. |
| weapon.missile-impact and weapon.sentry | JK2MP | --bolt-hit left server and target at 90 health with one visible projectile on each client. --sentry reject recovered from a denied first deployment and the accepted sentry reduced the target to 84. --reject restored a rejected Speed activation before retry. |
| weapon.detpack and respawn | JK2MP, JK3MP | --death-packs primed the owner's planted charge once on each server. Academy --respawn --academy-contact also checked corpse separation, press and release. |
| weapon.pickup and weapon.blaster | JK3MP | --academy-pickup applied the team rifle grant. The predicted and authoritative first shot both consumed two rounds and left 198. |
| weapon.blaster and weapon.charge | JK2MP, JK3MP | --arsenal reproduced all twelve reserve values on client and server, with 16 server launches and zero client launches. --academy-stores granted all six items, consumed three DEMP2 drains and reached 172 after release. Both contained an earlier failed run, detailed below. |

The combined suite exercised 19 distinct scenarios. The first Outcast arsenal run fired four repeater rounds during the short hold and omitted the final pistol shot. The first Academy stores run missed the tripmine shot. Both sequences passed on unchanged reruns with separate client and server logs. The cause remains unresolved. Keep the shot counts, release frames and ammunition assertions intact. The mixed-title inventory fixture required the [separate probe repair](#a9-inventory-fixture).

A9 closes the registered Pull transfer path. It leaves the earlier scope limitations visible. Academy MP still lacks immediate piloted-vehicle fire, Galak Mech lob selection and Boba Fett projectile leading. Independent Academy MP NPC firing and Academy campaign Wampa timing remain blocked. The partial outcomes include ammo grants, weapon restrictions, campaign presentation definitions and MP-specific pickup, zoom and equipment cases. This batch did not qualify every weapon, combatant, pause transition or mounted scenario.

### A9 dependency review

The full LLVM 23.1.7 scan covered 2,102 mappings and 5,595 targets. The first request timed out. The longer scan flagged 125 changes and four missing targets. Focused queries resolved the two shared methods behind those four targets by their original USRs. Thirteen dependency reports returned to the stored values on reinspection. The remaining 116 endpoints across 108 mappings represent 58 distinct ranges. They retain their target identities and prior review history. This refresh gives no additional gameplay credit.

- In 1c76e015d, SavePersistantInfo moves seeker count alongside sentry count for both campaigns. Academy secret counters still belong to Academy. AdjustClientSpeed skips roll updates during jetpack use. Earlier ae07ed9ea and 09101ce29 gate replay and clear hand ownership during recovery. Saber and Force speed modifiers keep the same owners.
- The same A7 change registers the six Academy equipment commands, routes extended inventory selection through PerformImpulse and adds equipment on peer join. Ambient dispatch remains separate. Direct and pulse DEMP hits now decloak Academy MP targets on the server. Campaign effects keep their existing gates. In fc42597b6 the bound Siege charge uses its own title for direct damage. Splash remains common.
- In 81616d48d, the bot laser joins WeaponDataSP and NPCAmmo. Academy cinematic burst spacing uses its own skill rule. Campaign pickup and equipment callers keep their previous variant boundaries.
- The other 47 ranges retained source fingerprints and structure. Changes in reported dependencies include converter model and rig overloads, native template and container references, prediction impulse signatures, saber release and recovery helpers, shared ammo and bot weapon lookups, mover activation, cloak reactions and dispenser reserve access. Reviewed the consuming branches separately from helper visibility. No new implementation sharing is inferred from a changed dependency.
### F6 weapon cadence

Profile uses the shared three-quarter active Rage delay and three-halves recovery delay for Academy SP and both arenas. MP takes its clocks from predicted player state. Rifle evasion locks the weapon hand independently of meditation. See [F6](jkx-force-source-inventory.md#f6-enhancements).

### F8 equipment interactions

Both arena clients now close binoculars on knockdown. The same selection command can cycle inventory when Academy has no selectable powers or Use is held. Campaign holocrons enter the loose supply path with their own tag and count. Normal ammunition quantity replacement does not apply. See [F8](jkx-force-source-inventory.md#f8-presentation) for the item and animation tests. Verify knockdown with the optics open in F9.

### A5 Pull and cloak

Raven Academy d71d53e8 `PM_RocketLock` tests the ordinal PW_CLOAKED (11) against a bitmask. Of the bits it intersects, Pull is produced by a normal cast or a counter. The flag lasts through the extra 200 ms beyond hand extension. Only Academy clears acquisition immediately here. Cloak's own targeting flag permits acquisition, independent no-target still vetoes it, and `GetGuideDir` stops following a cloaked target in flight. Outcast retains its existing acquisition rule. The MP NPC acquisition case requires a server NPC target. Check with an enemy NPC, then repeat against a teammate.

### A2 Selected holdables

Both pinned MP releases (85f5846 and d71d53e8) wait for a neutral item and primary attack after spawn. After release a selected press gets the first weapon tick. JKX keeps this separate from generic quick-use commands. The later OpenJK simultaneous-input suppression and rocket reset do not apply. Both Classic selectors route invuse through the selected tag. A held _useItem requires release even after rejection. A successful use scans back to the first selectable remaining tag. The requesting player receives localized rejection feedback for existing drones, turrets and blocked placement.

The client records the press in its command history for replay. Server item eligibility, inventory and placement stay authoritative. Private-duel rejection still requires a paired private-duel owner. Check inside and outside that pair. The existing large medpac has a distinct selected tag in Academy. See ARevisitMPTest and ARevisitRocketTest for the input, ordinal-mask and pose-byte fixtures. Live simultaneous-use and remote failure delivery remain separate checks.

### A2 roll stab

In Academy SP `PM_Weapon` and MP `PM_WeaponLightsaber`, forward attack can replace the last 250 ms of a forward roll. Both hilts can veto the move. The player keeps the existing saber controller and locks facing during the attack. Original SP controls waive the cost. The alternate SP setting and arena spend 25 on acceptance. Outcast does not request this Academy attack. Its MP switch guard retains an equipped saber through special jumps and rolls. The existing JK2SP pause has no Academy captive or roll-stab dependency. Academy's Wampa captive still requires a victim producer.

With staged DLL 29FE8103741D, Vulkan Pit MP, both ordinary roll checks held BOTH_ROLL_F for 64 samples over the 1020 ms request. In `jkx_mp_prediction.py --roll-stab`, the server and client entered BOTH_ROLL_STAB at 10912 ms with 204 ms left. Both ended the request at 11762 ms. All four client samples for the launch frame retained 75 energy. This verifies player prediction and pose selection. It does not exercise an enemy contact, SP NPC attack roll or dual camera pullback.

### A1 ammunition

The two SP item paths now include AMMO_EMPLACED. Both map writers preserve the authored quantity. Players and NPCs share the same 999 reserve cap. Mounted fire reads the driver again because an intervening target_give can modify that reserve. Campaign persistence transfers the count without granting a weapon slot. No installed gameplay placement was found. Q3BspTest exercises both writers and ARevisitSPTest covers grants, caps and overshoot. Negative ammunition debt remains a separate representation issue because the inventory treats negative reserve as unlimited.

Campaign missile callbacks no longer imply the light or flight sound. BindMissileTrail selects the imported mode's independent fields for the existing native light and loop. Academy supplies the Tusken and concussion radii and the concussion loop. The legacy walker alternate launcher reads the vehicle profile independently of the rider. The native Academy arsenal export supplies the projectile without requiring an Outcast install. The staged model was 3,518 bytes and the flight sound 141,854 bytes. These are source and conversion checks. The moving walker and the loop still require audiovisual inspection.

### A5 rocket contacts

Pin 85f5846 uses a swept box against MASK_SHOT in G_RunMissile. JKX acquired a target at the edge of its hull but tested the rocket against the animated mesh. Two 680 ms runs on the initial build left both server and observer at 100 HP. The second showed a wall impact 1072 ms after release. Outcast MP now uses the native body trace for both launcher projectiles, preserving additional projectile collision bits. Academy d71d53e8 and OpenJK default d_projectileGhoul2Collision to 1. Their skeletal trace and both campaigns remain unchanged.

On the Release DLL 04FD5065E3C2CD7651B571DBA1A51003D7C885939CE3B94DF09ECAFA57D2A515 the two-client Vulkan retests agreed on 0 HP for both 672 ms unguided and 1616 ms guided releases. The launch position remained (320, -1116, 252). Pit and Yavin1b firing probes consumed 1 and 2 blaster rounds. Academy pistol used 1 and 3. Concussion deadlines were 800 and 1200 ms. All four native fixture executables passed.

The selector probe switched from the medpac to binoculars. Both peers agreed on the activation sequence. Outcast sentry rejection preserved inventory. Academy's original medpac setup left 85 HP, too little missing health to check the full 25-point heal. The longer attack window reached 53 HP. The server granted exactly 25 once, the client predicted consumption and the empty retry left both at 78. These checks do not qualify private duels, NPC targets, or every holdable.

### A9 follow-up dependencies

The A1, A2 and A5 follow-up moves six weapon outcomes to implemented. Of 305 registered assignments, 278 are implemented, 14 partial, three missing, two blocked and eight inactive. The table groups the 19 applicable gaps by the next owner and check. These are dependencies to investigate, not additional completed outcomes.

| Weapon responsibility | Variants | Next owner and decisive check |
|---|---|---|
| ammo-grant | All four | Inventory persistence and arena reserves. Distinguish signed debt from the unlimited sentinel and the nine-bit replicated reserve. Give a negative count below zero, then a smaller positive refill across restore or replay. |
| trigger, wampa-timing | JK3SP | Wampa victim ownership. Capture, attack while hanging and interrupt by releasing the victim. Verify both switch time and saber trail. |
| disruptor | Both MP | Private-duel rules. Trace through a nonparticipant and repeat after the duel ends. Academy also needs the NPC damage recipient below. F6 already supplies Seeing dodge. |
| pickup-touch | Both MP | Mode item admission. Check prohibited and allowed contacts in the unavailable special modes, including the predicted item feedback. Rage and the supported equipment slots are now wired. |
| usability | JK3MP | Private-duel pair state. Reject a selected item while dueling, then verify the next press after leaving the duel. |
| npc-fire, rocket, baton, mp-concussion, seeker | JK3MP | Server NPC and vehicle lifecycle. Exercise an NPC shooter and hostile lock target, occupied speeder and dead droid, Galak's 10-damage exception and the optional Siege seeker NPC. |
| immediate-fire, lob-solution, missile-speed | JK3MP | Pilot and specialist combat. Compare first occupied shot, Galak's blocked arc and Boba's lead against moving targets. |

### W8 point weapon execution

See [specialist shooters](jkx-world-source-inventory.md#w8-specialist-shooters) for the pilot-independent origin and contact rules. Player baton and punch attacks still pass their own eye and view axis. The first and second hook retain separate damage. The caller supplies the attacker and the shared resolver owns hit testing and server damage. The walker shot helper retains skill scaling and title-specific equipment binding. Conversion and combat-policy fixtures passed with the integrated build.

### A9 campaign disarm recheck

On Vulkan build FC5C779E28BC the Kejim Post and Yavin1b probes initially read 87 energy after the 250 ms observation interval. Passive regeneration had already refunded two points. The fixture now postpones regeneration during each sample and still requires an exact 15-point debit. All seven cases ended at 85. Only front-facing rank two disarmed a live receiver, dropping one E-11 per map with 15 rounds and velocity (-492, 0, 150). Rank one, the rear approach and Academy's no-flee guard retained their rifles. This isolates the debit without changing player recovery.

### W8 NPC pickup integration

Both campaigns passed the seven combined E-11 disarm cases again on D1A2258CCBAC after [NPC saber grants](jkx-world-source-inventory.md#w8-npc-saber-grants) added hilt teardown to Disarm. Both front-facing rank-two drops retained 15 rounds and velocity (-492, 0, 150). This does not resolve signed ammo debt.

### A9 weapon caller review

Source review at `19ab639eb` followed the callers through their mode gates.

- Both arena bot paths reach `CombatBotAI` after alignment and reaction delay. `WeaponReserve` gained a const qualifier in `89f224c30`. The Bryars still read blaster ammunition and concussion uses metal bolts. Reserve availability affects fire selection independently of bot reaction policy.
- The Academy MP dual jump still checks and spends 25 points. `647c42aa9` moved the constant into RollStab.h. Clearance and roll-stab selection remain separate decisions.
- `PredictAttackBounce` and `CheckBodyParry` retain the default false missile argument of `SaberBlockMove` (`10fecef58`). The rank-three projectile test requires an explicit missile request. The body-parry caller runs in MP. Campaign guard decisions remain in `DecideGuards`.
- After raise and drop checks, Academy MP punch exits through `FireMeleeJK3MP`. The SP call still passes its owner even though `Melee` now also accepts a point shooter (`841db4777`). The wider attacker type does not expand player attack eligibility.
- `idPlayer::PerformImpulse` sends real campaign throws with the default false fake argument (`aacbada49`). MP weapon slots never enter that SP branch. Academy arena inventory cycling moved into `jkxClassicHud::CycleInvenJK3MP` (`c90130613`). It still returns before the campaign selector and checks living, nonspectating owners and carried items.

The same caller boundaries apply to the affected switch, selection and hit reactions. Preserve the observed sharing and prior runtime evidence. No new attack qualification follows from a signature change.

### A9 reserve and captive-state audit

The remaining ammo-grant result concerns signed counts. The retail Add_Ammo paths cap the upper bound. PM_Weapon exempts exactly -1 when spending. In JKX negative reserves conflict with unlimited ammo, failed pickup results and the native nine-bit arena reserve. A reserve of 2 followed by grants of -8, 4 and 3 should reach -6, -2 and 1. JKX currently reaches 0, 4 and 7. Check the -1 case separately, including later pickups. The inventory, save and replay owners must agree on signed balance before removing the clamp. The campaign BSP survey found no negative placed counts, so the reproducer needs a modified drop or a script-supplied count.

Academy d71d53e8 AI_Wampa.cpp and bg_pmove.cpp make the captive the owner of PM_WeaponWampa. Capture requires a living eligible enemy within 64 units of the hand near the end of BOTH_HOLD_START. The hand transform and reciprocal ownership constrain movement before PM_Weapon runs. Jaden has the HANG clips. The Wampa rig is present in retail assets, but JKX lacks the converted attacker, capture event, hand binding and saved relationship. Check switch recovery, a 150 ms saber trail from hang idle, interruption and release after restore against the real capture owner. A forced player flag alone would skip these dependencies.

### Private duel equipment

Both arena titles reject ordinary and tossed pickups, restrict weapon changes and spend a disruptor trace on an unrelated duelist before dodge or defense. Only Academy PM_ItemUsable denies selected holdables. The direct generic command path retains its separate eligibility. Third-party shots and mode-specific grant exclusions still need qualification. See [pair authority](jkx-modes-source-inventory.md#private-duel-authority).

### N18 arena NPC shots

At d71d53e, codemp/game/g_weapon.c assigns an ET_NPC blaster hit 10 damage at 2300 units/s. The pistol uses ordinary 1600 units/s and 10 base damage. In [N18](jkx-npc-source-inventory.md#n18-actor-integration), Fett and infantry submit the launch once through ShootJK3MP. The bolt owner now separates Academy MP NPCs from campaign difficulty reductions and temporary shooters. Check server hits against an unarmored target and compare the remote bolt, burst timing and alternate launches at N19.

### R2 pickup prediction boundary

Both MP clients pass a placed pickup at relative X −50 to BG_PlayerTouchesItem. The server broad phase stops at −49 for a placed item and retains −50 for drops. The JKX dispenser continues to use the server default. See [R2 predicted trigger visibility](jkx-network-source-inventory.md#r2-predicted-trigger-visibility) and the negative and positive edge assertions in DispenserTest.inl.

### G2 ballistic launch and reflection

Alternate repeater shots and flechette grenades start under arena gravity. Primary flechette rounds keep straight flight until their first reflection. See [motion consumers](jkx-systems-source-inventory.md#g2-arena-gravity-and-motion-consumers) for the mode boundary and outstanding remote check.

### G2 observer flight

The [moving arena projectile correction](jkx-systems-source-inventory.md#g2-remote-arena-flight) samples velocity after launch adjustments and on live reflection. Primary pellets still require the local transition to shrapnel gravity.

See [G2 campaign segment sampling](jkx-systems-source-inventory.md#g2-campaign-segment-sampling) for item flight, thermal Force redirection and native trajectory consumers.

Direct missile damage and physical rebounds use separate clocks. A resting arena grenade retains its authoritative fuse. See [G2 impact time and remote rest](jkx-systems-source-inventory.md#g2-impact-time-and-remote-rest).

See [G4 ceiling turret credit](jkx-systems-source-inventory.md#g4-ceiling-turret-credit) for capped weapon credit on the direct turret damage path.

Outcast saber retention now checks which instance owns the cached roll. See [R2 arena command ownership](jkx-network-source-inventory.md#r2-arena-command-ownership).

### R5 stationary input

The two arena gun paths reject commands from stale occupants and the Academy E-Web releases latched fire on input lock. See [R5 stationary command ownership](jkx-network-source-inventory.md#r5-stationary-command-ownership).

### R2 disruptor history

A replayed local charge belongs to its original instance. Outcast retains its horizontal stop and Academy retains its upmove cancellation while the charge is valid. [R2](jkx-network-source-inventory.md#r2-replay-across-native-instances) checks both branches with crouch and strafe.

### R5 gun fire sampling

[Mounted command review](jkx-network-source-inventory.md#r5-mounted-input-qualification) covers weapon.eweb-fire, weapon.emplaced-fire and weapon.mounted-fx. EWebTest checks both stale latch directions and ordinary admission. Alternating stationary shots retain the previous muzzle and flash policy.

### R5 dedicated gun admission

[Outcast gate](jkx-world-source-inventory.md#r5-outcast-weapon-time-gate) separates the first-person model from server weapon time. The shared Use diagnostic also covers dispenser traces without changing their eligibility or supply.

### V7 mounted weapons

Configured Academy SP pilots select exposed hand weapons through the mounted debounce and 200 ms drop / 250 ms raise. Preserve the extra attack tick. Forced thermal equipment and interruption during hand changes still need campaign checks. Arena fallback validates melee, saber and E11. The native converter binds all six mounted gun clips on the base Jaden model and each of the six families. V10 should check side selection and interrupted weapon changes against [vehicle firing](jkx-vehicle-source-inventory.md#v7-mounted-weapons).

### Timeout trigger release

R5/V10, following 34b3bf013. Both MP PM_Weapon implementations in bg_pmove.c stop ordinary fire without a current trigger. Q4 instead polls a latched attack. Player pause handling inherited from 22159d559 masks everything except the scoreboard, so the first live Think and prediction overwrite oldButtons with a command missing the prior attack. [Weapon_Combat](../../src/game/Player.cpp "idPlayer::Weapon_Combat") now also ends an outstanding MP attack when the command no longer requests it. Held fire still enters FireWeapon first. The ordinary SP release edge, reload, alternate trigger, charge clocks, usercmd encoding and snapshots stay unchanged. Authority and local prediction use the same release path. The regression check requires a single DEMP2 primary across a timeout and the frozen release report.

### D6 special FFA rules

The Master cannot collect weapons or ammunition, toss the objective as an ordinary weapon or use a mounted gun. Check the first selected weapon and entitlement after death. The master hilt uses the native pose binding and an independent return timer. See [mode decisions and pending live checks](jkx-modes-source-inventory.md#d6-special-ffa-rules).

## X0 item feedback

- `weapon.ammo-grant` — Academy double ammo includes the separate Force reserve, following OpenJK. Base eligibility still stops at 100. All four inventory paths floor signed debt at zero because negative native reserves signal infinite ammo. Inventory persistence and snapshot owners must check 3 minus 5 followed by a positive grant through travel and replay. No negative ammo counts appeared in 534 Outcast and 347 Academy BSP records.

- `weapon.pickup-touch` — Arena player contact covers Jedi restrictions even on dropped weapons. Academy ET_NPC eligibility still needs a nonplayer contact owner in idItem. Check ITMSF_ALLOWNPC with an unarmed combatant and an old drop.

- `weapon.usability` — Academy generic jetpack use now respects BG_IsItemSelectable like selected use. Check rejected use, release and repeat against the same authoritative inventory.

## X1 disruptor contacts

See [particle geometry](jkx-presentation-source-inventory.md#x1-particle-geometry) for all four `presentation.effect-bezier/rule` and `presentation.effect-cylinder/rule` paths. The original campaign weapon traces (85f5846 code/game/g_weapon.cpp and d71d53e8 code/game/g_weapon.cpp) and arena event consumers (CODE-mp/cgame/cg_event.c and codemp/cgame/cg_event.c) differ on actor confirmation and alternate hits. Academy arena concussion also uses the disruptor miss on sky. Damage and penetration remain independent of ring and smoke emission.

Full native weapon conversion adds the ring profiles to the disruptor definition and a separate Academy concussion flash identity to the repeater bundle. To refresh existing generated weapon media, run `jkxQ3Convert impact-media "<retail base directory>"` in the isolated converter profile. Compare the generated `def/player_disruptor.def` with its installed predecessor and verify all three profiles, then stage that file and `effects/jk3/concussion_explosion.fx` together. This operation assumes existing thermal shockwave, disruptor and repeater assets. It does not update geometry.

## X1 weapon dispatch

Revisit bfec06e90, e551525d8, 6ad02b199, 8404d992f and a9d5bd636. See [X1 presentation](jkx-presentation-source-inventory.md#x1-aim-charge-and-release) for related conditions.

- **weapon.immediate-fire**. V7 superseded the old mount veto finding. Academy MP d71d53e8 and OpenJK PM_Weapon call G_CheapWeaponFire on the server for a piloted vehicle. RunPrePhysics already passed the occupied seat to UpdateWeapons. Keep held homing acquisition before event dispatch, alternate priority and the separate muzzle bank deadlines. Consume a 100 ms attempt even if the primary speeder check rejects the rider’s active saber or ranged weapon. Carry tick overshoot only across held commands. RemoveDriver clears pending bank and target for the next rider. Vehicle entities lack the retail client danger and invulnerability timers. Do not clear the rider’s protection instead. The rule here covers immediate dispatch. Vehicle damage ownership must verify any future vehicle protection grant and cancellation independently. No matching shortcut in either campaign or Outcast arena.
- **weapon.rocket**. Academy arena WP_FireRocket and rocketThink allow living hostile client-backed NPCs and vehicle targets. RocketNPCJK3MP supplies eligibility at lock and guidance instead of discarding every non-player after launch. Cloak loss remains separate from initial target flags. Compare the ten-wedge release gate and eight displayed wedges, death, cloak and pilot loss. Outcast keeps player-only guidance.
- **weapon.trigger**. Academy campaign PM_WeaponWampa admits selection, ticks recovery, requires a settled saber and hanging idle, then starts the primary escape swing. MonsterInputJK3 owns commands, the saber controller owns interruption and TrailDuration reads the active full-body pose. Actor appends the four missing aliases after existing slots. BOTH_GRABBED, BOTH_HANG_ATTACK, BOTH_HANG_IDLE and BOTH_HANG_PAIN start at 7302, 7589, 7617 and 7619. Verify the 18, 28, 2 and 15 frame clips through capture, pain and release without changing the saved animation indices.

- **Outcast thermal throw dependency**. Pit exposed a missing stormtrooper binding before discharge. `jkxNPC::BeginWeaponCharge` correctly refuses an autonomous throw without BOTH_ATTACK10. The native Outcast armored actor exporter now binds the existing 20-frame clip at frame 512 after the combat aliases. Keep the interruptible pose and cooldown gates. Check the throw through both attack modes in [the Pit fixture](../../tools/tests/shared_weapon_runtime.py).

## X1 projectile decisions

**weapon.lob-solution**. Correct the earlier MP caller attribution. In the d71d53e8 archive the only match in codemp for WP_LobFire is its definition at game/g_weapon.c:2044. NPC_RunBehavior asserts and returns for CLASS_GALAKMECH. The pinned release has no server launch request, so this outcome is inactive with zero credit. OpenJK 14cea1563 supplies a different NPC.c dispatch. Its NPC_AI_GalakMech.c:1067 uses the 1500-speed initial candidate, seven attempts, half-second sweeps and the direct-fire fallback. Keep the OpenJK extension with the arena NPC owner. Before enabling it, import the Academy mech and verify a blocked shot against a breakable, an enemy and a clear rapid-fire line. Keep the two SP thermal callers, Outcast SP mech and Outcast MP exclusion separate.

Compare 85f5846 CODE-mp and d71d53e8 codemp against OpenJK 260c59c2 and JKX f2aed4ce8, 267051a17, 909887a74, 7094f3f71 and f02d4037a. See [presentation](jkx-presentation-source-inventory.md#x1-projectile-presentation) and [checks](jkx-sourcemap-qualification.md#x1-projectile-checks).

- **baton**. Keep the private-duel check, contact feedback and half-absorb damage without knockback before shock. Academy NPCs accept a 700 ms native event even on a damageable corpse. Match pause shifts the deadline. Animal and flier electrification draws 3000–4000 ms. Check speeder rejection, a dead droid and an occupied animal with an independent observer.
- **disruptor**. Outcast arena private-duel state now supplies the skip before dodge and saber defense. Check a third-party trace crossing a pair. Academy NPC defense uses rank three and records parry without a melee counter. The shared Academy arena actor event covers NPCs and animal mounts. A lethal charged hit releases the seat immediately and retains the dissolving hull briefly. Check a lined-up animal and a mechanical hull, charged and ordinary kills. The optional NPC Force dodge still needs active Seeing and speed roll selection.
- **missile-speed**. Academy arena Jedi_FaceEnemy uses a constant 500 before Boba changes weapon. Keep suppression and acquisition independent of the lead point. Compare a moving enemy below half health against the alternate rocket, flame and half-health exclusions. Neither campaign table nor player bot leading changes.
- **mp-concussion**. Academy alternate traces stop on the Galak Mech class after ten damage without the manual impulse. Check a class-bound receiver with a second victim behind it. The exception does not enable autonomous Galak AI.

## X1 arena rifle defense

Academy MP d71d53e8 w_force.c Jedi_DodgeEvasion and g_weapon.c agree with OpenJK on rifle trace order. Follow 11b949d44 and check private duel isolation, then Force dodge, then the rank-three saber defense on NPCs. Dodge consumes the current beam segment. The ordinary path needs active Seeing at rank three. NPC_stats assigns ranks without activating Seeing. Neither baseline automatically starts it on NPCs. Mode 2 instead checks Speed eligibility, reserve and the retail roll. No new AI activation policy was added.

Keep the grounded, busy-hand and power exclusions. The arena AI owns the 300 ms full-body hand state and 250 ms recovery, including pause shifts. Append directional dodge aliases after existing clip numbers. Check a second victim behind a successful dodge, a failed roll into a parry and a frozen match through recovery. See [qualification](jkx-sourcemap-qualification.md#x1-actor-and-debris-checks).

## X8 deploy sentries and seekers

Raven d71d53e8 codemp g_items.c ItemUse_Seeker and NPC_spawn.c NPC_SpawnType agree with OpenJK 260c59c2 on the optional Siege NPC. The authoritative impulse consumes an eligible seeker. Ordinary JK2MP and JK3MP retain the orbiting drone and deadline. Siege with d_siegeSeekerNPC enabled instead spawns remote with the activator's identity, without the orbit flag or 30-second lock. Keep prediction and native projectile transport separate from server target selection. Test both settings, repeated use, owner removal, enemy selection and observer presentation. See [NPC pursuit and targeting](jkx-npc-source-inventory.md#x8-deploy-sentries-and-seekers).

## X8 wake and pursue creatures

Academy SP only. Raven d71d53e8 g_missile.cpp and g_weapon.cpp handle a Sand Creature swallowing a thermal. OpenJK relocates the thermal logic to wp_thermal.cpp. Follow the holder's gut attachment, keep the delayed detonation and apply the 100 damage to the holder instead of also exploding against nearby actors. Preserve ordinary flight and arena projectile authority. Check capture, reload and a single terminal hit with a nearby bystander. See [creature decisions](jkx-npc-source-inventory.md#x8-wake-and-pursue-creatures).

## X0 pickup follow-up

- `weapon.ammo-grant` Accepted signed grants retain a per-pool remainder at zero instead of writing a negative count to Q4. Later grants and arena weapon comparisons include it. Campaign persistence carries balances. MP clears them at respawn and leaves replay of the playable reserve on the existing snapshot path.
- `weapon.pickup-touch` Academy arena NPCs now check class exclusions, ALLOWNPC or old-drop recovery, contact and ownership before granting weapons, ammunition or health through server item completion. NPC inventory and timed effect owners still need armor, holdable and powerup consumers. Test each on an authored flag 4 item and verify eligibility, cap and expiry.

Raven Add_Ammo2 and arena Add_Ammo cap above the maximum. Academy arena admission still checks the cap before granting. The native infinite sentinel stays independent from a signed pickup balance. Exercise 2, −8, +4, +3 through campaign travel and an arena correction. The expected balances are −6, −2 and 1 while the visible counts are 0, 0 and 1. Negative custom SP Force crystals still require the Force meter owner to reconcile regen and spending below zero. Check the first regen tick after a crystal exceeds the available energy in magnitude.

The JK3MP Touch_Item path extends 72ce1f756. The installed arena item survey found no placed flag 4 pickups. Use a controlled pickup with stationary and moving NPCs and compare recovery at 2999 and 3000 ms. No new snapshot or save fields.

[Batch qualification](jkx-sourcemap-qualification.md#x0-pickup-follow-up) records executable checks separately.

## Q6 arsenal image ownership

[Weapon image bindings](jkx-presentation-source-inventory.md#q6-weapon-image-bindings)
covers the presentation change. The Bryar definition still requires two
sound bindings, five image bindings, the two declaration files and three
flash or impact graphs. Its publication cursor counts only local declaration
and graph writes. A separate list tracks owned media. This preserves the
primary and charged projectile layers while removing five flat image
prerequisites from scene export. The same retail whiteglow and blob images
also feed other weapons through their own material stages.

### L6 shared projectile and pickup decisions

Projectile bounce and stopping (f18f0412b) and pickup selection (873b85e16)
retain the mode inputs supplied by WeaponFire, Projectile and Player.
MuzzleTrace (fad8b5e11) retains both title and mode at the BoltProjectile
caller. DisruptorRing (55edab4f5) remains on the HitScan path. Leave
Blaster, Ricochet, SaberReturn and Terminal in place. Their remaining
Outcast helpers, arena bounce sound, distinct return pulses and MP impact
marks require review below the file boundary.

### L6 shared weapon execution

Weapon dispatch reaches E11, Flechette and Repeater through the common
trigger, profile and projectile hooks. E11 retains partial-tick carry and
the empty-ammo path after arena interception (acad23cd7, 5b59a981b,
8caf69a1f). Flechette logging and repeater lift (a76291427, e4998693f)
leave variant balance with WeaponFire. DetPack stays with prediction and
replicated remote shots (5d31eb15b).

HitScan selects DisruptorLine and the impact profile (55edab4f5).
Collide reaches PlayRicochet (f18f0412b, 51804b07f). DefaultDamageEffect
and PlayDetonateEffect keep the existing impact and blast branches
(2b5666448). Leave the MP bounce and mark predicates in their mixed
headers. Class registrations, impact seeds and save layout are unchanged.

## XL3 Campaign camera

Raven PM_FinishWeaponChange in codeJK2 and code samples the accepted slot. [UpdateWeaponSwitch](../../src/game/jkx/weapon/Switch.inl "idPlayer::UpdateWeaponSwitch") retains common drop and raise timing. Its local campaign branch respects the Outcast saber and gun toggles, including the previous saber condition. Academy enters third person on saber selection and permits automatic first person on gun-to-gun changes. Vehicles and scripted views keep ownership. Neither MP path applies this branch. Check interrupted drops and both view preferences in the [Setup live pass](jkx-presentation-source-inventory.md#xl3-video-options-and-language).

## XL6 Campaign sabers and equipment

Both SP releases allow signed crystal counts in Add_Ammo2 and Pickup_Ammo. Grants can cross zero, regeneration pays back the signed balance and level transfer retains it subject to Academy refill. Presentation and spending still use a nonnegative amount. MP ammo remains separate.

Academy MP Touch_Item and BG_CanItemBeGrabbed gate NPC contact. GrantItemJK3MP now handles armor caps and decay, duplicate holdables and selection, stacked Force Boon and Ysalamiri. The server shifts timers on pause, suppresses powers and applies Boon regeneration and spending. NPCs without a Force side cannot take Enlightenment. Pickup ownership does not add tactical use. No changes to player replay, saves or snapshots.

Release and combat policy passed, including CrystalXL, NPCPickupXL and SeatAimXL. Pending live checks cover debt across map travel, flag 4 NPC pickups, expiry after pause and vehicle reacquisition. See [presentation](jkx-presentation-source-inventory.md#xl6-campaign-sabers-and-equipment).

## XL10 integration

Campaign grants respect a locked selection, the current seat and a pending weapon switch. See [XL10-19](jkx-presentation-source-inventory.md#xl10-campaign-character).

### XL270 Classic navigation and creature effects

G_MissileImpact in both campaigns excludes heavy shots and DEMP2 from ordinary shield and forcefield bounce. The shielded ion cannon still handles heavy projectiles and its ion hit owner handles DEMP2 first. MissileBounceAllowedSP also gates fallback reflection. The three-argument Collide changes only this campaign policy. Native MP collision and accuracy tracking are unchanged. MissileImpactSP and the campaign brush declaration fixture passed. Verify the scripted shield toggle, direct and splash fire in game.

### XL280 Classic saves and runner effects

In Outcast CTY only the timed Ysalamiri counts as the existing timed pickup in CanGrabArenaItem. A flag carrier still has the Force and tint restrictions. Compare re-collection before and after the timed effect ends with a carrier and a noncarrier. See the [presentation paths](jkx-presentation-source-inventory.md#xl280-classic-saves-and-runner-effects).

### XL311 Campaign prompts and movement decisions

CreateShield keeps the measured height for the north/south positive clip bound in both MP games. The other extents retain integer halves. Listen-server presentation uses the original width and height independently. Check an odd 253 unit height in both orientations against a remote client. The half-extent snapshot remains unchanged.

### XL320 Classic motion and shared decisions

Loose and carried arena relics share glow calculations and retain independent render handles. No changes to pickup acceptance, rider weapons or damage. Recheck removal during pickup and respawn.

### XL330 Classic menus and combat

Academy PM_WeaponWampa already has its captive owner. MonsterInputJK3 admits the idle hanging strike after weapon changes and attack cooldown, clears swing state and requests BOTH_HANG_ATTACK. SaberPresentation owns the 150 ms trail. Verify switches and recovery while held. Academy MP NPC_AimAdjust, WeaponThink and FireWeapon have an armed infantry path independent of client bots. Debit each burst once before callbacks and projectile spread. Verify an armed nonclient shot after callback weapon replacement before closing the profile.

### XL340 Creation and flight

Since be9dc3541 Academy MP infantry can aim and request fire after a script callback. Keep the existing replication gate. Check three authoritative weapon cues, E11 launch at 2300 within two units, damage 10 and both peer poses.

### XL350 Classic controls and trails

RiderBlasterPose keeps mounted attacks ahead of the campaign look and idle loops. A look has no gun suffix. Check both directions at rest and during recovery. The Academy saber branch preserves its own hand state.

### XL360 Classic load and probe effects

ExportAcademyWalkerRocket shares the campaign output promotion step with the probe importer. Only newly written dependencies enter the batch. A failed promotion removes the staged subset and remaining owned files. Verify a repeated rocket binding without taking ownership of an installed model.

### XL380 Host controls and body queue

Slot zero is the sidearm in both arenas. Slot 12 is Outcast's baton or Academy melee. Academy slot 15 is the baton and the old Bryar in 13 is dropped. Keep throw ownership separate. Hull explosion rings do not change mounted weapon damage. Verify a thrown hilt and a moving vehicle kill.

### XL390 Video warning and flight replay

Raven G_BounceMissile switches reflected shrapnel to gravity. The world speed event now distinguishes equal-speed linear redirects from moving gravity legs, including late arrivals and join replay. Launch and RestoreForceMissileMP resample by spawn and command time without a second fuse. Test unseen bounce and first visibility with matching peers. Terminal impact-only snapshots remain a separate limitation.

### XL400 Campaign setup and shields

Both arena titles replay the two missing extent bits and ShieldPain state on creation, change and PVS acknowledgement. Preserve solidity and sound on late rebuild. Check late join and the native persistent field against retail overlapping 50 ms lines.

### XL402 Campaign sound and arena options

Boba_FireDecide gates a four-second ignition with right-hand effect, repeated left-hand 128-unit swept damage and 20 to 30 points. Direct Academy NPC flame hits carrying noTeam bypass the Horde AI team rejection in idActor::Damage. Other monster and projectile paths keep their guards. The converted fthrw pulse schedules 30 births at 10 ms intervals with material selection and bounce, and only MP decays spin. Check replicated contact and ignition with fresh assets. Academy omits combustfire.mp3, so sound verification still requires that sample.

### XL403 Campaign options and advanced host

Academy arena NPC fire shares ShootThink burst timing for infantry and Boba. Consume timing before script callbacks and validate the target, owner and weapon before launching. Preserve JKX weapon switching because NPC_ChangeWeapon is commented out in the original and OpenJK. Saber and bowcaster follow ChangeWeapon. Check live ET_NPC weapon cue, E-11 speed and damage before promoting the profile.

### XL404 Voice banks and mounted combat

Bowcaster flight retains the enhanced beam and restores the authored shot cylinder and glow in both titles and modes. BindWalkerShotSP selects the AT-ST side shot before pilot handoff in both campaigns. ExportBoltCone and PresentBoltCone preserve independent line stages, scroll and model axes. Native BSE clamps the implicit Outcast millisecond to two, Academy specifies ten. Check moving heads, muzzle handoff and lifetime live.

Academy AnimalNPC and SpeederNPC AnimateRiders select armed idle, look and turbo blends before seat playback. RiderAttack follows the saber side and turbo decision. PM_VehicleWeaponAnimate skips passengers, fighters and walkers. Check live passenger station control and release with a saved rider.

### XL408 Host controls and arena effects

Both MP ShieldThink paths clear pain before the final drain, unlike a blocked solid retry. Pause shifts the next tick. ShieldRemove stops the loop before the 100 ms tail. Check late join and expiry audio. The native mesh still differs from the original repeated line effect.

### XL410 Classic menus and arena effects

Academy MP WP_FlechetteMainFire and AltFire give primary pellets 5 to 8 bounces. Trace the alternate origin once and sample both grenade launches independently at 700 to 1400 speed, 8 to 12 degrees lift and two degrees yaw either way. Check shoot distance, blast safety and replicas live. The shipped SP_NPC_Jedi trainer and ordinary Jedi pair precede OpenJK random modular students.

### XL414 Find Player and scripted movers

Academy MP NPC_BSST_Default and NPC_BSGrenadier_Default consume forced fire before autonomous shots. Keep shot deadlines on protected targets, use facing for a forced shot and invoke ATTACK for alternate fire as well. Recheck enemy, weapon and life after callbacks. The original d71d53e8 script setters only warn. Do not silently adopt OpenJK setter extensions. Check guided rockets, target loss and remote effects.

### XL417 Classic play and solo

Academy MP only. OpenJK codemp/game/NPC_spawn.c SP_NPC_Jedi extends the explicit profile path with RANDOM before MASTER and TRAINER. Following 44e1d65a4 and b990cdfbf, the converter resolves the twelve modular profiles and jkxNPCSpawner draws once before retries. Check repeated activation and remote appearance. NPC_stats.c species tint and per-hand random saber color replication remain separate presentation work for the arena actor owner. Compare jedi_zf2 on a joining peer.

### XL419 Classic demos and actor dispatch

Academy MP only. OpenJK enables CLASS_ATST pursuit that Raven left disabled. Native arena conversion selects the autonomous AT-ST rig for unflagged aliases. Bit 1 remains vehicle-owned. ThinkJK3MP dispatches idle, patrol, turn or hunt outside scripted orders, retains pursuit through sight loss and cancels chasing on command. NPC_WeaponsForTeam grants no gun. Re-export arena actors and check remote pursuit and cancellation.

### XL420 Multiplayer modes and event dispatch

Academy MP only. NPC_AI_Stormtrooper and Boba_FireDecide preload weaponTime. PM_Weapon returns before charging or locking, then NPC_ExecuteBState clears the unheld ALT request. Preserve the infantry 1000–2500 ms and Fett 500–1500 ms attempt without a phantom launch or cue. Retain recovery, lane cancellation and post-ATTACK life checks. Require the two-client infantry WEAPON_CUE and E11_LAUNCH check at 2300 ± 2 with damage 10, plus a hard guided attempt before profile credit.

Both SP g_combat DeathFX branches emit the CLASS_ATST pair at plus and minus 20 along local right, 180 above the actor. Empty misc_atst_die uses a single blast 15 below. Mount accounts for the converted foot origin and reuses the destruction guard. Check regenerated destruction graphs for empty, occupied and autonomous walkers including reload. Academy configurable vehicles and multiplayer retain their own paths.

### XL422 Controls and contact effects

Academy MP PM_Weapon selects BOTH_ATTACK4 for a scoped disruptor shot before the usual weapon animation. Boba_FireDecide shares the torso request with ordinary infantry and grenadiers only on actual firing. A cancelled guided attempt still has no discharge. Refresh the humanoid library before checking scoped shots, a cancelled hard guided attempt and two-client infantry WEAPON_CUE and E11_LAUNCH at 2300 plus or minus 2 with damage 10. Keep profile credit pending that existing gate.

### XL424 Arena controls and NPC playback

Academy MP PM_Weapon scales discharge intervals for Rage and recovery. Preserve guided attempts, grenade windup and burst spacing. A baton swing sounds even on a miss. CG_FireWeapon corresponds to server sound and PVS muzzle events on NPC fire, without replica discharge. Check two clients for one remote cue per shot and E11_LAUNCH at 2300 plus or minus 2 with damage 10, scoped pose, baton miss and no shot on a cancelled guided attempt. Profile credit waits for jkx_npc_replication.py.

### XL425 Controls and actor effects

Academy MP arena staging published 11,924 files after preserving multipart skins and budgeting for the full standalone cast. Four specialist checks passed including all twelve multipart student models. Native conversion accounted for 594,834,607 output bytes. The two-client Vulkan infantry fixture passed on Pit MP contact with staged DLL SHA-256 304F68FB8A46326D49469AAFF14CABC5930516FBA7B3995F278B4D393590B443. The server recorded seven stormtrooper E-11 shots at 2299 to 2300 units per second and damage 10, 25 commander repeater shots and seven officer flechette shots. Both observers including the late joiner received BOTH_ATTACK3 on channel 1 for all three. This qualifies the arena infantry profile. Test scoped and cancelled guided attacks and individual remote sound counts separately.

### XL426 Arena options and Academy views

Academy MP CG_Missile emits shotFX at the visible projectile alongside the model. VehicleShotFlightJK3MP checks the local instance and PVS and deduplicates replay by frame. Eight available effects serve eleven weapon definitions. Preserve the 50 ms default and width alias during native conversion. No MP wire or save layout changes. The pinned Academy SP release has no equivalent iShotFX call. Later OpenJK SP scales trails over 75 ms. Check fresh vehicle exports, mine, walker missile and volley playback during replay. Missing bomb and ion media remain asset dependencies.

### XL427 Player Setup and shared effects

Academy PM_Friction shares dry drag, knockback exclusion and additive water drag across modes. Campaign hover samples retain 1, 14 and 28 units on a 32-unit chassis, the 100 ms spawn window and airborne coefficient 0.1. Compare NPC_Begin and NPC_ParseParms. Check deep water and ledge recovery against PM_WaterMove before closing SP. CG_OffsetThirdPersonView carries the final lateral offset once into the next damped frame. Check repeated same-tick aim and the next frame under joystick strafe.

### XL428 Classic Setup and arena callbacks

Academy campaign PM_WaterMove and PM_CheckWaterJump now sample a forward ledge, apply depth-dependent launch and swim acceleration, and recover on descent or support. Both variants share the half-speed limit, landing test and native step. Campaign expiry uses the saved spawn arguments. MP retains its own probes and correction. Check a deep-water turn, shallow rejection, recoil expiry, a mid-jump restore and a corrected MP command.

### XL430 Multiplayer titles and NPC cues

Academy arena NPCs resolve animation sound events by model folder. Stormtroopers inherit the skeleton bank by include. Cultists, Reborn and Tuskens use standalone banks with the existing locomotion slots preserved. The NPC path has no player corpse queue. Missing Outcast shadowtrooper death samples and Academy hand-loss impacts still need source assets and a clip playback check.

Grounded NPC travel applies the duck cap after command scaling. Both Academy modes resolve the equipped crouch walks. Campaign holds BOTH_CROUCH1, arena uses BOTH_CROUCH1IDLE. Q4 owns collision and leg playback. Outcast retains its existing bindings and Outcast MP has no corresponding NPC path. Check 64 ms contact, boot clearance, reverse travel and remote playback.

### XL432 Classic notices and impact feedback

Academy MP player_die and slide impacts retain the hull on delayed falls across seat changes, credit the immediate ram pilot and resolve recent pushers on eligible world or self deaths. Crew explosion attribution includes the deadline and pauses with the match. ET_TERRAIN remains unsupported.

Release compiled and the staged DLL matched the linked module. Native UI, combat policy and effect fixtures passed. Checked both Classic controls exports, 228 bindings, eight language tables and Academy melee declarations and graphs in the staged runtime. The broader sound check still needs the separate deployable bank. Pending grouped Vulkan checks cover acknowledgement, droid deaths, melee contact, falling poses and driver changes during delayed deaths.

### XL433 Retry dialogs and contact effects

Shared SP computed NPC orders reach AI_SetActor for firing, forced march, greetings, chatter and subtitles. Academy adds fire without animation, safe removal and Boba jet effects. NPC_BSRemove checks player visibility through later orders. Jet audio and paired loops stay separate from flight and fuel. Academy pose and skin overrides remain open.

Release DLL matched the staged module. Passed 175 retained scene checks, 163 interaction checks, native RBSP and ICARUS fixtures, combat policy, saber sweep, Raven text and BSE math. Staged both banks and checked nine contact graphs, 22 declarations and 240 weighted triangles on 15 rigs. Pending Vulkan checks include password retries and cancellation, cuts during late joins, custom hilt contacts, safe removal across orders and scripted jets.

### XL434 Connection and campaign effects

Academy MP keeps a homing target through rejected volleys and unrelated shots. Linked launchers share it through the last launch before consuming it. Gauge selection follows the lock bank without extending the wire payload. Other vehicle effects still require independent checks.

Release build and staged DLL digests agree. Passed 178 retained scene checks and 163 interaction checks, native RBSP, gait, seat aiming, combat policy, saber sweep, Raven text and BSE math. Pending live checks cover connection failover and cancellation, control release at low ceilings, Base tube timing and linked missiles under packet delay.

### XL439 Server dialogs and combat timing

Academy MP CG_PlayerAnimation applies Force Speed to leg cycles and Rage to leg and torso cycles. ThinkJK3MP now retimes saber NPCs' live in-place loops, excluding locked and mounted actors. AI snapshots transmit an effective start through the existing start and rate fields to preserve phase, with integer millisecond quantization. No change to root travel or SP. Check late PVS entry, speed transitions, 64 ms contact and boot clearance. Phase alone does not establish a planted foot.

Release build, DLL 5399707EBFB9. The 215 retained model checks, 163 input checks, arena frame audit, saber sweep, combat policy, native BSP, Raven text and BSE math fixtures passed. The wider retained session gate stops at its existing connect.rui allowlist. Live matches and visual comparison remain pending.

### XL440 Classic list controls and actor feedback

Changes in the shared MP player entry points only record or consume presentation history. The weapon decisions retain their existing owners, save fields and wire layout. See [the command and body checks](jkx-presentation-source-inventory.md#xl440-classic-list-controls-and-actor-feedback).

Release DLL D48A79471B46 matched the staged module. Passed 169 scrollbar checks, 215 retained model checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live visual, sound and impaired-network checks remain pending.

### XL441 Feeder scrolling and Outcast flight

The pilot uses side-gun data and the existing walker projectile owner. See [Outcast flight](jkx-player-source-inventory.md#xl441-feeder-scrolling-and-outcast-flight).

Release DLL B2E95702DBB1 matches the staged module. Passed 177 scrollbar and 215 retained model checks, Classic arena frame checks, combat policy, saber sweep, BSE math, BSP and Raven text fixtures. Live Vulkan, network and reload checks remain pending.

### XL442 Arena settings and actor feedback

Outcast and Academy MP LaunchSaberAttack route lunge, flip and leap through listener jump feedback. Academy adds aerial and wall launch decisions. Match jumpMoveTime to the accepted command for positive snapshot recovery. StartSpecial retains campaign playback. No wire additions. Check listener preferences, loss, replays and simultaneous attack cues. Rejected prediction and unmarked delayed hops need acceptance history. The weapon rules and resource accounting retain their owners.

Release DLL B5BF76CF4321 matched the staged module. Passed 177 scrollbar and 215 retained model checks, the focused Classic layout assertions, combat policy, saber sweep, BSE math, BSP, Raven text and native Academy environment curve and waterfall fixtures. The broader UI gate stops on the existing connect.rui allowlist omission before the setup checks. Live playback and impaired replay remain pending.

### CL4 weapon phase and charge decisions

Outcast 85f5846 SP/MP (bg_pmove 5509/5596 and 2751/2783) and Academy d71d53e8 SP/MP (8921/9004 and 5626/5660) use 200 ms drop and 250 ms raise phases. Keep command timing with the player. [WeaponRaiseStep](../../src/game/jkx/weapon/WeaponPose.h "WeaponRaiseStep") checks interruption before choosing the command deadline or SDK animation. [WeaponLowerStep](../../src/game/jkx/weapon/WeaponPose.h "WeaponLowerStep") gives a slot reversal priority even before putaway. The SDK raise flag waits for holster. Preserve the three registered owners, Baton loop, Bryar charge cancellation, shot reset and original blend arguments. Saber has its own transition path. See 5969d85667 and b85cb84998.

[ChargeUpdate](../../src/game/jkx/weapon/TriggerPolicy.h "ChargeUpdate") ignores a missing local hold and acknowledgements older than its start. It accepts a correction or requests the existing weapon-specific cancel hook. Both MP command clocks use server time. JKX reconciles local holds while Raven restores player state before replay. Both campaigns can explicitly cancel a hold, including X-wing entry and scoped movement. Leave remote presentation separate. Compare 3e46ae7434, 2346e14bce and 25215f25d2. The combat policy fixture covers drop reversal, animation and command phases, stale acknowledgement and cancellation. Check live switch audio, disarm and boarding at CL11.

### CL7 arena pickup and deployment

Both multiplayer titles use jkxArenaPickup, the portable shield and the orbiting seeker. Preserve title-specific item lookup, restrictions and the server authority check before deployment. Compare ItemUse_Seeker in g_items.c at 85f5846 and d71d53e8 with e30eaa4cad and 00f5a9db24. The 30-second orbit and first 1.5-second fire delay stay shared. [SpawnSeekerJK3MP](../../src/game/jkx/jk3mp/SeekerDrone.inl "SpawnSeekerJK3MP") remains the optional Siege NPC replacement. Keep its cvar registration order, projection and floor check. Neither campaign uses these arena items.

### CL8 Academy concussion trigger

Both Academy variants enter [ProcessTrigger](../../src/game/jkx/jk3/weapon/WeaponConcussion.cpp "jkxWeaponConcussion::ProcessTrigger"). Preserve native weapon execution before the next-attack comparison. Multiplayer applies only alternate-fire recoil to the server or local owner. Campaign primary and alternate knockback keep their distinct durations. Neither Outcast variant passes the gate. The registration, model and event identity from 2c50088cc9 are unchanged.

### CL9 rocket indicator and filter

Both campaign and arena HUDs reach DrawRocketLock. In WeaponRocket the campaign branch returns before IgnoreTarget, which only filters the two arena titles. Retain those scopes independently of the shared indicator.
