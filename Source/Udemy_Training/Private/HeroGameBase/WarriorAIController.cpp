// Copyright by MF


#include "HeroGameBase/WarriorAIController.h"

#include "Navigation/CrowdFollowingComponent.h"
#include "DebugHelper.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AISenseConfig_Sight.h"

AWarriorAIController::AWarriorAIController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UCrowdFollowingComponent>("PathFollowingComponent"))
{
	if (UCrowdFollowingComponent* CrowdComp = Cast<UCrowdFollowingComponent>(GetPathFollowingComponent()))
	{
		Debug::Print(TEXT("CrowdFollowingComponent is valid"), FColor::Green);
	}

	AISenseConfig_SIght = CreateDefaultSubobject<UAISenseConfig_Sight>("EnemySenseConfig_Sight");
	AISenseConfig_SIght->DetectionByAffiliation.bDetectEnemies = true;
	AISenseConfig_SIght->DetectionByAffiliation.bDetectFriendlies = false;
	AISenseConfig_SIght->DetectionByAffiliation.bDetectNeutrals = false;
	AISenseConfig_SIght->SightRadius = 5000.0f;
	// 丢失视野半径必须大于视野半径，否则 AI 会立刻丢失目标（0 表示从未真正失去视线）。
	AISenseConfig_SIght->LoseSightRadius = 6000.0f;
	AISenseConfig_SIght->PeripheralVisionAngleDegrees = 360.0f;

	EnemyPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>("EnemyPerceptionComponent");
	EnemyPerceptionComponent->ConfigureSense(*AISenseConfig_SIght);
	EnemyPerceptionComponent->SetDominantSense(UAISenseConfig_Sight::StaticClass());
	EnemyPerceptionComponent->OnTargetPerceptionUpdated.AddUniqueDynamic(this, &AWarriorAIController::OnEnemyPerceptionUpdated);

	AAIController::SetGenericTeamId(FGenericTeamId(1));
}

ETeamAttitude::Type AWarriorAIController::GetTeamAttitudeTowards(const AActor& Other) const
{
	// 非 Pawn 目标（可破坏物、道具等）没有队伍归属，沿用原逻辑落到 Friendly 兜底，避免空解引用。
	const APawn* PawnToCheck = Cast<const APawn>(&Other);

	if (!PawnToCheck)
	{
		return ETeamAttitude::Friendly;
	}

	const IGenericTeamAgentInterface* OtherTeamAgent = Cast<const IGenericTeamAgentInterface>(PawnToCheck->GetController());

	if (OtherTeamAgent && OtherTeamAgent->GetGenericTeamId() != GetGenericTeamId())
	{
		return ETeamAttitude::Hostile;
	}

	return ETeamAttitude::Friendly;
}

void AWarriorAIController::OnEnemyPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus)
{
	if (!Actor)
	{
		return;
	}

	UBlackboardComponent* BlackboardComponent = GetBlackboardComponent();

	if (!BlackboardComponent)
	{
		return;
	}

	if (Stimulus.WasSuccessfullySensed())
	{
		BlackboardComponent->SetValueAsObject(FName("TargetActor"), Actor);
	}
	// LoseSightRadius 生效后会收到失焦回调：只有当前目标就是该 Actor 时才清空，
	// 避免 AI 一直追一个已经看不见的目标。
	else if (BlackboardComponent->GetValueAsObject(FName("TargetActor")) == Actor)
	{
		BlackboardComponent->ClearValue(FName("TargetActor"));
	}
}
