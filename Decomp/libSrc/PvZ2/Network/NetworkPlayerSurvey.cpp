//
//  NetworkPlayerSurvey.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-15.
//

#include "SexyAppFramework/Common.h"

#include "UIPlayerSurvey.h"
#include "ReflectionBuilder.h"

/////////////// Reflection ///////////////

RT_CLASS_IMPLEMENT(NetworkPlayerSurvey);

void NetworkPlayerSurvey::StaticClassInit()
{
	REFLECTION_CLASSBUILDER_BEGIN(PlayerSurveyStringData);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, QuestionStr, q);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::string, AnswerStr, a);
	REFLECTION_CLASSBUILDER_END(PlayerSurveyStringData);

	REFLECTION_CLASSBUILDER_BEGIN(NetworkPlayerSurvey);
	REFLECTION_CLASSBUILDER_RTCLASS_BIND;

		REFLECTION_CLASSBUILDER_ANCESTOR(INetworkData);

		REFLECTION_CLASSBUILDER_FIELD_RENAME(int, QuestionNum, n);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<PlayerSurveyStringData>, QuestionStrList, survey);
		REFLECTION_CLASSBUILDER_FIELD_RENAME(std::vector<S2C_BonusInfo>, RewardPreview, preview);
	REFLECTION_CLASSBUILDER_END(NetworkPlayerSurvey);
}
