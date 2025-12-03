// Fill out your copyright notice in the Description page of Project Settings.


#include "Controller/PNTPlayerController.h"

#include "PoliceNThieves.h"

APNTPlayerController::APNTPlayerController()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT(""));
}

void APNTPlayerController::PostNetInit()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));

	Super::PostNetInit();

	if (IsLocalController() == true)
	{
		UNetDriver* ClientNetDriver = GetNetDriver();
		if (IsValid(ClientNetDriver) == true)
		{
			UNetConnection* ServerConnection = ClientNetDriver->ServerConnection;
			if (IsValid(ServerConnection) == true)
			{
				PNT_LOG_NET(LogPNTNet, Log, TEXT("Server Connection: %s"), *ClientNetDriver->ServerConnection->GetName());
			}
			else
			{
				PNT_LOG_NET(LogPNTNet, Log, TEXT("There is no server connection."));
			}
		}
		else
		{
			PNT_LOG_NET(LogPNTNet, Log, TEXT("ClientNetDriver is invalid."));
		}
	}

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}

void APNTPlayerController::OnActorChannelOpen(class FInBunch& InBunch, class UNetConnection* Connection)
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));

	Super::OnActorChannelOpen(InBunch, Connection);

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}

void APNTPlayerController::PostInitializeComponents()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));

	Super::PostInitializeComponents();

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}

void APNTPlayerController::BeginPlay()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));

	Super::BeginPlay();

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}

void APNTPlayerController::OnPossess(APawn* InPawn)
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));
	
	Super::OnPossess(InPawn);

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}
