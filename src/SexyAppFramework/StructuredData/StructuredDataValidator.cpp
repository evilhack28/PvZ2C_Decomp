//
//  StructuredDataValidator.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-12-07.
//

#include "SexyAppFramework/Common.h"
#include "SexyAppFramework/StructuredDataValidator.h"
#include "SexyAppFramework/Base64.h"
#include "SexyAppFramework/JsonReader.h"

using namespace Sexy;

/////////////// Logic ///////////////

void StructuredDataValidator::LoadCoreMetaSchema(StructuredData* metaSchema)
{
	Base64 aBase64;
	Buffer* aBuffer = metaSchema->GetBufferForTextRead();
	aBase64.Decode(aBuffer, sCoreMetaSchemaBase64, 2497);
	JsonReader aReader;
	aReader.Read(aBuffer, metaSchema, NULL);
}

void StructuredDataValidator::AppendValidationError(const std::string& valuePath, const std::string& schemaPath, const std::string& message)
{
	if (mErrors)
	{
		mErrors->BeginObject();
		mErrors->AddString("property", valuePath);
		mErrors->AddString("schema", schemaPath);
		mErrors->AddString("message", message);
		mErrors->EndObject();
	}
}

bool StructuredDataValidator::ValidateSimpleType(const Value* instance, const Value* simple, std::string& instancePath, std::string& schemaPath)
{
	SchemaValueType aType = SchemaValueTypeFromString(simple->GetString());
	if (aType == SD_ANY)
		return true;
	if (instance->Type() == aType)
		return true;
	if (aType == StructuredData::SD_NUMBER && instance->IsInteger())
		return true;
	if (mErrors)
	{
		AppendValidationError(instancePath, schemaPath, StrFormat("%s value found, but a %s is required", kSchemaTypeStrings[instance->Type()], simple->GetString()));
		return false;
	}
	return false;
}

const StructuredDataValidator::Value* StructuredDataValidator::ResolveSchemaRef(const Value* schema, std::string& instancePath, std::string& schemaPath)
{
	const Value* aRef = schema->ValueForName("$ref");
	if (aRef)
	{
		String aRefString = aRef->GetString();
		if (strcmp(aRefString, "#") == 0)
		{
			schemaPath = mRootSchemaPath;
			return mRootSchema;
		}
		if (mErrors)
			AppendValidationError(instancePath, schemaPath, StrFormat("unable to resolve $ref to \"%s\".", aRefString));
		schemaPath = "<default>";
		return sDefaultSchema.Root();
	}
	return schema;
}

bool StructuredDataValidator::ValidateString(const Value* instance, const Value* schema, std::string& instancePath, std::string& schemaPath)
{
	int aLength = (int)strlen(instance->GetString());
	const Value* aMin = schema->ValueForName("minLength");
	if (aMin)
	{
		int aMinLength = (int)aMin->GetInteger();
		if (aLength < aMinLength)
		{
			if (mErrors)
				AppendValidationError(instancePath, schemaPath, StrFormat("string length (%d) is less than minLength (%d)", aLength, aMinLength));
			return false;
		}
	}
	const Value* aMax = schema->ValueForName("maxLength");
	if (aMax)
	{
		int aMaxLength = (int)aMax->GetInteger();
		if (aLength > aMaxLength)
		{
			if (mErrors)
				AppendValidationError(instancePath, schemaPath, StrFormat("string length (%d) is greater than maxLength (%d)", aLength, aMaxLength));
			return false;
		}
	}
	return true;
}


StructuredDataValidator::StructuredDataValidator()
	: mTraceValidation(false)
{
	if (sDefaultSchema.Empty())
	{
		sDefaultSchema.BeginObject(StructuredData::noName);
		sDefaultSchema.EndObject();
	}
}
