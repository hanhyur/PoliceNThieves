// Fill out your copyright notice in the Description page of Project Settings.


#include "Component/PNTHPTextWidgetComponent.h"

#include "UI/UW_HPText.h"

void UPNTHPTextWidgetComponent::InitWidget()
{
	Super::InitWidget();

	UUW_HPText* HPText = Cast<UUW_HPText>(GetWidget());
	if (IsValid(HPText) == true)
	{
		HPText->SetOwningActor(GetOwner());
	}
}