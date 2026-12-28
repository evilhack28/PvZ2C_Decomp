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

bool StructuredDataValidator::ValidateNumber(const Value* instance, const Value* schema, std::string& instancePath, std::string& schemaPath)
{
	double aNumber = instance->IsInteger() ? (double)instance->GetInteger() : instance->GetNumber();

	const Value* aMin = schema->ValueForName("minimum");
	if (aMin)
	{
		double aMinimum = aMin->IsInteger() ? (double)aMin->GetInteger() : aMin->GetNumber();
		const Value* anExclusiveValue = schema->ValueForName("exclusiveMinimum");
		bool anExclusive = anExclusiveValue ? anExclusiveValue->GetBoolean() : false;
		bool aValid = anExclusive ? aNumber > aMinimum : aNumber >= aMinimum;
		if (!aValid)
		{
			if (mErrors)
				AppendValidationError(instancePath, schemaPath, StrFormat("number (%f) is less than%s minimum (%f)", aNumber, anExclusive ? " or equal to exclusive" : "", aMinimum));
			return false;
		}
	}

	const Value* aMax = schema->ValueForName("maximum");
	if (aMax)
	{
		double aMaximum = aMax->IsInteger() ? (double)aMax->GetInteger() : aMax->GetNumber();
		const Value* anExclusiveValue = schema->ValueForName("exclusiveMaximum");
		bool anExclusive = anExclusiveValue ? anExclusiveValue->GetBoolean() : false;
		bool aValid = anExclusive ? aNumber < aMaximum : aNumber <= aMaximum;
		if (!aValid)
		{
			if (mErrors)
				AppendValidationError(instancePath, schemaPath, StrFormat("number (%f) is less than%s maximum (%f)", aNumber, anExclusive ? " or equal to exclusive " : "", aMaximum));
			return false;
		}
	}

	const Value* aDivisor = schema->ValueForName("divisibleBy");
	if (aDivisor)
	{
		double aDivisibleBy = aDivisor->IsInteger() ? (double)aDivisor->GetInteger() : aDivisor->GetNumber();
		if (fmod(aNumber, aDivisibleBy) != 0.0)
		{
			if (mErrors)
				AppendValidationError(instancePath, schemaPath, StrFormat("number (%f) is not evenly divisble by (%f)", aNumber, aDivisibleBy));
			return false;
		}
	}
	return true;
}

StructuredDataValidator::SchemaValueType StructuredDataValidator::SchemaValueTypeFromString(String schemaType)
{
	for (int i = 0; i < SD_SCHEMA_VALUE_TYPE_COUNT; i++)
	{
		if (strcmp(kSchemaTypeStrings[i], schemaType) == 0)
			return (SchemaValueType)i;
	}
	return SD_ANY;
}

int StructuredDataValidator::ValidateType(const Value* instance, const Value* schema, std::string& instancePath, std::string& schemaPath)
{
	const Value* aType = schema->ValueForName("type");
	if (aType)
	{
		if (aType->IsString())
			return ValidateSimpleType(instance, aType, instancePath, schemaPath);
		if (aType->IsArray())
		{
			size_t aMark;
			if (mErrors)
				aMark = mErrors->Mark();
			uint32 aCount = aType->ChildCount();
			const Value* aChild = aType->FirstChild();
			for (size_t i = 0; i < aCount; i++)
			{
				if (aChild->IsString())
				{
					if (ValidateSimpleType(instance, aChild, instancePath, schemaPath))
					{
						if (mErrors)
							mErrors->Rewind(aMark);
						return VALID_SIMPLE_TYPE;
					}
				}
				else
				{
					std::string aPath = schemaPath + StrFormat(".type[%u]", i);
					if (Validate(instance, aChild, instancePath, aPath))
					{
						if (mErrors)
							mErrors->Rewind(aMark);
						return VALID_SCHEMA_TYPE;
					}
				}
				aChild = aChild->Next();
			}
			return INVALID_TYPE;
		}
	}
	return VALID_SIMPLE_TYPE;
}

bool StructuredDataValidator::ValidateObject(const Value* instance, const Value* schema, std::string& instancePath, std::string& schemaPath)
{
	bool aValid = true;
	const Value* aProperties = schema->ValueForName("properties");
	const Value* anAdditionalProperties = schema->ValueForName("additionalProperties");
	uint32 aCount = instance->ChildCount();
	const Value* aChild = instance->FirstChild();
	for (size_t i = 0; i++ < aCount; aChild = aChild->Next())
	{
		std::string aChildInstancePath = instancePath + "." + aChild->Name();
		std::string aChildSchemaPath = schemaPath;
		const Value* aChildSchema = NULL;
		if (aProperties)
			aChildSchema = aProperties->ValueForName(aChild->Name());
		if (aChildSchema)
			aChildSchemaPath += StrFormat(".properties.%s", aChildSchema->Name());
		else if (anAdditionalProperties)
		{
			if (anAdditionalProperties->IsObject())
			{
				aChildSchema = anAdditionalProperties;
				aChildSchemaPath += ".additionalProperties";
			}
		}
		else
		{
			aChildSchema = sDefaultSchema.Root();
			aChildSchemaPath += ".(additionalProperties)";
		}
		if (aChildSchema)
		{
			if (!Validate(aChild, aChildSchema, aChildInstancePath, aChildSchemaPath))
				aValid = false;
		}
		else
		{
			if (mErrors)
				AppendValidationError(instancePath, schemaPath, StrFormat("additional property \"%s\" found, but not allowed", aChild->Name()));
			aValid = false;
		}
	}
	if (!aProperties)
		return aValid;

	uint32 aPropertyCount = aProperties->ChildCount();
	const Value* aProperty = aProperties->FirstChild();
	for (int i = 0; i < aPropertyCount; i++, aProperty = aProperty->Next())
	{
		const Value* aRequired = aProperty->ValueForName("required");
		if (aRequired)
		{
			if (aRequired->GetBoolean())
			{
				if (!instance->ValueForName(aProperty->Name()))
				{
					if (mErrors)
					{
						AppendValidationError(instancePath, schemaPath, StrFormat("required property \"%s\" is missing.", aProperty->Name()));
						aValid = false;
					}
				}
			}
		}
	}
	return aValid;
}

bool StructuredDataValidator::ValidateArray(const Value* instance, const Value* schema, std::string& instancePath, std::string& schemaPath)
{
	bool aValid = true;
	const Value* anItems = schema->ValueForName("items");
	const Value* anAdditionalItems = schema->ValueForName("additionalItems");
	const Value* aMinItems = schema->ValueForName("minItems");
	const Value* aMaxItems = schema->ValueForName("maxItems");
	uint32 aCount = instance->ChildCount();
	if (aMinItems)
	{
		size_t aMinCount = aMinItems->GetInteger();
		if (aMinCount > aCount)
		{
			if (mErrors)
				AppendValidationError(instancePath, schemaPath, StrFormat("array contains %u items, but the minimum is %d.", aCount, aMinCount));
			aValid = false;
		}
	}
	if (aMaxItems)
	{
		size_t aMaxCount = aMaxItems->GetInteger();
		if (aMaxCount < aCount)
		{
			if (mErrors)
				AppendValidationError(instancePath, schemaPath, StrFormat("array contains %u items, but the maximum is %d.", aCount, aMaxCount));
			aValid = false;
		}
	}

	const Value* aChild = instance->FirstChild();
	for (uint32 i = 0; i < aCount; i++, aChild = aChild->Next())
	{
		std::string aChildInstancePath = instancePath + StrFormat("[%u]", i);
		std::string aChildSchemaPath = schemaPath;
		const Value* aChildSchema = NULL;
		if (anItems)
		{
			if (anItems->IsObject())
			{
				aChildSchema = anItems;
				aChildSchemaPath += ".items";
			}
			else if (anItems->IsArray())
			{
				if (i < anItems->ChildCount())
				{
					aChildSchema = anItems->ValueAtIndex(i);
					aChildSchemaPath.append(".items[%u]", i);
				}
				else if (anAdditionalItems)
				{
					if (anAdditionalItems->IsObject())
					{
						aChildSchema = anAdditionalItems;
						aChildSchemaPath += ".additionalItems";
					}
				}
				else
				{
					aChildSchema = sDefaultSchema.Root();
					aChildSchemaPath += ".(additionalItems)";
				}
			}
		}
		else
		{
			aChildSchema = sDefaultSchema.Root();
			aChildSchemaPath += ".(items)";
		}
		if (aChildSchema)
		{
			if (!Validate(aChild, aChildSchema, aChildInstancePath, aChildSchemaPath))
				aValid = false;
		}
		else
		{
			AppendValidationError(instancePath, schemaPath, StrFormat("additional item [%u] found, but not allowed", i));
			aValid = false;
		}
	}
	return aValid;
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
