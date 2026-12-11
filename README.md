# TrafficCars 2.0.0

Makes all 17 stock traffic cars playable, with engine swaps, cockpit fixes,
FH2MODS plates and selected paint, livery and upgrade additions.
See [CHANGELOG.md](CHANGELOG.md) for the main changes, followed by car-specific
changes. The Brera high-detail interior is credited to **z760rs**.

## Install

1. Back up your save.
2. Use FH2 Mod Platform 2.8.0 or newer (API 3 or newer). With Extra Options,
   enable `EnableMediaOverrides=1`.
3. Replace the existing `fh2-mods\TrafficCars.dll` with the release DLL from
   `dist\TrafficCars.dll`. Do not load multiple TrafficCars builds together.
4. Restart the game. If newly added vinyl faces are missing, another full
   restart may be needed; see the known issues below.

The DLL embeds its resources; the donor archive is not needed at runtime.
All custom media goes through `Mount\mediaoverride`, not the stock car ZIPs.
The platform applies SQL to its database copy, not the original game database.
Avoid other mods that replace the same car scenes, body models or masks.

## FH2MP

FH2MP does not allow a modified game database. In online play, FH2MP suppresses
this mod's database changes.

## Build

Requires an x64 MSVC C++17 toolchain, Windows resource compiler and CMake 3.20+.
The platform headers are expected at `..\FH2-Mod-Platform-v2.8.0\include`.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

`TRAFFICCARS_V200_RELEASE` defaults to `ON` and selects the complete feature set
for both C++ and embedded resources. Output is `dist\TrafficCars.dll`, version
`2.0.0`. To build an older diagnostic/development configuration, explicitly set
`-DTRAFFICCARS_V200_RELEASE=OFF` before selecting its options.

## Known issues

- **Brera gauges:** backgrounds remain black. Preview.8's native gauge-shader
  test did not improve them; this is intentionally deferred. The adapted
  interior does not implement gauge/door animation; missing donor bones are
  held at rest. The confirmed cabin appearance, mirror paint and first-person
  mirror fix are retained.
- **Brera Novitec bumpers:** database choices exist, but the inspected stock
  archive has no corresponding bumper geometry. Selecting them does not add
  the missing body kits; restoring them needs suitable assets.
- **Remaining liveries:** masks are supplied only for the PG bus, truck box
  sides and Yaris. Other traffic cars, including the Brera, remain deferred.
- **Truck paint:** box-side vinyls work with custom normal paint, but were not
  visible with the tested manufacturer paint. Use a custom normal paint color.
  Yaris paint variants still need an in-game check.
- **Initial launch:** bus/truck vinyl faces previously appeared only on a second
  launch. Override timing is suspected but not proven; this release does not
  claim to resolve it.
- **Livery cameras:** bus/truck editor framing remains too close. The shared
  camera preset is not replaced because that can conflict with other mods.
- **Cockpit limitations:** original traffic interiors are low-detail. Some
  lower-LOD Punto driver geometry cannot be isolated cleanly; lower-LOD C32
  driver suppression can also remove interior detail.
- **Audio:** PG bus/truck and Transit use temporary Raptor sounds; Yaris uses
  Ford Ka sounds. Vehicle-specific banks are not supplied.
- **Extreme lowering:** PG race ride height permits very low settings;
  clipping and handling at the extremes are not guaranteed.
- **Final additions need visual testing:** the 16 non-Brera cars' new
  first-person wipers and the Yaris vinyl faces are structurally validated,
  but still need in-game checks, including rain, decal placement, save/reload
  and appearance outside the garage. Existing wiper animations are reused;
  this does not add new animation rigs.

## Credits

- **z760rs** - Brera Italia Independent high-detail interior used by this mod.
- FH2 Mod Platform and Extra Options - loading and media-override support.

Created by suderek. [Visit FH2mods](https://fh2mods.com/).

## Development history

The following records the earlier previews and experiments, not additional
installation steps or claims that every preview is part of the release.

The v2.0.0 development work preserves the traffic-car unlock and adds six engine swaps to cars in the
stock `TrafficCars` table: Veyron SS, Skyline F&F, LFA, Alfa Romeo 8C,
Ferrari Enzo and 2013 Mustang GT500. Existing swaps are preserved. The prices
for the Skyline (28,000), LFA (55,000) and 8C (27,500) swaps are provisional.
The stock Skyline F&F engine has no display name, so the mod supplies one.

The supplied Playground Games logo is embedded as small and large transparent
manufacturer textures. The platform writes those into `mediaoverride`; no
stock textures are replaced. The supplied SVG is kept in `assets\pg-logo.svg`.

The stock bus and box truck engines reference the existing 2012 Ford SVT
Raptor audio as a temporary placeholder. The engine IDs and physics data remain
unchanged. This reuses the game's original bank and events rather than renaming
a bank, and is intended to be replaced with proper truck and bus audio later.
The stock Yaris engine now reuses the Ford Ka audio, and the stock Transit
engine reuses the same Raptor audio as the PG vehicles. Their engine physics
and upgrade selections are unchanged; both donor banks already exist.

The previous preview's swaps, logos, and placeholder audio were reported
working in-game. The preview.2 bounds correction did not help, but the
subsequent estimated cinematic locators resolved the reported camera offset.
Update checks are disabled in this preview.
Earlier preview DLLs are retained in the named subdirectories under `dist`.

The platform applies SQL to its database copy in `Mount\mediaoverride`; it
does not modify the stock database. Restart the game after changing the mod.

## Testing the preview

### Tester database-fix build

`dist\dbfix-preview\TrafficCars.dll` is version `2.0.0-dbfix-preview`.
It includes the reserved-ID engine-swap fix, six swaps, traffic unlock,
placeholder PG engine audio and both PG logos. It excludes all experimental
camera bounds SQL, diagnostic hooks and diagnostic worker threads.
The probe source and existing probe builds are preserved for later work.

This variant is built with `TRAFFICCARS_DATABASE_FIX_ONLY` defined
(CMake option `-DTRAFFICCARS_DATABASE_FIX_ONLY=ON`).
Give the tester this DLL to replace their installed TrafficCars DLL; do not
load it alongside a different TrafficCars build.

### Estimated PG locator test

`dist\locators-preview\TrafficCars.dll` is version `2.0.0-locators-preview.1`.
It retains the database-fix features and supplies estimated bus and box truck
cinematic locators through the platform's `mediaoverride` layer, without
modifying the stock car archives. The front/rear bumper and lights, dashboard,
steering wheel and front wheel positions are approximations based on model
geometry and vehicle dimensions. It excludes the bounds SQL and camera probes.
Build this variant with CMake option `-DTRAFFICCARS_LOCATOR_TEST=ON`.

The user reported that these locators resolved the cinematic camera offset.
Replace rather than load alongside another TrafficCars DLL.

### Interior and license plate preview

`dist\interior-plates-preview\TrafficCars.dll` is version
`2.0.0-interior-plates-preview.1`. The user reported the seat-camera placement
seemed improved, but the interiors were invisible in driving view and both
plates still showed PGG2010.

`dist\interior-plates-preview2\TrafficCars.dll` is version
`2.0.0-interior-plates-preview.2`. It preserves the cinematic and estimated
seat locators. Each PG cabin and steering wheel scene record now includes the
cockpit render pass; their other scene settings are unchanged. The shared
plate atlas is copied to a unique texture GUID and path, with PGG2010 replaced
by FH2MODS; only the two PG plate models reference it. The original shared
texture is untouched. The extra damaged front-plate mesh and its shadow are
hidden on the bus, leaving the intact plate and all other LODs unchanged.
The artwork source is `assets\FH2MODS_TrafficLicensePlate.png`.

These are test changes, not yet confirmed in-game. Check both cockpit views,
the bus front plate, and both vehicles' plates after restarting. Build with
`-DTRAFFICCARS_LOCATOR_TEST=ON`. Another mod replacing either PG car's scene
or plate model can conflict.

The user confirmed preview.2's cockpit visibility and plates work.
`dist\cockpit-preview3\TrafficCars.dll` is `2.0.0-cockpit-preview.3`. It
uses separate cockpit-only cabin models without the embedded civilian drivers;
the original cabins remain in the exterior render pass. The user reports that
the driver visibility change worked. A scene override is not registered if
its corresponding cockpit model fails to register.

### Bus paint shader probe

`dist\livery-paint-probe1\TrafficCars.dll` is
`2.0.0-livery-paint-probe.1`. It retains the cockpit preview and changes only
the bus body's paint material reference to the standard playable-car paint.
The truck and other bus parts are unchanged. This tests material rendering
and paint behavior only; it does not add masks or enable the livery editor.
Build it with `-DTRAFFICCARS_LIVERY_PROBE=ON`. Check the bus body in the
garage and while driving, including solid-color paint and multiple views.
The user confirmed that solid paint works on the bus body. Replace this build
with the cockpit preview if the body renders incorrectly.

### PG upgrades preview

`dist\pg-upgrades-preview1\TrafficCars.dll` is
`2.0.0-pg-upgrades-preview.1`; build with
`-DTRAFFICCARS_UPGRADE_PREVIEW=ON`. It retains the bus paint probe and adds
street, sport and race tire and suspension upgrades to both PG vehicles.
Existing stock and rally parts remain. The stock suspension's shop level is
changed from 3 to 0 so a separate level-3 race upgrade can be offered; its ID
and physics are unchanged. New spring and damper rates scale the Hummer H1
upgrade ratios against each PG axle's stock values. Race ride height can be
adjusted down to 0.04, with maximum compression set to at most 0.01; handling,
wheel clearance and clipping at these extreme settings need in-game testing.

The bus also receives an optional 2012 Charger race wing, uniformly scaled 2x
and mounted at an estimated rear-roof position. Its geometry is supplied via
the bus's override path; its aero settings are the stock Charger wing's.
The user confirmed the suspension and tire upgrades work in preview.1, but
reported that selecting the wing made the tires disappear without showing
the wing.

`dist\pg-upgrades-preview2\TrafficCars.dll` is
`2.0.0-pg-upgrades-preview.2`. The donor wing meshes referenced the Charger's
trunk bone, which is absent from the bus skeleton. This build replaces the
wing model's skeleton with the bus skeleton, binds its meshes to the bus root,
and bakes the 2x scale and estimated placement into the geometry and bounds.
Whether this resolves the reported rendering issues requires an in-game test.
This scene uses rear-wing upgrade ID 414999. If another mod
already occupies that ID, the database transaction fails rather than replacing
its row. Back up the save before testing or removing the preview.

The user confirmed that preview.2 displayed the wing and retained the tires,
but the wing floated slightly above the roof.
Rebuilding with `TRAFFICCARS_UPGRADE_PREVIEW` alone produces
`2.0.0-pg-upgrades-preview.3` with the lowered wing and no livery masks.
`dist\bus-livery-preview1\TrafficCars.dll` is `2.0.0-bus-livery-preview.1`.
It lowers the wing by 0.06 game units (approximately 6 cm) and adjusts the
scene bounds accordingly. Build it with
`-DTRAFFICCARS_BUS_LIVERY_PREVIEW=ON`.

This build also tests five bus-specific livery masks and face settings. The
masks were rasterized from the bus paint mesh's fourth texture-coordinate
channel; windows and other non-paint geometry are excluded. The bus retains
the playable paint shader from the previous probe. This is an experiment:
editor availability, face alignment, decals, save/reload and visibility
outside the garage require in-game testing. The truck's box-side masks are
not included. If a mask or paint override fails, the mod does not register
the bus livery configuration. Replace this build with preview.2 to revert.
The user confirmed the lowered wing fits. Vinyl faces were initially absent,
but appeared on a later launch and the user confirmed that bus liveries work.
The reason for the initial absence is not known.
The `TRAFFICCARS_LIVERY_DIAGNOSTICS` build retains these assets and adds
signature-checked, read-only, sample-limited hooks for livery XML requests,
document availability and the six parsed face validity values. The probes
require platform API 7 and log installation failures rather than patching
unexpected game code. Compare the bus with a normal playable car in the design
editor and retain `fh2-mods\platform.log`.

### PG truck livery preview

`dist\pg-livery-preview1\TrafficCars.dll` is `2.0.0-pg-livery-preview.1`.
Build it with `-DTRAFFICCARS_TRUCK_LIVERY_PREVIEW=ON`. It retains the confirmed
bus masks and lowered wing without the livery diagnostic hooks. It adds
experimental left and right box-side masks and playable paint to the PG truck.
The cab is excluded from the masks, although the paint material change affects
the entire truck body. If the paint or a mask override fails, the truck mask
configuration is not registered; bus registration remains independent.

Back up the save, replace the existing TrafficCars DLL, and restart the game.
Test decals on both box sides, their alignment and possible bleed onto the cab
or other surfaces, solid paint on the whole truck, saving and reloading the
livery, and appearance outside the garage. Also check that bus vinyls and its
wing remain correct. Check `fh2-mods\platform.log` for override failures.

The user subsequently confirmed that truck vinyls are visible with a custom
normal paint color, but not with the tested manufacturer color. This
limitation is acceptable for now. Bus vinyls also worked in the same launch.
The truck faces were initially unavailable until the second launch; the
first-launch log shows media volume initialization before TrafficCars finished
registering its files, but the cause has not been confirmed. Save/reload and
other paint colors remain unverified.

The design editor's UI camera presets include per-car ordinal entries, but the
active camera preset file is already replaced by Underglow and the platform
allows one owner per file. This preview does not replace that shared file or
adjust the livery camera; a compatible per-car solution needs further testing.

### Remaining traffic cars: plates and cockpits preview

`dist\traffic-cockpits-preview1\TrafficCars.dll` is
`2.0.0-traffic-cockpits-preview.1`; build with
`-DTRAFFICCARS_TRAFFIC_COCKPITS_PREVIEW=ON`. It retains the PG truck preview
and supplies isolated FH2MODS plate assets for the other 15 traffic cars.
Four cars use an isolated US-style material and texture path; the artwork
currently reuses the European atlas and needs an in-game fit check.

The other 15 cars' existing seat-camera locators are retained. Their cabin and
steering wheel are enabled for cockpit rendering; where the driver is embedded
in the cabin, a separate cockpit-only model is used. Exterior cabin models are
unchanged. The Punto combines the driver and interior in some lower LODs, so
driver suppression there is incomplete; the C32's lower LOD may lose some
interior detail. None of these changes has been verified in game.

Back up the save, replace the previous DLL rather than loading both, and restart.
Check front and rear plates, cockpit placement, interiors and driver visibility
on each car, including the Punto and C32 at different camera/LOD settings.
Check the PG vehicles and `fh2-mods\platform.log` for regressions and errors.
This preview does not add livery masks for the other 15 cars.

The user confirmed that preview.1 worked.
`dist\traffic-cockpits-preview2\TrafficCars.dll` is
`2.0.0-traffic-cockpits-preview.2`, using the same build option. It adds the
Yaris/Transit audio substitutions described above and two Brera experiments:

- The mirror paint meshes use playable-car paint with the required additional
  vertex inputs. Original mirror positions, normals, triangles, lower-LOD
  geometry and nonpaint material are retained. Check both stock and custom
  body colors in game; the fixed green caps should now follow the body paint.
- The supplied Brera Italia Independent archive's 20 high-detail interior
  scene models and their dependencies are isolated under `ALF_BRERATCX_09`.
  Their skeleton bindings are adapted to the traffic Brera, including its
  steering-wheel bone. They are restricted to LODS/LOD0. The previous cabin,
  cockpit and steering wheel continue to supply LOD1 and below, with their
  previous driver suppression. Missing door/gauge animation bones are baked
  at their donor rest pose, so this does not add animated gauges or doors.

The donor archive is a local, user-supplied asset source; it is not required
at runtime. Stock archives and the donor archive are not modified. If an
embedded donor dependency fails to register, the mod logs the failure and
retains the previous Brera cockpit scene instead.

Offline checks cover stock/tester SQL, 56 registration/failure cases,
independent model loading, dependency paths, mirror geometry preservation,
and bone-space geometry for 114 high-detail interior meshes. In-game sound,
paint appearance, cabin fit, steering, and LOD transitions still need testing.
The preceding preview is preserved in `dist\traffic-cockpits-preview1`.

The user reported that preview.2 made the mirrors black and rendered both
interiors together. Its scene-only LOD restriction was therefore insufficient.

`dist\traffic-cockpits-preview3\TrafficCars.dll` is
`2.0.0-traffic-cockpits-preview.3`, built with the same option. The Brera mirror
scene now binds `CarPaint` to slot 1, matching its body, hood and bumpers,
instead of the stock mirror's slot 0. The original mirror model and shader
are restored byte-for-byte; the previous playable-paint experiment is removed.
The mirror binding is also corrected in the fallback scene.

The donor cabin and steering meshes now replace the highest-detail meshes
inside three combined models (exterior cabin, driverless cockpit and steering
wheel), rather than being additional independent scene models. Original
highest-detail meshes are disabled at mesh level. Lower-LOD mesh records are
preserved byte-for-byte, and scene draw groups and LOD settings are retained.
The donor is translated approximately 6.54 cm upward and 9.20 cm forward,
measured from the difference between the two steering-wheel bone origins.
Door/gauge animation limitations remain as described above.

Validation checks every imported mesh's indexed geometry and binding, exclusive
highest-detail selection, lower-LOD preservation, unchanged scene data outside
the three paths and mirror binding, independent model loading, dependency
closure, and 39 registration/failure cases. Audio/swap SQL is byte-identical to
preview.2. Mirror color, cabin/body alignment, steering and actual LOD
transitions still need an in-game check; offline checks do not establish those.

The user confirmed that preview.3 fixed the mirrors, cabin overlap and
alignment, but the imported cabin lacked its expected colors and gauge
graphics. `dist\traffic-cockpits-preview4\TrafficCars.dll` is
`2.0.0-traffic-cockpits-preview.4`. It retains that geometry and scene unchanged.
The supplied donor has stale embedded texture path hashes; the earlier import
also changed paths without reliably updating those hashes. Preview.4 recomputes
every imported texture binding's lowercase-path CRC32 and rebuilds donor model
texture-reference metadata from the actual material/texture dependency graph.
This includes gauge and needle materials, without adding gauge animation.
The focused binding regression test fails on preview.3 assets and passes on
preview.4. Cabin colors, gauge faces and needle visibility still require
in-game confirmation.

Preview.4 still rendered the cabin too dark and did not display the gauges
correctly. `dist\traffic-cockpits-preview5\TrafficCars.dll` is
`2.0.0-traffic-cockpits-preview.5`. The combined models previously contained
many donor materials while their scene records still declared only the stock
materials. Donor material names also collided across the formerly separate
models. Preview.5 gives each imported material a unique name and declares all
94 exterior-cabin, 91 cockpit and 18 wheel materials in the scene, preserving
their donor flags, including interior-glass flags. The cockpit excludes the
four meshes whose donor scene records do not enable cockpit drawing, including
the gauge-cover glass. The exterior retains them.

Checks cover exact scene/model material-name agreement, distinct material
names, original material parameters, donor visibility selection, all indexed
geometry and unchanged lower-LOD mesh records. The scene round-trip changes
only material declarations; confirmed alignment and mirror changes are retained.
The donor diffuse atlas contains the Brera gauge artwork, but actual lighting,
gauge appearance and needle visibility still require an in-game check.

Preview.5 still looked wrong. The user confirmed that the supplied donor
renders its interior colors and gauges correctly on its own.
`dist\traffic-cockpits-preview6\TrafficCars.dll` is
`2.0.0-traffic-cockpits-preview.6`. It removes the experimental combined-model
approach and registers the donor's 20 separate high-detail models. Their
original material names, layouts, assembly names, draw groups and material
flags are retained. The scene records round-trip byte-for-byte against the
donor outside isolated paths, new GUIDs and highest-detail LOD selection.
The existing aligned geometry and corrected texture hashes are reused.

The three old cabin/wheel resources now differ from their originals only by
disabled highest-detail mesh flags. All lower-LOD records, model headers,
materials, buffers and existing target scene settings remain unchanged.
This keeps mesh-level overlap prevention rather than relying solely on the
scene-only restriction that failed in preview.2.

Validation covers all 151 donor highest-detail meshes' aligned positions and
original UVs, native material/layout preservation, 24 independently parsed
models, texture bindings, unchanged lower LODs, and registration/failure
isolation. This is a structural replacement, not a proven lighting fix:
in-game cabin shading, gauges, overlap and LOD transitions still need testing.
Gauge animation is still not added. The preceding preview remains preserved.

The user confirmed preview.6's main interior renders correctly. Gauge faces
remained black and the exterior mirrors were absent in first-person.
`dist\traffic-cockpits-preview7\TrafficCars.dll` is
`2.0.0-traffic-cockpits-preview.7`. The imported gauge and illuminated-symbol
materials referenced custom donor shaders that were missing from the earlier
dependency scan. This build isolates those shader paths and embeds both shader
descriptors plus their 128 PC/Durango compiled variants. Scenario references
are isolated too; compiled shader bytecode is unchanged. The native models,
alignment, artwork, texture bindings and lower LODs are retained.

Both the HD and fallback scenes now enable the cockpit draw bit for the
original mirror assembly (draw groups 5 to 7), retaining paint slot 1. Scene
round-trip checks prove all other bytes are unchanged. Dependency regression
checks cover both material links, every shader variant and scenario reference;
registration tests include failure of each added resource. The gauge faces
and mirror visibility still require an in-game first-person check after restart.
Preview.6 remains preserved for rollback.

The user confirmed preview.7 fixed first-person mirrors, but gauge backgrounds
remained black. Its runtime log confirms the custom shaders were installed.
The imported gauge diffuse atlas contains the correct artwork and is fully
opaque. `dist\traffic-cockpits-preview8\TrafficCars.dll` is
`2.0.0-traffic-cockpits-preview.8`, a targeted material-compatibility test:
the private gauge material uses FH2's stock `gauges_diffemissivelerp` shader
declaration instead of the donor's custom shader. Its original parameters,
diffuse/emissive texture overrides and texture hashes are retained. The model
resources, textures and both mirror scenes are byte-identical to preview.7.
This tests the native gauge rendering path; it is not an established root-cause
fix. Check gauge artwork in daylight and with headlights enabled after restart.
Preview.7 remains preserved, including its confirmed mirror fix.

### Brera Novitec bumpers

The stock Brera database lists Novitec front and rear bumper choices requiring
graphics, but the inspected stock car archive and scene contain only stock
front and rear bumper models and no Novitec model bindings. The choices cannot
be restored from those assets alone; suitable geometry and scene bindings would
need to be supplied. A separate local Brera project contains an unverified
custom front model, but its identity and suitability are not established.

Back up the game save first. Replace the installed v1.0.0 DLL with
`dist\fix-preview\TrafficCars.dll` (do not load multiple versions), restart the game,
and check both PG manufacturer logos, the stock bus and truck sounds, and the
six engine swaps. Check `fh2-mods\platform.log` for errors. Removing the preview
removes its database changes, so restore the backup if a save using the new
swaps does not work without it.

## Camera test build (preview.2)

`dist\camera-preview\TrafficCars.dll` includes a targeted bounds correction for
the PG bus and box truck. The stock bus database bounds describe a smaller car;
the truck's are zero. This build sets their six pristine bounding-box fields
from the `CarBody` bounds in their original `.carbin` scenes. It leaves their
handling, dimension fields, driving-camera overrides, and all other cars alone.
These bounds also participate in the game's car geometry handling; test camera
collision as well as framing.

The user's platform log confirms that preview.2 applied its database changes,
but the PG bus camera was still displaced. This is not a verified camera fix.
Both cars also have empty `Locators.xml` files, and their livery faces are
disabled. Test garage wide/detail shots, event start/finish, and the design
editor separately, on both cars. Replace the previous preview DLL rather than
loading both. Keep the previous `dist\preview` build for comparison.

## Swap fix and camera diagnostics (preview.3)

`dist\fix-preview\TrafficCars.dll` fixes the reproduced
`UNIQUE constraint failed: List_UpgradeEngine.Id` error on the tester's
`platform-db-base.slt`. That database has empty reserved rows at bus IDs
414001–414006, with no `Ordinal` or `Level`. Allocation now considers every
occupied ID in each car's 1000-ID block as well as existing upgrade levels.
Reserved rows and existing upgrades are preserved, not ignored or replaced.
The bus's new swaps therefore use IDs 414007–414012 on that database; stock
databases still use 414001–414006. Gaps caused by reservations are intentional.
Tests on both databases confirm all six donors for all 17 traffic cars,
preservation of existing upgrades, and repeat execution without duplicates.

This build retains preview.2's bounds corrections for comparison, but adds no
new camera correction. It logs the PG car camera's actual physics bounds,
framing offset, input and converted position without changing the result.
The hook waits for patched game code and checks its signature; installation
failures are logged and do not prevent the database features from registering.
Output is limited to 32 samples per PG vehicle and at most one per second.

After restarting with this DLL, visit the bus/truck garage and design editor,
then trigger event start/finish cameras. Keep that launch's `platform.log`,
especially `Camera diagnostics enabled` and `camera diagnostic car=414` or
`car=1674` lines. These measurements are needed to distinguish incorrect
runtime bounds from an incorrect target offset; the database bounds alone
were insufficient.

## Expanded camera probe (preview.4)

`dist\probe-preview\TrafficCars.dll` retains the swap fix and existing bounds
changes. Preview.3 installed its hook successfully but produced no PG samples
while the garage cinematic ran, so this build no longer relies on that filter:

- Logs the first eight car-camera conversions regardless of the reported ID.
- Probes garage shot selection and UI preset conversion (up to 32 each).
- Probes the animated cinematic camera's relative position, anchor basis and
  resulting world position (up to 32, at most one per second).
- Logs cumulative call counts every ten seconds for the first minute, including
  zero counts, to distinguish an inactive path from a filtered target.

All instruction probes run after their respective function prologs, check
the stock executable signatures, and use the platform's shared hook mechanism.
They observe registers and camera data without changing them. Each hook failure
is logged independently; unavailable probes do not block the others.

Restart with only this TrafficCars DLL installed, reproduce the PG bus/truck
garage issue and IdleCamera sequence, and retain that launch's `platform.log`.
Look for `Camera probes enabled`, `camera probe garage`, `camera probe UI preset`,
`camera probe cinematic`, and `camera probe counters`. This remains a diagnostic
build, not a new camera fix.

## Launcher-safe probe startup (preview.5)

Preview.4's test launch stayed in Azimuth for about six minutes. TrafficCars
and IdleCamera both timed out before the game was mapped, so no TrafficCars
probe hooks were installed; that run does not establish a hook conflict.
Preview.5 waits without a timeout for game mapping, then starts the 30-second patched-code readiness
timeout. Probe behavior and database changes are otherwise unchanged.

IdleCamera is not modified by this build and still has its own startup timeout.
For an IdleCamera comparison, press Play promptly after starting Azimuth.

## Cinematic locator probe (preview.6)

Preview.5 installed all four probes, but their unfiltered counts remained zero
during IdleCamera's 12-shot garage sequence. IdleCamera's source shows this
sequence uses the separate native `Cinematics` scene system and retargets the
stock garage's `car:ui1:` spaces to `car:player1:`, rather than using the
UI/driving-camera implementations probed previously.

Preview.6 adds a read-only hook to the
native cinematic locator's space-transform resolver. It logs its actual `Space`
binding, local position, resolved origin and basis (up to 64 samples, at most
one per second), plus its total call count. It preserves the native matrix
pointer and any requested double-precision output position. Look for
`camera probe cinematic-space` and `cinematic-space=` in the next test log.
The other probes remain for comparison. This is still a diagnostic build,
not a camera correction.

## Final cinematic transforms (preview.7)

The preview.6 hook ran thousands of times during the garage cinematic, but
its once-per-second samples were all empty-space identity locators. This
does not establish that the car-space binding failed.

Preview.7 also observes the final cinematic object and camera transform
methods. It samples only `car:` spaces, with separate rate limits for
root/non-root and camera/object samples, recording local and world positions.
Counters distinguish no calls from no matching car bindings. It does not
alter the transform and still retains the previous experimental bounds SQL.
Compare bus and a normal car in the garage and IdleCamera; use the log
timestamps and `camera probe final` lines to distinguish the runs.

## Livery-mask feasibility

Both PG archives have `LiveryMasks\Masks.xml`, but every face is `valid="false"`
and none has the front/back/left/right/top mask textures. Turning on `HasLivery`
or copying another car's masks is not sufficient; the truck already has that
database flag enabled.

Adding support is feasible, but is an asset-authoring task:

- Inspect each paintable body's UV mapping and material shader support. Some
  PG body vertex layouts already contain texture-coordinate channels 0–3,
  like the Transit livery mesh; that alone does not prove usable livery UVs.
  PG body paint references the `traffic_vehicle_paint` shader, while a
  playable-car paint material references `carpaint_standard`. The stock PC
  playable-paint pixel shader exposes `LiveryTexture` and `LiverySwitchBool`;
  the corresponding traffic shader does not. The PC vertex shader's required
  mesh semantics are present on every PG body paint LOD. The bus paint probe
  renders and accepts solid paint and vinyls in-game.
- The bus preview supplies five model-specific mask textures and matching
  projection extents. The truck preview adds left and right cargo-box masks;
  their projection and appearance still require in-game validation. Stock
  examples use 1024x1024 BC4 textures with Xbox tile mode 14.
- If the existing paint meshes/materials cannot accept vinyl layers, add or
  adapt livery geometry, UVs, and materials, then reference them in the carbin.
- Verify projection, mirrored sides, window exclusion, paint, and save/reload.
  The bus database livery flags remain unchanged in the experiment; stock
  playable cars can have `HasLivery=0`.

The mod can supply the resulting files through `set_file` in the override
layer, without replacing stock archives. The likely difficulty is moderate if
the current paint meshes already support vinyls, high if mesh/UV/shader changes
are required. The experiment is not included in the camera test build.
