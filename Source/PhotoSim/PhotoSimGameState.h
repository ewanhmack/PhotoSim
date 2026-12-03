#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "PhotoSimGameState.generated.h"

UENUM(BlueprintType)
enum class EPhotoSimRoundState : uint8
{
	InProgress,
	Won,
	Lost
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnRoundStateChanged, EPhotoSimRoundState );

UCLASS()
class PHOTOSIM_API APhotoSimGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Round")
	EPhotoSimRoundState RoundState = EPhotoSimRoundState::InProgress;

	UPROPERTY(BlueprintReadOnly, Category = "Round")
	int32 ObjectivesCompleted = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Round")
	int32 ObjectivesTotal = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Round")
	float TimeRemainingSeconds = 0.f;

	FOnRoundStateChanged OnRoundStateChanged;

	void InitRound(int32 InObjectivesTotal, float InTimeLimitSeconds);

	void NotifySubjectCaptured();

	void TickTimer(float DeltaSeconds);

private:
	void SetRoundState(EPhotoSimRoundState NewState);
};
