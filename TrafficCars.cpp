// TrafficCars - lets traffic cars be used like any other car by emptying the
// game database's TrafficCars table (through the FH2 Mod Platform's add_sql).
#include "TrafficCarsBuild.h"
#include "fh2mod.h"
#include "resource.h"
#include <windows.h>
#include <atomic>
#include <cstdio>
#include <cstring>

namespace {
#if defined(TRAFFICCARS_LOCATOR_TEST) && !defined(TRAFFICCARS_DATABASE_FIX_ONLY)
#error TRAFFICCARS_LOCATOR_TEST requires TRAFFICCARS_DATABASE_FIX_ONLY
#endif
#if defined(TRAFFICCARS_LIVERY_PROBE) && !defined(TRAFFICCARS_LOCATOR_TEST)
#error TRAFFICCARS_LIVERY_PROBE requires TRAFFICCARS_LOCATOR_TEST
#endif
#if defined(TRAFFICCARS_UPGRADE_PREVIEW) && !defined(TRAFFICCARS_LIVERY_PROBE)
#error TRAFFICCARS_UPGRADE_PREVIEW requires TRAFFICCARS_LIVERY_PROBE
#endif
#if defined(TRAFFICCARS_BUS_LIVERY_PREVIEW) && !defined(TRAFFICCARS_UPGRADE_PREVIEW)
#error TRAFFICCARS_BUS_LIVERY_PREVIEW requires TRAFFICCARS_UPGRADE_PREVIEW
#endif
#if defined(TRAFFICCARS_LIVERY_DIAGNOSTICS) && !defined(TRAFFICCARS_BUS_LIVERY_PREVIEW)
#error TRAFFICCARS_LIVERY_DIAGNOSTICS requires TRAFFICCARS_BUS_LIVERY_PREVIEW
#endif
#if defined(TRAFFICCARS_TRUCK_LIVERY_PREVIEW) && !defined(TRAFFICCARS_BUS_LIVERY_PREVIEW)
#error TRAFFICCARS_TRUCK_LIVERY_PREVIEW requires TRAFFICCARS_BUS_LIVERY_PREVIEW
#endif
#if defined(TRAFFICCARS_TRAFFIC_PLATES_PREVIEW) && !defined(TRAFFICCARS_TRUCK_LIVERY_PREVIEW)
#error TRAFFICCARS_TRAFFIC_PLATES_PREVIEW requires TRAFFICCARS_TRUCK_LIVERY_PREVIEW
#endif
#if defined(TRAFFICCARS_TRAFFIC_COCKPITS_PREVIEW) && !defined(TRAFFICCARS_TRAFFIC_PLATES_PREVIEW)
#error TRAFFICCARS_TRAFFIC_COCKPITS_PREVIEW requires TRAFFICCARS_TRAFFIC_PLATES_PREVIEW
#endif
#if defined(TRAFFICCARS_V200_RELEASE) && defined(TRAFFICCARS_LIVERY_DIAGNOSTICS)
#error Release builds must not enable livery diagnostics
#endif
#ifdef TRAFFICCARS_V200_RELEASE
constexpr char kVersion[] = "2.0.0";
#elif defined(TRAFFICCARS_LIVERY_DIAGNOSTICS)
constexpr char kVersion[] = "2.0.0-bus-livery-diagnostics.1";
#elif defined(TRAFFICCARS_TRAFFIC_COCKPITS_PREVIEW)
constexpr char kVersion[] = "2.0.0-traffic-cockpits-preview.9";
#elif defined(TRAFFICCARS_TRAFFIC_PLATES_PREVIEW)
constexpr char kVersion[] = "2.0.0-traffic-plates-preview.1";
#elif defined(TRAFFICCARS_TRUCK_LIVERY_PREVIEW)
constexpr char kVersion[] = "2.0.0-pg-livery-preview.1";
#elif defined(TRAFFICCARS_BUS_LIVERY_PREVIEW)
constexpr char kVersion[] = "2.0.0-bus-livery-preview.1";
#elif defined(TRAFFICCARS_UPGRADE_PREVIEW)
constexpr char kVersion[] = "2.0.0-pg-upgrades-preview.3";
#elif defined(TRAFFICCARS_LIVERY_PROBE)
constexpr char kVersion[] = "2.0.0-livery-paint-probe.1";
#elif defined(TRAFFICCARS_LOCATOR_TEST)
constexpr char kVersion[] = "2.0.0-cockpit-preview.3";
#elif defined(TRAFFICCARS_DATABASE_FIX_ONLY)
constexpr char kVersion[] = "2.0.0-dbfix-preview";
#else
constexpr char kVersion[] = "2.0.0-preview.7";
#endif
// Stock front-engine swaps use a 0.3 mass-distribution factor; CurbWeight is in 100 kg units.
// Empty/reserved upgrade rows still occupy IDs, even without an Ordinal or Level.
constexpr char kTrafficSql[] = R"sql(
WITH donors(sequence, engine_id, price) AS (
    SELECT 1, 788, 540000 UNION ALL
    SELECT 2, 2514, 28000 UNION ALL
    SELECT 3, 720, 55000 UNION ALL
    SELECT 4, 474, 27500 UNION ALL
    SELECT 5, 87, 55000 UNION ALL
    SELECT 6, 1115, 27500
),
candidates AS (
    SELECT car.Id AS car_id, car.MakeID AS make_id, car.CurbWeight AS curb_weight,
           donors.sequence, donors.engine_id, donors.price,
           donor.[EngineMass-kg] - stock.[EngineMass-kg] AS mass_diff,
           MAX(COALESCE((SELECT MAX(Level) FROM List_UpgradeEngine
                         WHERE Ordinal = car.Id), 0),
               COALESCE((SELECT MAX(Id - car.Id * 1000) FROM List_UpgradeEngine
                         WHERE Id BETWEEN car.Id * 1000 AND car.Id * 1000 + 999), 0))
               AS max_level
    FROM TrafficCars traffic
    JOIN Data_Car car ON car.Id = traffic.CarId
    JOIN List_UpgradeEngine stock_upgrade
      ON stock_upgrade.Ordinal = car.Id AND stock_upgrade.IsStock = 1
    JOIN Data_Engine stock ON stock.EngineID = stock_upgrade.EngineID
    CROSS JOIN donors
    JOIN Data_Engine donor ON donor.EngineID = donors.engine_id
    WHERE NOT EXISTS (
        SELECT 1 FROM List_UpgradeEngine existing
        WHERE existing.Ordinal = car.Id AND existing.EngineID = donors.engine_id
    )
),
numbered AS (
    SELECT c.*,
           c.max_level + (SELECT COUNT(*) FROM candidates previous
                          WHERE previous.car_id = c.car_id
                            AND previous.sequence <= c.sequence) AS new_level
    FROM candidates c
)
INSERT INTO List_UpgradeEngine
    (Id, Ordinal, Level, EngineID, IsStock, ManufacturerID, Price,
     MassDiff, WeightDistDiff, DragScale, WindInstabilityScale)
SELECT car_id * 1000 + new_level, car_id, new_level, engine_id, 0, make_id, price,
       mass_diff, mass_diff * 0.3 / (curb_weight * 100.0), 1.0, 1.0
FROM numbered;
UPDATE Data_Engine
SET EngineName = '2.6L I6 - Twin Turbo (Skyline F&F)'
WHERE EngineID = 2514 AND MediaName = 'NIS_SkylineFF_99'
  AND (EngineName IS NULL OR EngineName = '');
UPDATE Data_Engine
SET MediaName = 'FOR_SVTRaptor_12'
WHERE MediaName IN ('PG_BUS_14', 'PG_BoxTruck_14')
  AND EngineID IN (
      SELECT upgrade.EngineID FROM List_UpgradeEngine upgrade
      JOIN TrafficCars traffic ON traffic.CarId = upgrade.Ordinal
      WHERE upgrade.IsStock = 1
  );
UPDATE Data_Engine
SET MediaName = CASE EngineID
    WHEN 494 THEN 'FOR_Ka_11'
    WHEN 410 THEN 'FOR_SVTRaptor_12'
END
WHERE (EngineID = 494 AND MediaName = 'TOY_YarisS_08')
   OR (EngineID = 410 AND MediaName = 'FOR_Transit_11');
DELETE FROM TrafficCars;
)sql";
#ifdef TRAFFICCARS_UPGRADE_PREVIEW
// The PG stock rows use the race level despite being stock. Keep their IDs and
// physics unchanged while making room for the separate race shop upgrade.
constexpr char kPgUpgradeSql[] = R"sql(
CREATE TEMP TABLE TrafficCars_PgSpringPlan (
    car_id INTEGER NOT NULL,
    level INTEGER NOT NULL,
    upgrade_id INTEGER NOT NULL UNIQUE,
    front_id INTEGER NOT NULL UNIQUE,
    rear_id INTEGER NOT NULL UNIQUE,
    stock_front INTEGER NOT NULL,
    stock_rear INTEGER NOT NULL,
    donor_front INTEGER NOT NULL,
    donor_rear INTEGER NOT NULL,
    donor_stock_front INTEGER NOT NULL,
    donor_stock_rear INTEGER NOT NULL,
    price INTEGER NOT NULL,
    manufacturer INTEGER NOT NULL,
    mass_diff REAL NOT NULL,
    CHECK (upgrade_id > 0 AND front_id > 0 AND rear_id > 0)
);
UPDATE List_UpgradeSpringDamper
SET Level = 0
WHERE IsStock = 1 AND Level = 3
  AND Ordinal IN (SELECT Id FROM Data_Car
                  WHERE (Id = 414 AND MediaName = 'PG_BUS_14')
                     OR (Id = 1674 AND MediaName = 'PG_BoxTruck_14'));
WITH RECURSIVE slots(n) AS (
    SELECT 0 UNION ALL SELECT n + 1 FROM slots WHERE n < 99
),
levels(level) AS (SELECT 1 UNION ALL SELECT 2 UNION ALL SELECT 3)
INSERT INTO TrafficCars_PgSpringPlan
SELECT car.Id, levels.level,
       COALESCE((SELECT car.Id * 1000 + levels.level WHERE NOT EXISTS (
                     SELECT 1 FROM List_UpgradeSpringDamper
                     WHERE Id = car.Id * 1000 + levels.level)),
                (SELECT MIN(car.Id * 1000 + 100 + levels.level * 100 + n)
                 FROM slots WHERE NOT EXISTS (
                     SELECT 1 FROM List_UpgradeSpringDamper
                     WHERE Id = car.Id * 1000 + 100 + levels.level * 100 + n)), -1),
       COALESCE((SELECT car.Id * 1000 + levels.level WHERE NOT EXISTS (
                     SELECT 1 FROM List_SpringDamperPhysics
                     WHERE SpringDamperPhysicsID = car.Id * 1000 + levels.level)),
                (SELECT MIN(car.Id * 1000 + 100 + levels.level * 100 + n)
                 FROM slots WHERE NOT EXISTS (
                     SELECT 1 FROM List_SpringDamperPhysics
                     WHERE SpringDamperPhysicsID = car.Id * 1000 + 100 + levels.level * 100 + n)), -1),
       COALESCE((SELECT car.Id * 1000 + 100 + levels.level WHERE NOT EXISTS (
                     SELECT 1 FROM List_SpringDamperPhysics
                     WHERE SpringDamperPhysicsID = car.Id * 1000 + 100 + levels.level)),
                (SELECT MIN(car.Id * 1000 + 500 + levels.level * 100 + n)
                 FROM slots WHERE NOT EXISTS (
                     SELECT 1 FROM List_SpringDamperPhysics
                     WHERE SpringDamperPhysicsID = car.Id * 1000 + 500 + levels.level * 100 + n)), -1),
       stock.FrontSpringDamperPhysicsID, stock.RearSpringDamperPhysicsID,
       (SELECT FrontSpringDamperPhysicsID FROM List_UpgradeSpringDamper
        WHERE Ordinal = 1345 AND Level = levels.level AND IsStock = 0),
       (SELECT RearSpringDamperPhysicsID FROM List_UpgradeSpringDamper
        WHERE Ordinal = 1345 AND Level = levels.level AND IsStock = 0),
       (SELECT FrontSpringDamperPhysicsID FROM List_UpgradeSpringDamper
        WHERE Ordinal = 1345 AND IsStock = 1),
       (SELECT RearSpringDamperPhysicsID FROM List_UpgradeSpringDamper
        WHERE Ordinal = 1345 AND IsStock = 1),
       (SELECT Price FROM List_UpgradeSpringDamper
        WHERE Ordinal = 1345 AND Level = levels.level AND IsStock = 0),
       (SELECT ManufacturerID FROM List_UpgradeSpringDamper
        WHERE Ordinal = 1345 AND Level = levels.level AND IsStock = 0),
       (SELECT MassDiff FROM List_UpgradeSpringDamper
        WHERE Ordinal = 1345 AND Level = levels.level AND IsStock = 0)
FROM Data_Car car
JOIN List_UpgradeSpringDamper stock ON stock.Ordinal = car.Id AND stock.IsStock = 1
CROSS JOIN levels
WHERE ((car.Id = 414 AND car.MediaName = 'PG_BUS_14')
    OR (car.Id = 1674 AND car.MediaName = 'PG_BoxTruck_14'))
  AND NOT EXISTS (SELECT 1 FROM List_UpgradeSpringDamper existing
                  WHERE existing.Ordinal = car.Id AND existing.Level = levels.level
                    AND existing.IsStock = 0);

CREATE TEMP TABLE TrafficCars_PgSpringCheck (ok INTEGER NOT NULL CHECK (ok = 1));
INSERT INTO TrafficCars_PgSpringCheck
SELECT CASE WHEN NOT EXISTS (
    SELECT 1 FROM TrafficCars_PgSpringPlan plan
    WHERE NOT EXISTS (SELECT 1 FROM List_SpringDamperPhysics WHERE SpringDamperPhysicsID = plan.stock_front)
       OR NOT EXISTS (SELECT 1 FROM List_SpringDamperPhysics WHERE SpringDamperPhysicsID = plan.stock_rear)
       OR NOT EXISTS (SELECT 1 FROM List_SpringDamperPhysics WHERE SpringDamperPhysicsID = plan.donor_front)
       OR NOT EXISTS (SELECT 1 FROM List_SpringDamperPhysics WHERE SpringDamperPhysicsID = plan.donor_rear)
       OR NOT EXISTS (SELECT 1 FROM List_SpringDamperPhysics
                      WHERE SpringDamperPhysicsID = plan.donor_stock_front AND DefRideHeight > 0
                        AND DefSpringRate > 0 AND DefDampenBumpRate > 0 AND DefDampenReboundRate > 0)
       OR NOT EXISTS (SELECT 1 FROM List_SpringDamperPhysics
                      WHERE SpringDamperPhysicsID = plan.donor_stock_rear AND DefRideHeight > 0
                        AND DefSpringRate > 0 AND DefDampenBumpRate > 0 AND DefDampenReboundRate > 0)
) THEN 1 ELSE 0 END;
DROP TABLE TrafficCars_PgSpringCheck;

WITH sides(side) AS (SELECT 0 UNION ALL SELECT 1),
settings AS (
    SELECT plan.*, sides.side, stock.*,
           stock.DefRideHeight * donor.DefRideHeight / donor_stock.DefRideHeight AS new_height,
           stock.DefSpringRate * donor.DefSpringRate / donor_stock.DefSpringRate AS new_spring,
           stock.DefDampenBumpRate * donor.DefDampenBumpRate / donor_stock.DefDampenBumpRate AS new_bump,
           stock.DefDampenReboundRate * donor.DefDampenReboundRate / donor_stock.DefDampenReboundRate AS new_rebound
    FROM TrafficCars_PgSpringPlan plan CROSS JOIN sides
    JOIN List_SpringDamperPhysics stock ON stock.SpringDamperPhysicsID =
        CASE sides.side WHEN 0 THEN plan.stock_front ELSE plan.stock_rear END
    JOIN List_SpringDamperPhysics donor ON donor.SpringDamperPhysicsID =
        CASE sides.side WHEN 0 THEN plan.donor_front ELSE plan.donor_rear END
    JOIN List_SpringDamperPhysics donor_stock ON donor_stock.SpringDamperPhysicsID =
        CASE sides.side WHEN 0 THEN plan.donor_stock_front ELSE plan.donor_stock_rear END
)
INSERT INTO List_SpringDamperPhysics (
    SpringDamperPhysicsID, Ordinal, SuspensionPhysicsTypeID, UseProgressiveSpring,
    DefRideHeight, MinRideHeight, MaxRideHeight, MaxCompressHeight,
    DefSpringRate, MinSpringRate, MaxSpringRate,
    DefDampenBumpRate, MinDampenBumpRate, MaxDampenBumpRate, DampenBumpClamp,
    DefDampenReboundRate, MinDampenReboundRate, MaxDampenReboundRate, DampenReboundClamp,
    BumpstopStiffness, BumpstopDamping, ChassisPivotX, ChassisPivotY, TirePivotX,
    CamberChangeRatioCompression, CamberChangeRatioExpansion, StaticToe, StaticCamber,
    Caster, SteerRotAxisTireOffsetX, YMaxSpringVel, MaxStretchDeltaFromRideHeight
)
SELECT CASE side WHEN 0 THEN front_id ELSE rear_id END, car_id,
       SuspensionPhysicsTypeID, UseProgressiveSpring,
       new_height, CASE WHEN level = 3 THEN 0.04 ELSE new_height END,
       CASE WHEN level = 3 THEN DefRideHeight ELSE new_height END,
       CASE WHEN level = 3 THEN MIN(MaxCompressHeight, 0.01) ELSE MaxCompressHeight END,
       new_spring, CASE WHEN level = 3 THEN MIN(MinSpringRate, new_spring) ELSE new_spring END,
       CASE WHEN level = 3 THEN MAX(MaxSpringRate, new_spring) ELSE new_spring END,
       new_bump, CASE WHEN level = 3 THEN MIN(MinDampenBumpRate, new_bump) ELSE new_bump END,
       CASE WHEN level = 3 THEN MAX(MaxDampenBumpRate, new_bump) ELSE new_bump END, DampenBumpClamp,
       new_rebound, CASE WHEN level = 3 THEN MIN(MinDampenReboundRate, new_rebound) ELSE new_rebound END,
       CASE WHEN level = 3 THEN MAX(MaxDampenReboundRate, new_rebound) ELSE new_rebound END, DampenReboundClamp,
       BumpstopStiffness, BumpstopDamping, ChassisPivotX, ChassisPivotY, TirePivotX,
       CamberChangeRatioCompression, CamberChangeRatioExpansion, StaticToe, StaticCamber,
       Caster, SteerRotAxisTireOffsetX, YMaxSpringVel, MaxStretchDeltaFromRideHeight
FROM settings;

CREATE TEMP TABLE TrafficCars_PgSpringCheck (ok INTEGER NOT NULL CHECK (ok = 1));
WITH sides(side) AS (SELECT 0 UNION ALL SELECT 1)
INSERT INTO TrafficCars_PgSpringCheck
SELECT CASE WHEN NOT EXISTS (
    SELECT 1 FROM TrafficCars_PgSpringPlan plan CROSS JOIN sides
    LEFT JOIN List_SpringDamperPhysics p ON p.SpringDamperPhysicsID =
        CASE sides.side WHEN 0 THEN plan.front_id ELSE plan.rear_id END
    WHERE p.SpringDamperPhysicsID IS NULL
       OR p.DefRideHeight IS NULL OR p.MinRideHeight IS NULL OR p.MaxRideHeight IS NULL
       OR p.MaxCompressHeight IS NULL OR p.MaxCompressHeight < 0
       OR p.MinRideHeight <= p.MaxCompressHeight
       OR p.DefRideHeight < p.MinRideHeight OR p.DefRideHeight > p.MaxRideHeight
       OR p.DefSpringRate IS NULL OR p.MinSpringRate IS NULL OR p.MaxSpringRate IS NULL
       OR p.DefSpringRate <= 0 OR p.DefSpringRate < p.MinSpringRate OR p.DefSpringRate > p.MaxSpringRate
       OR p.DefDampenBumpRate IS NULL OR p.MinDampenBumpRate IS NULL OR p.MaxDampenBumpRate IS NULL
       OR p.DefDampenBumpRate <= 0 OR p.DefDampenBumpRate < p.MinDampenBumpRate
       OR p.DefDampenBumpRate > p.MaxDampenBumpRate
       OR p.DefDampenReboundRate IS NULL OR p.MinDampenReboundRate IS NULL OR p.MaxDampenReboundRate IS NULL
       OR p.DefDampenReboundRate <= 0 OR p.DefDampenReboundRate < p.MinDampenReboundRate
       OR p.DefDampenReboundRate > p.MaxDampenReboundRate
) THEN 1 ELSE 0 END;
DROP TABLE TrafficCars_PgSpringCheck;

INSERT INTO List_UpgradeSpringDamper (
    Id, Ordinal, Level, ManufacturerID, MassDiff, DragScale, WindInstabilityScale,
    Price, IsStock, SuspensionDamageModDefID, TiresDamageModDefID,
    FrontSpringDamperPhysicsID, RearSpringDamperPhysicsID
)
SELECT plan.upgrade_id, plan.car_id, plan.level, plan.manufacturer, plan.mass_diff,
       stock.DragScale, stock.WindInstabilityScale, plan.price, 0,
       stock.SuspensionDamageModDefID, stock.TiresDamageModDefID, plan.front_id, plan.rear_id
FROM TrafficCars_PgSpringPlan plan
JOIN List_UpgradeSpringDamper stock ON stock.Ordinal = plan.car_id AND stock.IsStock = 1;
DROP TABLE TrafficCars_PgSpringPlan;

CREATE TEMP TABLE TrafficCars_PgTirePlan (
    car_id INTEGER NOT NULL, level INTEGER NOT NULL, upgrade_id INTEGER NOT NULL UNIQUE,
    compound_id INTEGER NOT NULL, price INTEGER NOT NULL, model_name TEXT NOT NULL,
    CHECK (upgrade_id > 0)
);
WITH RECURSIVE slots(n) AS (
    SELECT 0 UNION ALL SELECT n + 1 FROM slots WHERE n < 99
),
levels(level) AS (SELECT 1 UNION ALL SELECT 2 UNION ALL SELECT 3)
INSERT INTO TrafficCars_PgTirePlan
SELECT car.Id, levels.level,
       COALESCE((SELECT car.Id * 1000 + levels.level WHERE NOT EXISTS (
                     SELECT 1 FROM List_UpgradeTireCompound
                     WHERE Id = car.Id * 1000 + levels.level)),
                (SELECT MIN(car.Id * 1000 + 100 + levels.level * 100 + n)
                 FROM slots WHERE NOT EXISTS (
                     SELECT 1 FROM List_UpgradeTireCompound
                     WHERE Id = car.Id * 1000 + 100 + levels.level * 100 + n)), -1),
       (SELECT TireCompoundID FROM List_UpgradeTireCompound
        WHERE Ordinal = 631 AND Level = levels.level AND IsStock = 0),
       (SELECT Price FROM List_UpgradeTireCompound
        WHERE Ordinal = 631 AND Level = levels.level AND IsStock = 0),
       (SELECT TireModelName FROM List_UpgradeTireCompound
        WHERE Ordinal = 631 AND Level = levels.level AND IsStock = 0)
FROM Data_Car car CROSS JOIN levels
WHERE ((car.Id = 414 AND car.MediaName = 'PG_BUS_14')
    OR (car.Id = 1674 AND car.MediaName = 'PG_BoxTruck_14'))
  AND NOT EXISTS (SELECT 1 FROM List_UpgradeTireCompound existing
                  WHERE existing.Ordinal = car.Id AND existing.Level = levels.level
                    AND existing.IsStock = 0);
INSERT INTO List_UpgradeTireCompound (
    Id, Ordinal, Level, IsStock, TireCompoundID, ManufacturerID, Price, MassDiff,
    DragScale, WindInstabilityScale, RequiresGraphics, TireModelName
)
SELECT plan.upgrade_id, plan.car_id, plan.level, 0, plan.compound_id, stock.ManufacturerID,
       plan.price, stock.MassDiff, stock.DragScale, stock.WindInstabilityScale, 0, plan.model_name
FROM TrafficCars_PgTirePlan plan
JOIN List_UpgradeTireCompound stock ON stock.Ordinal = plan.car_id AND stock.IsStock = 1;
DROP TABLE TrafficCars_PgTirePlan;
)sql";
constexpr char kPgWingSql[] = R"sql(
CREATE TEMP TABLE TrafficCars_PgWingCheck (ok INTEGER NOT NULL CHECK (ok = 1));
INSERT INTO TrafficCars_PgWingCheck
SELECT CASE WHEN NOT EXISTS (
    SELECT 1 FROM Data_Car WHERE Id = 414 AND MediaName = 'PG_BUS_14'
) OR (
    EXISTS (SELECT 1 FROM List_UpgradeRearWing WHERE Id = 414000 AND Ordinal = 414 AND IsStock = 1)
    AND EXISTS (SELECT 1 FROM List_UpgradeRearWing WHERE Id = 1422001 AND Ordinal = 1422
                AND Level = 3 AND IsStock = 0 AND ManufacturerId = 492)
) THEN 1 ELSE 0 END;
DROP TABLE TrafficCars_PgWingCheck;
INSERT INTO List_UpgradeRearWing (
    Id, Ordinal, Level, IsStock, Sequence, ManufacturerId, PartsStringId, MassDiff,
    DragScale, WindInstabilityScale, Price, AeroPhysicsID, RequiresGraphics
)
SELECT 414999, 414, donor.Level, 0,
       COALESCE((SELECT MAX(Sequence) FROM List_UpgradeRearWing WHERE Ordinal = 414), 0) + 1,
       donor.ManufacturerId, donor.PartsStringId, donor.MassDiff, donor.DragScale,
       donor.WindInstabilityScale, donor.Price, donor.AeroPhysicsID, donor.RequiresGraphics
FROM List_UpgradeRearWing donor
WHERE donor.Id = 1422001
  AND EXISTS (SELECT 1 FROM Data_Car WHERE Id = 414 AND MediaName = 'PG_BUS_14')
  AND NOT EXISTS (
      SELECT 1 FROM List_UpgradeRearWing existing
      WHERE existing.Id = 414999 AND existing.Ordinal = 414 AND existing.Level = donor.Level
        AND existing.IsStock = 0 AND existing.ManufacturerId = donor.ManufacturerId
        AND existing.PartsStringId = donor.PartsStringId AND existing.AeroPhysicsID = donor.AeroPhysicsID
  );
)sql";
#endif
#ifndef TRAFFICCARS_DATABASE_FIX_ONLY
// Pristine bounds from each stock carbin's CarBody part, in model space.
constexpr char kCameraSql[] = R"sql(
UPDATE Data_CarBody
SET PristineBoundingBoxMinX = -1.4042356,
    PristineBoundingBoxMinY = 0.0007585049,
    PristineBoundingBoxMinZ = -6.6822495,
    PristineBoundingBoxMaxX = 1.404235,
    PristineBoundingBoxMaxY = 3.545943,
    PristineBoundingBoxMaxZ = 5.572703
WHERE Id = 414000
  AND EXISTS (
      SELECT 1 FROM Data_Car car JOIN List_UpgradeCarBody body ON body.Ordinal = car.Id
      WHERE car.Id = 414 AND car.MediaName = 'PG_BUS_14'
        AND body.CarBodyID = Data_CarBody.Id AND body.IsStock = 1
  );
UPDATE Data_CarBody
SET PristineBoundingBoxMinX = -1.3962795,
    PristineBoundingBoxMinY = -0.01392746,
    PristineBoundingBoxMinZ = -4.519283,
    PristineBoundingBoxMaxX = 1.3962797,
    PristineBoundingBoxMaxY = 3.9411488,
    PristineBoundingBoxMaxZ = 4.467279
WHERE Id = 1674000
  AND EXISTS (
      SELECT 1 FROM Data_Car car JOIN List_UpgradeCarBody body ON body.Ordinal = car.Id
      WHERE car.Id = 1674 AND car.MediaName = 'PG_BoxTruck_14'
        AND body.CarBodyID = Data_CarBody.Id AND body.IsStock = 1
  );
)sql";

struct alignas(16) CameraVector {
    float x, y, z, w;
};
struct CameraBox {
    CameraVector center, size;
};
struct CameraMatrix {
    CameraVector axes[3], translation;
};
using CameraConversion = CameraVector* (*)(void*, CameraVector*, const CameraVector*);
using CinematicSpace = const CameraMatrix* (*)(void*, double*);
using CameraOrdinal = int (*)(void*);
using CameraBoxGetter = CameraBox* (*)(void*, CameraBox*);
using CameraVectorGetter = CameraVector* (*)(void*, CameraVector*);
const FH2ModApi* g_api = nullptr;
FH2Mod* g_mod = nullptr;
CameraConversion g_camera_conversion = nullptr;
CinematicSpace g_cinematic_space = nullptr;
CinematicSpace g_cinematic_final = nullptr;
CinematicSpace g_cinematic_camera_final = nullptr;
std::atomic<unsigned> g_camera_samples[2]{};
std::atomic<ULONGLONG> g_camera_last_sample[2]{};
std::atomic<unsigned> g_conversion_calls{};
std::atomic<unsigned> g_shot_calls{};
std::atomic<unsigned> g_preset_calls{};
std::atomic<unsigned> g_animation_calls{};
std::atomic<unsigned> g_animation_samples{};
std::atomic<ULONGLONG> g_animation_last_sample{};
std::atomic<unsigned> g_space_calls{};
std::atomic<unsigned> g_space_samples{};
std::atomic<ULONGLONG> g_space_last_sample{};
std::atomic<unsigned> g_final_calls[2]{};
std::atomic<unsigned> g_final_car_calls[2]{};
std::atomic<unsigned> g_final_samples[4]{};
std::atomic<ULONGLONG> g_final_last_sample[4]{};
ULONG_PTR g_game_base = 0;

CameraVector* CameraConversionDiagnostic(void* target, CameraVector* output,
                                        const CameraVector* input) {
    const CameraVector source = *input;
    CameraVector* result = g_camera_conversion(target, output, input);
    auto** target_vtable = *reinterpret_cast<void***>(target);
    const int ordinal = reinterpret_cast<CameraOrdinal>(target_vtable[6])(target);
    if (g_conversion_calls.fetch_add(1) < 8) {
        char message[256];
        std::snprintf(message, sizeof(message),
            "camera probe conversion ordinal=%d input=(%.3f,%.3f,%.3f) output=(%.3f,%.3f,%.3f)",
            ordinal, source.x, source.y, source.z, result->x, result->y, result->z);
        g_api->log(g_mod, message);
    }
    if (ordinal != 414 && ordinal != 1674) {
        return result;
    }
    const unsigned index = ordinal == 414 ? 0 : 1;
    if (g_camera_samples[index].load() >= 32) {
        return result;
    }
    const ULONGLONG now = GetTickCount64();
    ULONGLONG last = g_camera_last_sample[index].load();
    if (now - last < 1000 ||
        !g_camera_last_sample[index].compare_exchange_strong(last, now)) {
        return result;
    }
    if (g_camera_samples[index].fetch_add(1) >= 32) {
        return result;
    }
    // The Car camera interface is at Car+0x20; these are the exact getters
    // used by the stock camera conversion and its distance calculation.
    void* physics = *reinterpret_cast<void**>(static_cast<unsigned char*>(target) + 0x4BE8);
    auto** physics_vtable = *reinterpret_cast<void***>(physics);
    CameraBox frame{}, distance{};
    CameraVector offset{};
    reinterpret_cast<CameraBoxGetter>(physics_vtable[0x1B0 / 8])(physics, &frame);
    reinterpret_cast<CameraBoxGetter>(physics_vtable[0x1A8 / 8])(physics, &distance);
    reinterpret_cast<CameraVectorGetter>(physics_vtable[0x9E0 / 8])(physics, &offset);
    char message[768];
    std::snprintf(message, sizeof(message),
        "camera diagnostic car=%d input=(%.3f,%.3f,%.3f) output=(%.3f,%.3f,%.3f) "
        "frame center=(%.3f,%.3f,%.3f) size=(%.3f,%.3f,%.3f) "
        "distance center=(%.3f,%.3f,%.3f) size=(%.3f,%.3f,%.3f) offset=(%.3f,%.3f,%.3f)",
        ordinal, source.x, source.y, source.z, result->x, result->y, result->z,
        frame.center.x, frame.center.y, frame.center.z, frame.size.x, frame.size.y, frame.size.z,
        distance.center.x, distance.center.y, distance.center.z,
        distance.size.x, distance.size.y, distance.size.z, offset.x, offset.y, offset.z);
    g_api->log(g_mod, message);
    return result;
}

CameraVector ReadCameraVector(const void* address) {
    CameraVector value;
    std::memcpy(&value, address, sizeof(value));
    return value;
}

void LogCinematicFinal(void* locator, const CameraMatrix* result, unsigned kind) {
    g_final_calls[kind].fetch_add(1);
    const auto* object = static_cast<const unsigned char*>(locator);
    const auto* space = object + 0x110;
    size_t length, capacity;
    std::memcpy(&length, space + 16, sizeof(length));
    std::memcpy(&capacity, space + 24, sizeof(capacity));
    if (length < 4 || length > capacity || length > 160) {
        return;
    }
    const char* text = reinterpret_cast<const char*>(space);
    if (capacity >= 16) {
        std::memcpy(&text, space, sizeof(text));
        if (!text) {
            return;
        }
    }
    if (std::memcmp(text, "car:", 4) != 0) {
        return;
    }
    g_final_car_calls[kind].fetch_add(1);
    const bool root = length >= 5 && std::memcmp(text + length - 5, ":root", 5) == 0;
    const unsigned bucket = kind * 2 + (root ? 0 : 1);
    if (g_final_samples[bucket].load() >= 32) {
        return;
    }
    const ULONGLONG now = GetTickCount64();
    ULONGLONG last = g_final_last_sample[bucket].load();
    if (now - last < 1000 || !g_final_last_sample[bucket].compare_exchange_strong(last, now) ||
        g_final_samples[bucket].fetch_add(1) >= 32) {
        return;
    }
    char binding[161]{};
    std::memcpy(binding, text, length);
    double local[3], world[3];
    std::memcpy(local, object + 0x130, sizeof(local));
    std::memcpy(world, object + 0x200, sizeof(world));
    ULONG_PTR vtable;
    std::memcpy(&vtable, object, sizeof(vtable));
    const CameraMatrix matrix = *result;
    char message[640];
    std::snprintf(message, sizeof(message),
        "camera probe final kind=%s vtable=game+0x%llx binding=%s "
        "local=(%.3f,%.3f,%.3f) world=(%.3f,%.3f,%.3f) matrix-origin=(%.3f,%.3f,%.3f)",
        kind ? "camera" : "object", static_cast<unsigned long long>(vtable - g_game_base),
        binding, local[0], local[1], local[2], world[0], world[1], world[2],
        matrix.translation.x, matrix.translation.y, matrix.translation.z);
    g_api->log(g_mod, message);
}

const CameraMatrix* CinematicFinalDiagnostic(void* locator, double* position) {
    const CameraMatrix* result = g_cinematic_final(locator, position);
    LogCinematicFinal(locator, result, 0);
    return result;
}

const CameraMatrix* CinematicCameraFinalDiagnostic(void* locator, double* position) {
    const CameraMatrix* result = g_cinematic_camera_final(locator, position);
    LogCinematicFinal(locator, result, 1);
    return result;
}

const CameraMatrix* CinematicSpaceDiagnostic(void* locator, double* position) {
    const CameraMatrix* result = g_cinematic_space(locator, position);
    g_space_calls.fetch_add(1);
    if (g_space_samples.load() >= 64) {
        return result;
    }
    const ULONGLONG now = GetTickCount64();
    ULONGLONG last = g_space_last_sample.load();
    if (now - last < 1000 || !g_space_last_sample.compare_exchange_strong(last, now) ||
        g_space_samples.fetch_add(1) >= 64) {
        return result;
    }
    const auto* object = static_cast<const unsigned char*>(locator);
    // The cinematic locator deserializer puts its native string "Space"
    // at +0x110 and its three double-precision local coordinates at +0x130.
    const auto* space = object + 0x110;
    size_t length, capacity;
    std::memcpy(&length, space + 16, sizeof(length));
    std::memcpy(&capacity, space + 24, sizeof(capacity));
    if (length > capacity) {
        g_api->log(g_mod, "Cinematic space probe: invalid native Space string length/capacity.");
        return result;
    }
    const char* text = reinterpret_cast<const char*>(space);
    if (capacity >= 16) {
        std::memcpy(&text, space, sizeof(text));
        if (!text && length) {
            g_api->log(g_mod, "Cinematic space probe: missing native Space string data.");
            return result;
        }
    }
    char binding[161]{};
    const size_t copied = length < sizeof(binding) - 1 ? length : sizeof(binding) - 1;
    if (copied) {
        std::memcpy(binding, text, copied);
    }
    double local[3];
    std::memcpy(local, object + 0x130, sizeof(local));
    const CameraMatrix matrix = *result;
    char message[640];
    std::snprintf(message, sizeof(message),
        "camera probe cinematic-space binding=%s local=(%.3f,%.3f,%.3f) "
        "origin=(%.3f,%.3f,%.3f) axes=(%.3f,%.3f,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f)",
        binding, local[0], local[1], local[2],
        matrix.translation.x, matrix.translation.y, matrix.translation.z,
        matrix.axes[0].x, matrix.axes[0].y, matrix.axes[0].z,
        matrix.axes[1].x, matrix.axes[1].y, matrix.axes[1].z,
        matrix.axes[2].x, matrix.axes[2].y, matrix.axes[2].z);
    g_api->log(g_mod, message);
    return result;
}

void GarageShotDiagnostic(FH2Context* ctx, void*) {
    if (g_shot_calls.fetch_add(1) >= 32) {
        return;
    }
    char message[256];
    std::snprintf(message, sizeof(message), "camera probe garage asset=%.*s",
                  160, reinterpret_cast<const char*>(ctx->rdx));
    g_api->log(g_mod, message);
}

void PresetDiagnostic(FH2Context* ctx, void*) {
    if (g_preset_calls.fetch_add(1) >= 32) {
        return;
    }
    const auto* camera = reinterpret_cast<const unsigned char*>(ctx->rdi);
    const void* target = *reinterpret_cast<void* const*>(camera + 0x10);
    const ULONG_PTR target_vtable = *reinterpret_cast<const ULONG_PTR*>(target);
    const CameraVector input = ReadCameraVector(reinterpret_cast<const void*>(ctx->rbx));
    const CameraVector converted = ReadCameraVector(reinterpret_cast<const void*>(ctx->rbp + 7));
    const CameraVector position = ReadCameraVector(camera + 0x90);
    char message[384];
    std::snprintf(message, sizeof(message),
        "camera probe UI preset target-vtable=game+0x%llx input=(%.3f,%.3f,%.3f) "
        "converted=(%.3f,%.3f,%.3f) previous-position=(%.3f,%.3f,%.3f)",
        static_cast<unsigned long long>(target_vtable - g_game_base),
        input.x, input.y, input.z, converted.x, converted.y, converted.z,
        position.x, position.y, position.z);
    g_api->log(g_mod, message);
}

void AnimationDiagnostic(FH2Context* ctx, void*) {
    g_animation_calls.fetch_add(1);
    if (g_animation_samples.load() >= 32) {
        return;
    }
    const ULONGLONG now = GetTickCount64();
    ULONGLONG last = g_animation_last_sample.load();
    if (now - last < 1000 ||
        !g_animation_last_sample.compare_exchange_strong(last, now) ||
        g_animation_samples.fetch_add(1) >= 32) {
        return;
    }
    const auto* camera = reinterpret_cast<const unsigned char*>(ctx->rbx);
    double relative[3];
    std::memcpy(relative, camera + 0x290, sizeof(relative));
    const CameraVector axis_x = ReadCameraVector(camera + 0x2D0);
    const CameraVector axis_y = ReadCameraVector(camera + 0x2E0);
    const CameraVector axis_z = ReadCameraVector(camera + 0x2F0);
    const CameraVector anchor = ReadCameraVector(camera + 0x300);
    const CameraVector world = ReadCameraVector(camera + 0x340);
    char message[512];
    std::snprintf(message, sizeof(message),
        "camera probe cinematic relative=(%.3f,%.3f,%.3f) anchor=(%.3f,%.3f,%.3f) "
        "world=(%.3f,%.3f,%.3f) axes=(%.3f,%.3f,%.3f;%.3f,%.3f,%.3f;%.3f,%.3f,%.3f)",
        relative[0], relative[1], relative[2], anchor.x, anchor.y, anchor.z,
        world.x, world.y, world.z, axis_x.x, axis_x.y, axis_x.z,
        axis_y.x, axis_y.y, axis_y.z, axis_z.x, axis_z.y, axis_z.z);
    g_api->log(g_mod, message);
}

bool RegisterCameraInstruction(unsigned char* base, ULONG_PTR rva, const unsigned char* signature,
                               size_t size, const char* name, FH2InstructionFn callback) {
    char message[256];
    if (std::memcmp(base + rva, signature, size) != 0) {
        std::snprintf(message, sizeof(message), "Camera probe unavailable (%s): code signature differs.", name);
        g_api->log(g_mod, message);
        return false;
    }
    FH2Hook* hook = g_api->hook_instruction(g_mod, name, base + rva, callback, nullptr);
    if (!hook || !g_api->enable_hooks(g_mod, hook)) {
        std::snprintf(message, sizeof(message), "Camera probe failed (%s); see the platform log.", name);
        g_api->log(g_mod, message);
        return false;
    }
    return true;
}

DWORD WINAPI RegisterCameraDiagnostics(void*) {
    g_api->log(g_mod, "Waiting for the game to be mapped; time in the Azimuth launcher has no timeout.");
    if (!g_api->wait_for_game(INFINITE)) {
        g_api->log(g_mod, "Camera diagnostics unavailable: waiting for game mapping failed.");
        return 0;
    }
    auto* base = static_cast<unsigned char*>(g_api->wait_for_code(30000));
    if (!base) {
        g_api->log(g_mod, "Camera diagnostics unavailable: timed out waiting for game code.");
        return 0;
    }
    g_game_base = reinterpret_cast<ULONG_PTR>(base);
    unsigned installed = 0;
    constexpr unsigned char signature[] = {
        0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74,
        0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x70
    };
    void* conversion = base + 0xF7A020;
    if (std::memcmp(conversion, signature, sizeof(signature)) != 0) {
        g_api->log(g_mod, "Camera diagnostics unavailable: car-camera code signature differs.");
    } else {
        FH2Hook* hook = g_api->hook_function(g_mod, "PG camera framing diagnostics", conversion,
            reinterpret_cast<void*>(&CameraConversionDiagnostic),
            reinterpret_cast<void**>(&g_camera_conversion));
        if (!hook || !g_api->enable_hooks(g_mod, hook)) {
            g_api->log(g_mod, "Camera diagnostics hook failed; see the platform log for details.");
        } else {
            ++installed;
        }
    }
    if (g_api->api_version < 7 || !g_api->hook_instruction) {
        g_api->log(g_mod, "Garage/cinematic probes unavailable: platform instruction-hook API is missing.");
    } else {
        constexpr unsigned char shot_signature[] = {
            0x48, 0x8B, 0x0D, 0x31, 0x3E, 0x61, 0x02, 0xE8, 0x84, 0x8C, 0xC9, 0xFF
        };
        constexpr unsigned char preset_signature[] = {
            0xC5, 0xF8, 0x28, 0x45, 0x07, 0xC5, 0xF8, 0x29, 0x45, 0xC7, 0xC5, 0xF8, 0x28, 0x4B, 0x10
        };
        constexpr unsigned char animation_signature[] = {
            0xE8, 0xB0, 0x37, 0x00, 0x00, 0x4C, 0x8D, 0x9C, 0x24, 0x90, 0x01, 0x00, 0x00
        };
        installed += RegisterCameraInstruction(base, 0xED0750, shot_signature, sizeof(shot_signature),
                                               "Garage shot selection probe", GarageShotDiagnostic);
        installed += RegisterCameraInstruction(base, 0xA9916B, preset_signature, sizeof(preset_signature),
                                               "UI camera preset probe", PresetDiagnostic);
        installed += RegisterCameraInstruction(base, 0x103C51B, animation_signature, sizeof(animation_signature),
                                               "Cinematic transform probe", AnimationDiagnostic);
    }
    constexpr unsigned char space_signature[] = {
        0x40, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0xC7, 0x44, 0x24, 0x20, 0xFE, 0xFF, 0xFF
    };
    void* space_resolver = base + 0x1743B70;
    if (std::memcmp(space_resolver, space_signature, sizeof(space_signature)) != 0) {
        g_api->log(g_mod, "Cinematic space probe unavailable: code signature differs.");
    } else {
        FH2Hook* hook = g_api->hook_function(g_mod, "Cinematic locator space probe", space_resolver,
            reinterpret_cast<void*>(&CinematicSpaceDiagnostic),
            reinterpret_cast<void**>(&g_cinematic_space));
        if (!hook || !g_api->enable_hooks(g_mod, hook)) {
            g_api->log(g_mod, "Cinematic space probe failed; see the platform log for details.");
        } else {
            ++installed;
        }
    }
    constexpr unsigned char final_signature[] = {
        0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x08, 0x57,
        0x48, 0x81, 0xEC, 0x70, 0x01, 0x00, 0x00
    };
    constexpr unsigned char camera_final_signature[] = {
        0x80, 0xB9, 0x44, 0x02, 0x00, 0x00, 0x00, 0x74,
        0x17, 0x48, 0x8B, 0x81, 0xC8, 0x03, 0x00, 0x00
    };
    struct FinalHookSpec {
        ULONG_PTR rva;
        const unsigned char* signature;
        size_t size;
        const char* name;
        CinematicSpace detour;
        CinematicSpace* original;
    };
    const FinalHookSpec final_hooks[] = {
        {0x1741F10, final_signature, sizeof(final_signature), "Cinematic final object transform",
         CinematicFinalDiagnostic, &g_cinematic_final},
        {0x1742680, camera_final_signature, sizeof(camera_final_signature), "Cinematic final camera transform",
         CinematicCameraFinalDiagnostic, &g_cinematic_camera_final}
    };
    for (const auto& spec : final_hooks) {
        void* address = base + spec.rva;
        if (std::memcmp(address, spec.signature, spec.size) != 0) {
            char error[192];
            std::snprintf(error, sizeof(error), "Camera probe unavailable (%s): code signature differs.", spec.name);
            g_api->log(g_mod, error);
            continue;
        }
        FH2Hook* hook = g_api->hook_function(g_mod, spec.name, address,
            reinterpret_cast<void*>(spec.detour), reinterpret_cast<void**>(spec.original));
        if (!hook || !g_api->enable_hooks(g_mod, hook)) {
            char error[192];
            std::snprintf(error, sizeof(error), "Camera probe failed (%s); see the platform log.", spec.name);
            g_api->log(g_mod, error);
        } else {
            ++installed;
        }
    }
    char message[256];
    std::snprintf(message, sizeof(message), "Camera probes enabled: %u/7; read-only; final samples restricted to car bindings.",
                  installed);
    g_api->log(g_mod, message);
    for (unsigned i = 0; i < 6; ++i) {
        Sleep(10000);
        std::snprintf(message, sizeof(message),
            "camera probe counters conversion=%u garage=%u UI-preset=%u cinematic=%u cinematic-space=%u final-object=%u car=%u final-camera=%u car=%u",
            g_conversion_calls.load(), g_shot_calls.load(), g_preset_calls.load(), g_animation_calls.load(),
            g_space_calls.load(), g_final_calls[0].load(), g_final_car_calls[0].load(),
            g_final_calls[1].load(), g_final_car_calls[1].load());
        g_api->log(g_mod, message);
    }
    return 0;
}
#endif

#ifdef TRAFFICCARS_LIVERY_DIAGNOSTICS
const FH2ModApi* g_livery_api = nullptr;
FH2Mod* g_livery_mod = nullptr;
std::atomic<unsigned> g_livery_paths{};
std::atomic<unsigned> g_livery_documents{};
std::atomic<unsigned> g_livery_faces{};

void LiveryPathDiagnostic(FH2Context* ctx, void*) {
    const auto* native = reinterpret_cast<const unsigned char*>(ctx->rdx);
    if (!native) return;
    size_t size = 0, capacity = 0;
    std::memcpy(&size, native + 16, sizeof(size));
    std::memcpy(&capacity, native + 24, sizeof(capacity));
    if (size == 0 || size > 240 || size > capacity) return;
    const char* text = reinterpret_cast<const char*>(native);
    if (capacity >= 16) std::memcpy(&text, native, sizeof(text));
    if (!text) return;
    char path[241];
    std::memcpy(path, text, size);
    path[size] = '\0';
    if (!std::strstr(path, "LiveryMasks") || g_livery_paths.fetch_add(1) >= 24) return;
    char message[320];
    std::snprintf(message, sizeof(message), "livery probe request thread=%lu path=%s",
                  GetCurrentThreadId(), path);
    g_livery_api->log(g_livery_mod, message);
}

void LiveryDocumentDiagnostic(FH2Context* ctx, void*) {
    if (!ctx->rcx || g_livery_documents.fetch_add(1) >= 24) return;
    const auto* object = reinterpret_cast<const unsigned char*>(ctx->rcx);
    uintptr_t document = 0;
    std::memcpy(&document, object + 0x838, sizeof(document));
    char message[192];
    std::snprintf(message, sizeof(message),
                  "livery probe document thread=%lu object=%p present=%u",
                  GetCurrentThreadId(), reinterpret_cast<const void*>(ctx->rcx),
                  static_cast<unsigned>(document != 0));
    g_livery_api->log(g_livery_mod, message);
}

void LiveryFaceDiagnostic(FH2Context* ctx, void*) {
    if (!ctx->r14 || ctx->r13 < 1 || ctx->r13 > 6 ||
        g_livery_faces.fetch_add(1) >= 144) return;
    const unsigned index = 6 - static_cast<unsigned>(ctx->r13);
    constexpr const char* names[] = { "Front", "Back", "Top", "Left", "Right", "Wing" };
    const auto* face = reinterpret_cast<const unsigned char*>(ctx->r14);
    const auto* object = face - 0x470 - 0xA8 * index;
    char message[192];
    std::snprintf(message, sizeof(message),
                  "livery probe face thread=%lu object=%p name=%s valid=%u",
                  GetCurrentThreadId(), object, names[index], static_cast<unsigned>(*face));
    g_livery_api->log(g_livery_mod, message);
}

DWORD WINAPI RegisterLiveryDiagnostics(void*) {
    if (!g_livery_api->wait_for_game(INFINITE)) {
        g_livery_api->log(g_livery_mod, "Livery diagnostics unavailable: waiting for game mapping failed.");
        return 0;
    }
    auto* base = static_cast<unsigned char*>(g_livery_api->wait_for_code(30000));
    if (!base) {
        g_livery_api->log(g_livery_mod, "Livery diagnostics unavailable: timed out waiting for game code.");
        return 0;
    }
    constexpr unsigned char path_signature[] = { 0xE8, 0x6C, 0x9C, 0x41, 0x00, 0x90 };
    constexpr unsigned char document_signature[] = { 0x4C, 0x39, 0xB9, 0x38, 0x08, 0x00, 0x00 };
    constexpr unsigned char face_signature[] = { 0x80, 0x7F, 0xC4, 0x00, 0x0F, 0x84, 0x0B, 0x02, 0x00, 0x00 };
    struct Probe { ULONG_PTR rva; const unsigned char* signature; size_t size; const char* name; FH2InstructionFn fn; };
    const Probe probes[] = {
        { 0xFC47EF, path_signature, sizeof(path_signature), "Livery XML request", LiveryPathDiagnostic },
        { 0x1229817, document_signature, sizeof(document_signature), "Livery XML document", LiveryDocumentDiagnostic },
        { 0x122992C, face_signature, sizeof(face_signature), "Livery face validity", LiveryFaceDiagnostic },
    };
    unsigned installed = 0;
    for (const auto& probe : probes) {
        void* address = base + probe.rva;
        if (std::memcmp(address, probe.signature, probe.size) != 0) {
            char message[160];
            std::snprintf(message, sizeof(message), "Livery probe unavailable (%s): code signature differs.", probe.name);
            g_livery_api->log(g_livery_mod, message);
            continue;
        }
        FH2Hook* hook = g_livery_api->hook_instruction(g_livery_mod, probe.name, address, probe.fn, nullptr);
        if (!hook || !g_livery_api->enable_hooks(g_livery_mod, hook)) {
            char message[160];
            std::snprintf(message, sizeof(message), "Livery probe failed (%s); see the platform log.", probe.name);
            g_livery_api->log(g_livery_mod, message);
        } else {
            ++installed;
        }
    }
    char message[128];
    std::snprintf(message, sizeof(message), "Livery probes enabled: %u/3; read-only and sample-limited.", installed);
    g_livery_api->log(g_livery_mod, message);
    return 0;
}
#endif

bool RegisterEmbeddedFile(const FH2ModApi* api, FH2Mod* mod, HMODULE module,
                          int resource_id, const char* media_path) {
    HRSRC resource = FindResourceA(module, MAKEINTRESOURCEA(resource_id), RT_RCDATA);
    if (!resource) {
        char message[256];
        std::snprintf(message, sizeof(message), "Embedded resource not found: %s", media_path);
        api->log(mod, message);
        return false;
    }
    HGLOBAL loaded = LoadResource(module, resource);
    const void* data = loaded ? LockResource(loaded) : nullptr;
    DWORD size = SizeofResource(module, resource);
    if (!data || !size) {
        char message[256];
        std::snprintf(message, sizeof(message), "Embedded resource could not be loaded: %s", media_path);
        api->log(mod, message);
        return false;
    }
    if (!api->set_file(mod, media_path, data, size)) {
        char message[256];
        std::snprintf(message, sizeof(message), "Override failed for %s; see the platform log.", media_path);
        api->log(mod, message);
        return false;
    }
    return true;
}
}

FH2MOD_EXPORT int fh2mod_init(const FH2ModApi* api) {
    if (!api || api->api_version < 3 || !api->register_mod || !api->log ||
        !api->add_sql || !api->set_file) {
        return 1;
    }
    FH2ModInfo info{};
    info.size = sizeof(info);
    info.name = "TrafficCars";
    info.version = kVersion;
    info.platform_version = "2.8.0";
    info.github_repo = "suderek22/FH2_TrafficCars";
    info.check_updates = 0;
    info.description = "Playable traffic cars with engine swaps, cockpit fixes, FH2MODS plates, PG upgrades and selected livery support. Brera interior by z760rs.";
    FH2Mod* mod = api->register_mod(&info);
    if (!mod) {
        return 1;
    }
#ifdef TRAFFICCARS_UPGRADE_PREVIEW
    bool bus_wing_scene_ready = false;
#endif
    HMODULE module = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(kTrafficSql), &module)) {
        api->log(mod, "Could not locate the TrafficCars module; embedded overrides were not registered.");
    } else {
        RegisterEmbeddedFile(api, mod, module, IDR_PG_LOGO, "Stripped/RC0/Manu_Logo_PG.swatchbin");
        RegisterEmbeddedFile(api, mod, module, IDR_PG_LOGO_LARGE, "Stripped/RC0/L_Manu_Logo_PG.swatchbin");
#ifdef TRAFFICCARS_LOCATOR_TEST
        struct CockpitPart { int id; const char* car; const char* path; bool ready; };
        CockpitPart cockpit_parts[] = {
#define COCKPIT_RESOURCE(id, car, path, asset) { id, car, path, false },
#include "TrafficCockpitResources.inc"
#undef COCKPIT_RESOURCE
        };
        for (auto& part : cockpit_parts) {
            part.ready = RegisterEmbeddedFile(api, mod, module, part.id, part.path);
        }
        const auto cockpit_parts_ready = [&](const char* scene) {
            for (const auto& part : cockpit_parts) {
                if (!part.ready && std::strstr(scene, part.car)) {
                    api->log(mod, "Cockpit scene not registered because a wiper model override failed.");
                    return false;
                }
            }
            return true;
        };
        const bool bus = RegisterEmbeddedFile(api, mod, module, IDR_PG_BUS_LOCATORS,
                                              "Cars/PG_Bus_14/Locators.xml");
        const bool truck = RegisterEmbeddedFile(api, mod, module, IDR_PG_TRUCK_LOCATORS,
                                                "Cars/PG_BoxTruck_14/Locators.xml");
        if (bus && truck) {
            api->log(mod, "Registered PG bus and truck cinematic and estimated driver-seat locators.");
        }
        if (RegisterEmbeddedFile(api, mod, module, IDR_PG_PLATE_TEXTURE,
                "Cars/_library/Textures/license_platex/swatches/trafficlicenseplate_diff_68e097c0-ea86-4ccc-a17d-d1255151f212.swatchbin")) {
            const bool bus_plate = RegisterEmbeddedFile(api, mod, module, IDR_PG_BUS_PLATES,
                "Cars/PG_Bus_14/scene/exterior/LicensePlates/france_back.modelbin");
            const bool truck_plate = RegisterEmbeddedFile(api, mod, module, IDR_PG_TRUCK_PLATES,
                "Cars/PG_BoxTruck_14/scene/exterior/LicensePlates/france_back.modelbin");
            if (bus_plate && truck_plate) {
                api->log(mod, "Registered isolated FH2MODS license plates for the PG bus and truck.");
            }
#ifdef TRAFFICCARS_TRAFFIC_PLATES_PREVIEW
            struct PlateResource { int id; const char* path; };
            const PlateResource plates[] = {
                { IDR_PLATE_ALF_155, "Cars/ALF_155_92/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_ALF_BRERA, "Cars/ALF_BreraTi_09/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_AUD_S4, "Cars/AUD_S4_04/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_FIA_PUNTO, "Cars/FIA_PuntoEvoSport_10/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_FOR_FIESTA, "Cars/FOR_Fiesta_09/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_FOR_KA, "Cars/FOR_Ka_11/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_FOR_TRANSIT, "Cars/FOR_Transit_11/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_KIA_CEED, "Cars/KIA_Ceed_11/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_MER_A200, "Cars/MER_A200Turbo_09/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_SUB_LEGACY, "Cars/SUB_LegacyB4GT_05/scene/exterior/LicensePlates/france_back.modelbin" },
                { IDR_PLATE_VW_FOX, "Cars/VW_Fox_11/scene/exterior/LicensePlates/france_back.modelbin" },
            };
            for (const auto& plate : plates) {
                RegisterEmbeddedFile(api, mod, module, plate.id, plate.path);
            }
            if (RegisterEmbeddedFile(api, mod, module, IDR_PLATE_US_TEXTURE,
                    "Cars/_library/Textures/license_platex/swatches/trafficlicenseplateus_diff_8f969f6b-bd96-4af0-8565-cb469fc59f36.swatchbin") &&
                RegisterEmbeddedFile(api, mod, module, IDR_PLATE_US_MATERIAL,
                    "Cars/_library/Materials/trafficvehiclx/trafficlicenseplate.materialbin")) {
                const PlateResource us_plates[] = {
                    { IDR_PLATE_MER_C32, "Cars/MER_C32AMG_04/scene/exterior/LicensePlates/france_back.modelbin" },
                    { IDR_PLATE_TOY_YARIS, "Cars/TOY_YarisS_08/scene/exterior/LicensePlates/france_back.modelbin" },
                    { IDR_PLATE_VW_BORA, "Cars/VW_BoraVR6_03/scene/exterior/LicensePlates/france_back.modelbin" },
                    { IDR_PLATE_VW_GTI, "Cars/VW_GTIVR6_98/scene/exterior/LicensePlates/france_back.modelbin" },
                };
                for (const auto& plate : us_plates) {
                    RegisterEmbeddedFile(api, mod, module, plate.id, plate.path);
                }
            } else {
                api->log(mod, "US-style traffic plate models not registered because a texture or material override failed.");
            }
#endif
        } else {
            api->log(mod, "PG license plate models not registered because their texture override failed.");
#ifdef TRAFFICCARS_TRAFFIC_PLATES_PREVIEW
            api->log(mod, "Additional traffic plate models not registered because their texture override failed.");
#endif
        }
        const bool bus_cockpit = RegisterEmbeddedFile(api, mod, module, IDR_PG_BUS_COCKPIT,
            "Cars/PG_Bus_14/scene/interior/interiorcabin/interior_cockpit.modelbin") &&
            cockpit_parts_ready("PG_Bus_14");
        const bool truck_cockpit = RegisterEmbeddedFile(api, mod, module, IDR_PG_TRUCK_COCKPIT,
            "Cars/PG_BoxTruck_14/scene/interior/interiorcabin/interior_cockpit.modelbin") &&
            cockpit_parts_ready("PG_BoxTruck_14");
        if (!bus_cockpit) {
            api->log(mod, "PG bus scene not registered because its cockpit model override failed.");
        }
        if (!truck_cockpit) {
            api->log(mod, "PG truck scene not registered because its cockpit model override failed.");
        }
#ifdef TRAFFICCARS_UPGRADE_PREVIEW
        const bool wing_model = RegisterEmbeddedFile(api, mod, module, IDR_PG_BUS_WING_MODEL,
            "Cars/PG_Bus_14/scene/exterior/Trunk/charger_race_wing.modelbin");
        if (!wing_model) {
            api->log(mod, "PG bus wing scene not registered because its model override failed.");
        }
        bus_wing_scene_ready = bus_cockpit && wing_model && RegisterEmbeddedFile(
            api, mod, module, IDR_PG_BUS_SCENE, "Cars/PG_Bus_14/PG_Bus_14.carbin");
        const bool bus_scene = bus_wing_scene_ready || (bus_cockpit && RegisterEmbeddedFile(
            api, mod, module, IDR_PG_BUS_BASE_SCENE, "Cars/PG_Bus_14/PG_Bus_14.carbin"));
#else
        const bool bus_scene = bus_cockpit && RegisterEmbeddedFile(api, mod, module, IDR_PG_BUS_SCENE,
            "Cars/PG_Bus_14/PG_Bus_14.carbin");
#endif
        const bool truck_scene = truck_cockpit && RegisterEmbeddedFile(api, mod, module, IDR_PG_TRUCK_SCENE,
            "Cars/PG_BoxTruck_14/PG_BoxTruck_14.carbin");
        if (bus_scene && truck_scene) {
            api->log(mod, "Registered PG cockpit interiors without civilian drivers.");
        }
#ifdef TRAFFICCARS_TRAFFIC_COCKPITS_PREVIEW
        struct InteriorResource { int id; const char* path; };
        const InteriorResource brera_interior[] = {
#define BRERA_RESOURCE(id, path, asset) { id, path },
#include "BreraInteriorResources.inc"
#undef BRERA_RESOURCE
            { IDR_BRERA_LOWER_CABIN, "Cars/ALF_BreraTi_09/scene/interior/interiorcabin/lower_cabin.modelbin" },
            { IDR_BRERA_LOWER_COCKPIT, "Cars/ALF_BreraTi_09/scene/interior/interiorcabin/lower_cockpit.modelbin" },
            { IDR_BRERA_LOWER_WHEEL, "Cars/ALF_BreraTi_09/scene/interior/interiorcabin/lower_wheel.modelbin" },
        };
        bool brera_interior_ready = true;
        for (const auto& resource : brera_interior) {
            if (!RegisterEmbeddedFile(api, mod, module, resource.id, resource.path)) {
                brera_interior_ready = false;
            }
        }
        RegisterEmbeddedFile(api, mod, module, IDR_BRERA_MIRRORS,
            "Cars/ALF_BreraTi_09/scene/exterior/Mirrors/wingsMirrorL.modelbin");
        struct CockpitResource { int scene_id; int cabin_id; const char* scene; const char* cabin; };
        const CockpitResource cockpits[] = {
            { IDR_SCENE_ALF_155, 0, "Cars/ALF_155_92/ALF_155_92.carbin", nullptr },
            { IDR_SCENE_ALF_BRERA, IDR_CABIN_ALF_BRERA, "Cars/ALF_BreraTi_09/ALF_BreraTi_09.carbin", "Cars/ALF_BreraTi_09/scene/interior/interiorcabin/interior_cockpit.modelbin" },
            { IDR_SCENE_AUD_S4, IDR_CABIN_AUD_S4, "Cars/AUD_S4_04/AUD_S4_04.carbin", "Cars/AUD_S4_04/scene/interior/interiorcabin/interior_cockpit.modelbin" },
            { IDR_SCENE_FIA_PUNTO, IDR_CABIN_FIA_PUNTO, "Cars/FIA_PuntoEvoSport_10/FIA_PuntoEvoSport_10.carbin", "Cars/FIA_PuntoEvoSport_10/scene/interior/interiorcabin/interior_cockpit.modelbin" },
            { IDR_SCENE_FOR_FIESTA, 0, "Cars/FOR_Fiesta_09/FOR_Fiesta_09.carbin", nullptr },
            { IDR_SCENE_FOR_KA, 0, "Cars/FOR_Ka_11/FOR_Ka_11.carbin", nullptr },
            { IDR_SCENE_FOR_TRANSIT, 0, "Cars/FOR_Transit_11/FOR_Transit_11.carbin", nullptr },
            { IDR_SCENE_KIA_CEED, 0, "Cars/KIA_Ceed_11/KIA_Ceed_11.carbin", nullptr },
            { IDR_SCENE_MER_A200, 0, "Cars/MER_A200Turbo_09/MER_A200Turbo_09.carbin", nullptr },
            { IDR_SCENE_MER_C32, IDR_CABIN_MER_C32, "Cars/MER_C32AMG_04/MER_C32AMG_04.carbin", "Cars/MER_C32AMG_04/scene/interior/interiorcabin/interior_cockpit.modelbin" },
            { IDR_SCENE_SUB_LEGACY, 0, "Cars/SUB_LegacyB4GT_05/SUB_LegacyB4GT_05.carbin", nullptr },
            { IDR_SCENE_TOY_YARIS, 0, "Cars/TOY_YarisS_08/TOY_YarisS_08.carbin", nullptr },
            { IDR_SCENE_VW_BORA, 0, "Cars/VW_BoraVR6_03/VW_BoraVR6_03.carbin", nullptr },
            { IDR_SCENE_VW_FOX, 0, "Cars/VW_Fox_11/VW_Fox_11.carbin", nullptr },
            { IDR_SCENE_VW_GTI, IDR_CABIN_VW_GTI, "Cars/VW_GTIVR6_98/VW_GTIVR6_98.carbin", "Cars/VW_GTIVR6_98/scene/interior/interiorcabin/interior_cockpit.modelbin" },
        };
        for (const auto& cockpit : cockpits) {
            const bool cabin_ready = !cockpit.cabin || RegisterEmbeddedFile(
                api, mod, module, cockpit.cabin_id, cockpit.cabin);
            if (cabin_ready && cockpit_parts_ready(cockpit.scene)) {
                const bool hd_brera = cockpit.scene_id == IDR_SCENE_ALF_BRERA && brera_interior_ready;
                RegisterEmbeddedFile(api, mod, module, hd_brera ? IDR_BRERA_HD_SCENE : cockpit.scene_id, cockpit.scene);
            } else if (!cabin_ready) {
                api->log(mod, "Traffic cockpit scene not registered because its driverless cabin override failed.");
            }
        }
        if (!brera_interior_ready) {
            api->log(mod, "Brera high-detail interior dependencies failed; retaining the previous cockpit scene.");
        }
        struct YarisResource { int id; const char* path; };
        const YarisResource yaris_paint[] = {
#define YARIS_PAINT_RESOURCE(id, path, asset) { id, path },
#define YARIS_MASK_RESOURCE(id, path, asset)
#include "YarisLiveryResources.inc"
#undef YARIS_MASK_RESOURCE
#undef YARIS_PAINT_RESOURCE
        };
        bool yaris_paint_ready = true;
        for (const auto& resource : yaris_paint) {
            if (!RegisterEmbeddedFile(api, mod, module, resource.id, resource.path)) {
                yaris_paint_ready = false;
            }
        }
        if (yaris_paint_ready) {
            const YarisResource yaris_masks[] = {
#define YARIS_PAINT_RESOURCE(id, path, asset)
#define YARIS_MASK_RESOURCE(id, path, asset) { id, path },
#include "YarisLiveryResources.inc"
#undef YARIS_MASK_RESOURCE
#undef YARIS_PAINT_RESOURCE
            };
            bool masks_ready = true;
            for (const auto& resource : yaris_masks) {
                if (!RegisterEmbeddedFile(api, mod, module, resource.id, resource.path)) {
                    masks_ready = false;
                }
            }
            if (masks_ready) {
                if (RegisterEmbeddedFile(api, mod, module, IDR_YARIS_LIVERY_XML,
                        "Cars/TOY_YarisS_08/LiveryMasks/Masks.xml")) {
                    api->log(mod, "Registered Yaris five-face livery masks and playable paint.");
                }
            } else {
                api->log(mod, "Yaris livery configuration not registered because a mask override failed.");
            }
        } else {
            api->log(mod, "Yaris livery masks not registered because a paint override failed.");
        }
#endif
#endif
#ifdef TRAFFICCARS_LIVERY_PROBE
        const bool bus_paint = RegisterEmbeddedFile(api, mod, module, IDR_PG_BUS_PAINT_PROBE,
                "Cars/PG_Bus_14/scene/exterior/Body/Body.modelbin");
#ifdef TRAFFICCARS_BUS_LIVERY_PREVIEW
        if (bus_paint) {
            struct LiveryMaskResource { int id; const char* path; };
            const LiveryMaskResource masks[] = {
                { IDR_PG_BUS_LIVERY_FRONT, "Cars/PG_Bus_14/LiveryMasks/Front.swatchbin" },
                { IDR_PG_BUS_LIVERY_BACK, "Cars/PG_Bus_14/LiveryMasks/Back.swatchbin" },
                { IDR_PG_BUS_LIVERY_TOP, "Cars/PG_Bus_14/LiveryMasks/Top.swatchbin" },
                { IDR_PG_BUS_LIVERY_LEFT, "Cars/PG_Bus_14/LiveryMasks/Left.swatchbin" },
                { IDR_PG_BUS_LIVERY_RIGHT, "Cars/PG_Bus_14/LiveryMasks/Right.swatchbin" },
            };
            bool masks_ready = true;
            for (const auto& mask : masks) {
                if (!RegisterEmbeddedFile(api, mod, module, mask.id, mask.path)) {
                    masks_ready = false;
                }
            }
            if (masks_ready) {
                if (RegisterEmbeddedFile(api, mod, module, IDR_PG_BUS_LIVERY_XML,
                        "Cars/PG_Bus_14/LiveryMasks/Masks.xml")) {
                    api->log(mod, "Registered experimental PG bus livery masks and playable paint.");
                }
            } else {
                api->log(mod, "PG bus livery configuration not registered because a mask override failed.");
            }
        } else {
            api->log(mod, "PG bus livery masks not registered because its paint override failed.");
        }
#else
        if (bus_paint) {
            api->log(mod, "Registered experimental playable-paint shader on the PG bus body; livery masks are not enabled.");
        }
#endif
#endif
#ifdef TRAFFICCARS_TRUCK_LIVERY_PREVIEW
        if (RegisterEmbeddedFile(api, mod, module, IDR_PG_TRUCK_PAINT_PROBE,
                "Cars/PG_BoxTruck_14/scene/exterior/Body/Body.modelbin")) {
            const bool left = RegisterEmbeddedFile(api, mod, module, IDR_PG_TRUCK_LIVERY_LEFT,
                "Cars/PG_BoxTruck_14/LiveryMasks/Left.swatchbin");
            const bool right = RegisterEmbeddedFile(api, mod, module, IDR_PG_TRUCK_LIVERY_RIGHT,
                "Cars/PG_BoxTruck_14/LiveryMasks/Right.swatchbin");
            if (left && right) {
                if (RegisterEmbeddedFile(api, mod, module, IDR_PG_TRUCK_LIVERY_XML,
                        "Cars/PG_BoxTruck_14/LiveryMasks/Masks.xml")) {
                    api->log(mod, "Registered experimental PG truck box-side livery masks and playable paint.");
                }
            } else {
                api->log(mod, "PG truck livery configuration not registered because a mask override failed.");
            }
        } else {
            api->log(mod, "PG truck livery masks not registered because its paint override failed.");
        }
#endif
    }
    api->add_sql(mod, kTrafficSql);
#ifdef TRAFFICCARS_UPGRADE_PREVIEW
    api->add_sql(mod, kPgUpgradeSql);
    if (bus_wing_scene_ready) {
        api->add_sql(mod, kPgWingSql);
    } else {
        api->log(mod, "PG bus wing upgrade not registered because its scene override failed.");
    }
#endif
    api->log(mod, "Registered traffic-car engine swaps, placeholder audio, and database unlock.");
#ifdef TRAFFICCARS_LIVERY_DIAGNOSTICS
    g_livery_api = api;
    g_livery_mod = mod;
    if (api->api_version < 7 || !api->wait_for_game || !api->wait_for_code || !api->hook_instruction || !api->enable_hooks) {
        api->log(mod, "Livery diagnostics unavailable: required platform hook API is missing.");
    } else {
        HANDLE thread = CreateThread(nullptr, 0, RegisterLiveryDiagnostics, nullptr, 0, nullptr);
        if (!thread) {
            char message[128];
            std::snprintf(message, sizeof(message), "Livery diagnostics thread failed (Windows error %lu).", GetLastError());
            api->log(mod, message);
        } else {
            CloseHandle(thread);
        }
    }
#endif
#ifndef TRAFFICCARS_DATABASE_FIX_ONLY
    api->add_sql(mod, kCameraSql);
    api->log(mod, "Registered stock PG bus and truck pristine-bounds corrections for camera testing.");
    g_api = api;
    g_mod = mod;
    if (!api->wait_for_game || !api->wait_for_code || !api->hook_function || !api->enable_hooks) {
        api->log(mod, "Camera diagnostics unavailable: required platform hook API is missing.");
    } else {
        HANDLE thread = CreateThread(nullptr, 0, RegisterCameraDiagnostics, nullptr, 0, nullptr);
        if (!thread) {
            char message[128];
            std::snprintf(message, sizeof(message), "Camera diagnostics thread failed (Windows error %lu).",
                          GetLastError());
            api->log(mod, message);
        } else {
            CloseHandle(thread);
        }
    }
#endif
    return 0;
}
