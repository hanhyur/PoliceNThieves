// Fill out your copyright notice in the Description page of Project Settings.


#include "PlayerState/PNTPlayerState.h"

#include "Net/UnrealNetwork.h"

void APNTPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, PlayerRole);
	DOREPLIFETIME(ThisClass, CollectedGemCount);
}
