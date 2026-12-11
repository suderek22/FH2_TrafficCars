<img width="1919" height="1068" alt="trafficcar" src="https://github.com/user-attachments/assets/9ac83338-d1d8-4844-b01f-62cd1c8e02c0" />


# TrafficCars v2.0.0




A mod for Forza Horizon 2 (Azimuth 1.0.0.64) that empties the game database's `TrafficCars` table, so traffic cars are no longer treated as a separate and can be bought from autoshow.

The original database is not touched. The game reads the database once at startup, so restart the game after installing or removing the mod.

FH2MP do not allow for modified gamedbRC to be used- in online this mod's changes are automatically surpressed by FH2MP.

## Requirements

- [FH2 Mod Platform](https://github.com/Trinculo54/FH2-Mod-Platform) v2.8.0 or newer.

## Installation

Copy `TrafficCars.dll` from the `fh2-mods` folder of this package into your `fh2-mods` folder and start the game. `platform.log` should show `[TrafficCars] Registered`.

## Uninstall

Delete `TrafficCars.dll` from `fh2-mods` and restart the game; the platform restores the original database.

## What's new in 2.0.0

<img width="480" height="270" alt="Zrzut ekranu 2026-12-10 195315" src="https://github.com/user-attachments/assets/161da13d-9393-4e95-aa6b-97f79611141b" />

### General changes

- Six engine swaps for all 17 traffic cars: Bugatti Veyron Super Sport, Skyline F&F, Lexus LFA, Alfa Romeo 8C V8, Ferrari Enzo and Ford Mustang GT500. Existing upgrades and reserved IDs are preserved.
- FH2MODS license plates across the traffic-car lineup.
- Corrected first-person views, visible cabins and steering wheels, with obstructing civilian drivers suppressed where possible.
- Cockpit-only wipers for all traffic cars except the Brera, which uses its custom interior.
- Selected cars gain playable paint and vinyl masks. Stock game archives remain untouched.

### Car-specific changes

- **PG bus:** placeholder Ford SVT Raptor engine audio, Playground Games manufacturer logo, corrected cinematic/cockpit locators, additional street/sport/race tires and suspension, an enlarged Dodge Charger rear wing, and front/rear/top/left/right vinyl masks.
- **PG truck:** placeholder Raptor audio, PG logo, corrected cinematic/cockpit locators, additional street/sport/race tires and suspension, and left/right box-side vinyl masks.
- **Toyota Yaris:** Ford Ka engine audio and five vinyl faces, with a consistent paint layout across all six LODs.
- **Ford Transit:** placeholder Raptor engine audio.
- **Alfa Romeo Brera:** corrected mirror paint and first-person mirror visibility, plus the high-detail Italia Independent interior by **z760rs** for LODS/LOD0. Lower-detail interiors remain unchanged.

See the [changelog](CHANGELOG.md) for the full release details.

### Known issues

- Brera gauge backgrounds remain black, and the custom interior lacks gauge/door animations. Novitec bumper choices have no corresponding stock geometry.
- Vinyl masks are currently limited to the PG bus, truck box sides and Yaris. Vinyls require custom normal paint.
- Bus/truck vinyl faces may appear only after a second launch; their livery-editor cameras remain too close.
- Traffic interiors retain their original low detail; some lower-LOD Punto/C32 driver-suppression limitations remain.
- Replacement engine audio uses shared/placeholder sounds rather than vehicle-specific banks.
- Extreme PG suspension lowering can cause clipping or handling issues.

## Updates

The platform checks https://github.com/suderek22/FH2_TrafficCars for new releases.

Created by suderek. [Visit FH2mods](https://fh2mods.com/)
