#pragma once

#include "CoreMinimal.h"
#include <Snooker/Math/CoreTypes.h>

/** Stateless table-local conversions owned by the UE adapter, callable on any thread.
 * Core is right-handed SI/double; UE is centimeters in M=diag(1,-1,1).
 * Apply world placement separately. Core service inputs/outputs retain SI units;
 * these functions never write simulation state.
 * Every failure preserves OutValue. No clamping, normalization, logging or PhysicsFault.
 */
namespace SnookerUE::Conversions
{
enum class EConversionResult : uint8
{
    Success,
    NonFiniteInput,
    NonUnitQuaternion,
    NonFiniteResult
};

// Positions: m <-> cm. Linear velocities: m/s <-> cm/s. Both use 100*M.
SNOOKERPHYSICSUE_API EConversionResult CorePositionToUE(const Snooker::Vec3d& Value, FVector& OutValue);
SNOOKERPHYSICSUE_API EConversionResult UEPositionToCore(const FVector& Value, Snooker::Vec3d& OutValue);
SNOOKERPHYSICSUE_API EConversionResult CoreLinearVelocityToUE(const Snooker::Vec3d& Value, FVector& OutValue);
SNOOKERPHYSICSUE_API EConversionResult UELinearVelocityToCore(const FVector& Value, Snooker::Vec3d& OutValue);

// Unscaled polar directions/normals use M; no normalization is performed.
SNOOKERPHYSICSUE_API EConversionResult CorePolarVectorToUE(const Snooker::Vec3d& Value, FVector& OutValue);
SNOOKERPHYSICSUE_API EConversionResult UEPolarVectorToCore(const FVector& Value, Snooker::Vec3d& OutValue);
// Unscaled axial vectors use det(M)*M: angular velocity retains rad/s, never cm/s.
SNOOKERPHYSICSUE_API EConversionResult CoreAxialVectorToUE(const Snooker::Vec3d& Value, FVector& OutValue);
SNOOKERPHYSICSUE_API EConversionResult UEAxialVectorToCore(const FVector& Value, Snooker::Vec3d& OutValue);

// R_UE = M*R_core*M, hence q_UE=(-x,y,-z,w); inverse is identical.
// Both directions require the core IsUnit() contract: |norm^2-1| <= 1e-9.
SNOOKERPHYSICSUE_API EConversionResult CoreQuaternionToUE(const Snooker::Quatd& Value, FQuat& OutValue);
SNOOKERPHYSICSUE_API EConversionResult UEQuaternionToCore(const FQuat& Value, Snooker::Quatd& OutValue);

// Translation uses position conversion, rotation uses basis conjugation.
// Scale is dimensionless and unchanged, including negative and zero scale.
// Zero scale allows forward transformation; it does not promise an inverse.
SNOOKERPHYSICSUE_API EConversionResult CoreTransformToUE(const Snooker::Transformd& Value, FTransform& OutValue);
SNOOKERPHYSICSUE_API EConversionResult UETransformToCore(const FTransform& Value, Snooker::Transformd& OutValue);
}
