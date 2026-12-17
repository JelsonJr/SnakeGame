#include "UI.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace ui
{
	sf::String utf8(std::string_view text)
	{
		return sf::String::fromUtf8(text.begin(), text.end());
	}

	void centerOrigin(sf::Text& text)
	{
		const sf::FloatRect bounds = text.getLocalBounds();

		// Usa um texto de referencia para a altura, assim "w" e "Seta" ficam
		// na mesma linha (senao cada palavra centraliza numa altura diferente).
		sf::Text reference = text;
		reference.setString("Hg");
		const sf::FloatRect referenceBounds = reference.getLocalBounds();

		text.setOrigin({
			bounds.position.x + bounds.size.x / 2.f,
			referenceBounds.position.y + referenceBounds.size.y / 2.f
		});
	}

	namespace
	{
		std::unordered_map<const sf::Font*, float>& fontScales()
		{
			static std::unordered_map<const sf::Font*, float> scales;
			return scales;
		}
	}

	void setFontScale(const sf::Font& font, float scale)
	{
		fontScales()[&font] = std::clamp(scale, 0.2f, 4.f);
	}

	unsigned int scaledSize(const sf::Font& font, unsigned int size)
	{
		const auto it = fontScales().find(&font);
		const float scale = it == fontScales().end() ? 1.f : it->second;
		return std::max(8u, static_cast<unsigned int>(std::lround(static_cast<float>(size) * scale)));
	}

	// ---------------------------------------------------------------- Button

	Button::Button(const sf::Font& font, const sf::String& label, sf::Vector2f size, unsigned int characterSize)
		: shape(size),
		text(font, label, scaledSize(font, characterSize)),
		baseCharacterSize(scaledSize(font, characterSize))
	{
		shape.setOrigin(size / 2.f);
		shape.setOutlineThickness(2.f);
		setHighlighted(false);
		fitText();
	}

	void Button::fitText()
	{
		// Fontes largas (ex.: pixel art) podem nao caber: diminui ate caber.
		constexpr float Padding = 24.f;
		text.setCharacterSize(baseCharacterSize);
		while (text.getCharacterSize() > 10 && text.getLocalBounds().size.x > shape.getSize().x - Padding)
		{
			text.setCharacterSize(text.getCharacterSize() - 1);
		}
		centerOrigin(text);
	}

	void Button::setCenter(sf::Vector2f center)
	{
		shape.setPosition(center);
		text.setPosition(center);
	}

	void Button::setLabel(const sf::String& label)
	{
		text.setString(label);
		fitText();
	}

	void Button::setHighlighted(bool value)
	{
		highlighted = value;
		shape.setFillColor(highlighted ? colors::ButtonHover : colors::Button);
		shape.setOutlineColor(highlighted ? sf::Color::White : colors::ButtonBorder);
		text.setFillColor(highlighted ? sf::Color::White : colors::Text);
	}

	bool Button::contains(sf::Vector2f point) const
	{
		return shape.getGlobalBounds().contains(point);
	}

	void Button::draw(sf::RenderTarget& target) const
	{
		target.draw(shape);
		target.draw(text);
	}

	// ---------------------------------------------------------------- Slider

	namespace
	{
		constexpr float TrackHeight = 8.f;
		constexpr float KnobRadius = 12.f;
	}

	Slider::Slider(sf::Vector2f position, float width, float initialValue)
		: track({ width, TrackHeight }),
		knob(KnobRadius),
		value(initialValue)
	{
		track.setPosition(position);
		track.setFillColor(sf::Color(70, 70, 70));
		fill.setPosition(position);
		fill.setFillColor(colors::ButtonHover);
		knob.setOrigin({ KnobRadius, KnobRadius });
		knob.setFillColor(sf::Color::White);
		knob.setOutlineColor(colors::ButtonBorder);
		knob.setOutlineThickness(2.f);
		setValue(initialValue);
	}

	bool Slider::hit(sf::Vector2f point) const
	{
		sf::FloatRect area = track.getGlobalBounds();
		area.position.x -= KnobRadius;
		area.position.y -= KnobRadius;
		area.size.x += KnobRadius * 2.f;
		area.size.y += KnobRadius * 2.f;
		return area.contains(point);
	}

	bool Slider::setFromX(float x)
	{
		const float left = track.getPosition().x;
		const float width = track.getSize().x;
		const float ratio = std::clamp((x - left) / width, 0.f, 1.f);
		const float newValue = std::round(ratio * 100.f);

		if (newValue == value)
		{
			return false;
		}

		setValue(newValue);
		return true;
	}

	bool Slider::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
	{
		if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
		{
			const sf::Vector2f point = window.mapPixelToCoords(pressed->position);
			if (pressed->button == sf::Mouse::Button::Left && hit(point))
			{
				dragging = true;
				return setFromX(point.x);
			}
		}
		else if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
		{
			if (dragging)
			{
				return setFromX(window.mapPixelToCoords(moved->position).x);
			}
		}
		else if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>())
		{
			if (released->button == sf::Mouse::Button::Left)
			{
				dragging = false;
			}
		}

		return false;
	}

	void Slider::setValue(float newValue)
	{
		value = std::clamp(newValue, 0.f, 100.f);
		const sf::Vector2f position = track.getPosition();
		const float filled = track.getSize().x * (value / 100.f);
		fill.setSize({ filled, TrackHeight });
		knob.setPosition({ position.x + filled, position.y + TrackHeight / 2.f });
	}

	float Slider::getValue() const
	{
		return value;
	}

	void Slider::draw(sf::RenderTarget& target) const
	{
		target.draw(track);
		target.draw(fill);
		target.draw(knob);
	}

	// ---------------------------------------------------------------- Menu

	namespace
	{
		const sf::Vector2f MenuButtonSize{ 340.f, 60.f };
		constexpr float MenuButtonSpacing = 18.f;
		constexpr float TitleBlockHeight = 140.f;
	}

	Menu::Menu(const sf::Font& titleFont, const sf::Font& uiFont, std::string_view titleText,
		const std::vector<std::string>& labels, sf::Vector2f menuCenter)
		: title(titleFont, utf8(titleText), scaledSize(titleFont, 64)),
		subtitle(uiFont, "", scaledSize(uiFont, 28)),
		center(menuCenter)
	{
		const float step = MenuButtonSize.y + MenuButtonSpacing;
		const float totalHeight = TitleBlockHeight + step * static_cast<float>(labels.size());
		const float top = center.y - totalHeight / 2.f;

		title.setFillColor(colors::Title);
		title.setOutlineColor(sf::Color::Black);
		title.setOutlineThickness(3.f);
		centerOrigin(title);
		title.setPosition({ center.x, top + 30.f });

		subtitle.setFillColor(colors::Text);
		subtitle.setPosition({ center.x, top + 90.f });

		float y = top + TitleBlockHeight + MenuButtonSize.y / 2.f;
		for (const std::string& label : labels)
		{
			Button& button = buttons.emplace_back(uiFont, utf8(label), MenuButtonSize);
			button.setCenter({ center.x, y });
			y += step;
		}

		resetSelection();
	}

	void Menu::setSubtitle(std::string_view text)
	{
		subtitle.setString(utf8(text));
		centerOrigin(subtitle);
	}

	void Menu::resetSelection()
	{
		select(0, false);
	}

	void Menu::setFeedbackHandler(FeedbackHandler handler)
	{
		feedback = std::move(handler);
	}

	void Menu::select(std::size_t index, bool notify)
	{
		if (notify && index != selected && feedback)
		{
			feedback(Feedback::Hover);
		}

		selected = index;
		for (std::size_t i = 0; i < buttons.size(); ++i)
		{
			buttons[i].setHighlighted(i == selected);
		}
	}

	std::optional<std::size_t> Menu::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
	{
		if (buttons.empty())
		{
			return std::nullopt;
		}

		if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
		{
			const sf::Vector2f point = window.mapPixelToCoords(moved->position);
			for (std::size_t i = 0; i < buttons.size(); ++i)
			{
				if (buttons[i].contains(point) && i != selected)
				{
					select(i, true);
				}
			}
		}
		else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
		{
			if (pressed->button != sf::Mouse::Button::Left)
			{
				return std::nullopt;
			}

			const sf::Vector2f point = window.mapPixelToCoords(pressed->position);
			for (std::size_t i = 0; i < buttons.size(); ++i)
			{
				if (buttons[i].contains(point))
				{
					select(i, false);
					return i;
				}
			}
		}
		else if (const auto* key = event.getIf<sf::Event::KeyPressed>())
		{
			switch (key->scancode)
			{
			case sf::Keyboard::Scancode::Up:
			case sf::Keyboard::Scancode::W:
				select(selected == 0 ? buttons.size() - 1 : selected - 1, true);
				break;

			case sf::Keyboard::Scancode::Down:
			case sf::Keyboard::Scancode::S:
				select((selected + 1) % buttons.size(), true);
				break;

			case sf::Keyboard::Scancode::Enter:
			case sf::Keyboard::Scancode::NumpadEnter:
			case sf::Keyboard::Scancode::Space:
				return selected;

			default:
				break;
			}
		}

		return std::nullopt;
	}

	void Menu::draw(sf::RenderTarget& target) const
	{
		target.draw(title);
		if (!subtitle.getString().isEmpty())
		{
			target.draw(subtitle);
		}
		for (const Button& button : buttons)
		{
			button.draw(target);
		}
	}
}
