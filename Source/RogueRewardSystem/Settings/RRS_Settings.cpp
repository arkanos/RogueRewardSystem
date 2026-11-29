// © at0mic Games

#include "RRS_Settings.h"

URRS_Settings::URRS_Settings()
{
	RewardDefinitionContentPaths.Add(FDirectoryPath(TEXT("/Game/GAS/Powerups")));
}

const URRS_Settings& URRS_Settings::Get()
{
	return *GetDefault<URRS_Settings>();
}

FPrimaryAssetType URRS_Settings::GetPrimaryAssetType() const
{
	return FPrimaryAssetType(PrimaryAssetType);
}
