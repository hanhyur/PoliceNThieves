// Fill out your copyright notice in the Description page of Project Settings.


#include "GameState/PNTGameStateBase.h"

#include "Net/UnrealNetwork.h"

void APNTGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, AlivePlayerControllerCount);
	DOREPLIFETIME(ThisClass, MatchState);
}
