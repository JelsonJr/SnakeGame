#pragma once

struct Position {
	int x;
	int y;

	bool operator == (const Position& other) const {
		return x == other.x && y == other.y;
	}
};

struct Area {
	int left;
	int top;
	int width;
	int height;

	bool contains(const Position& p) const {
		return p.x >= left && p.x < left + width &&
			p.y >= top && p.y < top + height;
	}

	int cellCount() const {
		return width * height;
	}
};
