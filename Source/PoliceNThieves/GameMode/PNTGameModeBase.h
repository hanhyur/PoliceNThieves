// Game mode header: match flow, role assignment, gem/NPC spawning

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "PNTGameModeBase.generated.h"

class APNTPlayerController;
class APNTGem;
class APNTNPCCharacter;

UCLASS()
class POLICENTHIEVES_API APNTGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnMainTimerElapsed();

	void NotifyToAllPlayer(const FString& NotificationString);

	/** 매치 시작 시 한 명을 경찰, 나머지를 도둑으로 배정 */
	void AssignRolesForMatchStart();

	/** 매치 시작 시 도둑 수 * 목표 보석 수 만큼 스폰 */
	void SpawnGemsForMatchStart(int32 ThiefCount);

	/** 매치 시작 시 NPC를 규칙에 맞게 스폰 */
	void SpawnNPCsForMatchStart(int32 PlayerCount);

	/** 매치 시작 시 플레이어를 랜덤 위치로 이동 */
	void TeleportPlayersToRandomSpawns();

	/** 현재 매치에서 도둑 수 계산 */
	int32 GetCurrentThiefCount() const;

public:
	FTimerHandle MainTimerHandle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 WaitingTime = 15;

	int32 RemainWaitingTimeForPlaying = 15;

	int32 MinimumPlayerCountForPlaying = 2;

	void OnCharacterDead(APNTPlayerController* InController);

	/** 도둑이 보석을 획득했을 때 처리(아이템에서 호출) */
	void HandleThiefGemCollected(class APNTPlayerController* ThiefController, int32 CollectedCount);

	/** 플레이 타임아웃 처리 */
	void HandleThiefWinByTimeout();

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 EndingTime = 15;

	int32 RemainWaitingTimeForEnding = 15;

	/** 도둑 승리 조건: 필요 보석 개수 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 ThiefGemTargetCount = 5;

	/** 플레이 제한 시간(초) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	int32 PlayTimeLimitSeconds = 60;

	/** 현재 남은 플레이 시간(초) */
	int32 RemainPlayTimeSeconds = 60;

	/** 보석 스폰에 사용할 클래스 (메시는 에디터에서 설정) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="GemSpawn")
	TSubclassOf<APNTGem> GemActorClass;

	/** 보석 스폰 영역 박스 중심 위치 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="GemSpawn")
	FVector GemSpawnBoxOrigin = FVector::ZeroVector;

	/** 보석 스폰 영역 박스 반경 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="GemSpawn")
	FVector GemSpawnBoxExtent = FVector(2000.f, 2000.f, 300.f);

	/** NPC 스폰에 사용할 클래스 (메시는 에디터에서 설정) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="NPC")
	TSubclassOf<APNTNPCCharacter> NPCCharacterClass;

	/** NPC 스폰 영역 박스 중심 위치 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	FVector NPCSpawnBoxOrigin = FVector::ZeroVector;

	/** NPC 스폰 영역 박스 반경 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	FVector NPCSpawnBoxExtent = FVector(2000.f, 2000.f, 300.f);

	/** 플레이어 랜덤 스폰 박스 중심 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="PlayerSpawn")
	FVector PlayerSpawnBoxOrigin = FVector::ZeroVector;

	/** 플레이어 랜덤 스폰 박스 반경 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="PlayerSpawn")
	FVector PlayerSpawnBoxExtent = FVector(2000.f, 2000.f, 300.f);
	
protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<TObjectPtr<APNTPlayerController>> AlivePlayerControllers;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TArray<TObjectPtr<APNTPlayerController>> DeadPlayerControllers;

	UPROPERTY()
	TArray<TObjectPtr<APNTNPCCharacter>> SpawnedNPCs;
};
