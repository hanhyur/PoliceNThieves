// 간단한 NPC 캐릭터: 뛰어다니기/잠시 서 있기 행동 반복

#include "Character/PNTNPCCharacter.h"

#include "AIController.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NavigationSystem.h"
#include "Components/CapsuleComponent.h"

APNTNPCCharacter::APNTNPCCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	// 기본 AI 설정
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
}

void APNTNPCCharacter::BeginPlay()
{
	Super::BeginPlay();

	CurrentHP = MaxHP;
	ScheduleNextAction();
}

void APNTNPCCharacter::ScheduleNextAction()
{
	// 50% 확률로 이동, 아니면 대기
	const bool bDoMove = FMath::RandBool();

	if (bDoMove)
	{
		MoveToRandomLocation();

		const float MoveDelay = FMath::FRandRange(MoveTimeRange.X, MoveTimeRange.Y);
		GetWorld()->GetTimerManager().SetTimer(BehaviorTimerHandle, this, &ThisClass::ScheduleNextAction, MoveDelay, false);
	}
	else
	{
		const float IdleDelay = FMath::FRandRange(IdleTimeRange.X, IdleTimeRange.Y);
		GetWorld()->GetTimerManager().SetTimer(BehaviorTimerHandle, this, &ThisClass::ScheduleNextAction, IdleDelay, false);
	}
}

void APNTNPCCharacter::MoveToRandomLocation()
{
	UNavigationSystemV1* NavSys = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (NavSys == nullptr)
	{
		return;
	}

	FNavLocation RandomLocation;
	const bool bFound = NavSys->GetRandomReachablePointInRadius(GetActorLocation(), WanderRadius, RandomLocation);
	if (bFound == false)
	{
		return;
	}

	AAIController* AICon = Cast<AAIController>(GetController());
	if (IsValid(AICon) == false)
	{
		return;
	}

	UAIBlueprintHelperLibrary::SimpleMoveToLocation(AICon, RandomLocation.Location);
}

float APNTNPCCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead == true)
	{
		return 0.f;
	}

	const float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (ActualDamage <= 0.f)
	{
		return 0.f;
	}

	CurrentHP -= ActualDamage;
	if (CurrentHP <= 0.f)
	{
		Die();
	}

	return ActualDamage;
}

void APNTNPCCharacter::Die()
{
	if (bIsDead == true)
	{
		return;
	}

	bIsDead = true;

	// AI 중지
	if (AAIController* AICon = Cast<AAIController>(GetController()))
	{
		AICon->StopMovement();
		AICon->UnPossess();
	}

	// 라그돌 처리
	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		// 물리 상태 복제가 되도록 설정 후 래그돌
		MeshComp->SetIsReplicated(true);
		MeshComp->SetSimulatePhysics(true);
		MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
	}

	// 캡슐 충돌 비활성화
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// 짧게 래그돌을 보여주고 제거
	SetLifeSpan(2.f);
}
