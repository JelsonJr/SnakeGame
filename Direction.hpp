#pragma once

enum class Direction {
	Left,
	Right,
	Up,
	Down,
};

Direction opposite(Direction dir);