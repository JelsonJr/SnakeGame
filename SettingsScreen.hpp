#pragma once

#include <SFML/Graphics.hpp>
#include <array>
#include <optional>
#include "Settings.hpp"
#include "UI.hpp"

enum class SettingsResult
{
	None,
	VolumeChanged,
	Back
};

class SettingsScreen
{
public:
	SettingsScreen(const sf::Font& titleFont, const sf::Font& uiFont, Settings& settings, sf::Vector2f windowSize);

	void open();
	SettingsResult handleEvent(const sf::Event& event, const sf::RenderWindow& window);
	void draw(sf::RenderTarget& target) const;
	void setFeedbackHandler(ui::FeedbackHandler handler);

private:
	struct KeySlot
	{
		std::size_t direction;
		std::size_t slot;
	};

	const sf::Font& uiFont;
	Settings& settings;
	float centerX;
	ui::FeedbackHandler feedback;
	const void* hovered = nullptr; // elemento sob o mouse

	sf::Text title, soundHeader, controlsHeader, hint;
	sf::Text musicLabel, sfxLabel, musicValue, sfxValue;
	sf::Text primaryHeader, secondaryHeader;
	std::array<sf::Text, DIRECTION_COUNT> directionLabels;

	ui::Slider musicSlider, sfxSlider;
	std::array<std::array<ui::Button, KEYS_PER_DIRECTION>, DIRECTION_COUNT> keyButtons;
	ui::Button resetButton, backButton;

	std::optional<KeySlot> capturing;

	void refreshLabels();
	void refreshVolumeLabels();
	void setHint(std::string_view text, sf::Color color);
	void updateHover(sf::Vector2f point);
	void assignKey(KeySlot target, sf::Keyboard::Scancode key);
	sf::String keyName(sf::Keyboard::Scancode key) const;
	void notify(ui::Feedback type);
};
