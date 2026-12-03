#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ObjectiveTrackerWidget.generated.h"

class UPhotoSubjectComponent;

UCLASS()
class PHOTOSIM_API UObjectiveTrackerWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	void SetSubjects(const TArray<TObjectPtr<UPhotoSubjectComponent>>& InSubjects);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	TSharedRef<SWidget> MakeObjectiveRow(TWeakObjectPtr<UPhotoSubjectComponent> Subject) const;
	FText GetObjectiveRowText(TWeakObjectPtr<UPhotoSubjectComponent> Subject) const;
	FSlateColor GetObjectiveRowColor(TWeakObjectPtr<UPhotoSubjectComponent> Subject) const;

	FText GetTimerText() const;

	FSlateColor GetTimerColor() const;

	TArray<TWeakObjectPtr<UPhotoSubjectComponent>> Subjects;
};
