# Copyright (C) 2026 JKX
[CmdletBinding()]
param([switch]$Setup, [string]$Quake4, [string]$Outcast,
      [ValidateSet('menu','kejim_post','pit','pit2')][string]$Map='menu',
      [switch]$SmokeTest)
$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
$client = Join-Path $PSScriptRoot 'jkx.exe'
if (!(Test-Path -LiteralPath $client -PathType Leaf)) { throw 'Missing jkx.exe. Extract the complete JKX package.' }
$data = Join-Path $PSScriptRoot 'content'
$pending = Join-Path $PSScriptRoot 'content.pending'
$utf8 = New-Object Text.UTF8Encoding($false)
function Resolve-Game($dir, $kind) {
    if (!$dir) { return }
    $suffixes = if ($kind -eq 'Quake 4') { @('q4base/pak001.pk4') } else {
        @('GameData/base/assets0.pk3','base/assets0.pk3','assets0.pk3')
    }
    foreach ($suffix in $suffixes) {
        $file = Join-Path $dir $suffix
        if (Test-Path -LiteralPath $file -PathType Leaf) {
            if ($kind -eq 'Quake 4') { return (Resolve-Path -LiteralPath $dir).ProviderPath }
            return (Get-Item -LiteralPath $file).Directory.FullName
        }
    }
}
function Find-Game($given, $kind, $libraries) {
    if ($given) {
        $path = Resolve-Game $given $kind
        if (!$path) { throw "Cannot find retail $kind archives in $given" }
        return $path
    }
    foreach ($lib in $libraries) {
        $path = Resolve-Game (Join-Path $lib "steamapps/common/$kind") $kind
        if ($path) { return $path }
    }
    Add-Type -AssemblyName System.Windows.Forms
    $dialog = New-Object Windows.Forms.FolderBrowserDialog
    $dialog.Description = "Select the installed $kind folder"
    $dialog.ShowNewFolderButton = $false
    try {
        while ($dialog.ShowDialog() -eq 'OK') {
            $path = Resolve-Game $dialog.SelectedPath $kind
            if ($path) { return $path }
            [void][Windows.Forms.MessageBox]::Show("This folder does not contain the $kind retail archives.")
        }
        throw 'Setup cancelled.'
    } finally { $dialog.Dispose() }
}
function Get-OutcastArchives($base) {
    # This package only installs JK2 maps. Search patches first, in reverse
    # native precedence, and never let a loose mod supply a shipped BSP.
    $files = Get-ChildItem -LiteralPath $base -File
    foreach ($name in 'assets5.pk3','assets2.pk3','assets1.pk3','assets0.pk3') {
        $selected = @($files | Where-Object { $_.Name.Equals($name, [StringComparison]::OrdinalIgnoreCase) })
        if ($selected.Count -gt 1) { throw "Case-colliding retail archives: $name" }
        if ($selected.Count) { $selected[0] }
    }
}
function Read-Member($member, $destination) {
    foreach ($archive in $archives) {
        $zip = [IO.Compression.ZipFile]::OpenRead($archive.FullName)
        try {
            $entry = $null
            foreach ($candidate in $zip.Entries) {
                if (!$candidate.FullName.Replace('\','/').Equals($member, [StringComparison]::OrdinalIgnoreCase)) { continue }
                if ($null -ne $entry) { throw "Duplicate retail asset in $($archive.Name): $member" }
                $entry = $candidate
            }
            if ($null -eq $entry) { continue }
            [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($destination)) | Out-Null
            [IO.Compression.ZipFileExtensions]::ExtractToFile($entry,$destination,$true)
            return
        } finally { $zip.Dispose() }
    }
    throw "Required retail asset missing: $member"
}
function Get-Sha256($path) {
    $sha = [Security.Cryptography.SHA256]::Create()
    $stream = [IO.File]::OpenRead($path)
    try { return [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','') }
    finally { $stream.Dispose(); $sha.Dispose() }
}
function Require-Output($relative) {
    $file = Get-Item -LiteralPath (Join-Path $game $relative)
    if (!$file.Length) { throw "Empty conversion output: $relative" }
}
function Invoke-Phase($name, [string[]]$lines) {
    Write-Host "JKX: $name"
    $cfg = Join-Path $game 'configs/setup.cfg'
    $marker = 'JKX_END_' + $name.Replace('-','_')
    [IO.File]::WriteAllLines($cfg, [string[]]($lines + "echo $marker" + 'quit'), $utf8)
    $log = Join-Path $game "logs/$name.log"
    if (Test-Path -LiteralPath $log) { [IO.File]::Delete($log) }
    & $client +set fs_game jkx +set fs_basepath $q4 +set fs_homepath $pending +set fs_savepath $pending +set fs_cachepath $pending +set fs_devpath $pending +set r_hiddenWindow 1 +set r_fullscreen 0 +set r_fullscreenDesktop 0 +set r_borderless 0 +set r_borderlessDefaultMigrated 1 +set r_renderApi gl +set r_mode -1 +set r_windowWidth 1280 +set r_windowHeight 720 +set win_noActivate 1 +set win_viewlog 0 +set s_volume 0 +set s_musicVolume 0 +set com_skipLogoVideos 1 +set com_skipModVideos 1 +set g_autoSkipCinematics 1 +set ui_autoJoin 0 +set logFile 2 +set logFileName "logs/$name.log" +exec configs/setup.cfg | Out-Null
    if ($LASTEXITCODE -ne 0 -or !(Test-Path -LiteralPath $log)) { throw "$name failed. See $log" }
    $text = [IO.File]::ReadAllText($log)
    if (!$text.Contains($marker) -or $text -match '(?im)^\s*(?:\^\d)*(?:FATAL(?: ERROR)?|ERROR):|\*{3,}\s+leaked|was not fully rebuilt') {
        throw "$name failed validation. See $log"
    }
    if ($name.EndsWith('-bake') -and !$text.Contains('bakeLightGrids: phase timings')) {
        throw "The light grid did not finish baking. See $log"
    }
}
function Publish-CampaignBatch($name, $outputs) {
    if ($name -eq 'disintegration') {
        $completion = 'jkxQ3Convert: Outcast campaign export complete disintegration'
        $allowed = '^(?:materials/jk2/disintegration\.mtr|effects/jk2/disruptor_death_smoke\.fx|textures/jk2/disruptor/(?:(?:alpha_smoke2|black_smoke2|burn)\.tga|whiteflare\.jpg))$'
    } elseif ($name -eq 'jk2-hud-holdables') {
        $completion = 'jkxQ3Convert: Outcast holdable export complete'
        $allowed = '^(?:materials/jk2/holdables\.mtr|strings/(?:english|french|german|british|italian|spanish)_jk2_holdables_datapad\.lang)$'
    } elseif ($name -eq 'jk2-arena-text') {
        $completion = 'jkxQ3Convert: exported jk2 arena text'
        # The recipe enumerates the complete Outcast font, icon, cue and label bank.
        $allowed = '^(?:textures/jk2/(?:hud|classic)/|sound/jk2/interface/|sound/jk2_|def/jk2mp_|materials/jk2/|strings/)'
    } else {
        $completion = 'jkxQ3Convert: movement media complete'
        $allowed = '^(?:(?:effects|sound|textures)/jk2/movement/[\w-]+\.\w+|materials/jk2_movement\.mtr|sound/jk2_movement\.sndshd)$'
    }
    $log = [IO.File]::ReadAllText("$game/logs/$name.log")
    $entries = [regex]::Matches($log, 'jkxQ3Convert: campaign output ([\w./-]+)')
    if (!$log.Contains($completion) -or !$entries.Count) {
        throw "Conversion failed. See $name.log."
    }
    foreach ($entry in $entries) {
        $key = $entry.Groups[1].Value
        if ($key -notmatch $allowed -or $key.Contains('..') -or
            ($name -eq 'jk2-arena-text' -and $key -cnotin $outputs)) {
            throw "Unexpected campaign output: $key"
        }
        Require-Output "q3campaign/$key"
        if (Test-Path -LiteralPath "$game/$key") { throw "Campaign output already exists: $key" }
    }
    foreach ($entry in $entries) {
        $key = $entry.Groups[1].Value
        $target = Join-Path $game $key
        [IO.Directory]::CreateDirectory([IO.Path]::GetDirectoryName($target)) | Out-Null
        Move-Item -LiteralPath "$game/q3campaign/$key" -Destination $target
    }
}
function Format-Command($words) {
    $tokens = foreach ($word in $words) {
        $value = ([string]$word).Replace('@retail@',$retail).Replace('@bsp@',[string]$bsp).Replace('\','/')
        if ($value -match '["\r\n]') { throw "Unsupported command argument: $value" }
        '"' + $value + '"'
    }
    return $tokens -join ' '
}
function Compile-Map($stem) {
    Invoke-Phase "$stem-compile" @("dmap savePath shadowOpt 1 maps/jk2/$stem")
    foreach ($suffix in 'proc','cm','aas32') { Require-Output "maps/jk2/$stem.$suffix" }
}
function Fit-Map($stem) {
    $fitted = "${stem}_fitted"
    $words = @('jkxQ3Convert','--namespace','jk2','surface-refresh',$bsp,$stem,$fitted,$retail,'trim-depth','8','64','trim-area-sides','trim-world-triangles','trim-static-models')
    if ($stem -eq 'kejim_post') { $words += 'refresh-movers' }
    Invoke-Phase "$stem-fit" @((Format-Command $words))
    Require-Output "maps/jk2/$fitted.map"
    [IO.File]::Copy("$maps/$fitted.map","$maps/$stem.map",$true)
    foreach ($suffix in 'map','script','entities.json') { [IO.File]::Delete("$maps/$fitted.$suffix") }
    if ($stem -ne 'pit') {
        $entities = Get-Content -Raw -LiteralPath "$maps/$stem.entities.json" | ConvertFrom-Json
        $fixtures = $entities.entities | Where-Object { ($_.pairs | Where-Object { $_[0] -eq 'model' -and $_[1] -in 'models/map_objects/cairn/light.md3','models/map_objects/cairn/floorlight.md3' }) } | Select-Object -First 1
        if ($fixtures) {
            Invoke-Phase "$stem-portals" @("dmap savePath noAAS noCM shadowOpt 1 maps/jk2/$stem")
            $output = "${stem}_fixtures"
            Invoke-Phase "$stem-fixtures" @((Format-Command @('jkxQ3Convert','--namespace','jk2','fixture-refresh',$bsp,$stem,$output,$retail,'--light-stem',$stem)))
            foreach ($pair in @(@("$maps/$output.map","$maps/$stem.map"),@("$game/materials/jk2/$($output)_fixtures.mtr","$game/materials/jk2/$($stem)_fixtures.mtr"))) {
                [IO.File]::Copy($pair[0],$pair[1],$true)
            }
            [IO.Directory]::CreateDirectory("$game/lights/jk2/$stem") | Out-Null
            Get-ChildItem -LiteralPath "$game/lights/jk2/$output" -File | ForEach-Object { [IO.File]::Copy($_.FullName,"$game/lights/jk2/$stem/$($_.Name)",$true) }
            [IO.File]::Delete("$game/materials/jk2/$($output)_fixtures.mtr")
            foreach ($suffix in 'map','script','entities.json') { [IO.File]::Delete("$maps/$output.$suffix") }
        }
    }
}
function Bake-Map($stem) {
    $proc = [IO.File]::ReadAllText("$maps/$stem.proc")
    $areas = if ($proc -match 'interAreaPortals\s*\{\s*/\* numAreas = \*/\s*(\d+)') { [int]$Matches[1] } else { 1 }
    $limit = [math]::Floor(8192/$areas)
    Invoke-Phase "$stem-bake" @('set com_skipLoadingContinue 1','set com_loadingContinueAutoAdvance 1','set r_useLightGrid 0','set r_lightGridPreload 0','set r_useLightPortalFlow 1','set r_surfaceLights 3','set r_untaggedLights 1','set r_subLights 1','set r_shadows 1','set r_useShadowMap 0',"devmap jk2/$stem",'wait 160','set g_stopTime 1',"bakeLightGrids force size64 samples64 blends1 bounce2 limit$limit grid (64 64 128)",'set g_stopTime 0')
    foreach ($suffix in 'lightgrid','lightgridpack') { Require-Output "maps/jk2/$stem.$suffix" }
}
if ($Setup) {
    if (Test-Path -LiteralPath $data) { throw "Content already exists at $data. Run Start-JKX.cmd." }
    $steam = (Get-ItemProperty 'HKCU:/Software/Valve/Steam' -ErrorAction SilentlyContinue).SteamPath
    $libraries = @()
    if ($steam) {
        $libraries += $steam
        $vdf = Join-Path $steam 'steamapps/libraryfolders.vdf'
        if (Test-Path -LiteralPath $vdf) {
            $libraries += [regex]::Matches([IO.File]::ReadAllText($vdf),'"path"\s+"([^"]+)"') | ForEach-Object { $_.Groups[1].Value.Replace('\\','\') }
        }
    }
    $q4 = Find-Game $Quake4 'Quake 4' $libraries
    $retail = Find-Game $Outcast 'Jedi Outcast' $libraries
    $archives = @(Get-OutcastArchives $retail)
    $plan = Get-Content -LiteralPath "$PSScriptRoot/conversion.json" -Raw | ConvertFrom-Json
    $grids = "$PSScriptRoot/jkx/jkx_grids.pk4"
    $prebaked = Test-Path -LiteralPath $grids -PathType Leaf
    if ($prebaked -and (Get-Sha256 $grids) -ne $plan.gridPackHash) {
        throw 'The lighting pack does not match this release. Extract the matching jkx_grids.pk4 or remove it to bake locally.'
    }
    [IO.Directory]::CreateDirectory($pending) | Out-Null
    $game = Join-Path $pending 'jkx'
    $maps = Join-Path $game 'maps/jk2'
    foreach ($sub in 'jkx/configs','jkx/logs','input') { [IO.Directory]::CreateDirectory("$pending/$sub") | Out-Null }
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    foreach ($phase in $plan.phases) {
        $incomplete = @($phase.outputs | Where-Object { !(Test-Path -LiteralPath "$game/$_" -PathType Leaf) })
        if ($incomplete.Count) {
            $lines = foreach ($cmd in $phase.commands) { Format-Command $cmd }
            Invoke-Phase $phase.name @($lines)
            if ($phase.name -in 'jk2-movement', 'jk2-arena-text', 'jk2-hud-holdables', 'disintegration') {
                Publish-CampaignBatch $phase.name $phase.outputs
            }
        }
        foreach ($path in $phase.outputs) { Require-Output $path }
    }
    foreach ($stem in $plan.maps.PSObject.Properties.Name) {
        $spec = $plan.maps.$stem
        if ($spec.source) {
            [IO.File]::Copy("$PSScriptRoot/$($spec.source)","$maps/$stem.map",$true)
        } else {
            $bsp = "$pending/input/$stem.bsp"
            Read-Member "maps/$stem.bsp" $bsp
            if ($spec.sha256 -and (Get-Sha256 $bsp) -ne $spec.sha256) {
                throw "Unexpected retail BSP for $stem"
            }
            $lines = foreach ($cmd in $spec.commands) { Format-Command $cmd }
            if (!(Test-Path -LiteralPath "$maps/$stem.scene-ok")) {
                Invoke-Phase "$stem-scene" @($lines)
                foreach ($suffix in 'map','entities.json','waypoints') { Require-Output "maps/jk2/$stem.$suffix" }
                if ($stem -ne 'pit') {
                    foreach ($suffix in 'script','sightgrid') { Require-Output "maps/jk2/$stem.$suffix" }
                }
                [IO.File]::WriteAllText("$maps/$stem.scene-ok",'')
            }
        }
        if ([IO.File]::ReadAllText("$maps/$stem.map").Contains('// source solid leaf ')) {
            throw "Unexpected reconstructed solid leaves in $stem. Check the converter and pending setup files."
        }
        if (!$spec.source -and $stem -ne 'pit' -and !(Test-Path -LiteralPath "$maps/$stem.fit-ok")) {
            Compile-Map $stem
            Fit-Map $stem
            [IO.File]::WriteAllText("$maps/$stem.fit-ok",'')
        }
        if (!$spec.source) { [IO.File]::Delete($bsp) }
        if ($prebaked -or !(Test-Path -LiteralPath "$maps/$stem.grid-ok")) {
            Compile-Map $stem
            if ($prebaked) {
                if ((Get-Sha256 "$maps/$stem.map") -ne $spec.gridMapHash) {
                    throw "The $stem map differs from the lighting pack. Remove jkx_grids.pk4 and run setup again to bake locally."
                }
                Write-Host "JKX: $stem uses jkx_grids.pk4"
            } else {
                Bake-Map $stem
            }
            if (!$prebaked) { [IO.File]::WriteAllText("$maps/$stem.grid-ok",'') }
        }
    }
    # The conversion profile uses a muted, hidden window. Keep those archived
    # cvars out of the game's search path when the player starts the release.
    foreach ($stem in $plan.maps.PSObject.Properties.Name) {
        foreach ($checkpoint in 'scene-ok','fit-ok','grid-ok') { [IO.File]::Delete("$maps/$stem.$checkpoint") }
    }
    [IO.File]::Delete("$game/openQ4Config.cfg")
    [IO.File]::Delete("$pending/baseoq4/openQ4Config.cfg")
    [IO.File]::Delete("$game/configs/setup.cfg")
    [IO.File]::WriteAllText("$pending/paths.json", (@{quake4=$q4;outcast=$retail} | ConvertTo-Json), $utf8)
    [IO.Directory]::Move($pending,$data)
    Write-Host 'Setup complete. Run Start-JKX.cmd.'
    exit 0
}
if (!(Test-Path -LiteralPath "$data/paths.json")) { throw 'Run Setup-JKX.cmd first.' }
$paths = Get-Content -Raw -LiteralPath "$data/paths.json" | ConvertFrom-Json
$q4 = Resolve-Game $paths.quake4 'Quake 4'
if (!$q4) { throw 'The configured Quake 4 installation is missing.' }
$player = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'JKX/player'
if ($SmokeTest) { $player = Join-Path $PSScriptRoot 'qualification' }
$argsList = @('+set','fs_game','jkx','+set','fs_basepath',$q4,'+set','fs_savepath',$player,'+set','fs_homepath',$player,'+set','fs_cachepath',$data,'+set','r_renderApi','gl','+set','r_fullscreen','0','+set','r_fullscreenDesktop','0','+set','r_borderless','1','+set','r_screen','0','+set','ui_autoJoin','0','+exec','controls.cfg','+exec','force_controls.cfg','+exec','lighting.cfg')
if ($SmokeTest) {
    if ($Map -eq 'menu') { throw 'Select a map for the gameplay check.' }
    $argsList += @('+set','developer','1','+set','r_windowWidth','1280','+set','r_windowHeight','720','+set','r_mode','-1','+set','r_hiddenWindow','1','+set','win_noActivate','1','+set','r_borderless','0','+set','s_volume','0','+set','s_musicVolume','0','+set','com_skipLogoVideos','1','+set','com_skipModVideos','1','+set','g_autoSkipCinematics','1','+set','com_skipLoadingContinue','1','+set','com_loadingContinueAutoAdvance','1','+set','logFile','2','+set','logFileName',"logs/verify-$Map.log",'+map',"jk2/$Map",'+wait','180','+screenshot',"screenshots/verify_$Map.png",'+echo','JKX_PLAYABLE','+quit')
    & $client @argsList | Out-Null
    $text = [IO.File]::ReadAllText("$player/jkx/logs/verify-$Map.log")
    if ((Test-Path -LiteralPath "$PSScriptRoot/jkx/jkx_grids.pk4") -and !$text.Contains("Loaded light-grid pack maps/jk2/$Map.lightgridpack")) {
        throw "Packaged light grid did not load for $Map"
    }
    if ($LASTEXITCODE -ne 0 -or !$text.Contains("Map: jk2/$Map") -or !$text.Contains('JKX_PLAYABLE') -or $text -notmatch 'SpawnPlayer|Spawning player|Spawned player|map spawned' -or $text -match '(?im)^(?:\^\d)*(?:FATAL(?: ERROR)?|ERROR):') { throw "Gameplay check failed: $Map" }
} else {
    if ($Map -ne 'menu') { $argsList += @('+map',"jk2/$Map") }
    & $client @argsList
}
