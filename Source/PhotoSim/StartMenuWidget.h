#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "StartMenuWidget.generated.h"

UCLASS()
class PHOTOSIM_API UStartMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	FSimpleDelegate OnStartRequested;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	FReply OnStartClicked();
};
