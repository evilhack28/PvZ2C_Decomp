//
//  DValue.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-11-20.
//

#include "SexyAppFramework/Common.h"

#include "DNode/DValue.h"

#include <new>
#include <sstream>
#include <iomanip>

/////////////// Lifecycle ///////////////

DValue::DValue(const std::string& v)
{
	_type = Type::STRING;
	_field.strVal = new std::string();
	*_field.strVal = v;
}

DValue::DValue(DValue&& v)
	: _type(Type::NONE)
{
	*this = std::move(v);
}

/////////////// Type management ///////////////

void DValue::clear()
{
	switch (_type)
	{
	case Type::BYTE:
		_field.byteVal = 0;
		break;
	case Type::INTEGER:
		_field.intVal = 0;
		break;
	case Type::FLOAT:
		_field.floatVal = 0.0f;
		break;
	case Type::DOUBLE:
		_field.doubleVal = 0.0;
		break;
	case Type::INTEGER64:
		_field.int64Val = 0;
		break;
	case Type::BOOLEAN:
		_field.boolVal = false;
		break;
	case Type::STRING:
		if (_field.strVal)
		{
			delete _field.strVal;
			_field.strVal = nullptr;
		}
		break;
	case Type::VECTOR:
		if (_field.vectorVal)
		{
			delete _field.vectorVal;
			_field.vectorVal = nullptr;
		}
		break;
	case Type::MAP:
		if (_field.mapVal)
		{
			delete _field.mapVal;
			_field.mapVal = nullptr;
		}
		break;
	case Type::INT_KEY_MAP:
		if (_field.intKeyMapVal)
		{
			delete _field.intKeyMapVal;
			_field.intKeyMapVal = nullptr;
		}
		break;
	}
	_type = Type::NONE;
}

void DValue::reset(Type type)
{
	if (_type == type)
		return;

	clear();
	switch (type)
	{
	case Type::STRING:
		_field.strVal = new std::string();
		break;
	case Type::VECTOR:
		_field.vectorVal = new (std::nothrow) DValueVector();
		break;
	case Type::MAP:
		_field.mapVal = new (std::nothrow) DValueMap();
		break;
	case Type::INT_KEY_MAP:
		_field.intKeyMapVal = new (std::nothrow) DValueMapIntKey();
		break;
	}
	_type = type;
}

/////////////// Assignment ///////////////

DValue& DValue::operator=(const DValue& other)
{
	if (this != &other)
	{
		reset(other._type);
		switch (other._type)
		{
		case Type::BYTE:
			_field.byteVal = other._field.byteVal;
			break;
		case Type::INTEGER:
			_field.intVal = other._field.intVal;
			break;
		case Type::FLOAT:
			_field.floatVal = other._field.floatVal;
			break;
		case Type::DOUBLE:
			_field.doubleVal = other._field.doubleVal;
			break;
		case Type::INTEGER64:
			_field.int64Val = other._field.int64Val;
			break;
		case Type::BOOLEAN:
			_field.boolVal = other._field.boolVal;
			break;
		case Type::STRING:
			if (_field.strVal == nullptr)
				_field.strVal = new std::string();
			*_field.strVal = *other._field.strVal;
			break;
		case Type::VECTOR:
			if (_field.vectorVal == nullptr)
				_field.vectorVal = new (std::nothrow) DValueVector();
			*_field.vectorVal = *other._field.vectorVal;
			break;
		case Type::MAP:
			if (_field.mapVal == nullptr)
				_field.mapVal = new (std::nothrow) DValueMap();
			*_field.mapVal = *other._field.mapVal;
			break;
		case Type::INT_KEY_MAP:
			if (_field.intKeyMapVal == nullptr)
				_field.intKeyMapVal = new (std::nothrow) DValueMapIntKey();
			*_field.intKeyMapVal = *other._field.intKeyMapVal;
			break;
		}
	}
	return *this;
}

DValue& DValue::operator=(DValue&& other)
{
	if (this != &other)
	{
		clear();
		switch (other._type)
		{
		case Type::BYTE:
			_field.byteVal = other._field.byteVal;
			break;
		case Type::INTEGER:
			_field.intVal = other._field.intVal;
			break;
		case Type::FLOAT:
			_field.floatVal = other._field.floatVal;
			break;
		case Type::DOUBLE:
			_field.doubleVal = other._field.doubleVal;
			break;
		case Type::INTEGER64:
			_field.int64Val = other._field.int64Val;
			break;
		case Type::BOOLEAN:
			_field.boolVal = other._field.boolVal;
			break;
		case Type::STRING:
			_field.strVal = other._field.strVal;
			break;
		case Type::VECTOR:
			_field.vectorVal = other._field.vectorVal;
			break;
		case Type::MAP:
			_field.mapVal = other._field.mapVal;
			break;
		case Type::INT_KEY_MAP:
			_field.intKeyMapVal = other._field.intKeyMapVal;
			break;
		}
		_type = other._type;

		memset(&other._field, 0, sizeof(other._field));
		other._type = Type::NONE;
	}
	return *this;
}

DValue& DValue::operator=(unsigned char v)
{
	reset(Type::BYTE);
	_field.byteVal = v;
	return *this;
}

DValue& DValue::operator=(int v)
{
	reset(Type::INTEGER);
	_field.intVal = v;
	return *this;
}

DValue& DValue::operator=(unsigned long long v)
{
	reset(Type::INTEGER64);
	_field.int64Val = v;
	return *this;
}

DValue& DValue::operator=(float v)
{
	reset(Type::FLOAT);
	_field.floatVal = v;
	return *this;
}

DValue& DValue::operator=(double v)
{
	reset(Type::DOUBLE);
	_field.doubleVal = v;
	return *this;
}

DValue& DValue::operator=(bool v)
{
	reset(Type::BOOLEAN);
	_field.boolVal = v;
	return *this;
}

DValue& DValue::operator=(const char* v)
{
	reset(Type::STRING);
	*_field.strVal = v ? v : "";
	return *this;
}

DValue& DValue::operator=(const std::string& v)
{
	reset(Type::STRING);
	*_field.strVal = v;
	return *this;
}

DValue& DValue::operator=(const DValueVector& v)
{
	reset(Type::VECTOR);
	*_field.vectorVal = v;
	return *this;
}

DValue& DValue::operator=(DValueVector&& v)
{
	reset(Type::VECTOR);
	*_field.vectorVal = std::move(v);
	return *this;
}

DValue& DValue::operator=(const DValueMap& v)
{
	reset(Type::MAP);
	*_field.mapVal = v;
	return *this;
}

DValue& DValue::operator=(DValueMap&& v)
{
	reset(Type::MAP);
	*_field.mapVal = std::move(v);
	return *this;
}

DValue& DValue::operator=(const DValueMapIntKey& v)
{
	reset(Type::INT_KEY_MAP);
	*_field.intKeyMapVal = v;
	return *this;
}

DValue& DValue::operator=(DValueMapIntKey&& v)
{
	reset(Type::INT_KEY_MAP);
	*_field.intKeyMapVal = std::move(v);
	return *this;
}

std::string DValue::asString() const
{
	if (_type == Type::STRING)
		return *_field.strVal;

	std::stringstream aStream(std::ios::out | std::ios::in);
	switch (_type)
	{
	case Type::BYTE:
		aStream << (char)_field.byteVal;
		break;
	case Type::INTEGER:
		aStream << _field.intVal;
		break;
	case Type::FLOAT:
		aStream << std::fixed << std::setprecision(7) << _field.floatVal;
		break;
	case Type::DOUBLE:
		aStream << std::fixed << std::setprecision(16) << _field.doubleVal;
		break;
	case Type::INTEGER64:
		aStream << _field.int64Val;
		break;
	case Type::BOOLEAN:
		aStream << (_field.boolVal ? "true" : "false");
		break;
	}
	return aStream.str();
}
