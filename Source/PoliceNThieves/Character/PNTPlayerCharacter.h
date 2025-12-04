// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "InputActionValue.h"
#include "PNTPlayerCharacter.generated.h"

class UCameraComponent;
class USpringArmComponent;
class UInputMappingContext;
class UInputAction;
class UAnimMontage;
class UPNTStatusComponent;
class UPNTHPTextWidgetComponent;
class UUW_HPText;

UCLASS()
class POLICENTHIEVES_API APNTPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

#pragma region ACharacter Override

public:
	APNTPlayerCharacter();

	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	
	virtual void BeginPlay() override;

	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void Tick(float DeltaTime) override;
	
#pragma endregion
	
#pragma region PNTPlayerCharacter Components

public:
	FORCEINLINE USpringArmComponent* GetSpringArm() const { return SpringArm; }

	FORCEINLINE UCameraComponent* GetCamera() const { return Camera; }
	
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PNTPlayerCharacter|Components")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PNTPlayerCharacter|Components")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="DXPlayerCharacter|Components")
	TObjectPtr<UPNTStatusComponent> StatusComponent;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="DXPlayerCharacter|Components")
	TObjectPtr<UPNTHPTextWidgetComponent> HPTextWidgetComponent;

#pragma endregion

#pragma region Input
	
public:
	float GetCurrentAimPitch() const { return CurrentAimPitch; }
	
private:
	void HandleMoveInput(const FInputActionValue& InValue);

	void HandleLookInput(const FInputActionValue& InValue);

	void HandleLandMineInput(const FInputActionValue& InValue);

	UFUNCTION(Server, Unreliable)
	void ServerRPCUpdateAimValue(const float& InAimPitchValue);

	void HandleMeleeAttackInput(const FInputActionValue& InValue);

	/** 로컬 플레이어/역할에 따라 HP 위젯 노출 결정 */
	void UpdateHPWidgetVisibility();

	/** HP 위젯 처리 여부(역할 미확정 시 중복 파괴 방지) */
	bool bHPWidgetEvaluated = false;
	
protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PNTPlayerCharacter|Input")
	TObjectPtr<UInputMappingContext> InputMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PNTPlayerCharacter|Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PNTPlayerCharacter|Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PNTPlayerCharacter|Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PNTPlayerCharacter|Input")
	TObjectPtr<UInputAction> LandMineAction;

	UPROPERTY(Replicated)
	float CurrentAimPitch = 0.f;

	float PreviousAimPitch = 0.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="PNTPlayerCharacter|Input")
	TObjectPtr<UInputAction> MeleeAttackAction;
	
#pragma endregion

#pragma region LandMine

private:
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerRPCSpawnLandMine();

protected:
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TSubclassOf<AActor> LandMineClass;
	
#pragma endregion

#pragma region Attack

public:
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;
	
	void CheckMeleeAttackHit();

	UFUNCTION()
	void OnDeath();

private:
	void DrawDebugMeleeAttack(const FColor& DrawColor, FVector TraceStart, FVector TraceEnd, FVector Forward);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerRPCMeleeAttack(float InStartMeleeAttackTime);
	
	UFUNCTION(NetMulticast, Unreliable)
	void MulticastRPCMeleeAttack();
	
	UFUNCTION()
	void OnRep_CanAttack();
	
	void PlayMeleeAttackMontage();

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerRPCPerformMeleeHit(ACharacter* InDamagedCharacters, float InCheckTime);

	UFUNCTION(Client, Unreliable)
	void ClientRPCPlayMeleeAttackMontage(APNTPlayerCharacter* InTargetCharacter);

	/** 사망 시 래그돌 처리 */
	void EnterRagdoll();
	
protected:
	UPROPERTY(ReplicatedUsing = OnRep_CanAttack)
	uint8 bCanAttack : 1;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	TObjectPtr<UAnimMontage> MeleeAttackMontage;

	float MeleeAttackMontagePlayTime;

	float LastStartMeleeAttackTime;

	float MeleeAttackTimeDifference;

	float MinAllowedTimeForMeleeAttack;
	
#pragma endregion

#pragma region HPWidget
	
public:
	void SetHPTextWidget(UUW_HPText* InHPTextWidget);

	void TakeBuff(float InBuffValue);
	
#pragma endregion
	
};
