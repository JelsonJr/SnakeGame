#include "Settings.hpp"
#include <algorithm>
#include <fstream>
#include <sstream>

using Scan = sf::Keyboard::Scancode;

namespace
{
	const std::array<const char*, DIRECTION_COUNT> KeyNames{ "up", "down", "left", "right" };

	bool isValidScancode(int value)
	{
		return value == static_cast<int>(Scan::Unknown) ||
			(value >= 0 && value < static_cast<int>(sf::Keyboard::ScancodeCount));
	}
}

KeyBindings Settings::defaultKeys()
{
	return { {
		{ Scan::W, Scan::Up },
		{ Scan::S, Scan::Down },
		{ Scan::A, Scan::Left },
		{ Scan::D, Scan::Right },
	} };
}

Direction Settings::directionAt(std::size_t index)
{
	switch (index)
	{
	case 0:  return Direction::Up;
	case 1:  return Direction::Down;
	case 2:  return Direction::Left;
	default: return Direction::Right;
	}
}

bool Settings::isReservedKey(Scan key)
{
	// Esc e P pausam/voltam; F3 mostra o contador de desempenho.
	return key == Scan::Escape || key == Scan::P || key == Scan::F3 || key == Scan::Unknown;
}

std::optional<Direction> Settings::directionFor(Scan key) const
{
	if (key == Scan::Unknown)
	{
		return std::nullopt;
	}

	for (std::size_t i = 0; i < DIRECTION_COUNT; ++i)
	{
		if (std::find(keys[i].begin(), keys[i].end(), key) != keys[i].end())
		{
			return directionAt(i);
		}
	}

	return std::nullopt;
}

bool Settings::load(const std::string& path)
{
	std::ifstream file(path);
	if (!file)
	{
		return false;
	}

	std::string line;
	while (std::getline(file, line))
	{
		const auto separator = line.find('=');
		if (separator == std::string::npos)
		{
			continue;
		}

		const std::string key = line.substr(0, separator);
		std::istringstream valueStream(line.substr(separator + 1));

		if (key == "music_volume")
		{
			float value = 0.f;
			if (valueStream >> value) musicVolume = std::clamp(value, 0.f, 100.f);
			continue;
		}

		if (key == "sfx_volume")
		{
			float value = 0.f;
			if (valueStream >> value) sfxVolume = std::clamp(value, 0.f, 100.f);
			continue;
		}

		for (std::size_t i = 0; i < DIRECTION_COUNT; ++i)
		{
			if (key != std::string("key_") + KeyNames[i])
			{
				continue;
			}

			for (std::size_t slot = 0; slot < KEYS_PER_DIRECTION; ++slot)
			{
				int code = 0;
				if (valueStream >> code && isValidScancode(code))
				{
					keys[i][slot] = static_cast<Scan>(code);
				}
			}
		}
	}

	return true;
}

bool Settings::save(const std::string& path) const
{
	std::ofstream file(path);
	if (!file)
	{
		return false;
	}

	file << "music_volume=" << musicVolume << '\n';
	file << "sfx_volume=" << sfxVolume << '\n';

	for (std::size_t i = 0; i < DIRECTION_COUNT; ++i)
	{
		file << "key_" << KeyNames[i] << '=';
		for (std::size_t slot = 0; slot < KEYS_PER_DIRECTION; ++slot)
		{
			file << static_cast<int>(keys[i][slot]) << (slot + 1 < KEYS_PER_DIRECTION ? " " : "");
		}
		file << '\n';
	}

	return static_cast<bool>(file);
}
