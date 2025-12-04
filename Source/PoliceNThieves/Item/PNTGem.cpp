// 보석 액터: 도둑만 획득 가능하며, 5개를 모으면 즉시 승리

#include "Item/PNTGem.h"

#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Character/PNTPlayerCharacter.h"
#include "Controller/PNTPlayerController.h"
#include "GameMode/PNTGameModeBase.h"
#include "PlayerState/PNTPlayerState.h"
#include "Kismet/GameplayStatics.h"

APNTGem::APNTGem()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;

	SphereComponent = CreateDefaultSubobject<USphereComponent>(TEXT("SphereComponent"));
	SphereComponent->InitSphereRadius(60.f);
	SphereComponent->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SphereComponent->SetCollisionObjectType(ECC_WorldDynamic);
	SphereComponent->SetCollisionResponseToAllChannels(ECR_Ignore);
	SphereComponent->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	SphereComponent->SetGenerateOverlapEvents(true);
	SphereComponent->SetCanEverAffectNavigation(false);
	RootComponent = SphereComponent;

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(RootComponent);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetCanEverAffectNavigation(false);
}

void APNTGem::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(SphereComponent) == true)
	{
		SphereComponent->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::OnOverlapBegin);
	}

	// 클라이언트에서만 가시성 처리 (도둑 전용)
	if (GetNetMode() != NM_DedicatedServer)
	{
		UpdateVisibilityForLocalPlayer();

		// 역할 복제가 늦게 도달할 경우를 대비해 짧게 폴링
		GetWorld()->GetTimerManager().SetTimer(VisibilityCheckTimerHandle, this, &ThisClass::UpdateVisibilityForLocalPlayer, 0.5f, true);
	}
}

void APNTGem::OnOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
                             UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep,
                             const FHitResult& SweepResult)
{
	// 서버에서만 획득 로직 처리
	if (HasAuthority() == false)
	{
		return;
	}

	APNTPlayerCharacter* OverlappedCharacter = Cast<APNTPlayerCharacter>(OtherActor);
	if (IsValid(OverlappedCharacter) == false)
	{
		return;
	}

	APNTPlayerState* PlayerState = OverlappedCharacter->GetPlayerState<APNTPlayerState>();
	if (IsValid(PlayerState) == false || PlayerState->PlayerRole != EPlayerRole::Thief)
	{
		return; // 도둑만 획득 가능
	}

	APNTPlayerController* PlayerController = OverlappedCharacter->GetController<APNTPlayerController>();

	// 보석 카운트 증가 (플레이어별 독립)
	++PlayerState->CollectedGemCount;

	// 현재 진행 상황 알림
	if (IsValid(PlayerController) == true)
	{
		const int32 TargetCount = 5;
		const FString GemNotification = FString::Printf(TEXT("보석 %d / %d"), PlayerState->CollectedGemCount, TargetCount);
		PlayerController->NotificationText = FText::FromString(GemNotification);
	}

	// 승리 체크
	APNTGameModeBase* GameMode = Cast<APNTGameModeBase>(GetWorld()->GetAuthGameMode());
	if (IsValid(GameMode) == true)
	{
		GameMode->HandleThiefGemCollected(PlayerController, PlayerState->CollectedGemCount);
	}

	// 획득 후 제거
	Destroy();
}

void APNTGem::UpdateVisibilityForLocalPlayer()
{
	// 서버는 가시성 처리 불필요
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	APlayerController* LocalPC = UGameplayStatics::GetPlayerController(this, 0);
	if (IsValid(LocalPC) == false)
	{
		return;
	}

	APNTPlayerState* PS = LocalPC->GetPlayerState<APNTPlayerState>();
	if (IsValid(PS) == false || PS->PlayerRole == EPlayerRole::None)
	{
		return;
	}

	const bool bIsThief = (PS->PlayerRole == EPlayerRole::Thief);

	// 도둑만 보이도록 전체 액터 가시성 및 메시 가시성 설정
	SetActorHiddenInGame(!bIsThief);
	SetActorEnableCollision(bIsThief);
	MeshComponent->SetVisibility(bIsThief, true);

	// 역할이 확정되면 폴링 종료
	if (VisibilityCheckTimerHandle.IsValid())
	{
		GetWorld()->GetTimerManager().ClearTimer(VisibilityCheckTimerHandle);
	}
}
