#if WITH_DEV_AUTOMATION_TESTS && !UE_BUILD_SHIPPING && !UE_BUILD_TEST

#include "SnookerUEDebug.h"
#include "AssetCompilingManager.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/TextRenderComponent.h"
#include "Engine/Font.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "ImageUtils.h"
#include "Materials/MaterialInterface.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "RenderingThread.h"
#include "TextureResource.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSnookerDebugRenderedDiagnostics,
    "Snooker.Foundation.FND008.RenderedDiagnostics",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSnookerDebugRenderedDiagnostics::RunTest(const FString& Parameters)
{
    FString Evidence;
    if (!FParse::Value(FCommandLine::Get(), TEXT("SnookerDebugRenderEvidence="), Evidence))
    {
        AddInfo(TEXT("GPU pixel acceptance is a separate -Render invocation with -SnookerDebugRenderEvidence=<directory>; this run supplies no pixel evidence."));
        return true;
    }
    if (!TestTrue(TEXT("Pixel acceptance requires a real rendering RHI"), FApp::CanEverRender()) ||
        !TestFalse(TEXT("NullRHI cannot supply pixel acceptance"), FParse::Param(FCommandLine::Get(), TEXT("NullRHI")))) return false;
    Evidence = FPaths::ConvertRelativePathToFull(Evidence);
    if (!TestTrue(TEXT("Create pixel evidence directory"), IFileManager::Get().MakeDirectory(*Evidence, true))) return false;

    auto* Options = IConsoleManager::Get().FindConsoleVariable(TEXT("Snooker.Debug.Options"));
    if (!TestNotNull(TEXT("Runtime debug option variable is registered"), Options)) return false;
    const FString SavedOptions = Options->GetString();
    const TCHAR* OverrideNames[] = {TEXT("Snooker.Debug.Trajectory"), TEXT("Snooker.Debug.CollisionPoints"),
        TEXT("Snooker.Debug.ContactNormals"), TEXT("Snooker.Debug.Sleeping"), TEXT("Snooker.Debug.PhysicsSteps")};
    int32 SavedOverrides[5];
    for (int32 Index = 0; Index < 5; ++Index)
        SavedOverrides[Index] = IConsoleManager::Get().FindConsoleVariable(OverrideNames[Index])->GetInt();

    UWorld::InitializationValues Values;
    Values.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
        .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false).CreateFXSystem(false);
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, true,
        ERHIFeatureLevel::Num, &Values);
    if (!TestNotNull(TEXT("Create isolated rendering world without a physics scene"), World)) return false;
    auto* Target = NewObject<UTextureRenderTarget2D>(World);
    Target->ClearColor = FLinearColor::Black;
    Target->InitCustomFormat(512, 256, PF_B8G8R8A8, true);
    Target->UpdateResourceImmediate(true);
    auto* Capture = NewObject<USceneCaptureComponent2D>(World);
    Capture->TextureTarget = Target;
    Capture->bCaptureEveryFrame = false;
    Capture->bCaptureOnMovement = false;
    Capture->CaptureSource = SCS_FinalColorLDR;
    Capture->ProjectionType = ECameraProjectionMode::Orthographic;
    Capture->OrthoWidth = 200.0f;
    Capture->ShowFlags.SetLighting(false);
    Capture->ShowFlags.SetPostProcessing(false);
    Capture->ShowFlags.SetAtmosphere(false);
    Capture->ShowFlags.SetFog(false);
    Capture->ShowFlags.SetAntiAliasing(false);
    Capture->ShowFlags.SetTemporalAA(false);
    Capture->ShowFlags.SetTextRender(true);
    Capture->SetWorldLocationAndRotation(FVector(300, 0, 0), FRotator(0, 180, 0));
    Capture->RegisterComponentWithWorld(World);

    // Deliberately separated presentation primitives exercise each real drawing path.
    // No ball state, rule state, service, physics scene, or Chaos outcome is involved.
    SnookerUE::FDebugFrame Frame;
    Frame.Trajectory.Add({FVector(0, -70, 30), FVector(0, -25, 30)});
    Frame.Contacts.Add({FVector(0, 0, 15), FVector(0, 0, 1)});
    Frame.Sleeping.Add({FVector(0, 55, 25), 5.0f, true});
    Frame.Sleeping.Add({FVector(0, 75, 25), 5.0f, false});
    Frame.PhysicsStep = 42;
    Frame.StepLabelPosition = FVector(0, 65, -20);
    Options->Set(TEXT("none"), ECVF_SetByConsole);
    SnookerUE::DrawDebugFrame(World, Frame);

    FString Report = TEXT("UE5.8.4 real-RHI SceneCapture2D, 512x256, isolated presentation fixture\n");
    // A lit text material can be black in this deliberately light-free capture.
    // Verify the production component's material, font and real GPU resources;
    // finish their actual compilation instead of relying on a warm cache or sleep.
    const auto* StepText = SnookerUE::GetDebugStepText(World);
    TestNotNull(TEXT("Production step-label component exists"), StepText);
    if (StepText)
    {
        auto* Material = StepText->GetMaterial(0);
        auto* Font = StepText->Font.Get();
        TestNotNull(TEXT("Step-label material exists"), Material);
        TestNotNull(TEXT("Step-label offline font exists"), Font);
        if (Material)
        {
            Material->EnsureIsComplete();
            TestTrue(TEXT("Step-label material compilation is complete"), Material->IsComplete());
            TestTrue(TEXT("Diagnostic step text uses an unlit material"),
                Material->GetShadingModels().HasShadingModel(MSM_Unlit));
            Report += FString::Printf(TEXT("text material=%s complete=%d unlit=%d\n"),
                *Material->GetPathName(), Material->IsComplete(), Material->GetShadingModels().HasShadingModel(MSM_Unlit));
        }
        if (Font)
        {
            TestTrue(TEXT("Step-label font has offline glyphs"), Font->FontCacheType == EFontCacheType::Offline);
            TestTrue(TEXT("Step-label font has glyph data and texture pages"), Font->Characters.Num() > 0 && Font->Textures.Num() > 0);
            TArray<UObject*> FontPages;
            for (UTexture2D* Texture : Font->Textures) if (Texture) FontPages.Add(Texture);
            FAssetCompilingManager::Get().FinishCompilationForObjects(FontPages);
            FlushRenderingCommands();
            Report += FString::Printf(TEXT("text font=%s cache=%d glyphs=%d pages=%d maxHeight=%g\n"),
                *Font->GetPathName(), static_cast<int32>(Font->FontCacheType), Font->Characters.Num(),
                Font->Textures.Num(), static_cast<double>(Font->GetMaxCharHeight()));
            for (UTexture2D* Texture : Font->Textures)
            {
                const auto* Resource = Texture ? Texture->GetResource() : nullptr;
                const bool bReady = Resource && Resource->TextureRHI.IsValid();
                TestTrue(TEXT("Step-label font texture has a real GPU resource"), bReady);
                Report += FString::Printf(TEXT("text page=%s ready=%d\n"), *GetPathNameSafe(Texture), bReady);
            }
        }
    }
    const TCHAR* Cases[] = {TEXT("none"), TEXT("trajectory"), TEXT("collision-points"), TEXT("contact-normals"),
        TEXT("sleeping"), TEXT("physics-steps"), TEXT("all"), TEXT("none")};
    int32 SinglePixels = 0;
    for (int32 Case = 0; Case < 8; ++Case)
    {
        Options->Set(Cases[Case], ECVF_SetByConsole); // Redraw cached frame through the production callback.
        World->SendAllEndOfFrameUpdates();
        FlushRenderingCommands();
        if (Case == 5 && StepText)
            Report += FString::Printf(TEXT("text visible=%d registered=%d proxy=%d boundsOrigin=%s boundsExtent=%s\n"),
                StepText->IsVisible(), StepText->IsRegistered(), StepText->GetSceneProxy() != nullptr,
                *StepText->Bounds.Origin.ToString(), *StepText->Bounds.BoxExtent.ToString());
        Capture->CaptureScene();
        FlushRenderingCommands();
        TArray<FColor> Pixels;
        auto* Resource = Target->GameThread_GetRenderTargetResource();
        const bool bRead = Resource && Resource->ReadPixels(Pixels);
        TestTrue(FString::Printf(TEXT("%s pixels read from real render target"), Cases[Case]), bRead);
        TestEqual(TEXT("Captured pixel count"), Pixels.Num(), 512 * 256);
        int32 Foreground = 0;
        int32 Cyan = 0, Red = 0, Yellow = 0, Green = 0, White = 0;
        for (const auto& Pixel : Pixels)
        {
            if (FMath::Max3(Pixel.R, Pixel.G, Pixel.B) > 20) ++Foreground;
            if (Pixel.G > 80 && Pixel.B > 80 && Pixel.R < 40) ++Cyan;
            if (Pixel.R > 80 && Pixel.G < 40 && Pixel.B < 40) ++Red;
            if (Pixel.R > 80 && Pixel.G > 80 && Pixel.B < 40) ++Yellow;
            if (Pixel.G > 80 && Pixel.R < 40 && Pixel.B < 40) ++Green;
            if (Pixel.R > 80 && Pixel.G > 80 && Pixel.B > 80) ++White;
        }
        if (Case == 0 || Case == 7)
            TestEqual(TEXT("none removes every diagnostic pixel"), Foreground, 0);
        else
            TestTrue(FString::Printf(TEXT("%s renders visible pixels"), Cases[Case]), Foreground > 0);
        if (Case == 1 || Case == 6) TestTrue(TEXT("Cyan trajectory is visible"), Cyan > 0);
        if (Case == 2 || Case == 6) TestTrue(TEXT("Red collision point is visible"), Red > 0);
        if (Case == 3 || Case == 6) TestTrue(TEXT("Yellow contact normal is visible"), Yellow > 0);
        if (Case == 4 || Case == 6) TestTrue(TEXT("Green sleeping state is visible"), Green > 0);
        if (Case == 5 || Case == 6) TestTrue(TEXT("White physics-step text is visible"), White > 0);
        if (Case > 0 && Case < 6) SinglePixels = FMath::Max(SinglePixels, Foreground);
        if (Case == 6) TestTrue(TEXT("all combines multiple visible categories"), Foreground > SinglePixels);
        const FString Filename = FPaths::Combine(Evidence, FString::Printf(TEXT("%02d-%s.png"), Case, Cases[Case]));
        TUniquePtr<FArchive> Archive(IFileManager::Get().CreateFileWriter(*Filename));
        const bool bExported = Archive && FImageUtils::ExportRenderTarget2DAsPNG(Target, *Archive);
        if (Archive) Archive->Close();
        TestTrue(TEXT("Save actual captured PNG"), bExported);
        Report += FString::Printf(TEXT("%s foreground=%d cyan=%d red=%d yellow=%d green=%d white=%d file=%s\n"),
            Cases[Case], Foreground, Cyan, Red, Yellow, Green, White, *Filename);
    }
    TestTrue(TEXT("Save actual pixel measurements"),
        FFileHelper::SaveStringToFile(Report, *FPaths::Combine(Evidence, TEXT("pixel-counts.txt")), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM));
    SnookerUE::ClearDebugDrawing(World);
    Capture->DestroyComponent();
    FlushRenderingCommands();
    World->DestroyWorld(false);
    Options->Set(*SavedOptions, ECVF_SetByConsole);
    for (int32 Index = 0; Index < 5; ++Index)
        IConsoleManager::Get().FindConsoleVariable(OverrideNames[Index])->Set(SavedOverrides[Index], ECVF_SetByConsole);
    return !HasAnyErrors();
}
#endif
