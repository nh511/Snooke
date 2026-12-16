#pragma once

#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

class FSnookerPlayerStateMachine;
class USnookerCueAimComponent;

/** Orthographic view of the cue ball from the butt of the cue. Both bindings are weak. */
class SNOOKERGAME_API SSnookerStrikePoint final : public SLeafWidget
{
public:
    SLATE_BEGIN_ARGS(SSnookerStrikePoint) : _TrainingMode(false) {}
        SLATE_ARGUMENT(USnookerCueAimComponent*, Aim)
        SLATE_ARGUMENT(TSharedPtr<const FSnookerPlayerStateMachine>, Interaction)
        SLATE_ARGUMENT(bool, TrainingMode)
    SLATE_END_ARGS()

    void Construct(const FArguments& Args);
    FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    FText GetFeedbackText() const;

private:
    FVector2D ComputeDesiredSize(float) const override { return FVector2D(180, 180); }
    int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
        FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const override;

    TWeakObjectPtr<USnookerCueAimComponent> Aim;
    TWeakPtr<const FSnookerPlayerStateMachine> Interaction;
    bool bTrainingMode = false;
};
