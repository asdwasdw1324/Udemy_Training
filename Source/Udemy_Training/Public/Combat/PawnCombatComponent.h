// Copyright by MF

#pragma once

#include "CoreMinimal.h"
#include "PawnExtensionComponentBase.h"
#include "GameplayTagContainer.h"
#include "PawnCombatComponent.generated.h"

//Pawn combat component to provide basic combat functionality for pawns
//Include register spawned weapon, get current equipped weapon, get carried weapon by tag, etc.

class AWarriorBaseWeapon;

// 当前装备武器发生变化时广播：NewWeapon 为新装备的武器，OldWeapon 为被替换或卸下的武器。
// 外部对象（例如英雄角色的朝向模式）订阅该事件即可，不需要在 Tick 里逐帧查询。
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCurrentEquippedWeaponChanged, AWarriorBaseWeapon* /*NewWeapon*/, AWarriorBaseWeapon* /*OldWeapon*/);

UENUM(BlueprintType)
enum class EToggleDamageType : uint8
{
	CurrentEquippedWeapon,
	LeftHandWeapon,
	RightHandWeapon
};

/**
 * 
 */
UCLASS()
class UDEMY_TRAINING_API UPawnCombatComponent : public UPawnExtensionComponentBase
{
	GENERATED_BODY()

public:
	//After registering weapon by tag, it will be added to CharacterCarriedWeaponMap
	UFUNCTION(BlueprintCallable, Category = "Warrior|Combat")
	void RegisterSpawnedWeapon(FGameplayTag InWeaponTagToRegister, AWarriorBaseWeapon* InWeaponToRegister, bool bRegisterAsEquippedWeapon = false);

	//Below are functions to get carried weapon by tag from CharacterCarriedWeaponMap
	UFUNCTION(BlueprintCallable, Category = "Warrior|Combat")
	AWarriorBaseWeapon* GetCharacterCarriedWeaponByTag(FGameplayTag InWeaponTagToGet) const;

	//Define a current equipped weapon tag and below function to get current equipped weapon from CharacterCarriedWeaponMap
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Warrior|Combat")
	FGameplayTag CurrentEquippedWeaponTag;

	UFUNCTION(BlueprintCallable, Category = "Warrior|Combat")
	AWarriorBaseWeapon* GetCharacterCurrentEquippedWeapon() const;

	//统一的装备武器入口：写入 CurrentEquippedWeaponTag 并广播 OnCurrentEquippedWeaponChanged。
	//蓝图侧也必须走这个函数，直接写属性不会触发通知。
	UFUNCTION(BlueprintCallable, Category = "Warrior|Combat")
	void SetCurrentEquippedWeaponTag(FGameplayTag InWeaponTag);

	//当前装备武器变化事件，替代逐帧轮询。
	FOnCurrentEquippedWeaponChanged OnCurrentEquippedWeaponChanged;

	//Toggle weapon collision
	UFUNCTION(BlueprintCallable, Category = "Warrior|Combat")
	void ToggleWeaponCollision(bool bShouldEnable, EToggleDamageType ToggleDamageType = EToggleDamageType::CurrentEquippedWeapon);

	virtual void OnHitTargetActor(AActor* HitActor);
	virtual void OnWeaponPulledFromTargetActor(AActor* InteractedActor);

protected:
	TArray<AActor*> OverlappedActors;
	
private:
	//CharacterCarriedWeaponMap is a map to store all registered weapons by tag
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Warrior|Combat", meta = (AllowPrivateAccess = "true"))
	TMap<FGameplayTag, AWarriorBaseWeapon*> CharacterCarriedWeaponMap;
	
};
