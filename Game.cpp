#include "Game.hpp"
#include "Platform.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>

namespace
{
	const std::string SettingsFile = "settings.cfg";
	const std::string GithubUrl = "https://github.com/JelsonJr";
	const std::string TitleFontFile = "assets/fonts/title.ttf";
	const std::string UiFontFile = "assets/fonts/ui.ttf";
	const std::string FontConfigFile = "assets/fonts/fonts.cfg";

	constexpr int WallThickness = 1;

	const sf::Color GrassTones[3] = { { 78, 120, 52 }, { 72, 114, 48 }, { 84, 126, 56 } };
	const sf::Color GridColor{ 0, 0, 0, 14 };

	const std::string SpriteSheetFile = "assets/sprites/snake.png";
	enum SpriteFrame
	{
		FrameHead = 0,     // olhando para a direita (pescoco a esquerda)
		FrameStraight = 1, // liga esquerda e direita
		FrameCorner = 2,   // liga esquerda e baixo
		FrameTail = 3,     // liga a direita
		FrameFruit = 4
	};

	// Barro (borda)
	const sf::Color MudColor{ 112, 80, 50 };
	const sf::Color MudDark{ 86, 60, 38 };
	const sf::Color MudLight{ 138, 102, 66 };
	const sf::Color MudRim{ 64, 44, 28 };          // linha onde o barro encontra o mato

	// semente fixa para que o tabuleiro seja sempre igual (mesmo layout de grama, barro e detalhes)
	constexpr unsigned int BoardSeed = 2024;

	const std::string GrassDetailsFile = "assets/sprites/grass.png";
	constexpr float GrassDetailChance = 0.2f;     // aproximadamente 1 em cada 5 casas do gramado recebe um detalhe
	constexpr unsigned int GrassDetailSeed = 7;

	// se o driver ignorar o VSync, limita aqui
	constexpr float VsyncCheckSeconds = 2.f;
	constexpr float VsyncBrokenFps = 300.f;
	constexpr unsigned int FallbackFpsLimit = 144;

	constexpr int MilestoneEvery = 10;           // som especial a cada 10 frutas
	constexpr float GameOverJingleDelay = 0.45f; // vinheta depois do som da batida

	void loadFont(sf::Font& font, const std::string& path)
	{
		if (!font.openFromFile(path))
		{
			throw std::runtime_error("Falha ao carregar a fonte " + path);
		}
	}

	std::pair<float, float> loadFontScales()
	{
		float titleScale = 1.f;
		float uiScale = 1.f;

		std::ifstream file(FontConfigFile);
		std::string line;
		while (std::getline(file, line))
		{
			const auto separator = line.find('=');
			if (separator == std::string::npos) continue;

			const std::string key = line.substr(0, separator);
			std::istringstream value(line.substr(separator + 1));
			float number = 1.f;
			if (!(value >> number)) continue;

			if (key == "title_scale") titleScale = number;
			else if (key == "ui_scale") uiScale = number;
		}

		return { titleScale, uiScale };
	}
}

Game::Game()
	: cols(20),
	rows(13),
	tileSize(64),
	width(cols* tileSize),
	height(rows* tileSize),
	playArea{ WallThickness, WallThickness, cols - 2 * WallThickness, rows - 2 * WallThickness },
	delay(0.18f),
	timer(0.f),
	state(GameState::MainMenu),
	window(
		sf::VideoMode({ static_cast<unsigned int>(width),
						 static_cast<unsigned int>(height) }),
		"Snake Game",
		sf::Style::Titlebar | sf::Style::Close
	),
	scoreText(uiFont, "Score: 0", 24),
	perfText(uiFont, "", 18),
	overlay({ static_cast<float>(width), static_cast<float>(height) })
{
	window.setKeyRepeatEnabled(false);
	window.setVerticalSyncEnabled(true);
	
	sf::Image icon;

	if (icon.loadFromFile("assets/sprites/icon.png")) {
		window.setIcon(icon);
	} else {
		std::cerr << "Aviso: nao foi possivel carregar o icone da janela\n";
	}

	const auto [titleScale, uiScale] = loadFontScales();
	loadFont(titleFont, TitleFontFile);
	loadFont(uiFont, UiFontFile);
	ui::setFontScale(titleFont, titleScale);
	ui::setFontScale(uiFont, uiScale);
	scoreText.setCharacterSize(ui::scaledSize(uiFont, 24));
	perfText.setCharacterSize(ui::scaledSize(uiFont, 18));
	perfText.setFillColor(sf::Color::White);
	perfText.setOutlineColor(sf::Color::Black);
	perfText.setOutlineThickness(2.f);
	perfText.setPosition({ 10.f, 8.f });

	settings.load(SettingsFile); // se nao existir, usa os valores padrao

	scoreText.setFillColor(sf::Color::White);
	scoreText.setOutlineColor(sf::Color::Black);
	scoreText.setOutlineThickness(2.f);
	overlay.setFillColor(ui::colors::Overlay);

	buildBoard();

	if (!spriteSheet.loadFromFile(SpriteSheetFile)) {
		throw std::runtime_error("Falha ao carregar " + SpriteSheetFile);
	}

	worldVertices.setPrimitiveType(sf::PrimitiveType::Triangles);

	build_screens();
	applyVolume();
	audio.playMusic(MusicTrack::Menu);
}

void Game::build_screens()
{
	const sf::Vector2f center{ width / 2.f, height / 2.f };

	mainMenu.emplace(titleFont, uiFont, "Snake Game",
		std::vector<std::string>{ "Jogar", "Configurações", "GitHub (JelsonJr)", "Sair" }, center);

	pauseMenu.emplace(titleFont, uiFont, "Pausado",
		std::vector<std::string>{ "Continuar", "Configurações", "Menu principal" }, center);

	gameOverMenu.emplace(titleFont, uiFont, "Game Over",
		std::vector<std::string>{ "Jogar novamente", "Menu principal" }, center);

	winMenu.emplace(titleFont, uiFont, "Você venceu!",
		std::vector<std::string>{ "Jogar novamente", "Menu principal" }, center);

	settingsScreen.emplace(titleFont, uiFont, settings, sf::Vector2f{ static_cast<float>(width), static_cast<float>(height) });

	const auto feedback = [this](ui::Feedback type) { playFeedback(type); };
	mainMenu->setFeedbackHandler(feedback);
	pauseMenu->setFeedbackHandler(feedback);
	gameOverMenu->setFeedbackHandler(feedback);
	winMenu->setFeedbackHandler(feedback);
	settingsScreen->setFeedbackHandler(feedback);
}

void Game::run() {
	while (window.isOpen())
	{
		float deltaTime = clock.restart().asSeconds();
		updateFrameStats(deltaTime);

		this->loop_events();

		if (!window.isOpen())
		{
			break;
		}

		this->update(deltaTime);
		audio.update(deltaTime);
		this->render();
	}
}

void Game::loop_events() {
	while (const std::optional event = window.pollEvent())
	{
		if (const auto* key = event->getIf<sf::Event::KeyPressed>();
			key && key->scancode == sf::Keyboard::Scancode::F3)
		{
			showPerf = !showPerf;
			continue;
		}

		if (event->is<sf::Event::Closed>())
		{
			quit();
			return;
		}

		// Pausa sozinho se a janela perder o foco (alt+tab, etc).
		if (event->is<sf::Event::FocusLost>() && state == GameState::Playing)
		{
			pause();
			continue;
		}

		switch (state)
		{
		case GameState::MainMenu: handleMainMenuEvent(*event); break;
		case GameState::Playing:  handlePlayingEvent(*event); break;
		case GameState::Paused:   handlePauseEvent(*event); break;
		case GameState::Settings: handleSettingsEvent(*event); break;
		case GameState::GameOver: handleEndScreenEvent(*gameOverMenu, *event); break;
		case GameState::Win:      handleEndScreenEvent(*winMenu, *event); break;
		}

		if (!window.isOpen())
		{
			return;
		}
	}
}

void Game::handleMainMenuEvent(const sf::Event& event)
{
	const std::optional<std::size_t> choice = mainMenu->handleEvent(event, window);
	if (!choice)
	{
		return;
	}

	audio.play(Sfx::Click);

	switch (*choice)
	{
	case 0: startGame(); break;
	case 1: settingsReturnState = GameState::MainMenu; openSettings(); break;
	case 2: openUrl(GithubUrl); break;
	case 3: quit(); break;
	}
}

void Game::handlePlayingEvent(const sf::Event& event)
{
	const auto* keyPressed = event.getIf<sf::Event::KeyPressed>();
	if (!keyPressed)
	{
		return;
	}

	if (keyPressed->scancode == sf::Keyboard::Scancode::Escape ||
		keyPressed->scancode == sf::Keyboard::Scancode::P)
	{
		pause();
		return;
	}

	if (const std::optional<Direction> direction = settings.directionFor(keyPressed->scancode))
	{
		snake.setDirection(*direction);
	}
}

void Game::handlePauseEvent(const sf::Event& event)
{
	if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>())
	{
		if (keyPressed->scancode == sf::Keyboard::Scancode::Escape ||
			keyPressed->scancode == sf::Keyboard::Scancode::P)
		{
			resume();
			return;
		}
	}

	const std::optional<std::size_t> choice = pauseMenu->handleEvent(event, window);
	if (!choice)
	{
		return;
	}

	switch (*choice)
	{
	case 0: resume(); break; // resume() ja toca o proprio som
	case 1: audio.play(Sfx::Click); settingsReturnState = GameState::Paused; openSettings(); break;
	case 2: audio.play(Sfx::Click); goToMainMenu(); break;
	}
}

void Game::handleSettingsEvent(const sf::Event& event)
{
	switch (settingsScreen->handleEvent(event, window))
	{
	case SettingsResult::VolumeChanged: applyVolume(); break;
	case SettingsResult::Back:          closeSettings(); break;
	case SettingsResult::None:          break;
	}
}

void Game::handleEndScreenEvent(ui::Menu& menu, const sf::Event& event)
{
	const std::optional<std::size_t> choice = menu.handleEvent(event, window);
	if (!choice)
	{
		return;
	}

	audio.play(Sfx::Click);

	switch (*choice)
	{
	case 0: startGame(); break;
	case 1: goToMainMenu(); break;
	}
}

void Game::updateFrameStats(float deltaTime)
{
	// Confere uma vez se o VSync esta funcionando.
	if (!vsyncChecked)
	{
		vsyncCheckTime += deltaTime;
		++vsyncCheckFrames;
		if (vsyncCheckTime >= VsyncCheckSeconds)
		{
			vsyncChecked = true;
			if (static_cast<float>(vsyncCheckFrames) / vsyncCheckTime > VsyncBrokenFps)
			{
				window.setVerticalSyncEnabled(false);
				window.setFramerateLimit(FallbackFpsLimit);
				std::cerr << "Aviso: VSync ignorado pelo driver, limitando a " << FallbackFpsLimit << " FPS\n";
			}
		}
	}

	// Contador do F3: media e pior quadro a cada meio segundo.
	perfTime += deltaTime;
	++perfFrames;
	perfWorst = std::max(perfWorst, deltaTime);
	if (perfTime >= 0.5f)
	{
		const float fps = static_cast<float>(perfFrames) / perfTime;
		const float avgMs = perfTime * 1000.f / static_cast<float>(perfFrames);
		perfText.setString("FPS: " + std::to_string(static_cast<int>(fps + 0.5f)) +
			"  |  quadro: " + std::to_string(static_cast<int>(avgMs * 10.f + 0.5f) / 10) + "." +
			std::to_string(static_cast<int>(avgMs * 10.f + 0.5f) % 10) + " ms" +
			"  |  pior: " + std::to_string(static_cast<int>(perfWorst * 1000.f + 0.5f)) + " ms");
		perfTime = 0.f;
		perfFrames = 0;
		perfWorst = 0.f;
	}
}

void Game::update(float deltaTime)
{
	if (state != GameState::Playing)
	{
		timer = 0.f;
		return;
	}

	timer += deltaTime;

	while (timer >= delay && state == GameState::Playing)
	{
		timer -= delay;
		snake.update();
		worldDirty = true;

		Position snakeHead = snake.getHead();
		bool hitSelf = snake.checkSelfColision();
		bool hitWall = !playArea.contains(snakeHead);

		if (hitSelf || hitWall)
		{
			gameOver();
			break;
		}

		Position fruitPosition = fruit.getPosition();

		if (snakeHead == fruitPosition) {
			snake.grow();
			score++;
			scoreText.setString("Score: " + std::to_string(score));
			audio.play(score % MilestoneEvery == 0 ? Sfx::Milestone : Sfx::Eat);

			if (snake.getSize() >= playArea.cellCount())
			{
				win();
				break;
			}

			fruit.spawn(playArea, snake);
		}
	}
}

void Game::startGame()
{
	score = 0;
	timer = 0.f;
	state = GameState::Playing;

	scoreText.setString("Score: 0");
	snake.reset();
	fruit.spawn(playArea, snake);
	worldDirty = true;

	audio.cancelPending();
	audio.playMusic(MusicTrack::Game);
}

void Game::pause()
{
	state = GameState::Paused;
	pauseMenu->resetSelection();
	audio.play(Sfx::Pause);
	audio.setMusicDucked(true);
}

void Game::resume()
{
	state = GameState::Playing;
	timer = 0.f;
	audio.play(Sfx::Resume);
	audio.setMusicDucked(false);
}

void Game::gameOver()
{
	state = GameState::GameOver;
	gameOverMenu->setSubtitle("Pontuação: " + std::to_string(score));
	gameOverMenu->resetSelection();

	audio.stopMusic();
	audio.play(Sfx::Death);
	audio.playAfter(Sfx::GameOver, GameOverJingleDelay);
}

void Game::win()
{
	state = GameState::Win;
	winMenu->setSubtitle("Pontuação: " + std::to_string(score));
	winMenu->resetSelection();

	audio.stopMusic();
	audio.play(Sfx::Win);
}

void Game::goToMainMenu()
{
	state = GameState::MainMenu;
	mainMenu->resetSelection();
	audio.cancelPending();
	audio.playMusic(MusicTrack::Menu);
}

void Game::openSettings()
{
	settingsScreen->open();
	state = GameState::Settings;
}

void Game::closeSettings()
{
	settings.save(SettingsFile);
	state = settingsReturnState;
}

void Game::applyVolume()
{
	audio.setMusicVolume(settings.musicVolume);
	audio.setSfxVolume(settings.sfxVolume);
}

void Game::playFeedback(ui::Feedback type)
{
	switch (type)
	{
	case ui::Feedback::Hover: audio.play(Sfx::Hover); break;
	case ui::Feedback::Click: audio.play(Sfx::Click); break;
	case ui::Feedback::Back:  audio.play(Sfx::Back); break;
	}
}

void Game::quit()
{
	settings.save(SettingsFile);
	window.close();
}

bool Game::isWorldVisible() const
{
	switch (state)
	{
	case GameState::MainMenu: return false;
	case GameState::Settings: return settingsReturnState == GameState::Paused;
	default:                  return true;
	}
}

void Game::render() {
	window.clear(sf::Color::Black);

	if (isWorldVisible())
	{
		drawWorld();
	}
	else
	{
		drawBoard();
	}

	if (state != GameState::Playing)
	{
		// Configuracoes tem mais texto, entao escurece mais o fundo.
		overlay.setFillColor(state == GameState::Settings ? ui::colors::OverlayStrong : ui::colors::Overlay);
		window.draw(overlay);
	}

	switch (state)
	{
	case GameState::MainMenu: mainMenu->draw(window); break;
	case GameState::Paused:   pauseMenu->draw(window); break;
	case GameState::Settings: settingsScreen->draw(window); break;
	case GameState::GameOver: gameOverMenu->draw(window); break;
	case GameState::Win:      winMenu->draw(window); break;
	case GameState::Playing:  break;
	}

	if (showPerf)
	{
		window.draw(perfText);
	}

	window.display();
}

namespace
{
	// Helpers para montar o tabuleiro com triangulos (2 triangulos = 1 retangulo).
	void addRect(sf::VertexArray& va, sf::Vector2f pos, sf::Vector2f size, sf::Color color)
	{
		const sf::Vector2f a = pos;
		const sf::Vector2f b{ pos.x + size.x, pos.y };
		const sf::Vector2f c{ pos.x + size.x, pos.y + size.y };
		const sf::Vector2f d{ pos.x, pos.y + size.y };
		for (const sf::Vector2f& p : { a, b, c, a, c, d })
		{
			va.append(sf::Vertex{ p, color });
		}
	}
}

void Game::buildBoard()
{
	board.clear();
	board.setPrimitiveType(sf::PrimitiveType::Triangles);

	std::mt19937 rng(BoardSeed);
	std::uniform_real_distribution<float> chance(0.f, 1.f);
	std::uniform_real_distribution<float> inTile(10.f, static_cast<float>(tileSize) - 10.f);
	std::uniform_real_distribution<float> speckSize(3.f, 8.f);

	const float tile = static_cast<float>(tileSize);

	for (int x = 0; x < cols; x++) {
		for (int y = 0; y < rows; y++) {
			const sf::Vector2f pos{ x * tile, y * tile };

			if (playArea.contains({ x, y })) {
				addRect(board, pos, { tile, tile }, GrassTones[rng() % 3]);
			}
			else {
				// Barro: base marrom com pedrinhas e manchas.
				addRect(board, pos, { tile, tile }, MudColor);

				const int specks = 3 + static_cast<int>(chance(rng) * 4.f);
				for (int i = 0; i < specks; i++) {
					const float s = speckSize(rng);
					addRect(board, pos + sf::Vector2f{ inTile(rng), inTile(rng) }, { s, s * 0.7f },
						chance(rng) < 0.5f ? MudDark : MudLight);
				}
			}
		}
	}

	const sf::Vector2f areaPos{ playArea.left * tile, playArea.top * tile };
	const sf::Vector2f areaSize{ playArea.width * tile, playArea.height * tile };

	for (int x = playArea.left + 1; x < playArea.left + playArea.width; x++) {
		addRect(board, { x * tile - 1.f, areaPos.y }, { 2.f, areaSize.y }, GridColor);
	}

	for (int y = playArea.top + 1; y < playArea.top + playArea.height; y++) {
		addRect(board, { areaPos.x, y * tile - 1.f }, { areaSize.x, 2.f }, GridColor);
	}

	constexpr float Rim = 4.f;
	addRect(board, { areaPos.x - Rim, areaPos.y - Rim }, { areaSize.x + 2 * Rim, Rim }, MudRim);           // cima
	addRect(board, { areaPos.x - Rim, areaPos.y + areaSize.y }, { areaSize.x + 2 * Rim, Rim }, MudRim);    // baixo
	addRect(board, { areaPos.x - Rim, areaPos.y }, { Rim, areaSize.y }, MudRim);                           // esquerda
	addRect(board, { areaPos.x + areaSize.x, areaPos.y }, { Rim, areaSize.y }, MudRim);                    // direita

	buildGrassDetails();
}

void Game::buildGrassDetails()
{
	grassDetails.clear();
	grassDetails.setPrimitiveType(sf::PrimitiveType::Triangles);
	hasGrassDetails = false;

	if (!std::filesystem::exists(GrassDetailsFile)) {
		return;
	}

	if (!grassDetailsTexture.loadFromFile(GrassDetailsFile)) {
		std::cerr << "Aviso: nao foi possivel carregar " << GrassDetailsFile << '\n';
		return;
	}

	const sf::Vector2u size = grassDetailsTexture.getSize();
	const unsigned int tile = static_cast<unsigned int>(tileSize);
	
	if (size.y != tile || size.x < tile || size.x % tile != 0) {
		std::cerr << "Aviso: " << GrassDetailsFile << " deve ter " << tile << " px de altura e largura multipla de "
			<< tile << " (exporte em 400%). Detalhes de grama desligados.\n";
		return;
	}

	const int frameCount = static_cast<int>(size.x / tile);
	const float t = static_cast<float>(tileSize);

	std::mt19937 rng(GrassDetailSeed);
	std::uniform_real_distribution<float> chance(0.f, 1.f);
	std::uniform_int_distribution<int> pickFrame(0, frameCount - 1);

	for (int x = playArea.left; x < playArea.left + playArea.width; x++) {
		for (int y = playArea.top; y < playArea.top + playArea.height; y++) {
			if (chance(rng) >= GrassDetailChance) {
				continue;
			}

			const int frame = pickFrame(rng);
			const bool mirrored = chance(rng) < 0.5f;

			const sf::Vector2f pos{ x * t, y * t };
			const sf::Vector2f corners[4] = { pos, { pos.x + t, pos.y }, { pos.x + t, pos.y + t }, { pos.x, pos.y + t } };

			float u0 = static_cast<float>(frame) * t;
			float u1 = u0 + t;
			
			if (mirrored) {
				std::swap(u0, u1);
			}

			const sf::Vector2f tex[4] = { { u0, 0.f }, { u1, 0.f }, { u1, t }, { u0, t } };

			for (int k : { 0, 1, 2, 0, 2, 3 }) {
				grassDetails.append(sf::Vertex{ corners[k], sf::Color::White, tex[k] });
			}
		}
	}

	hasGrassDetails = true;
}

void Game::drawBoard()
{
	window.draw(board);
	if (hasGrassDetails) {
		window.draw(grassDetails, sf::RenderStates(&grassDetailsTexture));
	}
}

void Game::drawWorld()
{
	drawBoard();

	if (worldDirty)
	{
		rebuildWorldVertices();
		worldDirty = false;
	}
	window.draw(worldVertices, sf::RenderStates(&spriteSheet));

	auto bounds = scoreText.getLocalBounds();

	scoreText.setPosition(
		{
			static_cast<float>(width) - bounds.size.x - 10.f,
			5.f
		}
	);

	window.draw(scoreText);
}

namespace
{
	// Direcao de a ate b (vizinhos), no sentido horario: 0 direita, 1 baixo, 2 esquerda, 3 cima.
	int directionTo(const Position& a, const Position& b)
	{
		if (b.x > a.x) return 0;
		if (b.y > a.y) return 1;
		if (b.x < a.x) return 2;
		return 3;
	}

	int wrap4(int value)
	{
		return ((value % 4) + 4) % 4;
	}

	// Adiciona um quadro do sprite sheet na casa, girado "rotation" x 90 graus (horario).
	void addSprite(sf::VertexArray& va, sf::Vector2f pos, float tile, int frame, int rotation)
	{
		const sf::Vector2f corners[4] = {
			pos, { pos.x + tile, pos.y }, { pos.x + tile, pos.y + tile }, { pos.x, pos.y + tile }
		};
		const float u = static_cast<float>(frame) * tile;
		const sf::Vector2f tex[4] = { { u, 0.f }, { u + tile, 0.f }, { u + tile, tile }, { u, tile } };

		// Girar a imagem = cada canto da casa mostra o canto da textura "rotation" posicoes antes.
		for (int k : { 0, 1, 2, 0, 2, 3 })
		{
			va.append(sf::Vertex{ corners[k], sf::Color::White, tex[wrap4(k - rotation)] });
		}
	}
}

void Game::rebuildWorldVertices()
{
	worldVertices.clear();
	const float tile = static_cast<float>(tileSize);
	auto cellPos = [&](const Position& p) { return sf::Vector2f{ p.x * tile, p.y * tile }; };

	addSprite(worldVertices, cellPos(fruit.getPosition()), tile, FrameFruit, 0);

	const auto& body = snake.getBody();
	// Logo depois de comer, a cauda fica repetida na mesma casa: ignora as copias.
	int last = snake.getSize() - 1;
	while (last > 0 && body[last] == body[last - 1]) {
		--last;
	}

	// Da cauda para a cabeca, para a cabeca ficar por cima.
	for (int i = last; i >= 0; --i)
	{
		int frame = FrameStraight;
		int rotation = 0;

		if (i == 0) {
			frame = FrameHead;
			// O quadro base tem o pescoco a esquerda (direcao 2).
			rotation = last > 0 ? wrap4(directionTo(body[0], body[1]) - 2) : 0;
		}
		else if (i == last) {
			frame = FrameTail;
			// O quadro base liga a direita (direcao 0).
			rotation = directionTo(body[i], body[i - 1]);
		}
		else {
			const int toHead = directionTo(body[i], body[i - 1]);
			const int toTail = directionTo(body[i], body[i + 1]);

			if (wrap4(toHead - toTail) == 2) {
				frame = FrameStraight; // reto: horizontal (0) ou vertical (1)
				rotation = toHead % 2;
			}
			else {
				// Curva: o quadro base liga baixo (1) e esquerda (2).
				// Gira ate ligar {s, s+1}, onde s e a primeira das duas direcoes no sentido horario.
				frame = FrameCorner;
				const int s = wrap4(toTail - toHead) == 1 ? toHead : toTail;
				rotation = wrap4(s - 1);
			}
		}

		addSprite(worldVertices, cellPos(body[i]), tile, frame, rotation);
	}
}
