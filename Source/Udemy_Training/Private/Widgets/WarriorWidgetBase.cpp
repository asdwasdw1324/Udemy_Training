// Copyright by MF


#include "Widgets/WarriorWidgetBase.h"
#include "Interfaces/PawnUIInterface.h"
#include "UI/HeroUIComponent.h"

void UWarriorWidgetBase::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (IPawnUIInterface* PawnUIInterface = Cast<IPawnUIInterface>(GetOwningPlayerPawn()))
	{
		if (UHeroUIComponent* HeroUIComponent = PawnUIInterface->GetHeroUIComponent())
		{
			BP_OnOwningHeroUIComponentInitialized(HeroUIComponent);
		}
		
	}
	
}

void UWarriorWidgetBase::InitEnemyCreateWidget(AActor* OwningEnemyActor)
{
	if (IPawnUIInterface* PawnUIInterface = Cast<IPawnUIInterface>(OwningEnemyActor))
	{
		UEnemyUIComponent* EnemyUIComponent = PawnUIInterface->GetEnemyUIComponent();

		if (!EnemyUIComponent)
		{
			// 内容配置错误（给非敌人 Actor 创建了敌人血条）：开发期提示，运行时跳过初始化。
			ensureMsgf(false, TEXT("Failed to extract an EnemyUIComponent from %s"), *GetNameSafe(OwningEnemyActor));
			return;
		}

		BP_OnOwningEnemyUIComponentInitialized(EnemyUIComponent);
	}
}
