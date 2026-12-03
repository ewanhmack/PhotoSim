#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "PhotoLibrarySubsystem.generated.h"

class UTexture2D;

DECLARE_MULTICAST_DELEGATE(FOnPhotoLibraryChanged);

USTRUCT()
struct FPhotoMetadata
{
	GENERATED_BODY()

	UPROPERTY()
	float Aperture = 0.f;

	UPROPERTY()
	float ShutterSpeed = 0.f;

	UPROPERTY()
	float ISO = 0.f;

	UPROPERTY()
	float FocalLengthMM = 0.f;

	UPROPERTY()
	FString CameraBodyName;

	UPROPERTY()
	FDateTime Timestamp = FDateTime::MinValue();
};

USTRUCT()
struct FPhotoRecord
{
	GENERATED_BODY()

	UPROPERTY()
	FGuid Id;

	UPROPERTY()
	TObjectPtr<UTexture2D> Texture = nullptr;

	UPROPERTY()
	FPhotoMetadata Metadata;

	UPROPERTY()
	bool bFavorite = false;
};

USTRUCT()
struct FPendingFilmRoll
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<FPhotoRecord> Shots;
};

UCLASS()
class PHOTOSIM_API UPhotoLibrarySubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	void AddPhoto(UTexture2D* Photo, const FPhotoMetadata& Metadata);

	const TArray<FPhotoRecord>& GetPhotos() const { return Photos; }

	void AddPendingFilmShot(const FGuid& RollId, UTexture2D* Photo, const FPhotoMetadata& Metadata);

	void DevelopRoll(const FGuid& RollId);

	void DeletePhoto(const FGuid& PhotoId);

	void ToggleFavorite(const FGuid& PhotoId);

	FOnPhotoLibraryChanged OnPhotoLibraryChanged;

private:
	UPROPERTY(Transient)
	TArray<FPhotoRecord> Photos;

	UPROPERTY(Transient)
	TMap<FGuid, FPendingFilmRoll> PendingRolls;
};
