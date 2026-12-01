#if WITH_DEV_AUTOMATION_TESTS

#include "SnookerTypeConversions.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include <limits>

namespace
{
using namespace SnookerUE::Conversions;
constexpr double CoreTolerance = 1e-12;
constexpr double CentimeterTolerance = 1e-9;

bool CheckResult(FAutomationTestBase& Test, const TCHAR* Label,
    EConversionResult Actual, EConversionResult Expected = EConversionResult::Success)
{
    return Test.TestTrue(Label, Actual == Expected);
}

bool CheckVector(FAutomationTestBase& Test, const TCHAR* Label,
    const Snooker::Vec3d& Actual, const Snooker::Vec3d& Expected, double Tolerance = CoreTolerance)
{
    return Test.TestTrue(Label, Actual.NearlyEquals(Expected, Tolerance));
}

bool CheckVector(FAutomationTestBase& Test, const TCHAR* Label,
    const FVector& Actual, const FVector& Expected, double Tolerance = CentimeterTolerance)
{
    return Test.TestTrue(Label, FMath::Abs(Actual.X - Expected.X) <= Tolerance &&
        FMath::Abs(Actual.Y - Expected.Y) <= Tolerance && FMath::Abs(Actual.Z - Expected.Z) <= Tolerance);
}

bool CheckQuaternion(FAutomationTestBase& Test, const TCHAR* Label,
    const Snooker::Quatd& Actual, const Snooker::Quatd& Expected, double Tolerance = CoreTolerance)
{
    return Test.TestTrue(Label, FMath::Abs(Actual.X - Expected.X) <= Tolerance &&
        FMath::Abs(Actual.Y - Expected.Y) <= Tolerance && FMath::Abs(Actual.Z - Expected.Z) <= Tolerance &&
        FMath::Abs(Actual.W - Expected.W) <= Tolerance);
}

void CheckTransform(FAutomationTestBase& Test, const Snooker::Transformd& Actual,
    const Snooker::Transformd& Expected, double Tolerance = CoreTolerance)
{
    CheckVector(Test, TEXT("Core translation preserved"), Actual.Translation, Expected.Translation, Tolerance);
    CheckQuaternion(Test, TEXT("Core rotation components preserved"), Actual.Rotation, Expected.Rotation, Tolerance);
    CheckVector(Test, TEXT("Core dimensionless scale preserved"), Actual.Scale, Expected.Scale, Tolerance);
}

void CheckTransform(FAutomationTestBase& Test, const FTransform& Actual,
    const FTransform& Expected, double Tolerance = CoreTolerance)
{
    CheckVector(Test, TEXT("UE translation preserved"), Actual.GetTranslation(), Expected.GetTranslation(), Tolerance);
    const FQuat A = Actual.GetRotation();
    const FQuat B = Expected.GetRotation();
    CheckQuaternion(Test, TEXT("UE rotation components preserved"), {A.X, A.Y, A.Z, A.W},
        {B.X, B.Y, B.Z, B.W}, Tolerance);
    CheckVector(Test, TEXT("UE dimensionless scale preserved"), Actual.GetScale3D(), Expected.GetScale3D(), Tolerance);
}

Snooker::Quatd AxisAngle(const Snooker::Vec3d& Axis, double Angle)
{
    Snooker::Quatd Result;
    verify(Snooker::Quatd::TryFromAxisAngle(Axis, Angle, Result));
    return Result;
}

// Independent Rodrigues calculation validates physical rotations, beyond component round trips.
Snooker::Vec3d Rodrigues(const Snooker::Vec3d& Axis, double Angle, const Snooker::Vec3d& Point)
{
    const Snooker::Vec3d Unit = Axis * (1.0 / std::hypot(Axis.X, Axis.Y, Axis.Z));
    return Point * std::cos(Angle) + Unit.Cross(Point) * std::sin(Angle) +
        Unit * (Unit.Dot(Point) * (1.0 - std::cos(Angle)));
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerConversionVectorsTest,
    "Snooker.Integration.COR008.Vectors",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerConversionVectorsTest::RunTest(const FString& Parameters)
{
    using namespace SnookerUE::Conversions;
    TestTrue(TEXT("Conversion module loaded at startup"), FModuleManager::Get().IsModuleLoaded(TEXT("SnookerPhysicsUE")));
    const FString Binary = FModuleManager::Get().GetModuleFilename(TEXT("SnookerPhysicsUE"));
    AddInfo(FString::Printf(TEXT("Conversion binary: %s"), *Binary));
    TestTrue(TEXT("Conversion binary belongs to this isolated project"),
        FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(Binary),
            FPaths::ConvertRelativePathToFull(FPaths::ProjectDir())));

    const Snooker::Vec3d Values[] = {{}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1},
        {1.234567891, -2.345678912, 0.02625}, {-123.125, 234.25, -345.5}, {1e-8, -2e-8, 3e-8}};
    using ToUE = EConversionResult (*)(const Snooker::Vec3d&, FVector&);
    using ToCore = EConversionResult (*)(const FVector&, Snooker::Vec3d&);
    const ToUE Forward[] = {CorePositionToUE, CoreLinearVelocityToUE, CorePolarVectorToUE, CoreAxialVectorToUE};
    const ToCore Reverse[] = {UEPositionToCore, UELinearVelocityToCore, UEPolarVectorToCore, UEAxialVectorToCore};
    for (int Kind = 0; Kind < 4; ++Kind)
    {
        for (const Snooker::Vec3d& Value : Values)
        {
            FVector UEValue(9, 8, 7);
            const double Factor = Kind < 2 ? 100.0 : 1.0;
            const FVector Expected = Kind == 3 ? FVector(-Value.X, Value.Y, -Value.Z) :
                FVector(Factor * Value.X, -Factor * Value.Y, Factor * Value.Z);
            CheckResult(*this, TEXT("Core vector conversion succeeds"), Forward[Kind](Value, UEValue));
            CheckVector(*this, TEXT("Explicit units and reflected axes"), UEValue, Expected);
            Snooker::Vec3d RoundTrip;
            CheckResult(*this, TEXT("Core vector return succeeds"), Reverse[Kind](UEValue, RoundTrip));
            CheckVector(*this, TEXT("Vec3d to FVector to Vec3d round trip"), RoundTrip, Value);

            // Start independently in UE numeric space to cover the other direction.
            const FVector Original(Value.X, Value.Y, Value.Z);
            CheckResult(*this, TEXT("UE vector conversion succeeds"), Reverse[Kind](Original, RoundTrip));
            CheckResult(*this, TEXT("UE vector return succeeds"), Forward[Kind](RoundTrip, UEValue));
            CheckVector(*this, TEXT("FVector to Vec3d to FVector round trip"), UEValue, Original);
        }
    }

    const Snooker::Vec3d Omega{0.3, 2.0, -1.0};
    const Snooker::Vec3d Radius{1.2, -0.4, 0.02625};
    FVector UEOmega = FVector::ZeroVector, UERadius = FVector::ZeroVector, UEVelocity = FVector::ZeroVector;
    CheckResult(*this, TEXT("Angular velocity in radians per second"), CoreAxialVectorToUE(Omega, UEOmega));
    CheckResult(*this, TEXT("Radius in centimeters"), CorePositionToUE(Radius, UERadius));
    CheckResult(*this, TEXT("Tangential velocity in centimeters per second"),
        CoreLinearVelocityToUE(Omega.Cross(Radius), UEVelocity));
    CheckVector(*this, TEXT("Axial cross polar equals polar tangential velocity"),
        FVector::CrossProduct(UEOmega, UERadius), UEVelocity);
    FVector PolarX = FVector::ZeroVector, PolarY = FVector::ZeroVector, AxialZ = FVector::ZeroVector;
    CorePolarVectorToUE({1, 0, 0}, PolarX);
    CorePolarVectorToUE({0, 1, 0}, PolarY);
    CoreAxialVectorToUE({0, 0, 1}, AxialZ);
    CheckVector(*this, TEXT("Reflection has determinant minus one"),
        FVector::CrossProduct(PolarX, PolarY), FVector(0, 0, -1));
    CheckVector(*this, TEXT("Cross product is an axial vector"), FVector::CrossProduct(PolarX, PolarY), AxialZ);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerConversionQuaternionsTest,
    "Snooker.Integration.COR008.Quaternions",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerConversionQuaternionsTest::RunTest(const FString& Parameters)
{
    using namespace SnookerUE::Conversions;
    const Snooker::Vec3d Axes[] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {1, -2, 3}};
    const double Angles[] = {0, Snooker::Pi / 2, -Snooker::Pi / 2, Snooker::Pi, 0.731};
    const Snooker::Vec3d Points[] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.3, -0.7, 1.1}};
    for (const Snooker::Vec3d& Axis : Axes)
    {
        for (double Angle : Angles)
        {
            const Snooker::Quatd Positive = AxisAngle(Axis, Angle);
            for (double Sign : {1.0, -1.0})
            {
                const Snooker::Quatd Core{Sign * Positive.X, Sign * Positive.Y, Sign * Positive.Z, Sign * Positive.W};
                FQuat UE = FQuat::Identity;
                CheckResult(*this, TEXT("Unit quaternion conversion succeeds"), CoreQuaternionToUE(Core, UE));
                CheckQuaternion(*this, TEXT("Quaternion basis conjugation components"), {UE.X, UE.Y, UE.Z, UE.W},
                    {-Core.X, Core.Y, -Core.Z, Core.W});
                Snooker::Quatd RoundTrip;
                CheckResult(*this, TEXT("Quaternion return succeeds"), UEQuaternionToCore(UE, RoundTrip));
                CheckQuaternion(*this, TEXT("Quatd round trip retains sign and components"), RoundTrip, Core);
                for (const Snooker::Vec3d& Point : Points)
                {
                    FVector UEPoint = FVector::ZeroVector, UEExpected = FVector::ZeroVector;
                    CorePolarVectorToUE(Point, UEPoint);
                    CorePolarVectorToUE(Rodrigues(Axis, Angle, Point), UEExpected);
                    CheckVector(*this, TEXT("Rotation agrees with independent Rodrigues basis conjugation"),
                        UE.RotateVector(UEPoint), UEExpected, CoreTolerance);
                }
            }
        }
    }
    const Snooker::Quatd A = AxisAngle({1, 2, 0}, 0.41);
    const Snooker::Quatd B = AxisAngle({0, -1, 3}, -0.82);
    FQuat UEA = FQuat::Identity, UEB = FQuat::Identity, UEProduct = FQuat::Identity;
    CoreQuaternionToUE(A, UEA);
    CoreQuaternionToUE(B, UEB);
    CoreQuaternionToUE(A * B, UEProduct);
    const FQuat ActualProduct = UEA * UEB;
    CheckQuaternion(*this, TEXT("Compound quaternion multiplication commutes with basis conversion"),
        {ActualProduct.X, ActualProduct.Y, ActualProduct.Z, ActualProduct.W},
        {UEProduct.X, UEProduct.Y, UEProduct.Z, UEProduct.W});

    const FQuat Original(FVector(1, 2, -3).GetSafeNormal(), 0.653);
    Snooker::Quatd Core;
    FQuat Returned = FQuat::Identity;
    CheckResult(*this, TEXT("Independent UE quaternion conversion succeeds"), UEQuaternionToCore(Original, Core));
    CheckResult(*this, TEXT("Independent UE quaternion return succeeds"), CoreQuaternionToUE(Core, Returned));
    CheckQuaternion(*this, TEXT("FQuat round trip"), {Returned.X, Returned.Y, Returned.Z, Returned.W},
        {Original.X, Original.Y, Original.Z, Original.W});
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerConversionTransformsTest,
    "Snooker.Integration.COR008.Transforms",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerConversionTransformsTest::RunTest(const FString& Parameters)
{
    using namespace SnookerUE::Conversions;
    const Snooker::Vec3d Scales[] = {{1, 1, 1}, {2, 3, 4}, {-2, 0.5, -3}, {0, 2, -1}};
    const Snooker::Vec3d Points[] = {{}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.37, -0.72, 1.15}};
    const Snooker::Quatd Rotation = AxisAngle({1, -2, 3}, 0.713);
    for (const Snooker::Vec3d& Scale : Scales)
    {
        const Snooker::Transformd Original{{1.234, -2.345, 0.02625}, Rotation, Scale};
        FTransform UE;
        Snooker::Transformd Returned;
        CheckResult(*this, TEXT("Core transform conversion including signed/zero scale succeeds"), CoreTransformToUE(Original, UE));
        CheckVector(*this, TEXT("Transform translation scales meters exactly once"), UE.GetTranslation(), FVector(123.4, 234.5, 2.625));
        CheckVector(*this, TEXT("Transform scale is dimensionless and unreflected"), UE.GetScale3D(), FVector(Scale.X, Scale.Y, Scale.Z));
        CheckResult(*this, TEXT("Core transform return succeeds"), UETransformToCore(UE, Returned));
        CheckTransform(*this, Returned, Original);
        for (const Snooker::Vec3d& Point : Points)
        {
            FVector UEPoint = FVector::ZeroVector, UEExpected = FVector::ZeroVector;
            CorePositionToUE(Point, UEPoint);
            CorePositionToUE(Original.TransformPoint(Point), UEExpected);
            CheckVector(*this, TEXT("TransformPoint commutes with basis and length conversion"),
                UE.TransformPosition(UEPoint), UEExpected);
        }

        const FTransform Independent(FQuat(FVector(-2, 1, 3).GetSafeNormal(), -0.397),
            FVector(-321.125, 234.25, 12.75), FVector(Scale.X, Scale.Y, Scale.Z));
        CheckResult(*this, TEXT("Independent UE transform conversion succeeds"), UETransformToCore(Independent, Returned));
        CheckResult(*this, TEXT("Independent UE transform return succeeds"), CoreTransformToUE(Returned, UE));
        CheckTransform(*this, UE, Independent);
    }
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerConversionInvalidInputsTest,
    "Snooker.Integration.COR008.InvalidInputs",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerConversionInvalidInputsTest::RunTest(const FString& Parameters)
{
    using namespace SnookerUE::Conversions;
    using ToUE = EConversionResult (*)(const Snooker::Vec3d&, FVector&);
    using ToCore = EConversionResult (*)(const FVector&, Snooker::Vec3d&);
    const ToUE Forward[] = {CorePositionToUE, CoreLinearVelocityToUE, CorePolarVectorToUE, CoreAxialVectorToUE};
    const ToCore Reverse[] = {UEPositionToCore, UELinearVelocityToCore, UEPolarVectorToCore, UEAxialVectorToCore};
    const double BadNumbers[] = {std::numeric_limits<double>::quiet_NaN(),
        std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity()};
    const FVector UESentinel(17, -23, 31);
    const Snooker::Vec3d CoreSentinel{17, -23, 31};
    const Snooker::Quatd CoreQuaternionSentinel = AxisAngle({1, 2, 3}, 0.4);
    const FQuat UEQuaternionSentinel(CoreQuaternionSentinel.X, CoreQuaternionSentinel.Y,
        CoreQuaternionSentinel.Z, CoreQuaternionSentinel.W);
    for (double Bad : BadNumbers)
    {
        for (int Component = 0; Component < 3; ++Component)
        {
            Snooker::Vec3d BadCore{1, 2, 3};
            FVector BadUE(1, 2, 3);
            if (Component == 0) { BadCore.X = Bad; BadUE.X = Bad; }
            if (Component == 1) { BadCore.Y = Bad; BadUE.Y = Bad; }
            if (Component == 2) { BadCore.Z = Bad; BadUE.Z = Bad; }
            for (int Kind = 0; Kind < 4; ++Kind)
            {
                FVector UEOutput = UESentinel;
                Snooker::Vec3d CoreOutput = CoreSentinel;
                CheckResult(*this, TEXT("Every vector converter rejects each nonfinite core component"),
                    Forward[Kind](BadCore, UEOutput), EConversionResult::NonFiniteInput);
                CheckResult(*this, TEXT("Every vector converter rejects each nonfinite UE component"),
                    Reverse[Kind](BadUE, CoreOutput), EConversionResult::NonFiniteInput);
                CheckVector(*this, TEXT("Failed UE vector output unchanged"), UEOutput, UESentinel, 0);
                CheckVector(*this, TEXT("Failed core vector output unchanged"), CoreOutput, CoreSentinel, 0);
            }
        }
        for (int Component = 0; Component < 4; ++Component)
        {
            Snooker::Quatd BadCore;
            FQuat BadUE = FQuat::Identity;
            if (Component == 0) { BadCore.X = Bad; BadUE.X = Bad; }
            if (Component == 1) { BadCore.Y = Bad; BadUE.Y = Bad; }
            if (Component == 2) { BadCore.Z = Bad; BadUE.Z = Bad; }
            if (Component == 3) { BadCore.W = Bad; BadUE.W = Bad; }
            FQuat UEOutput = UEQuaternionSentinel;
            Snooker::Quatd CoreOutput = CoreQuaternionSentinel;
            CheckResult(*this, TEXT("Nonfinite core quaternion rejected"), CoreQuaternionToUE(BadCore, UEOutput), EConversionResult::NonFiniteInput);
            CheckResult(*this, TEXT("Nonfinite UE quaternion rejected"), UEQuaternionToCore(BadUE, CoreOutput), EConversionResult::NonFiniteInput);
            CheckQuaternion(*this, TEXT("Failed core quaternion unchanged"), CoreOutput, CoreQuaternionSentinel, 0);
            CheckQuaternion(*this, TEXT("Failed UE quaternion unchanged"), {UEOutput.X, UEOutput.Y, UEOutput.Z, UEOutput.W}, CoreQuaternionSentinel, 0);
        }
    }
    const Snooker::Quatd InvalidQuaternions[] = {{0, 0, 0, 0}, {0, 0, 0, 2},
        {0, 0, 0, 1 + 1e-8}, {std::numeric_limits<double>::max(), 0, 0, 1}};
    for (const Snooker::Quatd& Bad : InvalidQuaternions)
    {
        FQuat UEOutput = UEQuaternionSentinel;
        Snooker::Quatd CoreOutput = CoreQuaternionSentinel;
        CheckResult(*this, TEXT("Nonunit core quaternion rejected without normalization"),
            CoreQuaternionToUE(Bad, UEOutput), EConversionResult::NonUnitQuaternion);
        const FQuat BadUE(Bad.X, Bad.Y, Bad.Z, Bad.W);
        CheckResult(*this, TEXT("Nonunit UE quaternion rejected using core tolerance"),
            UEQuaternionToCore(BadUE, CoreOutput), EConversionResult::NonUnitQuaternion);
        CheckQuaternion(*this, TEXT("Nonunit rejection preserves core output"), CoreOutput, CoreQuaternionSentinel, 0);
        CheckQuaternion(*this, TEXT("Nonunit rejection preserves UE output"), {UEOutput.X, UEOutput.Y, UEOutput.Z, UEOutput.W}, CoreQuaternionSentinel, 0);
    }
    for (const ToUE Converter : {CorePositionToUE, CoreLinearVelocityToUE})
    {
        FVector Output = UESentinel;
        CheckResult(*this, TEXT("Finite meters overflowing centimeters rejected"),
            Converter({std::numeric_limits<double>::max(), 2, 3}, Output), EConversionResult::NonFiniteResult);
        CheckVector(*this, TEXT("Overflow preserves vector output"), Output, UESentinel, 0);
    }

    const Snooker::Transformd CoreTransformSentinel{{1, 2, 3}, AxisAngle({1, 2, 3}, 0.4), {-2, 3, 4}};
    const FTransform UETransformSentinel(FQuat(FVector(1, 2, 3).GetSafeNormal(), 0.4), UESentinel, FVector(-2, 3, 4));
    for (double Bad : BadNumbers)
    {
        for (int Field = 0; Field < 3; ++Field)
        {
            Snooker::Transformd BadCore;
            if (Field == 0) BadCore.Translation.Y = Bad;
            if (Field == 1) BadCore.Rotation.Z = Bad;
            if (Field == 2) BadCore.Scale.X = Bad;
            FTransform UEOutput = UETransformSentinel;
            CheckResult(*this, TEXT("Each nonfinite core transform field rejected transactionally"),
                CoreTransformToUE(BadCore, UEOutput), EConversionResult::NonFiniteInput);
            CheckTransform(*this, UEOutput, UETransformSentinel, 0);

            FTransform BadUE;
            FVector BadVector = FVector::ZeroVector;
            BadVector.X = Bad;
            FQuat BadRotation = FQuat::Identity;
            BadRotation.Z = Bad;
#if ENABLE_NAN_DIAGNOSTIC
            // The setter intentionally diagnoses malformed test data before our adapter sees it.
            AddExpectedError(TEXT("TTransform<T> Vectorized"), EAutomationExpectedErrorFlags::Contains, 1);
#endif
            if (Field == 0) BadUE.SetTranslation(BadVector);
            if (Field == 1) BadUE.SetRotation(BadRotation);
            if (Field == 2) BadUE.SetScale3D(BadVector);
            Snooker::Transformd CoreOutput = CoreTransformSentinel;
            CheckResult(*this, TEXT("Each nonfinite UE transform field rejected before diagnostic getters"),
                UETransformToCore(BadUE, CoreOutput), EConversionResult::NonFiniteInput);
            CheckTransform(*this, CoreOutput, CoreTransformSentinel, 0);
        }
    }
    Snooker::Transformd NonUnit;
    NonUnit.Rotation.W = 2;
    FTransform UEOutput = UETransformSentinel;
    CheckResult(*this, TEXT("Core transform rejects nonunit rotation"), CoreTransformToUE(NonUnit, UEOutput), EConversionResult::NonUnitQuaternion);
    CheckTransform(*this, UEOutput, UETransformSentinel, 0);
    FTransform BadUE;
    BadUE.SetRotation(FQuat(0, 0, 0, 2));
    Snooker::Transformd CoreOutput = CoreTransformSentinel;
    CheckResult(*this, TEXT("UE transform rejects nonunit rotation"), UETransformToCore(BadUE, CoreOutput), EConversionResult::NonUnitQuaternion);
    CheckTransform(*this, CoreOutput, CoreTransformSentinel, 0);
    Snooker::Transformd Overflow;
    Overflow.Translation.X = std::numeric_limits<double>::max();
    CheckResult(*this, TEXT("Transform conversion rejects centimeter overflow"), CoreTransformToUE(Overflow, UEOutput), EConversionResult::NonFiniteResult);
    CheckTransform(*this, UEOutput, UETransformSentinel, 0);
    return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
