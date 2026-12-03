#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PhotoSimGameState.h"
#include "EndOfRoundWidget.generated.h"

UCLASS()
class PHOTOSIM_API UEndOfRoundWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	FSimpleDelegate OnRestartRequested;

	void SetOutcome(EPhotoSimRoundState InOutcome, int32 InObjectivesCompleted, int32 InObjectivesTotal);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	FReply OnRestartClicked();
	FText GetHeadlineText() const;
	FText GetSubtitleText() const;

	EPhotoSimRoundState Outcome = EPhotoSimRoundState::InProgress;
	int32 ObjectivesCompleted = 0;
	int32 ObjectivesTotal = 0;
};
