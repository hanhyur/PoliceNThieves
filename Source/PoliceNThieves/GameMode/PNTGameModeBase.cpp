// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/PNTGameModeBase.h"

#include "Controller/PNTPlayerController.h"
#include "GameState/PNTGameStateBase.h"
#include "PlayerState/PNTPlayerState.h"
#include "Item/PNTGem.h"
#include "Character/PNTNPCCharacter.h"
#include "Character/PNTPlayerCharacter.h"

#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"
#include "Engine/World.h"



void APNTGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	APNTGameStateBase* PNTGameState = GetGameState<APNTGameStateBase>();
	if (IsValid(PNTGameState) == false)
	{
		return;
	}

	if (PNTGameState->MatchState != EMatchState::Waiting)
	{
		NewPlayer->SetLifeSpan(0.1f);
		return;
	}

	APNTPlayerController* NewPlayerController = Cast<APNTPlayerController>(NewPlayer);
	if (IsValid(NewPlayerController) == true)
	{
		AlivePlayerControllers.Add(NewPlayerController);

		NewPlayerController->NotificationText = FText::FromString(TEXT("Connected to the game server."));
	}
}

void APNTGameModeBase::Logout(AController* Exiting)
{
	Super::Logout(Exiting);

	APNTPlayerController* ExitingPlayerController = Cast<APNTPlayerController>(Exiting);
	if (IsValid(ExitingPlayerController) == true && AlivePlayerControllers.Find(ExitingPlayerController) != INDEX_NONE)
	{
		AlivePlayerControllers.Remove(ExitingPlayerController);
		DeadPlayerControllers.Add(ExitingPlayerController);
	}
}

void APNTGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	GetWorld()->GetTimerManager().SetTimer(MainTimerHandle, this, &ThisClass::OnMainTimerElapsed, 1.f, true);

	RemainWaitingTimeForPlaying = WaitingTime;

	RemainWaitingTimeForEnding = EndingTime;
}

void APNTGameModeBase::NotifyToAllPlayer(const FString& NotificationString)
{
	for (auto AlivePlayerController : AlivePlayerControllers)
	{
		AlivePlayerController->NotificationText = FText::FromString(NotificationString);
	}

	for (auto DeadPlayerController : DeadPlayerControllers)
	{
		DeadPlayerController->NotificationText = FText::FromString(NotificationString);
	}
}

void APNTGameModeBase::OnMainTimerElapsed()
{
	APNTGameStateBase* PNTGameState = GetGameState<APNTGameStateBase>();

	if (IsValid(PNTGameState) == false)
	{
		return;
	}

	switch (PNTGameState->MatchState)
	{
	case EMatchState::None:
		break;
	case EMatchState::Waiting:
		{
			FString NotificationString = FString::Printf(TEXT(""));

			if (AlivePlayerControllers.Num() < MinimumPlayerCountForPlaying)
			{
				NotificationString = FString::Printf(TEXT("Wait another players for playing."));

				RemainWaitingTimeForPlaying = WaitingTime;
			}
			else
			{
				NotificationString = FString::Printf(TEXT("Wait %d seconds for playing."), RemainWaitingTimeForPlaying);

				--RemainWaitingTimeForPlaying;
			}

			if (RemainWaitingTimeForPlaying <= 0)
			{
				PNTGameState->MatchState = EMatchState::Playing;

				AssignRolesForMatchStart();

				// 플레이 시간 제한 초기화
				RemainPlayTimeSeconds = PlayTimeLimitSeconds;

				// 플레이어를 랜덤 위치로 이동
				TeleportPlayersToRandomSpawns();

				// 도둑 수에 맞춰 보석 스폰
				SpawnGemsForMatchStart(GetCurrentThiefCount());

				// 플레이어 수에 맞춰 NPC 스폰
				SpawnNPCsForMatchStart(AlivePlayerControllers.Num());

				// 역할 부여 직후 빈 알림으로 덮어쓰지 않도록 바로 반환
				return;
			}

			NotifyToAllPlayer(NotificationString);

			break;
		}
	case EMatchState::Playing:
		{
			PNTGameState->AlivePlayerControllerCount = AlivePlayerControllers.Num();

			// 남은 시간 알림
			FString NotificationString = FString::Printf(TEXT("남은 시간: %d초"), RemainPlayTimeSeconds);

			NotifyToAllPlayer(NotificationString);

			// 시간 경과 체크
			--RemainPlayTimeSeconds;
			if (RemainPlayTimeSeconds <= 0)
			{
				HandleThiefWinByTimeout();
				break;
			}

			// 생존한 도둑이 없으면 경찰 승리
			const bool bAnyThiefAlive = AlivePlayerControllers.ContainsByPredicate([](const APNTPlayerController* Controller)
			{
				const APNTPlayerState* PS = Controller ? Controller->GetPlayerState<APNTPlayerState>() : nullptr;
				return IsValid(PS) && PS->PlayerRole == EPlayerRole::Thief;
			});

			if (bAnyThiefAlive == false)
			{
				PNTGameState->MatchState = EMatchState::Ending;

				// 경찰 승리 알림/결과
				for (APNTPlayerController* Controller : AlivePlayerControllers)
				{
					if (IsValid(Controller) == false)
					{
						continue;
					}

					const APNTPlayerState* PS = Controller->GetPlayerState<APNTPlayerState>();
					const bool bIsPolice = IsValid(PS) && PS->PlayerRole == EPlayerRole::Police;
					Controller->ClientRPCShowGameResultWidget(bIsPolice ? 1 : 2);
				}
			}

			break;
		}
	case EMatchState::Ending:
		{
			FString NotificationString = FString::Printf(TEXT("Waiting %d for returning to title."), RemainWaitingTimeForEnding);

			NotifyToAllPlayer(NotificationString);

			--RemainWaitingTimeForEnding;

			if (RemainWaitingTimeForEnding <= 0)
			{
				for (auto AliveController : AlivePlayerControllers)
				{
					AliveController->ClientRPCReturnToTitle();
				}
				for (auto DeadController : DeadPlayerControllers)
				{
					DeadController->ClientRPCReturnToTitle();
				}

				MainTimerHandle.Invalidate();

				FName CurrentLevelName = FName(UGameplayStatics::GetCurrentLevelName(this));
				UGameplayStatics::OpenLevel(this, CurrentLevelName, true, FString(TEXT("listen")));
				
				return;
			}

			break;
		}
	case EMatchState::End:
		break;
	default:
		break;
	}
}

void APNTGameModeBase::AssignRolesForMatchStart()
{
	if (AlivePlayerControllers.Num() <= 0)
	{
		return;
	}

	const int32 PoliceIndex = FMath::RandRange(0, AlivePlayerControllers.Num() - 1);

	for (int32 Index = 0; Index < AlivePlayerControllers.Num(); ++Index)
	{
		APNTPlayerController* PlayerController = AlivePlayerControllers[Index];
		if (IsValid(PlayerController) == false)
		{
			continue;
		}

		APNTPlayerState* PlayerState = PlayerController->GetPlayerState<APNTPlayerState>();
		if (IsValid(PlayerState) == false)
		{
			continue;
		}

		const bool bIsPolice = (Index == PoliceIndex);

		PlayerState->PlayerRole = bIsPolice ? EPlayerRole::Police : EPlayerRole::Thief;

		PlayerController->NotificationText = FText::FromString(bIsPolice ? TEXT("당신은 경찰입니다.") : TEXT("당신은 도둑입니다."));
	}
}

void APNTGameModeBase::OnCharacterDead(APNTPlayerController* InController)
{
	if (IsValid(InController) == false || AlivePlayerControllers.Find(InController) == INDEX_NONE)
	{
		return;
	}

	InController->ClientRPCShowGameResultWidget(AlivePlayerControllers.Num());

	AlivePlayerControllers.Remove(InController);
	DeadPlayerControllers.Add(InController);
}

void APNTGameModeBase::HandleThiefGemCollected(APNTPlayerController* ThiefController, int32 CollectedCount)
{
	APNTGameStateBase* PNTGameState = GetGameState<APNTGameStateBase>();
	if (IsValid(PNTGameState) == false || PNTGameState->MatchState != EMatchState::Playing)
	{
		return;
	}

	// 목표 개수에 도달하지 않았거나 이미 엔딩 상태인 경우 무시
	if (CollectedCount < ThiefGemTargetCount)
	{
		return;
	}

	PNTGameState->MatchState = EMatchState::Ending;
	RemainWaitingTimeForEnding = EndingTime;

	NotifyToAllPlayer(TEXT("도둑이 보석을 모두 모아 승리했습니다!"));

	// 승리자 결과
	if (IsValid(ThiefController) == true)
	{
		ThiefController->ClientRPCShowGameResultWidget(1);
	}

	// 나머지 플레이어 결과 (2위 처리)
	auto NotifyOthers = [ThiefController](const TArray<TObjectPtr<APNTPlayerController>>& Controllers)
	{
		for (APNTPlayerController* Controller : Controllers)
		{
			if (IsValid(Controller) == true && Controller != ThiefController)
			{
				Controller->ClientRPCShowGameResultWidget(2);
			}
		}
	};

	NotifyOthers(AlivePlayerControllers);
	NotifyOthers(DeadPlayerControllers);
}

void APNTGameModeBase::HandleThiefWinByTimeout()
{
	APNTGameStateBase* PNTGameState = GetGameState<APNTGameStateBase>();
	if (IsValid(PNTGameState) == false)
	{
		return;
	}

	PNTGameState->MatchState = EMatchState::Ending;
	RemainWaitingTimeForEnding = EndingTime;

	NotifyToAllPlayer(TEXT("시간 종료! 도둑 승리"));

	auto NotifyWithRole = [](const TArray<TObjectPtr<APNTPlayerController>>& Controllers, int32 ThiefRank, int32 PoliceRank)
	{
		for (APNTPlayerController* Controller : Controllers)
		{
			if (IsValid(Controller) == false)
			{
				continue;
			}

			const APNTPlayerState* PS = Controller->GetPlayerState<APNTPlayerState>();
			if (IsValid(PS) == false)
			{
				continue;
			}

			const bool bIsThief = PS->PlayerRole == EPlayerRole::Thief;
			Controller->ClientRPCShowGameResultWidget(bIsThief ? ThiefRank : PoliceRank);
		}
	};

	NotifyWithRole(AlivePlayerControllers, 1, 2);
	NotifyWithRole(DeadPlayerControllers, 1, 2);
}

void APNTGameModeBase::SpawnGemsForMatchStart(int32 ThiefCount)
{
	if (HasAuthority() == false)
	{
		return;
	}

	if (ThiefCount <= 0 || ThiefGemTargetCount <= 0)
	{
		return;
	}

	if (IsValid(GemActorClass) == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("GemActorClass is not set. Gems will not spawn."));
		return;
	}

	const int32 SpawnCount = ThiefCount * ThiefGemTargetCount;
	const float TraceHeight = 2000.f; // 상단에서 아래로 트레이스

	for (int32 Index = 0; Index < SpawnCount; ++Index)
	{
		// 스폰 박스 내 무작위 위치 선정
		const FVector RandomPoint = GemSpawnBoxOrigin + FVector(
			FMath::FRandRange(-GemSpawnBoxExtent.X, GemSpawnBoxExtent.X),
			FMath::FRandRange(-GemSpawnBoxExtent.Y, GemSpawnBoxExtent.Y),
			FMath::FRandRange(-GemSpawnBoxExtent.Z, GemSpawnBoxExtent.Z));

		// 지면 찾기 위한 라인트레이스
		const FVector TraceStart = RandomPoint + FVector(0.f, 0.f, TraceHeight);
		const FVector TraceEnd = RandomPoint - FVector(0.f, 0.f, TraceHeight);

		FHitResult HitResult;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GemSpawnTrace), false, this);
		bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, Params);

		FVector SpawnLocation = RandomPoint;
		if (bHit == true)
		{
			SpawnLocation = HitResult.Location;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		GetWorld()->SpawnActor<APNTGem>(GemActorClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
	}
}

int32 APNTGameModeBase::GetCurrentThiefCount() const
{
	int32 ThiefCount = 0;

	for (APNTPlayerController* Controller : AlivePlayerControllers)
	{
		if (IsValid(Controller) == false)
		{
			continue;
		}

		const APNTPlayerState* PlayerState = Controller->GetPlayerState<APNTPlayerState>();
		if (IsValid(PlayerState) == true && PlayerState->PlayerRole == EPlayerRole::Thief)
		{
			++ThiefCount;
		}
	}

	return ThiefCount;
}

void APNTGameModeBase::SpawnNPCsForMatchStart(int32 PlayerCount)
{
	if (HasAuthority() == false)
	{
		return;
	}

	// 규칙: 2명 플레이어일 때 NPC 8명, 플레이어가 1명 늘 때마다 NPC 1명 감소 => NPC = max(0, 10 - PlayerCount)
	const int32 NPCCount = FMath::Max(0, 10 - PlayerCount);

	if (NPCCount <= 0)
	{
		return;
	}

	if (IsValid(NPCCharacterClass) == false)
	{
		UE_LOG(LogTemp, Warning, TEXT("NPCCharacterClass is not set. NPCs will not spawn."));
		return;
	}

	SpawnedNPCs.Reset();
	const float TraceHeight = 2000.f;

	for (int32 Index = 0; Index < NPCCount; ++Index)
	{
		const FVector RandomPoint = NPCSpawnBoxOrigin + FVector(
			FMath::FRandRange(-NPCSpawnBoxExtent.X, NPCSpawnBoxExtent.X),
			FMath::FRandRange(-NPCSpawnBoxExtent.Y, NPCSpawnBoxExtent.Y),
			FMath::FRandRange(-NPCSpawnBoxExtent.Z, NPCSpawnBoxExtent.Z));

		const FVector TraceStart = RandomPoint + FVector(0.f, 0.f, TraceHeight);
		const FVector TraceEnd = RandomPoint - FVector(0.f, 0.f, TraceHeight);

		FHitResult HitResult;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(NPCSpawnTrace), false, this);
		bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, Params);

		FVector SpawnLocation = RandomPoint;
		if (bHit == true)
		{
			SpawnLocation = HitResult.Location;
		}

		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		APNTNPCCharacter* SpawnedNPC = GetWorld()->SpawnActor<APNTNPCCharacter>(NPCCharacterClass, SpawnLocation, FRotator::ZeroRotator, SpawnParams);
		if (IsValid(SpawnedNPC) == true)
		{
			SpawnedNPCs.Add(SpawnedNPC);
		}
	}
}

void APNTGameModeBase::TeleportPlayersToRandomSpawns()
{
	if (HasAuthority() == false)
	{
		return;
	}

	const float TraceHeight = 2000.f;

	for (APNTPlayerController* Controller : AlivePlayerControllers)
	{
		if (IsValid(Controller) == false)
		{
			continue;
		}

		APawn* Pawn = Controller->GetPawn();
		if (IsValid(Pawn) == false)
		{
			continue;
		}

		const FVector RandomPoint = PlayerSpawnBoxOrigin + FVector(
			FMath::FRandRange(-PlayerSpawnBoxExtent.X, PlayerSpawnBoxExtent.X),
			FMath::FRandRange(-PlayerSpawnBoxExtent.Y, PlayerSpawnBoxExtent.Y),
			FMath::FRandRange(-PlayerSpawnBoxExtent.Z, PlayerSpawnBoxExtent.Z));

		const FVector TraceStart = RandomPoint + FVector(0.f, 0.f, TraceHeight);
		const FVector TraceEnd = RandomPoint - FVector(0.f, 0.f, TraceHeight);

		FHitResult HitResult;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(PlayerSpawnTrace), false, this);
		bool bHit = GetWorld()->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, Params);

		FVector SpawnLocation = RandomPoint;
		if (bHit == true)
		{
			SpawnLocation = HitResult.Location;
		}

		Pawn->SetActorLocation(SpawnLocation, false, nullptr, ETeleportType::TeleportPhysics);
	}
}
