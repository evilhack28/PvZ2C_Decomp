//
//  XYRect.cpp
//
//  Base libxyTvControl64.so (arm64-v8a, PvZ2C 3.5.7 TV).
//  Reconstructed by EvilHack28 on 2026-12-29.
//

#include "XYRect.h"

#include "../ThirdParty/cJSON/cJSON.h"

/////////////// Lifecycle ///////////////

XYRect::XYRect()
	: x(0)
	, y(0)
	, width(0)
	, height(0)
{
}

XYRect::XYRect(int i_x, int i_y, int i_width, int i_height)
	: x(i_x)
	, y(i_y)
	, width(i_width)
	, height(i_height)
{
}

XYRect::XYRect(const XYRect& i_rect)
{
	x = i_rect.x;
	y = i_rect.y;
	width = i_rect.width;
	height = i_rect.height;
}

XYRect::~XYRect()
{
}

/////////////// Operators ///////////////

bool XYRect::operator==(const XYRect& i_rect)
{
	return x == i_rect.x && y == i_rect.y && width == i_rect.width && height == i_rect.height;
}

bool XYRect::operator!=(const XYRect& i_rect)
{
	return x != i_rect.x || y != i_rect.y || width != i_rect.width || height != i_rect.height;
}

/////////////// Bounds ///////////////

bool XYRect::Contains(const XYRect& i_rect)
{
	return Contains(i_rect.x, i_rect.y) && Contains(i_rect.x + i_rect.width, i_rect.y + i_rect.height);
}

bool XYRect::Contains(int i_x, int i_y)
{
	return i_x >= x && i_x <= x + width && i_y >= y && i_y <= y + height;
}

/////////////// Serialization ///////////////

std::string XYRect::ToString()
{
	cJSON* json = ToJson();
	char* text = cJSON_Print(json);
	std::string result(text);
	delete text;
	cJSON_Delete(json);
	return result;
}

cJSON* XYRect::ToJson()
{
	cJSON* json = cJSON_CreateObject();
	cJSON_AddNumberToObject(json, "x", x);
	cJSON_AddNumberToObject(json, "y", y);
	cJSON_AddNumberToObject(json, "width", width);
	cJSON_AddNumberToObject(json, "height", height);
	return json;
}
