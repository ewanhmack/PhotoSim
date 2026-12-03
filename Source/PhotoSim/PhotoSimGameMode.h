#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PhotoSimGameMode.generated.h"

class UPhotoSubjectComponent;

UCLASS(minimalapi)
class APhotoSimGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	APhotoSimGameMode();

	UPROPERTY(EditAnywhere, Category = "Round")
	float TimeLimitSeconds = 300.f;

	UPROPERTY(EditAnywhere, Category = "Round")
	float TimerTickInterval = 0.25f;

	UFUNCTION(BlueprintCallable, Category = "Round")
	void StartRound();

	void TryCaptureObjectiveAt(const FVector& Location, const FVector& Forward);

	const TArray<TObjectPtr<UPhotoSubjectComponent>>& GetSubjects() const { return Subjects; }

protected:
	virtual void BeginPlay() override;

private:
	void HandleSubjectCaptured();
	void TickRoundTimer();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPhotoSubjectComponent>> Subjects;

	FTimerHandle RoundTimerHandle;
};
