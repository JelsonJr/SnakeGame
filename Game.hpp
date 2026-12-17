#pragma once
#include <SFML/Graphics.hpp>
#include <optional>
#include <stdexcept>
#include "Snake.hpp"
#include "Fruit.hpp"
#include "GameState.hpp"
#include "Settings.hpp"
#include "SettingsScreen.hpp"
#include "UI.hpp"
#include "Audio.hpp"

class Game
{
public:
	Game();
	void run();

private:
	const int cols, rows, tileSize, width, height;
	int score = 0;
	const float delay;
	float timer;
	const Area playArea;

	Snake snake;
	Fruit fruit;
	GameState state;
	GameState settingsReturnState = GameState::MainMenu;

	Settings settings;
	AudioManager audio;

	sf::Font titleFont; 
	sf::Font uiFont;    
	sf::Text scoreText;

	// Contador de desempenho (F3) e checagem do VSync.
	sf::Text perfText;
	bool showPerf = false;
	float perfTime = 0.f, perfWorst = 0.f;
	int perfFrames = 0;
	bool vsyncChecked = false;
	float vsyncCheckTime = 0.f;
	int vsyncCheckFrames = 0;

	sf::RenderWindow window;
	sf::Clock clock;

	sf::RectangleShape overlay;
	sf::VertexArray board; 
	sf::Texture grassDetailsTexture; // assets/sprites/grass.png (opcional)
	sf::VertexArray grassDetails;  
	bool hasGrassDetails = false;
	sf::Texture spriteSheet;      // assets/sprites/snake.png (cabeca, corpo, curva, cauda, fruta)
	sf::VertexArray worldVertices; 
	bool worldDirty = true;     

	std::optional<ui::Menu> mainMenu, pauseMenu, gameOverMenu, winMenu;
	std::optional<SettingsScreen> settingsScreen;

	// Eventos
	void loop_events();
	void handleMainMenuEvent(const sf::Event& event);
	void handlePlayingEvent(const sf::Event& event);
	void handlePauseEvent(const sf::Event& event);
	void handleSettingsEvent(const sf::Event& event);
	void handleEndScreenEvent(ui::Menu& menu, const sf::Event& event);

	// Logica
	void update(float deltaTime);
	void updateFrameStats(float deltaTime);
	void startGame();
	void pause();
	void resume();
	void gameOver();
	void win();
	void goToMainMenu();
	void openSettings();
	void closeSettings();
	void applyVolume();
	void playFeedback(ui::Feedback feedback);
	void quit();

	// Desenho
	void render();
	void buildBoard();
	void buildGrassDetails();
	void drawBoard();
	void drawWorld();
	void rebuildWorldVertices();
	bool isWorldVisible() const;

	void build_screens();
};
