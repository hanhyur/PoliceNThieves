// 간단한 NPC 캐릭터: 뛰어다니기/잠시 서 있기 행동 반복

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PNTNPCCharacter.generated.h"

UCLASS()
class POLICENTHIEVES_API APNTNPCCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	APNTNPCCharacter();

protected:
	virtual void BeginPlay() override;

	/** 다음 행동(이동/대기) 예약 */
	void ScheduleNextAction();

	/** 주변 랜덤 지점으로 이동 시작 */
	void MoveToRandomLocation();

	/** 이동/대기 주기를 제어하는 타이머 */
	FTimerHandle BehaviorTimerHandle;

protected:
	/** 이동 반경 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	float WanderRadius = 1200.f;

	/** 대기 시간 범위 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	FVector2D IdleTimeRange = FVector2D(1.5f, 3.5f);

	/** 이동 후 다음 행동까지 걸리는 시간 범위 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	FVector2D MoveTimeRange = FVector2D(3.f, 6.f);

	/** 체력 (경찰 공격 시 20씩 감소, 기본 20으로 1타 사망) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	float MaxHP = 20.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
	float CurrentHP = 20.f;

	/** 사망 여부 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="NPC")
	uint8 bIsDead : 1;

public:
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

protected:
	void Die();
};
