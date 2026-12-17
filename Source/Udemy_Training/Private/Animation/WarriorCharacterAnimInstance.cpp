// Copyright by MF


#include "Animation/WarriorCharacterAnimInstance.h"
#include "BaseHeroCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

void UWarriorCharacterAnimInstance::NativeInitializeAnimation()
{
	OwningCharacter = Cast<ABaseHeroCharacter>(TryGetPawnOwner());
	if (OwningCharacter)
	{
		OwningMovementComponent = OwningCharacter->GetCharacterMovement();
	}
}

void UWarriorCharacterAnimInstance::NativeThreadSafeUpdateAnimation(float DeltaSeconds)
{
	if (!OwningCharacter || !OwningMovementComponent)
	{
		return;
	}

	const FVector Velocity = OwningCharacter->GetVelocity();
	
	GroundSpeed = Velocity.Size2D();
	
	// 相对角色朝向的移动方向，范围 -180~180：0 = 正前，90 = 正右，180 = 正后。
	// 约定与 UKismetAnimationLibrary::CalculateDirection 一致，可直接接 blendspace 的 Direction 轴。
	Direction = 0.f;
	if (GroundSpeed > KINDA_SMALL_NUMBER)
	{
		const FVector LocalVelocity = OwningCharacter->GetActorRotation().UnrotateVector(Velocity);
		Direction = FMath::RadiansToDegrees(FMath::Atan2(LocalVelocity.Y, LocalVelocity.X));
	}

	bHasAcceleration = OwningMovementComponent->GetCurrentAcceleration().SizeSquared2D()>0.f;
}
