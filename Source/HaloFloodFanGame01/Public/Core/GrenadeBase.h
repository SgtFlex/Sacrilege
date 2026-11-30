// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/DamageableInterface.h"
#include "GameplayTagAssetInterface.h"
#include "Interfaces/PickupInterface.h"
#include "GameFramework/Actor.h"
#include "GrenadeBase.generated.h"

class UForceFeedbackAttenuation;
class USphereComponent;
class UImage;
class UProjectileMovementComponent;
class UPickupComponent;
class UNiagaraSystem;
UCLASS(Abstract)
class HALOFLOODFANGAME01_API AGrenadeBase : public AActor, public IPickupInterface, public IDamageableInterface, public IGameplayTagAssetInterface
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AGrenadeBase();

	UPROPERTY(EditAnywhere)
	float ArmedAutoDetonateTime = 30;

	UPROPERTY(EditAnywhere)
	float FuseTime = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (ExposeOnSpawn))
	bool bArmed = false;

	bool FuseStarted = false;

	UPROPERTY(EditAnywhere)
	float InnerExplosionRadius = 300;
	
	UPROPERTY(EditAnywhere)
	float OuterExplosionRadius = 1000;

	UPROPERTY(EditAnywhere)
	float ExplosionDamageFalloff = 5;

	UPROPERTY(EditAnywhere)
	float MinExplosionDamage = 25;
	
	UPROPERTY(EditAnywhere)
	float MaxExplosionDamage = 150;

	UPROPERTY(EditAnywhere)
	float ExplosionForce = 50000;

	UPROPERTY(EditAnywhere)
	USoundBase* ThrowSFX;

	UPROPERTY(EditAnywhere)
	UNiagaraSystem* ExplosionPFX;

	UPROPERTY(EditAnywhere)
	USoundBase* ExplosionSFX;

	UPROPERTY(EditAnywhere)
	USoundBase* PickupSFX;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UStaticMeshComponent* Mesh;

	FTimerHandle MaxArmTimer;

	FTimerHandle FuseTimer;

	UPROPERTY(EditAnywhere)
	UPickupComponent* PickupComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly)
	UProjectileMovementComponent* ProjectileMovementComponent;

	UPROPERTY(EditAnywhere)
	UTexture2D* GrenadeIcon;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite)
	UMaterialInterface* ExplosionDecal;

	UPROPERTY(EditDefaultsOnly)
	UForceFeedbackEffect* ExplosionFeedback;

	UPROPERTY(EditDefaultsOnly)
	UForceFeedbackAttenuation* ExplosionFeedbackAttenuation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "GameplayTags")
	FGameplayTagContainer GameplayTags;
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void Explode();

	UFUNCTION(BlueprintCallable, Server, Reliable)
	void SV_Explode();

	UFUNCTION(BlueprintCallable, NetMulticast, Reliable)
	void MC_Explode();

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void SetArmed(bool NewArmed = false);

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable)
	void StartFuse(float NewFuseTime = 4);

	UFUNCTION(BlueprintNativeEvent)
	void OnCollide(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit );
	
	UFUNCTION()
	virtual void Pickup(ACharacterBase* Character) override;

	UFUNCTION()
	virtual float CustomOnTakeAnyDamage(float DamageAmount, FVector Force, AController* EventInstigator, AActor* DamageCauser) override;

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	float CustomTakeDamage(float Damage, FVector Force, AController* EventInstigator = nullptr, AActor* DamageCauser = nullptr);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	float CustomTakePointDamage(float Damage, FVector Direction, const FHitResult& HitInfo, float Force, AController* EventInstigator = nullptr, AActor* DamageCauser = nullptr);

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent)
	float CustomTakeRadialDamage(FVector Origin, float Radius, float Force, const FHitResult& HitInfo, FRadialDamageEvent const& RadialDamageEvent, float MinimumRadius, AController* EventInstigator = nullptr, AActor* DamageCauser = nullptr);

	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override { TagContainer = GameplayTags; return; }
};
