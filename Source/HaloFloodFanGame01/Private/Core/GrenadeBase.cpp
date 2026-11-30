// Fill out your copyright notice in the Description page of Project Settings.


#include "Core/GrenadeBase.h"

#include "Interfaces/DamageableInterface.h"
#include "FunctionLibraries/MyCustomBlueprintFunctionLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "Components/PickupComponent.h"
#include "Subsystems/WorldCleanupManager.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"

// Sets default values
AGrenadeBase::AGrenadeBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	//CollisionMesh = CreateDefaultSubobject<USphereComponent>(FName("CollisionMesh"));
	//CollisionMesh->SetSimulatePhysics(true);
	
	
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>("Mesh");
	//Mesh->SetSimulatePhysics(true);
	SetRootComponent(Mesh);
	//Mesh->SetupAttachment(CollisionMesh);
	
	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>("ProjectileMovementComp");
	PickupComponent = CreateDefaultSubobject<UPickupComponent>("PickupComp");
	PickupComponent->SetupAttachment(GetRootComponent());
	PickupComponent->SetEnabled(true);

	
}

// Called when the game starts or when spawned
void AGrenadeBase::BeginPlay()
{
	Super::BeginPlay();
	Mesh->OnComponentHit.AddDynamic(this, &AGrenadeBase::OnCollide);

	//GetWorld()->GetSubsystem<UWorldCleanupManager>()->ManageWeapon(this);
	//Cast<AHaloGameState>(GetWorld()->GetGameState())->ManageWeapon(this);
}

// Called every frame
void AGrenadeBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}



void AGrenadeBase::Explode_Implementation()
{
	// if (ExplosionSFX) UGameplayStatics::PlaySoundAtLocation(GetWorld(), ExplosionSFX, GetActorLocation());
	// if (ExplosionPFX) UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ExplosionPFX, GetActorLocation());
	// TArray<AActor*> ActorsToIgnore;
	// UMyCustomBlueprintFunctionLibrary::FireExplosion(GetWorld(), ActorsToIgnore, GetActorLocation(), MaxExplosionDamage, MinExplosionDamage, OuterExplosionRadius, InnerExplosionRadius, ExplosionDamageFalloff, ExplosionForce, this, GetInstigatorController());
	// UGameplayStatics::SpawnForceFeedbackAtLocation(GetWorld(), ExplosionFeedback, GetActorLocation(), FRotator::ZeroRotator, false, 1, 0, ExplosionFeedbackAttenuation);
	// ADecalActor* DecalActor = GetWorld()->SpawnActor<ADecalActor>(ADecalActor::StaticClass(), GetActorLocation(), FRotator(0,0,0));
	// DecalActor->SetDecalMaterial(ExplosionDecal);
	// DecalActor->GetDecal()->DecalSize = FVector(512, 512, 512);
	// Cast<AHaloGameState>(GetWorld()->GetGameState())->ManageDecal(UGameplayStatics::SpawnDecalAtLocation(GetWorld(), ExplosionDecal, FVector(512, 512, 512), GetActorLocation()));
	// Destroy();
	if (HasAuthority()) SV_Explode();
}

void AGrenadeBase::SV_Explode_Implementation()
{
	
	TArray<AActor*> ActorsToIgnore;
	//ActorsToIgnore.Add(this);
	UMyCustomBlueprintFunctionLibrary::FireExplosion(ActorsToIgnore, GetActorLocation(), MaxExplosionDamage, MinExplosionDamage, OuterExplosionRadius, InnerExplosionRadius, ExplosionDamageFalloff, ExplosionForce, this, GetInstigatorController());
	MC_Explode();
}

void AGrenadeBase::MC_Explode_Implementation()
{
	if (ExplosionSFX) UGameplayStatics::PlaySoundAtLocation(GetWorld(), ExplosionSFX, GetActorLocation());
	if (ExplosionPFX) UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), ExplosionPFX, GetActorLocation());
	UGameplayStatics::SpawnForceFeedbackAtLocation(GetWorld(), ExplosionFeedback, GetActorLocation(), FRotator::ZeroRotator, false, 1, 0, ExplosionFeedbackAttenuation);
	GetWorld()->GetSubsystem<UWorldCleanupManager>()->ManageDecal(UGameplayStatics::SpawnDecalAtLocation(GetWorld(), ExplosionDecal, FVector(512, 512, 512), GetActorLocation(), FRotator(FMath::RandRange(-180, 180), 0,0)));
	Destroy();
}

void AGrenadeBase::SetArmed_Implementation(bool NewArmed)
{
	bArmed = NewArmed;
	PickupComponent->SetEnabled(!NewArmed);
	if (NewArmed)
	{
		if (!GetWorldTimerManager().TimerExists(MaxArmTimer))
		{
			GetWorldTimerManager().SetTimer(MaxArmTimer, this, &AGrenadeBase::Explode, ArmedAutoDetonateTime);
		}
		Mesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_PhysicsBody, ECollisionResponse::ECR_Block);
		Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh->SetSimulatePhysics(false);
		ProjectileMovementComponent->Activate();
		ProjectileMovementComponent->bSimulationEnabled = true;
		
	} else
	{
		Mesh->SetCollisionResponseToChannel(ECollisionChannel::ECC_PhysicsBody, ECollisionResponse::ECR_Ignore);
	}
}

void AGrenadeBase::StartFuse_Implementation(float NewFuseTime)
{
	SetArmed(true);
	FuseStarted = true;
	if (NewFuseTime > 0)
	{
		if (!GetWorldTimerManager().TimerExists(FuseTimer) || NewFuseTime < GetWorldTimerManager().GetTimerRemaining(FuseTimer))
		{
			GetWorldTimerManager().SetTimer(FuseTimer, this, &AGrenadeBase::Explode, NewFuseTime);
		}
	} else
	{
		Explode();
	}
}

void AGrenadeBase::OnCollide_Implementation(UPrimitiveComponent* HitComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!bArmed) return;
	StartFuse(FuseTime);
}

void AGrenadeBase::Pickup(ACharacterBase* Character)
{
	if (!Character->GameplayTags.HasTag(FGameplayTag::RequestGameplayTag(FName("Character.CanUseGrenades")))) return;
	IPickupInterface::Pickup(Character);
	
	if (Character->AddGrenade(GetClass(), 1))
	{
		Destroy();
	}
}

float AGrenadeBase::CustomOnTakeAnyDamage(float DamageAmount, FVector Force,
                               AController* EventInstigator, AActor* DamageCauser)
{
	IDamageableInterface::CustomOnTakeAnyDamage(DamageAmount, Force, EventInstigator, DamageCauser);
	if (EventInstigator) SetInstigator(EventInstigator->GetPawn());
	this->StartFuse(FMath::RandRange(0.25, 0.5));
	return DamageAmount;
}

float AGrenadeBase::CustomTakeDamage_Implementation(float Damage, FVector Force, AController* EventInstigator, AActor* DamageCauser)
{
	return CustomOnTakeAnyDamage(Damage, Force, EventInstigator, DamageCauser);
}


float AGrenadeBase::CustomTakePointDamage_Implementation(float Damage, FVector Direction, const FHitResult& HitInfo, float Force, AController* EventInstigator, AActor* DamageCauser)
{
	return CustomOnTakeAnyDamage(Damage, Direction * Force, EventInstigator, DamageCauser);
}

float AGrenadeBase::CustomTakeRadialDamage_Implementation(FVector Origin, float Radius, float Force, const FHitResult& HitInfo, FRadialDamageEvent const& RadialDamageEvent, float MinimumRadius, AController* EventInstigator, AActor* DamageCauser)
{
	Mesh->AddImpulse((HitInfo.ImpactPoint - Origin).GetSafeNormal()*Force);
	return CustomOnTakeAnyDamage(RadialDamageEvent.Params.BaseDamage, (GetActorLocation() - RadialDamageEvent.Origin).GetSafeNormal() * Force, EventInstigator, DamageCauser);
}
