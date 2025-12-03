// Fill out your copyright notice in the Description page of Project Settings.


#include "GameState/PNTGameStateBase.h"

#include "PoliceNThieves.h"

APNTGameStateBase::APNTGameStateBase()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT(""));
}

void APNTGameStateBase::HandleBeginPlay()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));
	
	Super::HandleBeginPlay();

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}

void APNTGameStateBase::OnRep_ReplicatedHasBegunPlay()
{
	PNT_LOG_NET(LogPNTNet, Log, TEXT("Begin"));
	
	Super::OnRep_ReplicatedHasBegunPlay();

	PNT_LOG_NET(LogPNTNet, Log, TEXT("End"));
}
