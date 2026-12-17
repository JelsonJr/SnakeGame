#pragma once

#include <SFML/Audio.hpp>
#include <array>
#include <optional>
#include <vector>

// Efeitos sonoros curtos 
enum class Sfx
{
	Hover,     // selecao do menu mudou
	Click,     // botao confirmado
	Back,      // voltar / cancelar
	Pause,
	Resume,
	Eat,       // comeu a fruta
	Milestone, // marco de pontuacao
	Death,     // bateu
	GameOver,  // vinheta depois da batida
	Win,       // vinheta de vitoria
	Count
};

// Musicas longas
enum class MusicTrack
{
	None,
	Menu,
	Game
};

class AudioManager
{
public:
	AudioManager();

	void setMusicVolume(float volume);
	void setSfxVolume(float volume);

	void play(Sfx sfx);
	void playAfter(Sfx sfx, float delaySeconds);
	void cancelPending(); // descarta sons agendados com playAfter

	void playMusic(MusicTrack track);
	void stopMusic();
	void setMusicDucked(bool ducked);

	void update(float deltaTime);

private:
	struct Delayed
	{
		Sfx sfx;
		float remaining;
	};

	static constexpr std::size_t SfxCount = static_cast<std::size_t>(Sfx::Count);

	std::array<std::optional<sf::SoundBuffer>, SfxCount> buffers;
	std::array<std::vector<sf::Sound>, SfxCount> voices;
	std::array<std::size_t, SfxCount> nextVoice{};
	std::vector<Delayed> delayed;

	sf::Music menuMusic;
	sf::Music gameMusic;
	bool menuMusicLoaded = false;
	bool gameMusicLoaded = false;
	MusicTrack currentTrack = MusicTrack::None;

	float musicVolume = 50.f;
	float sfxVolume = 70.f;
	bool ducked = false;

	sf::Music* musicFor(MusicTrack track);
	void applyMusicVolume();
};
