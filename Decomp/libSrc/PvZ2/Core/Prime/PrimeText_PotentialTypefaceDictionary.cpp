// PvZ2/Core/Prime/PrimeText_PotentialTypefaceDictionary.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28.
//

#include "SexyAppFramework/Common.h"

#include "PrimeText_PotentialTypeface.h"
#include "PVZTypes.h"

static std::string s_DefaultTypeface;

/////////////// Typefaces ///////////////

void PrimeText_PotentialTypefaceDictionary::SetDefaultTypeface(const std::string& i_name)
{
	s_DefaultTypeface = i_name;
}

PrimeTypeface* PrimeText_PotentialTypefaceDictionary::GetTypeface(const std::string& i_name)
{
	return GetPotentialTypeface(i_name)->Typeface();
}

PrimeText_PotentialTypeface* PrimeText_PotentialTypefaceDictionary::GetPotentialTypeface(const std::string& i_name)
{
	PotentialTypefacePtr typeface;
	PotentialTypefaceAliasPtr alias = gPotentialTypefaceAliasTypeMgr->GetTypeFromTypeName(i_name);
	if (alias.IsValid())
		typeface = gPotentialTypefaceTypeMgr->GetTypeFromTypeName(alias->Font);
	else
		typeface = gPotentialTypefaceTypeMgr->GetTypeFromTypeName(i_name);

	if (!typeface.IsValid() && !s_DefaultTypeface.empty() && i_name != s_DefaultTypeface)
		return GetPotentialTypeface(i_name);
	return typeface->CastChecked<PrimeText_PotentialTypeface>();
}
