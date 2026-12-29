#pragma once

#include <string>

struct cJSON;

class XYRect
{
public:
	XYRect();
	XYRect(int i_x, int i_y, int i_width, int i_height);
	XYRect(const XYRect& i_rect);
	~XYRect();

	bool operator==(const XYRect& i_rect);
	bool operator!=(const XYRect& i_rect);

	bool Contains(const XYRect& i_rect);
	bool Contains(int i_x, int i_y);

	std::string ToString();
	cJSON* ToJson();

	int x;
	int y;
	int width;
	int height;
};
