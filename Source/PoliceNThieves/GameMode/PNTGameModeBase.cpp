// Fill out your copyright notice in the Description page of Project Settings.


#include "GameMode/PNTGameModeBase.h"

#include "PoliceNThieves.h"

APNTGameModeBase::APNTGameModeBase()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT(""));
}

void APNTGameModeBase::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId,
                                FString& ErrorMessage)
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));

	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

	// ErrorMessage = TEXT("The server is currently full. Please try again later.");

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}

APlayerController* APNTGameModeBase::Login(UPlayer* NewPlayer, ENetRole InRemoteRole, const FString& Portal,
                                           const FString& Options, const FUniqueNetIdRepl& UniqueId,
                                           FString& ErrorMessage)
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));

	APlayerController* LoginPlayerController = Super::Login(NewPlayer, InRemoteRole, Portal, Options, UniqueId,
	                                                        ErrorMessage);

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));

	return LoginPlayerController;
}

void APNTGameModeBase::PostLogin(APlayerController* NewPlayer)
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));

	Super::PostLogin(NewPlayer);

	UNetDriver* ServerNetDriver = GetNetDriver();
	if (IsValid(ServerNetDriver) == true)
	{
		if (ServerNetDriver->ClientConnections.Num() == 0)
		{
			PNT_LOG_NET(LogPNTNet, Log, TEXT("There is no client connection."));
		}
		else
		{
			for (const auto& ClientConnection : ServerNetDriver->ClientConnections)
			{
				if (IsValid(ClientConnection) == true)
				{
					PNT_LOG_NET(LogPNTNet, Log, TEXT("Client Connection: %s"), *ClientConnection->GetName());
				}
			}
		}
	}
	else
	{
		PNT_LOG_NET(LogPNTNet, Log, TEXT("ServerNetDriver is invalid."));
	}

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End")); 
}

void APNTGameModeBase::StartPlay()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}
