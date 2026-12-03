#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PatrolNPC.generated.h"

UCLASS()
class PHOTOSIM_API APatrolNPC : public ACharacter
{
	GENERATED_BODY()

public:
	APatrolNPC();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol")
	TArray<FVector> PatrolPoints;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol")
	float PatrolSpeed = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol")
	float WaypointReachedTolerance = 50.f;

	static int32 ComputeNextWaypointIndex(int32 CurrentIndex, int32 NumWaypoints, bool& bForwardDirection);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	FVector OriginLocation;
	int32 CurrentWaypointIndex = 0;
	bool bMovingForward = true;
};
