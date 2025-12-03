// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "PNTGameStateBase.generated.h"

/**
 * 
 */
UCLASS()
class POLICENTHIEVES_API APNTGameStateBase : public AGameStateBase
{
	GENERATED_BODY()

#pragma region AGameStateBase override

public:
	APNTGameStateBase();

	virtual void HandleBeginPlay() override;

	virtual void OnRep_ReplicatedHasBegunPlay() override;

#pragma endregion
	
};
