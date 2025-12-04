// 보석 액터: 도둑만 획득 가능하며, 5개를 모으면 즉시 승리

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PNTGem.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class APNTPlayerState;

UCLASS()
class POLICENTHIEVES_API APNTGem : public AActor
{
	GENERATED_BODY()

public:
	APNTGem();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp,
	                    int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** 클라이언트별(로컬 플레이어) 보석 가시성 갱신: 도둑만 보이게 */
	void UpdateVisibilityForLocalPlayer();

protected:
	/** 충돌 감지용 컴포넌트 (트리거) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<USphereComponent> SphereComponent;

	/** 시각화용 메시 (에디터에서 설정) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	FTimerHandle VisibilityCheckTimerHandle;
};
