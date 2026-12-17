#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace ui
{
	sf::String utf8(std::string_view text);
	void centerOrigin(sf::Text& text);
	void setFontScale(const sf::Font& font, float scale);
	unsigned int scaledSize(const sf::Font& font, unsigned int size);

	// Retorno sonoro da interface
	enum class Feedback
	{
		Hover,
		Click,
		Back
	};
	using FeedbackHandler = std::function<void(Feedback)>;

	namespace colors
	{
		inline const sf::Color Overlay{ 0, 0, 0, 170 };
		inline const sf::Color OverlayStrong{ 0, 0, 0, 215 };
		inline const sf::Color Button{ 34, 46, 34, 230 };
		inline const sf::Color ButtonHover{ 76, 150, 64, 240 };
		inline const sf::Color ButtonBorder{ 120, 200, 100 };
		inline const sf::Color Title{ 140, 230, 110 };
		inline const sf::Color Text{ 235, 235, 235 };
		inline const sf::Color TextMuted{ 170, 170, 170 };
		inline const sf::Color Warning{ 255, 190, 80 };
	}

	class Button
	{
	public:
		Button(const sf::Font& font, const sf::String& label, sf::Vector2f size, unsigned int characterSize = 26);

		void setCenter(sf::Vector2f center);
		void setLabel(const sf::String& label);
		void setHighlighted(bool highlighted);
		bool contains(sf::Vector2f point) const;
		void draw(sf::RenderTarget& target) const;

	private:
		sf::RectangleShape shape;
		sf::Text text;
		unsigned int baseCharacterSize;
		bool highlighted = false;

		void fitText();
	};

	class Slider
	{
	public:
		Slider(sf::Vector2f position, float width, float value);

		bool handleEvent(const sf::Event& event, const sf::RenderWindow& window);
		void setValue(float value);
		float getValue() const;
		void draw(sf::RenderTarget& target) const;

	private:
		sf::RectangleShape track;
		sf::RectangleShape fill;
		sf::CircleShape knob;
		float value;
		bool dragging = false;

		bool hit(sf::Vector2f point) const;
		bool setFromX(float x);
	};

	class Menu
	{
	public:
		Menu(const sf::Font& titleFont, const sf::Font& uiFont, std::string_view title,
			const std::vector<std::string>& labels, sf::Vector2f center);

		std::optional<std::size_t> handleEvent(const sf::Event& event, const sf::RenderWindow& window);
		void setSubtitle(std::string_view subtitle);
		void resetSelection();
		void setFeedbackHandler(FeedbackHandler handler);
		void draw(sf::RenderTarget& target) const;

	private:
		sf::Text title;
		sf::Text subtitle;
		std::vector<Button> buttons;
		std::size_t selected = 0;
		sf::Vector2f center;
		FeedbackHandler feedback;

		void select(std::size_t index, bool notify);
	};
}
