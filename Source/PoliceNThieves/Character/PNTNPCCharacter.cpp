// 간단한 NPC 캐릭터: 뛰어다니기/잠시 서 있기 행동 반복

#include "Character/PNTNPCCharacter.h"

#include "AIController.h"
#include "Blueprint/AIBlueprintHelperLibrary.h"
#include "NavigationSystem.h"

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
