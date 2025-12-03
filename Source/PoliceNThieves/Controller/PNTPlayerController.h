// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "PNTPlayerController.generated.h"

/**
 * 
 */
UCLASS()
class POLICENTHIEVES_API APNTPlayerController : public APlayerController
{
	GENERATED_BODY()

#pragma region APlayerController override

public:
	APNTPlayerController();

	virtual void PostNetInit() override;

	virtual void OnActorChannelOpen(class FInBunch& InBunch, class UNetConnection* Connection) override;

	virtual void PostInitializeComponents() override;

	virtual void BeginPlay() override;

	virtual void OnPossess(APawn* InPawn) override;

#pragma endregion
	
};
