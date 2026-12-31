// © at0mic Games

#include "RRS_RewardDefinition.h"

#include "RRS_Settings.h"

FPrimaryAssetId URRS_RewardDefinition::GetPrimaryAssetId() const
{
	// The package path is unique across folders. The asset name alone is not.
	const FName PackageName = GetOutermost() ? GetOutermost()->GetFName() : GetFName();
	return FPrimaryAssetId(URRS_Settings::Get().GetPrimaryAssetType(), PackageName);
}
