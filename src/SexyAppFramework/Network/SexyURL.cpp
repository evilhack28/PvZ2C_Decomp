//
//  SexyURL.cpp
//
//  Base PvZ2C (arm64-v8a, 3.5.7).
//  Reconstructed by EvilHack28 on 2026-09-25.
//

#include "SexyAppFramework/Common.h"

#include "SexyURL.h"

/////////////// Lifecycle ///////////////

SexyURL::~SexyURL()
{
}

SexyURL::SexyURL()
{
}

SexyURL::SexyURL(const std::string& fromString)
	: mAbsoluteString(fromString)
{
	IdentifyComponents();
}

/////////////// Accessors ///////////////

bool SexyURL::IsEmpty()
{
	return mAbsoluteString.empty();
}

/////////////// Logic ///////////////

const std::string& SexyURL::AbsoluteString() const
{
}

void SexyURL::Clear()
{
	mAbsoluteString.clear();
	ClearComponents();
}

void SexyURL::ClearComponents()
{
	mScheme.clear();
	mUser.clear();
	mPassword.clear();
	mHost.clear();
	mPort.clear();
	mPath.clear();
	mParams.clear();
	mQuery.clear();
	mFragment.clear();
	mQueryValues.clear();
}

SexyURL& SexyURL::operator=(const std::string& fromString)
{
	mAbsoluteString = fromString;
	ClearComponents();
	IdentifyComponents();
	return *this;
}

std::string SexyURL::Scheme() const
{
	return MinisculePart(mScheme);
}

std::string SexyURL::Host() const
{
	return MinisculePart(mHost);
}

std::string SexyURL::Fragment() const
{
	return mAbsoluteString.substr(mFragment.begin, mFragment.length());
}

std::string SexyURL::User() const
{
	return mAbsoluteString.substr(mUser.begin, mUser.length());
}

std::string SexyURL::Password() const
{
	return mAbsoluteString.substr(mPassword.begin, mPassword.length());
}

std::string SexyURL::Port() const
{
	return mAbsoluteString.substr(mPort.begin, mPort.length());
}

std::string SexyURL::Path() const
{
	return mAbsoluteString.substr(mPath.begin, mPath.length());
}

std::string SexyURL::Params() const
{
	return mAbsoluteString.substr(mParams.begin, mParams.length());
}

std::string SexyURL::Query() const
{
	return mAbsoluteString.substr(mQuery.begin, mQuery.length());
}

std::string SexyURL::MinisculePart(Range part) const
{
	std::string result;
	result.reserve(part.length());
	const unsigned char* p = (const unsigned char*)mAbsoluteString.data() + part.begin;
	const unsigned char* end = p + part.length();
	for (; p < end; ++p)
		result.append(1, tolower(*p));
	return result;
}

bool SexyURL::StringWithoutPrefix(const std::string& str, Range range, const char* prefix, Range* output) const
{
	size_t prefixLength = strlen(prefix);
	if (str.compare(range.begin, prefixLength, prefix) != 0)
		return false;
	output->begin = range.begin + prefixLength;
	output->end = range.end;
	return true;
}

bool SexyURL::SplitStringFromLeft(const std::string& str, Range range, char separator, Range* left, Range* right) const
{
	size_t pos = str.rfind(separator, range.end - 1);
	if (pos >= range.begin && pos != std::string::npos)
	{
		left->begin = range.begin;
		left->end = pos;
		right->begin = pos + 1;
		right->end = range.end;
		return true;
	}
	left->begin = range.begin;
	left->end = range.end;
	right->begin = range.end;
	right->end = range.end;
	return false;
}

bool SexyURL::SplitStringFromRight(const std::string& str, Range range, char separator, Range* left, Range* right) const
{
	size_t pos = str.find(separator, range.begin);
	if (pos < range.end)
	{
		left->begin = range.begin;
		left->end = pos;
		right->begin = pos + 1;
		right->end = range.end;
		return true;
	}
	left->begin = range.begin;
	left->end = range.begin;
	right->begin = range.begin;
	right->end = range.end;
	return false;
}

std::string SexyURL::ValueForKey(const char* key, KeyedValues& keyedValues) const
{
	for (KeyedValues::iterator it = keyedValues.begin(); it != keyedValues.end(); ++it)
	{
		if (mAbsoluteString.compare(it->key.begin, it->key.length(), key) == 0)
		{
			std::string value = DecodedPart(it->value);
			return value;
		}
	}
	return mAbsoluteString.substr(0, 0);
}

// returns 0xff for a character that is not a letter digit, the game adds no 10
static unsigned char HexDigitValue(unsigned char c)
{
	if (c >= 'a' && c <= 'f')
		return c - 'a';
	if (c >= 'A' && c <= 'F')
		return c - 'A';
	return 0xff;
}

std::string SexyURL::DecodedPart(Range part) const
{
	std::string result;
	result.reserve(part.length());
	const unsigned char* p = (const unsigned char*)mAbsoluteString.data() + part.begin;
	const unsigned char* end = p + part.length();
	const unsigned char* last = end - 2;
	while (p < end)
	{
		const unsigned char* next = p + 1;
		unsigned char c = *p;
		bool escaped = c == '%';
		if (next < last && escaped && isxdigit(p[1]) && isxdigit(p[2]))
		{
			c = (HexDigitValue(p[1]) << 4) | HexDigitValue(p[2]);
			next = p + 3;
		}
		else if (c == '+')
			c = ' ';
		result.append(1, c);
		p = next;
	}
	return result;
}

std::string SexyURL::QueryValueForKey(const char* key) const
{
	if (mQueryValues.empty() && !mQuery.empty())
		CrackKeyedValues(mQuery, '&', '=', mQueryValues);
	return ValueForKey(key, mQueryValues);
}

std::string SexyURL::FragmentValueForKey(const char* key) const
{
	if (mFragmentValues.empty() && !mFragment.empty())
		CrackKeyedValues(mFragment, '&', '=', mFragmentValues);
	return ValueForKey(key, mFragmentValues);
}

void SexyURL::CrackKeyedValues(Range source, char pairSeparator, const char keySeparator, KeyedValues& keyedValues) const
{
	Range pair;
	Range remaining = source;
	while (!remaining.empty())
	{
		if (!SplitStringFromRight(mAbsoluteString, remaining, pairSeparator, &pair, &remaining))
		{
			pair = remaining;
			remaining.clear();
		}
		KeyedValue keyedValue;
		if (SplitStringFromLeft(mAbsoluteString, pair, keySeparator, &keyedValue.key, &keyedValue.value))
			keyedValues.push_back(keyedValue);
	}
}

size_t SexyURL::SeparateStringIntoParts(const std::string& str, Range range, const char* separators, ...) const
{
	size_t count = 0;
	va_list args;
	va_start(args, separators);
	Range* part = va_arg(args, Range*);
	size_t begin = range.begin;
	while (begin < range.end)
	{
		size_t end = range.end;
		if (*separators)
			end = std::min(range.end, str.find_first_of(separators, begin));
		do
		{
			if (end > begin)
				count++;
			part->begin = begin;
			part->end = end;
			part = va_arg(args, Range*);
			if (!*separators || str[end] == *separators++)
				break;
			begin = end;
		} while (true);
		begin = end + 1;
	}
	va_end(args);
	return count;
}

void SexyURL::IdentifyComponents()
{
	mAbsoluteString.begin();
	mAbsoluteString.end();
	Range remaining;
	if (SplitStringFromRight(mAbsoluteString, Range(0, mAbsoluteString.size()), ':', &mScheme, &remaining))
	{
		Range afterSlashes;
		if (StringWithoutPrefix(mAbsoluteString, remaining, "//", &afterSlashes))
		{
			Range authority;
			SeparateStringIntoParts(mAbsoluteString, afterSlashes, ":/;?#", &authority, &mPort, &mPath, &mParams, &mQuery, &mFragment);
			if (!authority.empty())
			{
				Range userInfo;
				if (SplitStringFromRight(mAbsoluteString, authority, '@', &userInfo, &mHost))
					SplitStringFromLeft(mAbsoluteString, userInfo, ':', &mUser, &mPassword);
			}
		}
		else
			mPath = remaining;
	}
}
