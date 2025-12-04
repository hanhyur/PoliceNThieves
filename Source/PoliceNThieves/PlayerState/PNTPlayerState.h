// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "PNTPlayerState.generated.h"

/** 플레이어 역할 종류 */
UENUM(BlueprintType)
enum class EPlayerRole : uint8
{
	None,
	Police,
	Thief
};

/**
 * 
 */
UCLASS()
class POLICENTHIEVES_API APNTPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 현재 플레이어의 역할(서버에서 설정, 클라이언트로 복제) */
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Role")
	EPlayerRole PlayerRole = EPlayerRole::None;

	/** 도둑이 모은 보석 개수(플레이어별 누적) */
	UPROPERTY(Replicated, VisibleAnywhere, BlueprintReadOnly, Category="Role")
	int32 CollectedGemCount = 0;
};
