# JKX unreleased changes

## Windows installation

- Campaign exits and Academy mission selection can request first-time preparation of installed maps. The Kejim Base exit now leads to Artus Mine.
- Setup now includes all 46 Outcast and 57 Academy map sources when both games are selected. The 98 experimental maps remain available for testing. Choose Kejim Post or Yavin 1 to compile first. Other maps compile on demand.
- Follow overall setup progress alongside the current operation. Optionally prepare shared textures, characters and weapons during setup. New installations generate missing PBR textures on the game loading screen by default. Press Escape to skip enhancement. In-game generation remains available as an experimental option.
- Setup checks write access before conversion. Converted PK4s go in `content\jkx` beside the game executable and generated PBR textures in `content\jkx\upscale`. If the game folder is read-only, JKX uses `%APPDATA%\JKX\content`. Saves and settings stay in `%APPDATA%\JKX`. Setup skips its redundant texture cache.

## Classic main menus

- Multiplayer warmup messages move below the Add Bot panel while it is open.
- Academy’s saber reward screen gives the current and new style labels enough room on widescreen displays.

- Controls now leaves room for both keyboard and controller assignments on the Jump and Crouch rows in both games.
- Outcast control labels and descriptions now have translations in eleven more languages. Chinese, Japanese and Korean menus include previously missing glyphs. Long dropdown labels stay inside their controls.

- Both games now offer the same graphics presets and editable Custom settings from the main menu and pause. Settings supplied by the launcher stay in effect.
- Campaign datapads keep their original proportions on widescreen displays. Arrows show when you can scroll through more objectives.
- Campaign pause and load screens now fit widescreen displays. You can replace a selected manual save after confirmation or keep using Save Game to create a new slot.
- After a failed Outcast mission, press Fire to retry or Escape to choose a save.

- Jedi Outcast’s starfield now fills widescreen displays in single-player and multiplayer. The emblems turn at their original speed. Reduced motion keeps them still.
- Switching games or modes and returning from credits now brings the selected menu back into view.

## Classic HUD

- Outcast subtitles leave space for objective updates. Academy's Moves preview keeps the saber inside the datapad frame.
- Enlarging the HUD keeps turret sights centered and selector icons between the meters. Multiplayer chat and spectator prompts leave room for the scoreboard.

## Classic multiplayer menus

- The Join menu highlights your current team or Power Duel role while you browse. You can navigate Siege classes and objectives with the keyboard.
- Choose modes, server filters and bots directly from lists. Both games now show widescreen multiplayer menus and a Classic Welcome screen. You can cancel a connection and return to Play.
- Outcast's profile controls stay visible over the menu background. Advanced server settings now work when you open Host after single-player.

- In both games, the server browser now opens with Scan selected and Create Server starts on Mode. Academy also plays the browser entrance when motion is enabled.

## Enhanced encounters

- Both games now offer **Campaign modifiers** on the Classic New Game difficulty screen. Keep the original encounters or request up to 2×, 3× or 4× enemy numbers where space permits. Variety and equipment affect only reinforcements. Bosses and friendly characters stay unchanged.
- Enter a seed to repeat your rolls or leave it at 0 for an automatic seed. Back saves your choices for the next campaign. Loading a save keeps that campaign’s settings.
- Re-export older loose maps with the updated converter to add reinforcement positions. Once exported, the same map supports every density setting.

## Classic HUD

- Switch games from the main menu before choosing a difficulty. Both campaigns now hand off to their intro movies when you start a new game.

- Academy saber previews no longer have a black rectangle behind the blade. Duel spectator prompts sit below the scoreboard, and long Power Duel names fit between the portraits.

- JKX now shows its own logo and translated loading progress while the engine initializes the menus.

- The Jedi main menus and quit dialogs now use translated labels in eleven additional languages, including Hungarian.

- Player setup now keeps portraits, selection borders and scrollbars together as the interface scales. Academy’s plain white color option works without a separate image.

- Classic sliders, battery indicators, the Disruptor charge arc and Siege completion marks now scale with the interface.

- Classic settings panels, warnings and server windows now keep their edges sharp as the interface scales.

- Multiplayer Force costs and menu highlights now scale with the interface. Academy Siege shows the selected objective title. Refresh the Academy arena text export for the new translations.

- Opening Credits in Outcast or Academy multiplayer now shows the selected game’s production team. Back returns to the same menu.
- The optional multiplayer network graph now clears the armor and ammo dials at larger HUD scales.

- Both campaigns now show scalable end credits. Multiplayer scores use the same layout system as the health and armor dials.

- Character and saber setup now use scalable text around the live model previews. Academy’s second saber hilt no longer turns solid white or cyan.

- Multiplayer pause menus now keep Exit clear of the match timer. Toolbar labels cast shadows against bright scenery, and Academy’s server version is easier to read.

- Outcast keeps the score difference above the network graph when you enable the lagometer.

- Spectator labels fit the scoreboard without crowding the ping column. Korriban now shows location names and wraps mission objectives and class descriptions.

- Multiplayer Force templates and rank labels now fit the allocation panel in both games. Academy voice commands and Siege class details use the same retained text system.

- Team panels now show the team tint over the original artwork. Multiplayer notices maintain their spacing at larger HUD scales, and chat messages stay readable after colored names.

- Multiplayer scoreboards and spectator views preserve player name colors in both games. Scoreboard text stops growing at the original row size so larger HUD settings keep columns readable.

- Binoculars, goggles and the disruptor scope use the retained HUD. Camera transitions hide and restore campaign messages alongside the HUD.

- Campaign pause menus fit save labels and dates to their columns. Academy’s datapad keeps the animated Moves preview between its panel and controls.

- Health, armor, Force and ammunition dials stay legible at larger HUD scales. Outcast's datapad shows weapon and inventory icons again.

## Classic menus and loading

- Switch between installed Jedi titles and between single-player and multiplayer from the main menu. Disconnect returns to the corresponding Jedi menu.
- Outcast single-player shows Kejim’s opening text, level statistics between missions and a screenshot when restoring a save with a preview.
- Classic Academy loading shows the opening card or the mission image and carried equipment. Multiplayer loading shows the arena and match rules, with separate progress for each package download.

## Siege and campaign combat

- Academy multiplayer restores Light Flares and the original Video 2 layout. Multiplayer saber jumps respect listener feedback settings. Academy fire and waterfall effects now use their authored timing.
- Classic lists page in whole rows and track the mouse by the center of the grip. Outcast restores the fly_xwing cheat. Both multiplayer games can borrow a compatible player appearance while loading a new one.
- Classic lists now use Jedi-style arrows and scroll grips. Academy Rancors step back during close grabs, and multiplayer can recover missed jump sounds and preserve a fallen player’s ragdoll on respawn.
- Classic multiplayer restores Find Player result text and highlights, and keeps host dialogs open on outside clicks. Refresh Classic controls for the translated summary. Academy multiplayer also adjusts NPC stride timing under Force powers and accounts for movement in held saber contacts.
- Academy’s Classic menus now show each step of the difficulty, character zoom and saber panel transitions even on slower frames. Reconvert Kejim Post for updated fuel jets and smoke.
- Academy’s Classic saber setup restores the campaign style frame and multiplayer hilt scrollbars, movement and selection sounds. Multiplayer deaths can use a separate visual ragdoll on listen hosts and remote clients.
- Both campaigns now resolve scripted NPC orders at execution time. Reconvert Kejim Post and Base to use authored steam timing and aiming.
- Classic Academy video settings follow the original campaign and multiplayer layouts. Light Flares can be switched independently of bloom in the campaign.
- Academy supports scripted Tavion skin changes, Force-side corpse effects and varied smoke on destructible Siege consoles. Refresh converted assets for the new effects.
- Classic multiplayer shows download speed and time remaining on the original connection screens. Exploding emplacements flash red in both games.
- Both campaigns honor timed facial expressions from scripts. Academy can suspend character gaze for scripted poses.
- Reconvert Kejim Post to see the original tripmine explosions on the walkway and generators.
- Classic multiplayer shows each game’s connection screen and request count. Refresh Classic controls for both titles.
- Directly controlled campaign characters respond to partial movement input. Academy vehicles keep missile locks when a volley fails to launch.
- Reconvert Kejim Base to use authored tube effects and spark bursts.
- Classic server password retries now use the Outcast and Academy dialogs. Academy adds its original Cancel button.
- Multiplayer saber contacts now use the original sparks, smoke and impact sounds. Refresh both titles’ deployable effects and character markers.
- Campaign actors respond to more scripted orders, including Academy’s safe removal and Boba Fett’s jet effects.
- Classic notices use the original Outcast and Academy frames. Refresh controls for both titles to include the artwork and localized headers.
- Academy kicks and punches use their own impact effects. Refresh Academy melee assets for the new sounds and smoke rings.
- Academy multiplayer tracks credit for vehicle collisions through delayed falls and driver changes.
- Academy Classic now lists installed engine mods under pause → Setup → Mods. Refresh Academy controls to add the page.
- Multiplayer saber attacks and clashes use more of the original sounds. Refresh saber audio for both titles.
- Academy multiplayer smooths dropped objectives and uses the collision point for vehicle impact damage.
- Classic multiplayer now opens on the Outcast or Academy title screen. Back from Play returns to the title.
- Academy NPCs use their own animation sounds and crouching poses. Regenerate arena actors to pick up the new cues.
- Kejim explosions now use the original effect timing and sound combinations. Regenerate the effects to see the changes.
- Academy Classic multiplayer Profile now offers the portrait grid, custom character parts, team skins and single, dual or staff saber choices.
- Classic Setup now lists installed engine mods and warns before leaving edited Video settings for Mods or Defaults. Refresh Classic control labels after upgrading. Original JK game binaries remain incompatible.
- Academy speeders can swim and jump out at a clear ledge in deep water.
- Outcast multiplayer Setup opens on Player with name, saber color, team skin and portrait selection. Both arena menus let you disable server downloads or request a prompt. Refresh Classic control labels after upgrading.
- Classic multiplayer Options now controls team chat, player models, pickup icons and team overlays without changing campaign options. Academy zoom adjusts global fog on freshly converted maps.
- Classic Controls restores the original tab highlights and Academy campaign fades. Pressing Escape at a multiplayer video warning now continues your pending menu action.
- Multiplayer Controls now uses the original Outcast and Academy layouts, with separate Force tabs and shortcuts for team chat. Academy NPC weapon flashes and firing sounds now reach remote players.
- Classic Controls keeps your selected game when you return from Setup or load a save. Fresh conversions restore more reactor beams, ship explosions and environmental effects.
- Classic campaign controls now include Mouse/Joystick and Other, with descriptions, sensitivity and stick dead zone sliders, and weapon switching preferences.
- Fresh conversion restores water and slime splashes, thruster impacts and scripted background loops. Academy multiplayer infantry use the scoped disruptor firing pose.
- Campaign key bindings now follow each game’s original sections in Classic. Mouse and controller settings remain available on the device page.
- Fresh conversion restores Artus meteors and impact effects, wall smoke and lava spurts. Academy vehicles now use their own team for homing and impact checks.
- Classic Host and Join now offer the original multiplayer modes for each game. Academy Solo skips Siege. Opponents can hear Academy saber jumps and NPCs no longer launch a stray rocket during a guided attempt.
- Fresh conversion restores campaign debris trails, falling rock impacts and AT-ST explosions.
- Browse and play recordings from the Classic multiplayer menu in both games. View still opens the extended browser. Updated Outcast conversion also restores the Jedi and trainer voices.
- Academy’s Classic multiplayer Rules menu demonstrates moves with your selected character. Updated asset conversion restores Academy student colors, shield ripples and moving debris effects.
- Classic multiplayer brings back the original Play and Rules layouts and Academy’s offline Solo setup. Refresh Classic controls for the new labels.
- Classic multiplayer now opens Create Server with the layout for your selected game. Refresh Classic controls for the new labels. View opens the extended settings.
- Academy multiplayer speeders can jump out of water at ledges.
- Classic multiplayer restores the Outcast and Academy server lists. Refresh Classic controls for the new labels. Select View for the extended browser.
- Academy speeder exhaust now finishes its animation after releasing the throttle. Multiplayer speeders slow down in water.
- Classic multiplayer can search for a player by name, show their server roster and join the selected match. Refresh Classic controls for both games.
- Refresh Artus Mine to see the animated spotlight cones.
- Classic multiplayer lets you save a favorite by IP address, even when the server list is empty. Refresh Classic controls for the new labels.
- Academy Jedi use their backward saber walks and preserve the original timing of reversed clips. Outcast beam effects regain moving light trails on reconversion.
- Academy multiplayer vehicles restore boarding sounds, engine loops and flybys. Looping Siege brushes correct their timing on remote clients.

- Classic multiplayer lets you enter a server password from the browser using each game’s original popup layout. Refresh Classic controls for the new translations.
- Reconverted maps gain Outcast Jedi variants, campaign lightning that stops at obstacles and Academy’s animated Korriban crystal shield.
- Academy Interrogators regain their own explosion effect. Vehicle engines rev as they start moving forward.

- Classic multiplayer Server Information shows each game’s original button highlights and contextual help. Refresh Classic controls to install the new translations.
- Academy multiplayer speeders react to wall impacts locally. Hidden passengers follow the vehicle’s view.
- Campaign explosions regain layered sounds and burn marks on newly converted maps. Skipped animation frames no longer replay distant sound cues.

- Classic Setup keeps the selected section highlighted. Academy’s menu movie continues into New Game and reopens at full size.
- Multiplayer shield hits retain their short overlapping flashes. Academy NPCs launch flechette grenades on independent arcs.
- Reconvert affected maps for restored smoke, sparks, steam and explosions, including the T2 Wedge sequence.

- Classic campaign Setup restores the original panel artwork, highlighted rows and video restart prompts.
- Seekers explode when destroyed. Reconvert older map profiles for their death effect. Outcast’s Valley conversion now includes the animated pool effects.
- Academy multiplayer pilots respect their mount’s view limits. Pausing a match also pauses mounted weapon cooldowns and ammo recharge.

- Classic multiplayer host controls use the original password field positions, eight-character limit and button sounds.
- Multiplayer weapon and powerup stands project light again. Refresh both titles’ converted bolt effects to see the new assets. Portable shields stop humming when they expire.

- Classic Setup now opens on the original Video page in both campaigns. Change presets, full screen, texture detail or filtering, then apply or discard edits. The Display button keeps modern resolutions and renderer settings accessible.
- Outcast multiplayer keeps Bowcaster cylinders visible up close. Academy multiplayer follows the near-effect setting and retains distant impact marks.
- Refresh converted Academy droids to use their authored sight, hearing and movement settings.

- Open Driver Info from Classic More Video in either campaign to see the active graphics device and available OpenGL extensions.
- Academy arena actors retain their individual saber colors after regenerating NPC profiles. Scripted actors keep their pose when a requested animation is unavailable on their model.
- Refresh the converted bolt effects to see the AT-ST side cannon impact in both campaigns.

- Adjust brightness on the original Classic More Video calibration chart. Outcast and Academy use their own shadow and texture filtering controls.
- Arena hosts can set minimum and maximum ping for remote players. Academy also offers a reconnect delay. LAN players bypass the ping limits.
- Academy multiplayer NPCs can play heavy footsteps on remote clients. Hidden NPCs no longer give themselves away with footstep sounds in either campaign.
- After refreshing converted effects, Academy multiplayer respects the particle count setting for supported bursts.

- Choose spoken dialogue separately from subtitles in Classic Setup. Missing recordings fall back to English. Outcast hosts can set a password and warmup in the original Advanced layout. Refresh the converted Outcast controls for these labels.
- Bowcaster bolts and campaign AT-ST side shots regain their animated heads after refreshing the converted effects. Academy riders use updated mounted poses and fighter steering respects the launch delay.

- Open Game Options from Classic campaign Setup to adjust crosshair, camera, subtitles and other gameplay preferences. Academy includes footstep settings.
- Outcast hosts can change friendly fire, voting and saber-only play on the main host page. Academy hosts get an Advanced panel. Refresh both titles’ converted control labels.
- Reconvert affected campaign maps for scripted moving props and Academy rocket trooper searchlights. Academy multiplayer NPCs now respect more weapon delays and stop firing when a script removes their weapon.

- Adjust voices, music and effects directly in Classic campaign Setup. Sound Quality opens the engine's full audio options.
- Classic hosts can configure Force mastery, power restrictions, team balance and automatic map cycling. Refresh the converted control labels for both games.
- Reconvert affected maps for Outcast's animated train attachments and Academy's Vjun lightning. Academy multiplayer flamethrowers can now damage opposing NPCs that share an internal AI team.

- Classic multiplayer hosts can change private duels, Force teams and Outcast Holocron limits in the modes that support them. Refresh converted menu assets for the labels.
- Reconvert affected maps for animated props and Academy generator rings.

- Classic campaign Setup returns to each game's layout and remembers the section you visited. More Video opens image settings.
- Use matching multiplayer builds for portable shield size and damage corrections. Refresh Academy assets for the combat students and breath effects.

- Campaign video changes now prompt you with the original Outcast or Academy warning panel.
- Use matching multiplayer builds for reflected flechette trajectories. Academy attack jump voices follow `cg_jumpSounds`.
- Refresh converted Academy assets for campaign Seekers and ship debris.

- Classic multiplayer hosts can type arena limits directly and choose Power Duel on Academy Duel maps.
- Both campaigns recognize separate music introductions and loops. Refresh Academy vehicle assets for the new explosion rings.
- Use matching multiplayer builds for weapon attachments on fallen players.

- Classic load screens separate the two campaigns. Resume Mission uses the latest checkpoint. Academy shows the map preview and Outcast prefers the saved screenshot.
- Use matching server and client builds for Academy multiplayer creature attacks.

- Classic load screens show save timestamps. A single click selects a save and a double click loads it. Classic multiplayer lists use each game's map colors.
- Academy probe droids use their original explosion after refreshing the converted cast. Rotating cylindrical effects keep their shape.
- Both campaigns accept `playmusic` for converted tracks and score profiles.

- The Academy skin picker shows a horizontal scrollbar when needed. Saber colors brighten on focus.
- Duel hosts can set a win limit. Academy Siege hosts can toggle side switching after refreshing the converted arena text.
- Speeder riders can look behind with Use and strafe. Moving debris trails follow the original games’ spacing and timing.

- Academy character creation restores the original Exit and Begin Game controls. Right-click to cycle species and hilts backward. Refresh converted menu text to see the new labels.
- Both multiplayer host menus remember the difficulty for named bots.

- Classic difficulty menus keep your choice highlighted while you browse the other buttons. Academy hosts can edit all 16 Quick Bots slots in one dialog. Refresh the converted interface text for the new labels.
- The campaign levelshot command captures a square map preview without the HUD.

- Academy's New Game controls slide into place and the character preview zooms in when selecting a head. Refresh the converted Academy interface sounds for the transition cue.
- Multiplayer Holocrons glow on the ground again. Voting for the current arena reloads it without advancing the rotation.

- Academy displays the translated security-key message again after refreshing campaign presentation assets. Fighters no longer bank twice during a strafe.
- Multiplayer shield placement preserves odd dimensions on the host. NPCs can step aside again after a push clears.

- The Classic load screen keeps your game selected when returning to the main menu, starting a campaign or opening the quit screen.
- Outcast team orders skip disconnected players and spectators. Academy Wampas and Rancors now respect their attack recovery tick.

- Classic campaign menus now ask for confirmation on each game’s original quit screen. Refresh Classic controls for the translated question.
- Arena players can vote to reload the current eligible map. The model picker remembers your portrait when the list refreshes.
- Campaign conversion now includes Imperial protocol droids, more dust and steam effects, and previously missed cinematic skip callbacks.

- Classic single-player menus now open with Outcast’s rotating emblem or Academy’s animated title screen. Refresh converted Classic controls for the Academy artwork.
- Refresh campaign media for Outcast astromechs and missing cinematic props in both games.

- Load saves from the Classic campaign screens with the original Outcast or Academy layout. Load Checkpoint resumes the latest protected automatic save.
- Outcast CTY now uses the matching flag models, colored carrier effects and announcements. Refresh converted deployables to see the new models.
- Rancors and Wampas stop dealing contact damage when another animation interrupts the attack. Converted spark effects now use their original sounds and line effects.

- Open Load Game, Controls and Setup directly from the Classic campaign screens. Exit asks for confirmation.
- Outcast CTY now displays the carried Ysalamiri and applies its Force restrictions on supported arenas. Refresh the arena declarations and Classic team artwork for existing loose installations.

- Choose Jaden’s appearance, outfit tint, saber hilt and blade color before starting Academy. Jaden and the selected saber rotate in the preview. Escape keeps the chosen hilt and color, while Back discards the draft. Existing loose installations need a fresh Classic HUD export for torso and leg thumbnails.
- Academy multiplayer Seekers now follow explicit orders and stand guard when they lose their leader. Eligible spectators can enter Power Duel directly by choosing a role.
- Changing multiplayer modes by vote clears settings that could restart the previous mode.

- Select a JKX server in the Classic desktop browser and open Server Info for the original Outcast or Academy layout. Shield and sentry targeting now follows the owner and deployment team.
- Refresh the thermal, detpack, trip mine and flechette bundles for weapon-specific explosion shake. Multiplayer clients avoid replaying the detonation effect on snapshot receipt.

- Academy character creation shows the original textured color choices and scrolling side panels. Regenerate Academy arena text to refresh existing menu assets.
- Refresh the Heavy Repeater bundle to see alternate-fire impact rings. Academy multiplayer updates NPC targeting feedback when allegiance changes.
- Academy character and saber selections now move their previews like the original menus. Moving off a vote button in either game clears its highlight without losing keyboard focus.
- Multiplayer hosts now see the original roster frames and per-game arena order. Selecting a server refreshes its details. Academy character previews animate through pauses and respond to speech.
- Right-click a multiplayer roster or difficulty row to cycle backward. Arena previews now use each game’s original proportions. Academy radar warns of incoming missiles with positional alarms. Refresh the Academy arena sound declarations to hear them.
- Academy mission results now separate counts from labels and distinguish light and dark powers. Refresh the selection export to restore both dividers and the original Drain and Grip rows. Multiplayer riders show the direction of their attacks to observers.
- Refresh the Classic menu materials for the moving title reflections and multiplayer top bar. JKX servers can now show player scores alongside ping in the browser.
- Refresh both titles’ Controls assets for the original highlight positions, focus order and menu sounds. Keyboard navigation now reaches the tabs and menu buttons.
- Classic menus open reliably again. Refresh Outcast controls to see the rotating emblem in the campaign and multiplayer Rules pages.
- Matching multiplayer builds show rate-limited snapshots in yellow and preserve Academy vehicle lock timing on remote clients.
- Create Server restores the original animated roster highlights and difficulty frames. Refresh converted menus for the Outcast skill graphic.
- Multiplayer replies now select the attacker when you issue the command. Use matching client and server builds.

- Classic controls and pause screens restore scrolling highlights in both games. Academy also restores the original saber color chips and animated mission buttons.
- Aiming at an occupied Academy vehicle uses the pilot's team color and concealment rules.

- Classic multiplayer restores animated menu backgrounds and focus highlights for Force selection, Add Bot and Academy voice commands.

- Keyboard navigation follows the visible Force ranks. Use Page Up and Page Down to select templates, or Home and End to browse without changing your build.
- The Classic team HUD keeps the timer below teammate rows. Academy Siege displays the original first-side clock on maps with two time limits.

- The Classic multiplayer Force menu now fits every rank on its row and explains when Saber Attack is required. Duel results use the original winner and opponent headings.

- Choose bot difficulty under the Classic Create Server roster using the original skill names. Academy hides this choice for Siege.
- Save and browse Force templates from the Classic multiplayer menu in both games. Saving a draft leaves your active loadout unchanged.
- Create Server lets you fill individual seats with bots in both games. Lowering the player limit keeps your choices for later. Siege remains human-only.
- Academy flying droids can steer around blocked approaches. Creature attacks now use the intended knockdown reactions, and Galak plays his falling animation during the final blasts.

- Classic Setup now follows the original menu highlights. Multiplayer restores the connection indicator and lets you dismiss Controls and Setup by clicking outside them.
- Academy multiplayer remembers your custom character parts when you switch to a roster model. Hidden campaign actors no longer play visible animation cues.

- Classic menus now show the original animated pointer, including the Academy multiplayer size. In Academy saber creation, Back returns to character selection and Escape saves your preferences first.
- Multiplayer death notices distinguish homing rockets. Opening setup no longer delays an Outcast CTF order.

- Duel scoreboards now identify the winner during review. Academy can keep showing opponent health outside the camera’s visibility area when the server enables it.

- On a Siege team, use `briefing` to review your side’s primary and secondary goals. Refresh the converted Academy menu data to enable it.
- Both multiplayer scoreboards show tied standings. Outcast identifies the player who killed you.
- Refresh the Outcast boss effects to see individual sparks vary along Galak’s laser.

- Open Objectives from the Academy Siege pause menu to inspect both teams' goals without changing class. Refresh Academy menu assets for the new labels.
- Tauntaun riders can roll off to the side. Wampa and Rancor swipes now respect armor in Academy single-player.
- Refresh Outcast boss assets to see sparks along Galak’s laser.

## Classic character and match screens

- In an Academy campaign, open the console and enter `uimenu characterMenu` to preview Jaden's outfit and colors. Next applies the choice and opens saber creation. Back discards your changes. Refresh Academy menu assets if upgrading a loose installation.
- Team overlays keep timed pickups visible when teammates leave view. The browser remembers the last scan for each server source.

## Windows on-demand installation

- The optional PBR pack is now `jkx_upscale.pk4`. Replace the previous model pack when updating. JKX generates fresh textures on demand using models exported directly from Kim2091's checkpoints.

- Install Outcast, Academy or both. Once setup has converted a title, you can play its supported maps without the original Jedi game directory. Keep the original files available for repairs and conversion updates.
- The Windows package includes the engine files needed to start setup. The inference-enabled build requires the Microsoft Visual C++ x64 Redistributable.
- Breaking glass, crates and other debris now use their converted sound effects on packed maps in both games.

## Campaign movement and multiplayer

- Reconverted campaign triggers now respect team restrictions and facing. Academy's use icon also checks whether you can actually mount an E-Web.
- Academy NPCs retain their equipped blade colors when dropping collectible sabers. Refresh duelist profiles and campaign beast assets for the updated drops.
- Custom ammo pickups that subtract more than you carry now reduce the next grant without enabling unlimited fire. Academy multiplayer NPCs can collect eligible weapons, ammunition and health.

- Scripted moving brushes now respect authored crush damage. Reconvert affected maps to import the damage setting.
- Academy multiplayer now warns mounted players about approaching radar-marked rotors. Enclosed seats protect riders from space exposure, and shielded droids can deflect discarded hilts.
- Stationary flechette pellets now report their resting pose to other players in both games.

- Moving brushes can carry their secondary meshes in both games. Academy scenery now uses separate campaign and arena visibility distances, and animated props keep time when revealed. Reconvert affected maps to pick up the new model data.
- Lights from sky effects stay in the sky view. Update the executable, renderer and game module together.

- Server selections follow the address you saw even when a refresh reorders the list. Back stops the active refresh. Searching demos in the console no longer changes the menu's list.
- The save page suggests the next free Outcast or Academy slot. You can still type your own name.
- In developer mode, the default F12 menu capture accepts `ui_screenshotType jpg`, `tga` or `png`. Ordinary screenshots and F8 keep their existing settings.

- Choose a new saber style or hilt at Academy campaign rewards and continue the briefing from the selection screen.
- Browse Force presets in the Classic multiplayer editor. Use `forcePreset save <name>` to save a draft. Hosts can use `ui_addbot` to choose a bot, team and skill in supported matches.

- Navigate Classic datapads and Academy mission choices with the arrow keys. Unavailable choices are skipped. Arena Force allocation now accepts mouse input, and Academy Siege offers class selection on interactive entry.

- Classic team matches show teammate gear, flag notices and Academy radar. In Siege, use `ui_opensiegemenu ingame_siegeclass` to choose a class and view objectives. Refresh arena text assets and Siege entities, and use matching clients and servers for CTF notices.

- In Academy team matches, use `voicechat` and choose a category and a call. Both multiplayer games now support `tell_target` and `tell_attacker`. Refresh arena text and sounds for each installed game and use matching client and server builds for attacker replies.

- Classic multiplayer now uses the original scoreboard layout, duel portraits and spectator prompts. Refresh the Classic HUD and arena text assets for each installed game. Enable the network graph with `cg_lagometer 1` or the campaign clock with `cg_drawTimer 1`.

- Classic separates objective and Force updates, shows Outcast mission statistics on eligible transitions and restores campaign failure messages and closing credits. Refresh the Classic HUD assets for each installed game. Use `cg_simpleItems 1` for pickup icons where available.

- Classic restores rotating disruptor sights, binocular markings, projected rocket locks and Force status icons. Refresh both titles’ Classic HUD and arena roster assets for the original artwork and sounds.

- Classic now shows campaign inventory stacks, keys and pickup notices. Refresh campaign presentation, Classic HUD, arena roster and deployable assets for the new artwork and sounds. Use `cg_autoswitch 0` to keep your weapon, `1` for safer pickups or `2` for the highest-ranked pickup. A newly acquired campaign lightsaber still takes priority.

- Classic HUD meters now show low armor, ammo gains and Academy equipment fuel. Refresh both titles’ HUD assets for the Outcast shield tick and Academy Force warning sound. In multiplayer, use `cg_crosshairHealth 1` to color the reticle by your health and shields.

- Refresh Classic HUD assets to use the original Jedi Knight menu positions and fonts. Classic also supports scrolling campaign text and rotating multiplayer flag icons. Use `cg_draw2D` for the overlay and `cg_drawStatus` for the meters.

- Legacy AT-ST legs turn independently of the guns. Multiplayer sentries track their targets between updates. Refresh Academy vehicle profiles and actors for mounted weapon flashes, exhaust, damage effects and X-wing droids.

- Force Speed leaves fading body images in Academy and both multiplayer games. Use `cg_speedTrail 0` to disable them. Refresh character materials, Academy environment assets and arena deployables for Speed images, encounter dust and attached gear.

- Charged pistol shots leave larger scorch marks. Armor hits show their direction in multiplayer. Refresh glass, droid, deployable and disintegration assets for the new impact effects.

- First-person weapons now follow alternating steps and settle after landing. Bowcaster and DEMP2 charging use the original flicker and camera response. Rejoining a match waits for both weapon models before displaying them.
- Refresh the Academy arsenal, weapon views and duelist profiles for concussion rings, Kothos healing beams and optional repeater distortion (`cg_repeaterOrb 1`). Refresh Outcast fixed-beam assets for the campaign laser effects.

- Rockets and DEMP2 pulses briefly light your view. Reduced flashing softens these bursts. Refresh weapon assets for the disruptor smoke trail and expanding thermal shockwaves, and reconvert maps for individual glass shards.

- Academy jet and flamethrower effects resume their firing rhythm after loading a save. Stopped effects release their attachments sooner. Reconvert supported scenes to pick up lights that follow moving platforms.

- Hear laser impacts and Seeker shots at their original positions. Thrown sabers keep spinning longer on distant Outcast multiplayer returns. Reconvert scenes to pick up corrected ambient banks and droid motors.

- Campaigns gain slow-motion finishing shots and smoother Force Speed camera movement. Academy and multiplayer views show active Force effects. After reconverting HUD art, multiplayer players can use `cg_viewsize` from 30 to 100 for the original tiled border.

- Third-person cameras follow turns and obstacles more smoothly. Campaign saber attacks adjust framing, walkers change camera height with pitch, and both multiplayer gun sights respect the barrel limit.

- Speaking characters nod during campaign dialogue. Reconverted movement media adds contact shadows and water wakes. Multiplayer clients ignore duplicate pain cues, and repeated Outcast jump events preserve the previous pose.

- Attached models stop blending from the previous joint after a rebind. Campaign characters turn their legs and return their gaze more naturally. Academy multiplayer turrets now fire along the displayed pitch.

- Newly converted Academy maps can show a separate sky scene. Academy multiplayer maps also keep outdoor weather zones and custom radar ranges. Maps that clear all three channels of a preset light style now retain the original lamp color.

- Reloading a Jedi Outcast save can show its screenshot on the loading screen after refreshing campaign map declarations. Multiplayer clients now show a notice when the server changes maps.
- Refresh the multiplayer roster assets to hear distinct pickup sounds for shields, health, ammunition and powers. Academy character swaps also clear stale voice cues and saber visuals.

- The Classic HUD shows your weapon after respawn. Switching teams or spectator views clears stale feedback.
- Multiplayer clients can use `cg_forceModel` to simplify player models and `cg_drawTeamOverlay` to hide teammate rows. The connection warning now detects missed commands even with the graph hidden.

- Returning arena spectators can keep watching the same player after a restart. Changing match rules or reusing a player slot clears the old selection.

- Multiplayer servers can give bots alternate display names and fractional skill levels, for example `addbot Luke 2.5 free 0 Mentor`. The chosen character keeps its model and personality.
- Multiplayer bots can try nearby switches while stationary and release jump between repeated attempts.
- Multiplayer bots now hear more player actions, including weapon changes, charged jumps and equipment use. They also check Force ammunition separately from Force power.
- Multiplayer bots can find weapons and equipment beyond long waypoint trails, including on Imperial Labs.
- Fixed a server shutdown when deploying a portable shield. Refresh both titles’ deployable assets and Academy melee sounds on the server and clients.
- Fixed a dedicated server shutdown when a Jedi Academy saber switched off in multiplayer. Regenerate Academy saber assets on both server and client if upgrading an existing conversion.
- On maps with bot routes, Saga and Siege bots can follow team orders to attack objectives or defend against nearby opponents. The original objective maps lack those routes.
- Multiplayer bots form squads, send help to wounded teammates and switch CTF assignments when flags change hands.
- Flag defenders can hold camp positions and Jedi Master bots chase the saber as it changes hands. Bots also respond to saber locks and incoming explosives.
- Arena bots now check their footing before closing for melee, hold charged shots when a friend crosses their aim and look for places to plant traps. Academy bots can use both sizes of medpac.
- Multiplayer bots now listen for footsteps and Force powers, remember attackers behind cover and interrupt chat when they spot an enemy. Mind Trick breaks pursuit at different ranges in Outcast and Academy.
- Arena bots now choose pickups from the items placed in the map, avoid retriggering lifts and try to find their way back onto a lost route. Reconvert multiplayer routes to preserve the original shortcut restrictions and trail lengths. Moving or relinking a waypoint in the editor recalculates the affected distance.

- Outcast team and Duel bots now use arena tactics. In either multiplayer game, use `addbot name 3 free 2000` to delay a bot's entry by two seconds, or choose `red` or `blue` for a team. Reconvert bot rosters to pick up personality metadata. Switching to Academy Siege by vote removes existing bots.

- Academy Siege swaps teams after a timed first round. Beat the first team's time or set `g_siegeTeamSwitch 0` for one round. Reinforcements arrive in 20-second waves by default. Set `g_siegeRespawn 0` for individual respawns. Reconvert Siege arenas to include their end targets and class roles before playing.

- In freshly converted Academy Siege arenas, carry objectives to their delivery points, track them on the Classic radar and repair eligible targets as a technician. Reconvert Outcast arenas to pick up authored team protection on breakable objects.

- Academy Siege waits for both teams and starts a five-second countdown. Changing `siegeclass` during play now checks the requested team and replaces the old kit on respawn. Reconvert Siege arenas to include team-specific objective messages and announcer sounds.
- The Outcast arena converter now recognizes custom Saga definitions and faction starts. A Saga map needs its matching `.saga` file.

- Outcast CTF now awards flag captures, assists and defense using Outcast rules. In both games, pausing a match keeps the remaining assist time intact. Academy teammates can still earn separate assists for returning a flag and stopping its carrier.

- Casual FFA servers can select Holocron with `si_jkRules 1` or Jedi Master with `si_jkRules 2` before loading a map. Use `0` for standard FFA. Reconvert arenas to import their original pickup locations. Holocron requires a map with holocrons. Academy can place a missing Master saber at a deathmatch start, following OpenJK. Update both clients and server for Academy multiplayer and special Outcast matches.

- Duel now announces the next lineup during the results screen. The next eligible challenger can fill a vacancy in either game. In Academy Power Duel, a surviving partner can finish the fight after a teammate drops out.

- Casual arena votes now use a 30-second ballot and check that voted maps support the selected mode. Use `callteamvote leader <slot>` and `teamvote yes` for team ballots. Outcast promotes the elected player. Academy announces the result, as in the original release. Academy server operators can list individual vote options with `toggleallowvote`.

- Use `tell <slot> <message>` for private arena chat, `gc <slot> <0–6>` for a quick order and `teamtask <number>` to update your team task. Private requests require an updated server.

- Casual arena matches now use the original intermission camera and wait for player readiness. Press fire or use an item to request the next game. Automatic rotation keeps Academy Siege separate from Team FFA.

- Reconvert arenas to pick up original start flags, player restrictions and spawn triggers. Casual multiplayer now supports team requests and automatic side selection. Academy servers can enable Jedi versus Mercenary kits with `g_jediVmerc 1`.

- Newly converted multiplayer arenas use the original spectator camera when available. In casual matches, use `follow <player>` to switch to spectating and `follow` to return to free flight.
- Casual Duel players retain their records through compatible restarts. Academy also retains Power Duel roles.

- In Academy multiplayer the Lambda shuttle can carry four passengers. The first remaining passenger takes over when the pilot exits.

- Releasing the trigger during a multiplayer timeout now stops automatic fire when play resumes.

- Dedicated servers can pause and resume active matches with `pause` and `timein`. In Academy multiplayer the wait to board a recently vacated vehicle now stops during a timeout.

- In Academy multiplayer, DEMP2 hits slow walkers and disrupt speeder steering and acceleration. Vehicle shock lasts through match pauses.

- Refreshing Yavin scripts keeps cinematic skips connected to the existing maps. Kejim Base script updates also recognize usable doors without animated textures.

- Academy now offers weapons at the appropriate story tier and remembers which slot you picked. Confirming a new loadout clears old holdables while keeping unrelated ammunition. Multi-map missions keep kill and saber totals when the next map requests them.

- Mission scripts can set a message for a later death without ending play. An explicit mission failure takes precedence. Academy rescue objectives now show updated prisoner counts.

- Combat music now responds to enemy activity and visibility. Dynamic tracks overlap on rewind. Press Use during a scripted camera sequence to fast-forward, then press it again to stop fast-forwarding.

- Interrupted lines can release scripted waits early. Cinematic bars fade in and out, scripts can hide the status display and the current caption replaces the previous speaker’s line. Reconvert scripted maps to enable playback-aware waits and loop commands.

- Cinematics can now direct camera turns, roll and track moving subjects. Scripted remote views release control when a security camera is destroyed. Reconvert maps to pick up the new script commands.

- Scripted movers can now follow owner-specific tags and play motion cues. Academy multiplayer can issue scripted upper and lower body animations. Reconvert affected maps and use matching client and server builds for player animation events.

- Scripted equipment grants now refill weapons and respect inventory limits. Missed Force throws cost less, and wide casts can cost more. Reconvert scripted maps and refresh Outcast Force audio for the equipment changes.

- Reconvert scripted maps to enable attack callbacks, cleanup of deployed explosives and scripted damage restrictions. Characters now recheck protected targets during queued blaster fire.

- Reconvert scripted maps so characters can wait for a location or turn and resume a route after an animation without following a replacement actor of the same name.

- Reconvert scripted maps to pick up corrected NPC sight, movement, team changes and teleports. Academy multiplayer scripts can also change actor health and armor.

- Reconvert scripted maps to pick up live target changes, delayed NPC orders and Academy multiplayer spawn and trigger callbacks.

- Interrupted scripts now resume timed orders more reliably. Reconvert scripted maps for corrected task ordering and Academy multiplayer signals.

- Mission scripts now preserve typed variables and signed parameter changes. Reconvert maps with scripted counters or random loops to pick up the corrected branching and timing.

- Campaign scripts now address the most recently registered character when names overlap. Academy multiplayer clears old script orders on respawn. Reconvert affected arena maps to pick up nested use scripts.
- Academy vehicles now use their own shields and destruction timers. Fighters now animate landing gear and wings where the model supports them. In multiplayer, damaged parts affect steering and hyperspace gates steer ships through the jump. The kill command now releases hidden Academy multiplayer pilots. Reconvert Academy vehicles to restore X-wing, TIE and Z-95 names and sounds. Use matching server and client builds on maps with these vehicles.

- Classic multiplayer now shows the final scoreboard with players on their original teams when the match ends. Academy's Force Sight also reveals nearby arena NPCs.

- Pausing a multiplayer match now preserves the time between pain reactions in both games.

- Arena servers announce simultaneous rule changes in the original game order. Academy hosts can opt into public player identity logs, skip high-ping Duel challengers without losing their queue positions and adjust frag limits automatically on Duel votes.
- Academy multiplayer now uses the server's saber collision settings for blade width and face checks during prediction and combat.

- Outcast servers can enable a timed warmup with `g_doWarmup 1` and set its length with `g_warmup` in seconds. Leave `si_warmup` off to use this option.
- Both games support `g_autoMapCycle 1` for newly converted arena definitions. With bots enabled, casual servers can cycle through installed maps of the same game and mode in arena order. Explicit playlists still take precedence.

- Academy multiplayer's precise crosshair can see past gaps in a nearby character's pose. Remote players also recover more cleanly after large position corrections in both games.
- Mounted guns now ignore stale controls when you lose the seat. Academy's deployed E-Web stops firing when the match locks player input.

- Multiplayer keeps long player names within the display limit when resolving duplicates. Academy servers recognize returning players after a port change.
- Switching arenas clears pending movement and saber input from the previous arena.
- Campaign pickups and thermal detonators follow their launch arcs more closely. In multiplayer, stopped flechette grenades stay visible at their landing point until detonation.

- Campaign characters can resume a matching stride after a torso action. Use `g_synchSplitAnims 0` to disable phase matching.
- Academy campaign saber locks now respond to `g_saberLockRandomNess` when attacks cross or meet a guard.
- Arena servers now announce the final setting once when an operator changes it several times in one frame, even when it returns to the original value.
- Multiplayer players can respawn with attack or use-item after the death pose. Servers can change the 60-second automatic respawn timer with `g_forcerespawn` or set it to zero to disable it.
- With subtitles enabled, use `g_subtitles 1` for nearby dialogue, `2` for cinematics or `0` to hide ordinary lines. Scripted overrides still respect your subtitle preference.
- Both Jedi campaigns now honor custom movement speed and use Knight-level opponents with a default 50-health cap on Master. An explicit handicap still takes priority.
- Academy players can step across shallow ledges with a steep final edge. Academy campaign saber damage now accounts for difficulty and boss status.
- Multiplayer weapon drops, alternate repeater shots and flechette grenades now follow their usual arcs even when a server changes gravity.
- Remote players now see alternate repeater shots and flechette grenades curve in flight. Moving grenades update their trajectory after a bounce.
- Reconvert affected campaign content to pick up fixes for music lists and vehicle scripts that use multiple names for the same vehicle.

- Switching to Academy preserves your Outcast saber preferences. Multiplayer servers apply Force and weapon restrictions at restart, and joining players receive the active gravity and knockback settings.

- Backing away from a fixed gun or Academy E-Web releases your controls immediately. A stale gun can no longer reclaim a player after respawn.
- The Classic multiplayer scoreboard now groups the leading team first, shows flag carriers and matches team colors to player skins. Team notices stay with the team during spectator changes.
- Academy Siege classes with teammate scanning can see health and ammo when aiming at allies. Use matching client and server builds and refresh older Siege class declarations on both.

- Multiplayer spectators get smoother follow views. Force Sight now shows eligible players through walls. Set `cg_auraShell 0` to hide the aura.
- Academy multiplayer aims the dynamic crosshair at animated models. Set `cg_dynamicCrosshairPrecision 0` to use bounding boxes or `cg_dynamicCrosshair 0` for a fixed crosshair.

- Multiplayer corrections now replay saber choices and trigger touches. Academy restores first-person rocket and concussion kick. Landing sounds play once per impact. Refresh Outcast movement audio for the added impact samples.
- On spectator-enabled JK servers, `g_timeouttospec` moves players to spectators after 70 seconds without a fresh command. Use zero to disable it. Holding a direction still counts as sending commands.
- Short teleports and airborne crouch changes in both campaigns reset the view and attached models together.
- Academy Siege keeps the active class while you queue a change for your next spawn. Update Academy multiplayer clients and servers together. Older snapshot revisions cannot join.
- The Classic Academy multiplayer crosshair shows health on supported damageable objectives and emplacements.
- Arena hosts can manage IPv4 filters with `addip`, `removeip` and `listip`. Zero and omitted octets match any value. Set `g_password` to an empty string or `none` to disable the password.

## Installation and graphics

- Experimental Windows packages can prepare Pit and the two Yavin maps on first use. Select Outcast, Academy or both. Quake 4 remains required.
- Local test builds with a model pack can enhance simple opaque textures while loading or in the background. The graphics menu offers three GPU budgets. A small brightness change can occur as the material switches lighting models.
- Update the client, renderers and runtime packs together. The Windows JKX staging target now refreshes them as a set.

## Academy saber selection

- Choose saber types and colors directly in Classic. In multiplayer, scroll the two hilt lists independently without losing your current selection. Siege class descriptions now scroll, too.

- Type `saberMenu` in the console to preview your lightsaber with the original Academy artwork. Use Up and Down to change rows, Left and Right to cycle choices, Enter on Continue to confirm, or Escape to cancel. Campaign upgrades control which saber types are available.

## Combat

- Shields now absorb Force lightning in both campaigns. A head hit scales the damage left after shields absorb their share.
- Both multiplayer games protect newly spawned players for three seconds by default. Attacking ends protection early.
- Academy multiplayer servers can enable arm injuries with `g_armBreakage 1`. Repeated hits to the same arm or hand can impair attacks until respawn. The option defaults to off. Refresh Academy character bindings for the new pain animations.
- Lethal hits now choose poses from the hit location and interrupted movement. Multiplayer observers see the server's selection, and planted detpacks trigger when their owner dies.
- Refresh the multiplayer rosters for the new detachable model parts. Dismemberment remains off by default.

- Academy’s Classic HUD shows the original animated Force Sight overlay at every rank. Both campaign timers hide during cinematics and security camera views. Refresh Academy HUD assets to install the two Sight textures.
- Refresh both multiplayer rosters to see translated power names and controls in the Force setup menu.
- Returning to play directly from spectator follow now clears the previous player selection in Outcast and Academy multiplayer.

## Cameras and effects

- Force Speed and remote character views now follow campaign camera timing more closely. Multiplayer steps and knockdowns also use the original camera cues.
- Refresh multiplayer deployable assets to hear Jedi Master pickup and death cues and see the reflection on the loose saber. Refresh converted weapon effects for distance-sensitive camera shake.

- Breakable props and glass use a wider range of debris effects. Individual shards can now vary within one burst and fall consistently on maps with different gravity. Regenerate converted scene assets for these changes and Academy’s positional bounty hunter footsteps.
- Academy multiplayer droid motors now stop when a droid dies or leaves view and resume when it returns.
