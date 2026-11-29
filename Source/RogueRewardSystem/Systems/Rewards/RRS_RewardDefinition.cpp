// © at0mic Games

#include "RRS_RewardDefinition.h"

#include "RRS_Settings.h"

FPrimaryAssetId URRS_RewardDefinition::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(URRS_Settings::Get().GetPrimaryAssetType(), GetFName());
}
