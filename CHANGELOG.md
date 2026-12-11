# Changelog

## 2.0.0

### Main changes

- Retains the traffic-car unlock for all 17 stock traffic cars.
- Adds six engine swaps to every traffic car: Bugatti Veyron Super Sport,
  Skyline F&F, Lexus LFA, Alfa Romeo 8C V8, Ferrari Enzo and Ford Mustang GT500.
  Existing upgrades and reserved upgrade IDs are preserved.
- Replaces traffic license-plate artwork with isolated FH2MODS plates.
- Enables first-person cabins and steering wheels, suppressing the embedded
  civilian drivers where they would obstruct the view.
- Adds isolated cockpit-only wiper geometry for all
  traffic cars except the Brera, which retains its custom interior.
- Adds paint/livery support to selected cars, as detailed below.
- Uses the FH2 Mod Platform's media overrides and database copy; stock game
  archives are not edited. Diagnostic camera/livery hooks are not in the release.

### Car-specific changes

#### Playground Games bus

- Adds placeholder Ford SVT Raptor engine audio and the Playground Games
  manufacturer logo.
- Corrects estimated cinematic and driver-seat locators.
- Adds a visible, driverless first-person cabin and wipers.
- Adds street, sport and race tire/suspension choices alongside the existing
  stock/rally parts, with substantially lower adjustable race ride height.
- Adds the 2012 Dodge Charger SRT8 race rear wing, enlarged 2x and fitted to
  the rear roof.
- Enables front, rear, top, left and right vinyl faces and playable body paint.
- Adds FH2MODS plates and hides the extra damaged front-plate mesh.

#### Playground Games box truck

- Adds the same placeholder Raptor audio and PG manufacturer logo.
- Corrects estimated cinematic and driver-seat locators.
- Adds a visible, driverless first-person cabin and wipers.
- Adds street, sport and race tire/suspension choices alongside stock/rally
  parts, including very low adjustable race suspension.
- Adds left/right box-side vinyl masks and playable body paint.
- Adds FH2MODS plates.

#### Toyota Yaris S

- Reuses Ford Ka engine audio for the otherwise silent stock engine.
- Adds five vinyl faces: front, rear, top, left and right.
- Supplies playable paint and a consistent livery UV layout across all six
  LODs of the body, bumpers, hood, side skirts and hatch. Non-livery vertex
  attributes, geometry and skeleton bindings are retained. Mirrors are not
  included in the vinyl masks.
- Adds FH2MODS plates, cockpit visibility and wipers.

#### Ford Transit

- Reuses the same Raptor audio as the PG vehicles for the silent stock engine.
- Adds FH2MODS plates, cockpit visibility and wipers.

#### Alfa Romeo Brera

- Fixes permanently green mirror caps through the scene paint binding.
- Enables the side mirrors in first-person.
- Adapts the high-detail Brera Italia Independent interior by **z760rs** for
  LODS/LOD0. Existing lower-detail interiors remain in use at lower LODs.
- Retains the aligned cabin, native donor material/model structure and corrected
  texture bindings, without the original highest-detail cabin overlapping it.
- Adds FH2MODS plates. Gauge-background issues remain unresolved.

#### Other traffic cars

Alfa Romeo 155, Audi S4, Fiat Punto Evo, Ford Fiesta, Ford Ka, Kia cee'd,
Mercedes-Benz A200 Turbo, Mercedes-Benz C32 AMG, Subaru Legacy B4 GT,
Volkswagen Bora VR6, Volkswagen Fox and Volkswagen Golf GTI VR6 receive the
shared swaps/plates/cockpit changes, plus cockpit-only wipers.

### Known issues and deferred work

See [Known issues](README.md#known-issues) for the release limitations, including
Brera gauges, unavailable Novitec bumper geometry, remaining livery masks,
truck manufacturer-paint limitations and first-launch override behavior.

### Credits

- **z760rs** - Brera Italia Independent high-detail interior.
- FH2 Mod Platform and Extra Options - mod loading and media overrides.
