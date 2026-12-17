#include "Audio.hpp"
#include <algorithm>
#include <iostream>

namespace
{
	// Quantas copias do mesmo som podem tocar ao mesmo tempo
	constexpr std::size_t VoicesPerSfx = 3;
	constexpr float DuckedMusicFactor = 0.35f;

	constexpr float MenuMusicGain = 0.55f;
	constexpr float GameMusicGain = 0.45f;

	struct SfxInfo
	{
		const char* file;
		float gain;
	};

	constexpr std::array<SfxInfo, static_cast<std::size_t>(Sfx::Count)> SfxTable{ {
		{ "assets/sounds/hover.wav",     0.35f },
		{ "assets/sounds/click.wav",     0.70f },
		{ "assets/sounds/back.wav",      0.70f },
		{ "assets/sounds/pause.wav",     0.70f },
		{ "assets/sounds/resume.wav",    0.70f },
		{ "assets/sounds/eat.wav",       0.60f },
		{ "assets/sounds/milestone.wav", 0.70f },
		{ "assets/sounds/death.wav",     0.80f },
		{ "assets/sounds/gameover.wav",  0.75f },
		{ "assets/sounds/win.wav",       0.80f },
	} };

	constexpr const char* MenuMusicFile = "assets/music/menu.ogg";
	constexpr const char* GameMusicFile = "assets/music/game.ogg";
}

AudioManager::AudioManager()
{
	// Se um arquivo faltar, o jogo continua funcionando
	for (std::size_t i = 0; i < SfxTable.size(); ++i)
	{
		sf::SoundBuffer buffer;
		if (buffer.loadFromFile(SfxTable[i].file))
		{
			buffers[i] = std::move(buffer);

			voices[i].reserve(VoicesPerSfx); // evita realocar (o som guarda ponteiro p/ o buffer)
			for (std::size_t v = 0; v < VoicesPerSfx; ++v)
			{
				voices[i].emplace_back(*buffers[i]);
			}
		}
		else
		{
			std::cerr << "Aviso: nao foi possivel carregar " << SfxTable[i].file << '\n';
		}
	}

	menuMusicLoaded = menuMusic.openFromFile(MenuMusicFile);
	gameMusicLoaded = gameMusic.openFromFile(GameMusicFile);
	if (!menuMusicLoaded) std::cerr << "Aviso: nao foi possivel abrir " << MenuMusicFile << '\n';
	if (!gameMusicLoaded) std::cerr << "Aviso: nao foi possivel abrir " << GameMusicFile << '\n';

	menuMusic.setLooping(true);
	gameMusic.setLooping(true);
	applyMusicVolume();
}

void AudioManager::setMusicVolume(float volume)
{
	musicVolume = std::clamp(volume, 0.f, 100.f);
	applyMusicVolume();
}

void AudioManager::setSfxVolume(float volume)
{
	sfxVolume = std::clamp(volume, 0.f, 100.f);
}

void AudioManager::play(Sfx sfx)
{
	const std::size_t index = static_cast<std::size_t>(sfx);
	if (!buffers[index] || sfxVolume <= 0.f)
	{
		return;
	}

	// Revezamento: usa a proxima voz desse som (se ainda tocando, recomeca).
	sf::Sound& sound = voices[index][nextVoice[index]];
	nextVoice[index] = (nextVoice[index] + 1) % voices[index].size();

	sound.setVolume(sfxVolume * SfxTable[index].gain);
	sound.stop();
	sound.play();
}

void AudioManager::playAfter(Sfx sfx, float delaySeconds)
{
	delayed.push_back({ sfx, delaySeconds });
}

void AudioManager::update(float deltaTime)
{
	for (Delayed& item : delayed)
	{
		item.remaining -= deltaTime;
	}

	// Copia antes de tocar, porque play() pode ser chamado durante a iteracao.
	std::vector<Sfx> ready;
	for (const Delayed& item : delayed)
	{
		if (item.remaining <= 0.f)
		{
			ready.push_back(item.sfx);
		}
	}

	delayed.erase(
		std::remove_if(delayed.begin(), delayed.end(), [](const Delayed& item) { return item.remaining <= 0.f; }),
		delayed.end());

	for (Sfx sfx : ready)
	{
		play(sfx);
	}
}

sf::Music* AudioManager::musicFor(MusicTrack track)
{
	switch (track)
	{
	case MusicTrack::Menu: return menuMusicLoaded ? &menuMusic : nullptr;
	case MusicTrack::Game: return gameMusicLoaded ? &gameMusic : nullptr;
	default:               return nullptr;
	}
}

void AudioManager::playMusic(MusicTrack track)
{
	if (track == currentTrack)
	{
		return;
	}

	stopMusic();
	currentTrack = track;
	ducked = false;
	applyMusicVolume();

	if (sf::Music* music = musicFor(track))
	{
		music->play();
	}
}

void AudioManager::stopMusic()
{
	menuMusic.stop();
	gameMusic.stop();
	currentTrack = MusicTrack::None;
}

void AudioManager::cancelPending()
{
	delayed.clear();
}

void AudioManager::setMusicDucked(bool value)
{
	ducked = value;
	applyMusicVolume();
}

void AudioManager::applyMusicVolume()
{
	const float factor = ducked ? DuckedMusicFactor : 1.f;
	menuMusic.setVolume(musicVolume * MenuMusicGain * factor);
	gameMusic.setVolume(musicVolume * GameMusicGain * factor);
}
