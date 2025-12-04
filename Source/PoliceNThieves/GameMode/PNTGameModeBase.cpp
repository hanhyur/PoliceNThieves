// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/PNTGameModeBase.h"

#include "Controller/PNTPlayerController.h"
#include "GameState/PNTGameStateBase.h"
#include "PlayerState/PNTPlayerState.h"

#include "Kismet/GameplayStatics.h"
#include "Math/UnrealMathUtility.h"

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
				NotificationString = FString::Printf(TEXT(""));

				PNTGameState->MatchState = EMatchState::Playing;

				AssignRolesForMatchStart();
			}

			NotifyToAllPlayer(NotificationString);

			break;
		}
	case EMatchState::Playing:
		{
			PNTGameState->AlivePlayerControllerCount = AlivePlayerControllers.Num();

			FString NotificationString = FString::Printf(TEXT("%d / %d"), PNTGameState->AlivePlayerControllerCount,
			                                             PNTGameState->AlivePlayerControllerCount +
			                                             DeadPlayerControllers.Num());

			NotifyToAllPlayer(NotificationString);

			if (PNTGameState->AlivePlayerControllerCount <= 1)
			{
				PNTGameState->MatchState = EMatchState::Ending;

				AlivePlayerControllers[0]->ClientRPCShowGameResultWidget(1);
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
