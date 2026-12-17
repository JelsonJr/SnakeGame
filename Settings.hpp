#pragma once

#include <SFML/Window/Keyboard.hpp>
#include <array>
#include <optional>
#include <string>
#include "Direction.hpp"

// Cada direcao aceita duas teclas (principal e alternativa).
constexpr std::size_t KEYS_PER_DIRECTION = 2;
constexpr std::size_t DIRECTION_COUNT = 4;

using KeyBindings = std::array<std::array<sf::Keyboard::Scancode, KEYS_PER_DIRECTION>, DIRECTION_COUNT>;

struct Settings
{
	float musicVolume = 50.f; // 0 a 100
	float sfxVolume = 70.f;   // 0 a 100
	KeyBindings keys = defaultKeys();

	static KeyBindings defaultKeys();
	static Direction directionAt(std::size_t index);
	static bool isReservedKey(sf::Keyboard::Scancode key);

	std::optional<Direction> directionFor(sf::Keyboard::Scancode key) const;

	bool load(const std::string& path);
	bool save(const std::string& path) const;
};
