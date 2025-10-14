#pragma once

#include <fmod.h>
#include <fmod_errors.h>
#include <string>
#include <map>
#include <memory>

class AudioWrapper
{
public:
	enum class LoadMode
	{
		STATIC,     // Carica tutto il file in memoria
		STREAMING   // Streaming dal disco
	};

	enum class PlayMode
	{
		ONE_SHOT,   // Suona una volta
		LOOP        // Loop continuo
	};

	struct AudioChannel
	{
		FMOD_CHANNEL* channel = nullptr;
		std::string soundId;
		bool isPlaying = false;
		bool isPaused = false;
		float volume = 1.0f;
		float pan = 0.0f;  // -1.0 (left) to 1.0 (right)
	};

private:
	FMOD_SYSTEM* m_system;
	std::map<std::string, FMOD_SOUND*> m_sounds;
	std::map<int, std::unique_ptr<AudioChannel>> m_channels;
	int m_nextChannelId;
	bool m_isInitialized;

	// Funzione helper per gestire gli errori FMOD
	bool checkFMODResult(FMOD_RESULT result, const std::string& operation);

public:
	AudioWrapper();
	~AudioWrapper();

	// Inizializzazione del sistema audio
	bool initSystem(int maxChannels = 32);

	// Shutdown del sistema
	void shutdown();

	// Caricamento suoni
	bool loadSound(const std::string& soundId, const std::string& filepath, LoadMode mode);

	// Rimozione suoni dalla memoria
	void unloadSound(const std::string& soundId);

	// Riproduzione
	int playSound(const std::string& soundId, PlayMode mode = PlayMode::ONE_SHOT);

	// Controlli di riproduzione
	bool pauseChannel(int channelId);
	bool resumeChannel(int channelId);
	bool stopChannel(int channelId);

	// Controllo volume (0.0 - 1.0)
	bool setChannelVolume(int channelId, float volume);
	float getChannelVolume(int channelId);

	// Controllo pan (-1.0 left, 0.0 center, 1.0 right)
	bool setChannelPan(int channelId, float pan);
	float getChannelPan(int channelId);

	// Stato dei canali
	bool isChannelPlaying(int channelId);
	bool isChannelPaused(int channelId);

	// Update del sistema (da chiamare nel game loop)
	void update();

	// Utility
	int getActiveChannelsCount();
	void stopAllChannels();

	// Getters
	bool isInitialized() const
	{
		return m_isInitialized;
	}
};