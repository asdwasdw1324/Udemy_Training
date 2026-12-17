// Copyright by MF


#include "Combat/PawnCombatComponent.h"
#include "WarriorBaseWeapon.h"
#include "Components/BoxComponent.h"

void UPawnCombatComponent::RegisterSpawnedWeapon(FGameplayTag InWeaponTagToRegister, AWarriorBaseWeapon* InWeaponToRegister, bool bRegisterAsEquippedWeapon)
{
	if (!InWeaponToRegister)
	{
		// 武器生成流程传空属于程序性错误：开发期提示，运行时直接返回，避免空解引用。
		ensureMsgf(false, TEXT("WeaponTag: %s to register is nullptr!"), *InWeaponTagToRegister.ToString());
		return;
	}

	if (AWarriorBaseWeapon** RegisteredWeapon = CharacterCarriedWeaponMap.Find(InWeaponTagToRegister))
	{
		if (*RegisteredWeapon == InWeaponToRegister)
		{
			// 同一个武器实例重复注册，委托已经绑好，直接忽略。
			return;
		}

		// 同一 tag 换成了新的武器实例：先断开旧武器的委托，
		// 否则旧武器会继续往本组件派发命中事件（delegate 孤儿）。
		if (AWarriorBaseWeapon* OldWeapon = *RegisteredWeapon)
		{
			OldWeapon->OnWeaponHitTarget.Unbind();
			OldWeapon->OnWeaponPulledFromTarget.Unbind();
		}
	}

	//Register weapon as carried weapon
	CharacterCarriedWeaponMap.Emplace(InWeaponTagToRegister, InWeaponToRegister);

	InWeaponToRegister->OnWeaponHitTarget.BindUObject(this, &UPawnCombatComponent::OnHitTargetActor);
	InWeaponToRegister->OnWeaponPulledFromTarget.BindUObject(this, &UPawnCombatComponent::OnWeaponPulledFromTargetActor);
	
	if (bRegisterAsEquippedWeapon)
	{
		SetCurrentEquippedWeaponTag(InWeaponTagToRegister);
	}
}

void UPawnCombatComponent::SetCurrentEquippedWeaponTag(FGameplayTag InWeaponTag)
{
	AWarriorBaseWeapon* OldWeapon = GetCharacterCurrentEquippedWeapon();

	CurrentEquippedWeaponTag = InWeaponTag;

	// 即使 tag 没变也广播：武器实例可能已经被替换，订阅方按最新结果重算即可（幂等）。
	OnCurrentEquippedWeaponChanged.Broadcast(GetCharacterCurrentEquippedWeapon(), OldWeapon);
}

AWarriorBaseWeapon* UPawnCombatComponent::GetCharacterCarriedWeaponByTag(const FGameplayTag InWeaponTagToGet) const
{
	if (CharacterCarriedWeaponMap.Contains(InWeaponTagToGet))
	{
		if (const auto FoundWeapon = CharacterCarriedWeaponMap.Find(InWeaponTagToGet))
		{
			return *FoundWeapon;
		}
	}
	return nullptr;
}

//Call the above function to get the current equipped weapon
AWarriorBaseWeapon* UPawnCombatComponent::GetCharacterCurrentEquippedWeapon() const
{
	if (!CurrentEquippedWeaponTag.IsValid())
	{
		return nullptr;
	}
	return GetCharacterCarriedWeaponByTag(CurrentEquippedWeaponTag);
}

//Related Combat Functions
void UPawnCombatComponent::ToggleWeaponCollision(bool bShouldEnable, EToggleDamageType ToggleDamageType)
{
	if (ToggleDamageType != EToggleDamageType::CurrentEquippedWeapon)
	{
		// 左右手武器尚未实现，显式提示，避免调用方误以为碰撞已经切换。
		ensureMsgf(false, TEXT("ToggleWeaponCollision does not support EToggleDamageType %d yet."), static_cast<int32>(ToggleDamageType));
		return;
	}

	AWarriorBaseWeapon* WeaponToToggle = GetCharacterCurrentEquippedWeapon();

	if (!WeaponToToggle)
	{
		// 未装备武器却要求开关碰撞属于战斗流程错误：开发期提示，运行时降级为返回。
		ensureMsgf(false, TEXT("There is no equipped weapon to toggle the collision for."));
		return;
	}

	UBoxComponent* WeaponCollisionBox = WeaponToToggle->GetWeaponCollisionBox();

	if (!WeaponCollisionBox)
	{
		ensureMsgf(false, TEXT("The weapon %s has no collision box to toggle."), *WeaponToToggle->GetName());
		return;
	}

	if (bShouldEnable)
	{
		WeaponCollisionBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		//Debug::Print(FString::Printf(TEXT("Weapon collision enabled for the weapon: %s"), *WeaponToToggle->GetName()), FColor::Green);
	}
	else
	{
		WeaponCollisionBox->SetCollisionEnabled(ECollisionEnabled::NoCollision); 

		OverlappedActors.Empty();
		//Debug::Print(FString::Printf(TEXT("Weapon collision disabled for the weapon: %s"), *WeaponToToggle->GetName()), FColor::Red);
	}
}

void UPawnCombatComponent::OnHitTargetActor(AActor* HitActor)
{
	//...
	//GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("Hit actor: %s"), *HitActor->GetName()));
}

void UPawnCombatComponent::OnWeaponPulledFromTargetActor(AActor* InteractedActor)
{
	//...
	//GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("Weapon pulled from actor: %s"), *InteractedActor->GetName()));
}
