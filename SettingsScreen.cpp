#include "SettingsScreen.hpp"
#include <string>

using Scan = sf::Keyboard::Scancode;

namespace
{
	constexpr float LabelX = 330.f;
	constexpr float SliderX = 540.f;
	constexpr float SliderWidth = 380.f;
	constexpr float PrimaryColumnX = 640.f;
	constexpr float SecondaryColumnX = 870.f;

	constexpr float MusicRowY = 210.f;
	constexpr float SfxRowY = 270.f;
	constexpr float FirstKeyRowY = 420.f;
	constexpr float KeyRowStep = 60.f;

	const sf::Vector2f KeyButtonSize{ 200.f, 46.f };
	const sf::Vector2f BottomButtonSize{ 270.f, 56.f };

	const std::array<const char*, DIRECTION_COUNT> DirectionNames{ "Cima", "Baixo", "Esquerda", "Direita" };

	const char* DefaultHint = "Clique em uma tecla para alterar. Esc volta.";

	sf::Text makeText(const sf::Font& font, std::string_view text, unsigned int size, sf::Color color)
	{
		sf::Text result(font, ui::utf8(text), ui::scaledSize(font, size));
		result.setFillColor(color);
		return result;
	}

	void placeLeft(sf::Text& text, float x, float y)
	{
		const sf::FloatRect bounds = text.getLocalBounds();
		text.setOrigin({ bounds.position.x, bounds.position.y + bounds.size.y / 2.f });
		text.setPosition({ x, y });
	}

	void placeCenter(sf::Text& text, float x, float y)
	{
		ui::centerOrigin(text);
		text.setPosition({ x, y });
	}

	ui::Button makeKeyButton(const sf::Font& font)
	{
		return ui::Button(font, "", KeyButtonSize, 22);
	}

	sf::Text makeDirectionLabel(const sf::Font& font, std::size_t index)
	{
		return makeText(font, DirectionNames[index], 26, ui::colors::Text);
	}
}

SettingsScreen::SettingsScreen(const sf::Font& titleFontRef, const sf::Font& fontRef, Settings& settingsRef, sf::Vector2f windowSize)
	: uiFont(fontRef),
	settings(settingsRef),
	centerX(windowSize.x / 2.f),
	title(makeText(titleFontRef, "Configurações", 56, ui::colors::Title)),
	soundHeader(makeText(titleFontRef, "Som", 30, ui::colors::Title)),
	controlsHeader(makeText(titleFontRef, "Controles", 30, ui::colors::Title)),
	hint(makeText(fontRef, DefaultHint, 22, ui::colors::TextMuted)),
	musicLabel(makeText(fontRef, "Música", 26, ui::colors::Text)),
	sfxLabel(makeText(fontRef, "Efeitos", 26, ui::colors::Text)),
	musicValue(makeText(fontRef, "", 24, ui::colors::Text)),
	sfxValue(makeText(fontRef, "", 24, ui::colors::Text)),
	primaryHeader(makeText(fontRef, "Principal", 20, ui::colors::TextMuted)),
	secondaryHeader(makeText(fontRef, "Alternativa", 20, ui::colors::TextMuted)),
	directionLabels{ {
		makeDirectionLabel(fontRef, 0), makeDirectionLabel(fontRef, 1),
		makeDirectionLabel(fontRef, 2), makeDirectionLabel(fontRef, 3)
	} },
	musicSlider({ SliderX, MusicRowY - 4.f }, SliderWidth, settingsRef.musicVolume),
	sfxSlider({ SliderX, SfxRowY - 4.f }, SliderWidth, settingsRef.sfxVolume),
	keyButtons{ {
		{ { makeKeyButton(fontRef), makeKeyButton(fontRef) } },
		{ { makeKeyButton(fontRef), makeKeyButton(fontRef) } },
		{ { makeKeyButton(fontRef), makeKeyButton(fontRef) } },
		{ { makeKeyButton(fontRef), makeKeyButton(fontRef) } },
	} },
	resetButton(fontRef, ui::utf8("Restaurar padrão"), BottomButtonSize),
	backButton(fontRef, ui::utf8("Voltar"), BottomButtonSize)
{
	placeCenter(title, centerX, 80.f);
	placeLeft(soundHeader, LabelX, 155.f);
	placeLeft(musicLabel, LabelX, MusicRowY);
	placeLeft(sfxLabel, LabelX, SfxRowY);

	placeLeft(controlsHeader, LabelX, 340.f);
	placeCenter(primaryHeader, PrimaryColumnX, 380.f);
	placeCenter(secondaryHeader, SecondaryColumnX, 380.f);

	for (std::size_t i = 0; i < DIRECTION_COUNT; ++i)
	{
		const float y = FirstKeyRowY + KeyRowStep * static_cast<float>(i);
		placeLeft(directionLabels[i], LabelX, y);
		keyButtons[i][0].setCenter({ PrimaryColumnX, y });
		keyButtons[i][1].setCenter({ SecondaryColumnX, y });
	}

	setHint(DefaultHint, ui::colors::TextMuted);
	resetButton.setCenter({ centerX - 150.f, windowSize.y - 90.f });
	backButton.setCenter({ centerX + 150.f, windowSize.y - 90.f });

	refreshLabels();
}

void SettingsScreen::open()
{
	capturing.reset();
	musicSlider.setValue(settings.musicVolume);
	sfxSlider.setValue(settings.sfxVolume);
	setHint(DefaultHint, ui::colors::TextMuted);
	hovered = nullptr;
	updateHover({ -1.f, -1.f });
	refreshLabels();
}

void SettingsScreen::setFeedbackHandler(ui::FeedbackHandler handler)
{
	feedback = std::move(handler);
}

void SettingsScreen::notify(ui::Feedback type)
{
	if (feedback)
	{
		feedback(type);
	}
}

sf::String SettingsScreen::keyName(Scan key) const
{
	const bool hasArrows = uiFont.hasGlyph(U'↑') && uiFont.hasGlyph(U'↓') &&
		uiFont.hasGlyph(U'←') && uiFont.hasGlyph(U'→');

	switch (key)
	{
	case Scan::Unknown: return ui::utf8(uiFont.hasGlyph(U'—') ? "—" : "-");
	case Scan::Up:      return ui::utf8(hasArrows ? "Seta ↑" : "Seta Cima");
	case Scan::Down:    return ui::utf8(hasArrows ? "Seta ↓" : "Seta Baixo");
	case Scan::Left:    return ui::utf8(hasArrows ? "Seta ←" : "Seta Esq.");
	case Scan::Right:   return ui::utf8(hasArrows ? "Seta →" : "Seta Dir.");
	default:            break;
	}

	sf::String name = sf::Keyboard::getDescription(key);
	if (name.getSize() == 1 && name[0] >= U'a' && name[0] <= U'z')
	{
		name[0] = name[0] - U'a' + U'A'; // "w" -> "W"
	}
	return name;
}

void SettingsScreen::refreshLabels()
{
	refreshVolumeLabels();

	for (std::size_t i = 0; i < DIRECTION_COUNT; ++i)
	{
		for (std::size_t slot = 0; slot < KEYS_PER_DIRECTION; ++slot)
		{
			const bool waiting = capturing && capturing->direction == i && capturing->slot == slot;
			keyButtons[i][slot].setLabel(waiting ? ui::utf8("...") : keyName(settings.keys[i][slot]));
		}
	}
}

void SettingsScreen::refreshVolumeLabels()
{
	musicValue.setString(std::to_string(static_cast<int>(settings.musicVolume)) + "%");
	sfxValue.setString(std::to_string(static_cast<int>(settings.sfxVolume)) + "%");
	placeLeft(musicValue, SliderX + SliderWidth + 30.f, MusicRowY);
	placeLeft(sfxValue, SliderX + SliderWidth + 30.f, SfxRowY);
}

void SettingsScreen::setHint(std::string_view text, sf::Color color)
{
	hint.setString(ui::utf8(text));
	hint.setFillColor(color);
	placeCenter(hint, centerX, FirstKeyRowY + KeyRowStep * DIRECTION_COUNT + 10.f);
}

void SettingsScreen::updateHover(sf::Vector2f point)
{
	const void* nowHovered = nullptr;

	for (std::size_t i = 0; i < DIRECTION_COUNT; ++i)
	{
		for (std::size_t slot = 0; slot < KEYS_PER_DIRECTION; ++slot)
		{
			const bool waiting = capturing && capturing->direction == i && capturing->slot == slot;
			const bool over = keyButtons[i][slot].contains(point);
			keyButtons[i][slot].setHighlighted(waiting || over);
			if (over) nowHovered = &keyButtons[i][slot];
		}
	}

	resetButton.setHighlighted(resetButton.contains(point));
	backButton.setHighlighted(backButton.contains(point));
	if (resetButton.contains(point)) nowHovered = &resetButton;
	if (backButton.contains(point)) nowHovered = &backButton;

	if (nowHovered != hovered && nowHovered != nullptr)
	{
		notify(ui::Feedback::Hover);
	}
	hovered = nowHovered;
}

void SettingsScreen::assignKey(KeySlot target, Scan key)
{
	Scan& current = settings.keys[target.direction][target.slot];

	// Se a tecla ja estiver em uso em outro lugar, troca as duas de lugar.
	for (auto& directionKeys : settings.keys)
	{
		for (Scan& other : directionKeys)
		{
			if (&other != &current && other == key)
			{
				other = current;
			}
		}
	}

	current = key;
}

SettingsResult SettingsScreen::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
	// Esperando o jogador pressionar a nova tecla.
	if (capturing)
	{
		if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
		{
			const Scan key = keyPressed->scancode;

			if (key == Scan::Escape)
			{
				capturing.reset();
				setHint(DefaultHint, ui::colors::TextMuted);
				notify(ui::Feedback::Back);
			}
			else if (Settings::isReservedKey(key))
			{
				setHint("Essa tecla é reservada (Esc, P e F3). Escolha outra.", ui::colors::Warning);
				notify(ui::Feedback::Back);
				return SettingsResult::None;
			}
			else
			{
				assignKey(*capturing, key);
				capturing.reset();
				setHint(DefaultHint, ui::colors::TextMuted);
				notify(ui::Feedback::Click);
			}

			refreshLabels();
			updateHover(window.mapPixelToCoords(sf::Mouse::getPosition(window)));
			return SettingsResult::None;
		}
	}
	else if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
	{
		if (keyPressed->scancode == Scan::Escape)
		{
			notify(ui::Feedback::Back);
			return SettingsResult::Back;
		}
	}

	SettingsResult result = SettingsResult::None;

	if (musicSlider.handleEvent(event, window))
	{
		settings.musicVolume = musicSlider.getValue();
		result = SettingsResult::VolumeChanged;
	}
	if (sfxSlider.handleEvent(event, window))
	{
		settings.sfxVolume = sfxSlider.getValue();
		result = SettingsResult::VolumeChanged;
	}

	if (result == SettingsResult::VolumeChanged)
	{
		refreshVolumeLabels();
	}

	if (const auto* moved = event.getIf<sf::Event::MouseMoved>())
	{
		updateHover(window.mapPixelToCoords(moved->position));
	}
	else if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>())
	{
		if (pressed->button != sf::Mouse::Button::Left)
		{
			return result;
		}

		const sf::Vector2f point = window.mapPixelToCoords(pressed->position);

		for (std::size_t i = 0; i < DIRECTION_COUNT; ++i)
		{
			for (std::size_t slot = 0; slot < KEYS_PER_DIRECTION; ++slot)
			{
				if (keyButtons[i][slot].contains(point))
				{
					capturing = KeySlot{ i, slot };
					notify(ui::Feedback::Click);
					setHint(std::string("Pressione a nova tecla para ") + DirectionNames[i] + " (Esc cancela)", ui::colors::Warning);
				}
			}
		}

		if (resetButton.contains(point))
		{
			settings.keys = Settings::defaultKeys();
			settings.musicVolume = Settings{}.musicVolume;
			settings.sfxVolume = Settings{}.sfxVolume;
			musicSlider.setValue(settings.musicVolume);
			sfxSlider.setValue(settings.sfxVolume);
			capturing.reset();
			setHint("Configurações restauradas.", ui::colors::TextMuted);
			notify(ui::Feedback::Click);
			result = SettingsResult::VolumeChanged;
		}
		else if (backButton.contains(point))
		{
			notify(ui::Feedback::Back);
			return SettingsResult::Back;
		}

		refreshLabels(); // um clique pode ter mudado teclas ou o estado de captura
		updateHover(point);
	}

	return result;
}

void SettingsScreen::draw(sf::RenderTarget& target) const
{
	target.draw(title);
	target.draw(soundHeader);
	target.draw(musicLabel);
	target.draw(sfxLabel);
	musicSlider.draw(target);
	sfxSlider.draw(target);
	target.draw(musicValue);
	target.draw(sfxValue);

	target.draw(controlsHeader);
	target.draw(primaryHeader);
	target.draw(secondaryHeader);

	for (std::size_t i = 0; i < DIRECTION_COUNT; ++i)
	{
		target.draw(directionLabels[i]);
		for (const ui::Button& button : keyButtons[i])
		{
			button.draw(target);
		}
	}

	target.draw(hint);
	resetButton.draw(target);
	backButton.draw(target);
}
