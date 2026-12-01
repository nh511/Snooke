#include "SnookerTypeConversions.h"

namespace SnookerUE::Conversions
{
namespace
{
EConversionResult StoreUEVector(const Snooker::Vec3d& Input, const Snooker::Vec3d& Candidate, FVector& Output)
{
    if (!Input.IsFinite()) return EConversionResult::NonFiniteInput;
    // Validate before constructing UE math objects, whose diagnostic builds may sanitize NaNs.
    if (!Candidate.IsFinite()) return EConversionResult::NonFiniteResult;
    Output = FVector(Candidate.X, Candidate.Y, Candidate.Z);
    return EConversionResult::Success;
}

Snooker::Vec3d ReadUEVector(const FVector& Value)
{
    return {Value.X, Value.Y, Value.Z};
}

EConversionResult StoreCoreVector(const FVector& Input, const Snooker::Vec3d& Candidate, Snooker::Vec3d& Output)
{
    if (!ReadUEVector(Input).IsFinite()) return EConversionResult::NonFiniteInput;
    if (!Candidate.IsFinite()) return EConversionResult::NonFiniteResult;
    Output = Candidate;
    return EConversionResult::Success;
}

EConversionResult ValidateQuaternion(const Snooker::Quatd& Value)
{
    if (!Value.IsFinite()) return EConversionResult::NonFiniteInput;
    return Value.IsUnit() ? EConversionResult::Success : EConversionResult::NonUnitQuaternion;
}
}

EConversionResult CorePositionToUE(const Snooker::Vec3d& Value, FVector& OutValue)
{
    return StoreUEVector(Value, Snooker::CorePositionToUECentimeters(Value), OutValue);
}

EConversionResult UEPositionToCore(const FVector& Value, Snooker::Vec3d& OutValue)
{
    return StoreCoreVector(Value, Snooker::UEPositionCentimetersToCore(ReadUEVector(Value)), OutValue);
}

EConversionResult CoreLinearVelocityToUE(const Snooker::Vec3d& Value, FVector& OutValue)
{
    return CorePositionToUE(Value, OutValue);
}

EConversionResult UELinearVelocityToCore(const FVector& Value, Snooker::Vec3d& OutValue)
{
    return UEPositionToCore(Value, OutValue);
}

EConversionResult CorePolarVectorToUE(const Snooker::Vec3d& Value, FVector& OutValue)
{
    return StoreUEVector(Value, Snooker::CoreDirectionToUE(Value), OutValue);
}

EConversionResult UEPolarVectorToCore(const FVector& Value, Snooker::Vec3d& OutValue)
{
    return StoreCoreVector(Value, Snooker::UEDirectionToCore(ReadUEVector(Value)), OutValue);
}

EConversionResult CoreAxialVectorToUE(const Snooker::Vec3d& Value, FVector& OutValue)
{
    return StoreUEVector(Value, Snooker::CoreAngularVelocityToUE(Value), OutValue);
}

EConversionResult UEAxialVectorToCore(const FVector& Value, Snooker::Vec3d& OutValue)
{
    return StoreCoreVector(Value, Snooker::UEAngularVelocityToCore(ReadUEVector(Value)), OutValue);
}

EConversionResult CoreQuaternionToUE(const Snooker::Quatd& Value, FQuat& OutValue)
{
    const auto Result = ValidateQuaternion(Value);
    if (Result != EConversionResult::Success) return Result;
    OutValue = FQuat(-Value.X, Value.Y, -Value.Z, Value.W);
    return EConversionResult::Success;
}

EConversionResult UEQuaternionToCore(const FQuat& Value, Snooker::Quatd& OutValue)
{
    const Snooker::Quatd Candidate{-Value.X, Value.Y, -Value.Z, Value.W};
    const auto Result = ValidateQuaternion(Candidate);
    if (Result != EConversionResult::Success) return Result;
    OutValue = Candidate;
    return EConversionResult::Success;
}

EConversionResult CoreTransformToUE(const Snooker::Transformd& Value, FTransform& OutValue)
{
    if (!Value.Translation.IsFinite() || !Value.Scale.IsFinite() || !Value.Rotation.IsFinite())
        return EConversionResult::NonFiniteInput;
    FVector Translation;
    FQuat Rotation;
    auto Result = CorePositionToUE(Value.Translation, Translation);
    if (Result != EConversionResult::Success) return Result;
    Result = CoreQuaternionToUE(Value.Rotation, Rotation);
    if (Result != EConversionResult::Success) return Result;
    OutValue = FTransform(Rotation, Translation, FVector(Value.Scale.X, Value.Scale.Y, Value.Scale.Z));
    return EConversionResult::Success;
}

EConversionResult UETransformToCore(const FTransform& Value, Snooker::Transformd& OutValue)
{
    // Check raw storage before getters can diagnose or replace nonfinite components.
    if (Value.ContainsNaN()) return EConversionResult::NonFiniteInput;
    Snooker::Transformd Candidate;
    auto Result = UEPositionToCore(Value.GetTranslation(), Candidate.Translation);
    if (Result != EConversionResult::Success) return Result;
    Result = UEQuaternionToCore(Value.GetRotation(), Candidate.Rotation);
    if (Result != EConversionResult::Success) return Result;
    Candidate.Scale = ReadUEVector(Value.GetScale3D());
    OutValue = Candidate;
    return EConversionResult::Success;
}
}
