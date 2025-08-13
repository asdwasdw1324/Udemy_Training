// Copyright by MF


#include "BasePlayerController.h"

ABasePlayerController::ABasePlayerController()
{
	HeroTeamId = FGenericTeamId(0);
}

FGenericTeamId ABasePlayerController::GetGenericTeamId() const
{
	return HeroTeamId;
}
