#include "SSnookerStrikePoint.h"

#include "Application/SlateApplicationBase.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElementTypes.h"
#include "Rendering/SlateRenderer.h"
#include "SnookerCueAimComponent.h"
#include "SnookerPlayerStateMachine.h"
#include "Styling/CoreStyle.h"

void SSnookerStrikePoint::Construct(const FArguments& Args)
{
    Aim = Args._Aim;
    Interaction = Args._Interaction;
    bTrainingMode = Args._TrainingMode;
    ForceVolatile(true); // The preview can restart or change phase outside Slate.
}

FReply SSnookerStrikePoint::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
    const auto State = Interaction.Pin();
    const FVector2D Center = FVector2D(Geometry.GetLocalSize()) * 0.5;
    const double Radius = Center.GetMin();
    if (!Aim.IsValid() || !State || Radius <= 0 || Event.GetEffectingButton() != EKeys::LeftMouseButton)
        return FReply::Unhandled();

    const FVector2D Local = Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition());
    const FVector2D Point((Local.X - Center.X) / Radius, (Center.Y - Local.Y) / Radius);
    return Aim->SelectStrikePoint(Point, *State) ? FReply::Handled() : FReply::Unhandled();
}

FText SSnookerStrikePoint::GetFeedbackText() const
{
    if (!Aim.IsValid() || !Interaction.IsValid()) return FText::GetEmpty();
    switch (Aim->GetStrikeStatus())
    {
    case ESnookerStrikeStatus::Inactive:
    case ESnookerStrikeStatus::Reachable:
        return FText::GetEmpty();
    case ESnookerStrikeStatus::MiscueRisk:
        return NSLOCTEXT("SnookerStrike", "Risk", "Miscue risk");
    case ESnookerStrikeStatus::OffsetLimit:
        if (bTrainingMode) return NSLOCTEXT("SnookerStrike", "Offset", "Cue offset exceeded");
        break;
    case ESnookerStrikeStatus::TipClearance:
        if (bTrainingMode) return NSLOCTEXT("SnookerStrike", "Tip", "Tip overlaps rim");
        break;
    case ESnookerStrikeStatus::InvalidDraft:
        return NSLOCTEXT("SnookerStrike", "Invalid", "Invalid shot input");
    }
    return NSLOCTEXT("SnookerStrike", "Blocked", "Out of reach");
}

int32 SSnookerStrikePoint::OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
    FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
    const auto State = Interaction.Pin();
    const FVector2f Center = FVector2f(Geometry.GetLocalSize()) * 0.5f;
    const float Radius = Center.GetMin();
    if (!Aim.IsValid() || !Aim->GetDraft() || !State || Radius <= 0) return Layer;

    const bool bActive = ShouldBeEnabled(bParentEnabled) &&
        EnumHasAnyFlags(State->GetPermissions().Adjustments, ESnookerAdjustment::Spin);
    const auto Effect = bActive ? ESlateDrawEffect::None : ESlateDrawEffect::DisabledEffect;
    const FLinearColor Tint = Style.GetColorAndOpacityTint();
    auto Disc = [&](FVector2f Origin, float R, const FSlateBrush& Brush)
    {
        const FVector2f Extent(R, R);
        FSlateDrawElement::MakeBox(Elements, ++Layer,
            Geometry.ToPaintGeometry(Extent * 2.f, FSlateLayoutTransform(Origin - Extent)),
            &Brush, Effect, Tint * Brush.GetTint(Style));
    };

    static const FSlateRoundedBoxBrush Ball(FLinearColor(0.96f, 0.94f, 0.86f), FLinearColor(0.1f, 0.16f, 0.18f), 2.f);
    static const FSlateRoundedBoxBrush Guide(FLinearColor::Transparent, FLinearColor(0.12f, 0.22f, 0.24f, 0.3f), 1.f);
    static const FSlateRoundedBoxBrush Mark(FLinearColor(0.86f, 0.055f, 0.02f), FLinearColor(0.23f, 0.02f, 0.01f), 1.5f);
    Disc(Center, Radius, Ball);
    const float Reach = Radius * Aim->GetReachRadiusRatio();
    if (Reach > 0) Disc(Center, Reach, Guide);
    for (const FVector2f Axis : {FVector2f(1, 0), FVector2f(0, 1)})
    {
        const FVector2f Delta = Axis * (Radius * 0.93f);
        FSlateDrawElement::MakeLines(Elements, ++Layer, Geometry.ToPaintGeometry(),
            TArray<FVector2f>{Center - Delta, Center + Delta}, Effect, Tint * FLinearColor(0.12f, 0.22f, 0.24f, 0.45f));
    }
    const FVector2D Point = Aim->GetStrikePoint();
    Disc(Center + FVector2f(Point.X, -Point.Y) * Radius, Radius * 0.075f, Mark);

    const FText Feedback = GetFeedbackText();
    if (!Feedback.IsEmpty())
    {
        // Keep the message on the opposite half of the ball from the selected point.
        static const FSlateRoundedBoxBrush Badge(FLinearColor(0.03f, 0.07f, 0.09f), 5.f);
        const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle("Bold", 10);
        const auto Measure = FSlateApplicationBase::Get().GetRenderer()->GetFontMeasureService();
        const FVector2f Size(Measure->Measure(Feedback, Font));
        const FVector2f Padding(6.f, 3.f);
        const float Scale = FMath::Min(1.f, Radius * 1.7f / (Size.X + 2 * Padding.X));
        const FVector2f Origin = Center + FVector2f(0, Point.Y >= 0 ? Radius * 0.4f : -Radius * 0.4f)
            - Size * (0.5f * Scale);
        FSlateDrawElement::MakeBox(Elements, ++Layer,
            Geometry.ToPaintGeometry(Size + Padding * 2.f, FSlateLayoutTransform(Scale, Origin - Padding * Scale)),
            &Badge, Effect, Tint * Badge.GetTint(Style));
        FSlateDrawElement::MakeText(Elements, ++Layer, Geometry.ToPaintGeometry(Size, FSlateLayoutTransform(Scale, Origin)),
            Feedback, Font, Effect, Tint);
    }
    return Layer;
}
