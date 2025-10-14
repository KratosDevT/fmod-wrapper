#include "AudioWrapper.h"
#include <iostream>
#include <algorithm>

AudioWrapper::AudioWrapper()
    : m_system(nullptr), m_nextChannelId(1), m_isInitialized(false)
{}

AudioWrapper::~AudioWrapper()
{
    shutdown();
}

bool AudioWrapper::checkFMODResult(FMOD_RESULT result, const std::string& operation)
{
    if (result != FMOD_OK)
    {
        std::cerr << "FMOD Error in " << operation << ": "
            << FMOD_ErrorString(result) << std::endl << std::endl;
        return false;
    }
    return true;
}

bool AudioWrapper::initSystem(int maxChannels)
{
    if (m_isInitialized)
    {
        std::cout << "Audio system already initialized!" << std::endl << std::endl;
        return true;
    }

    // Crea il sistema FMOD
    FMOD_RESULT result = FMOD_System_Create(&m_system, FMOD_VERSION);
    if (!checkFMODResult(result, "System_Create"))
    {
        return false;
    }

    // Inizializza il sistema
    result = FMOD_System_Init(m_system, maxChannels, FMOD_INIT_NORMAL, nullptr);
    if (!checkFMODResult(result, "System_Init"))
    {
        FMOD_System_Release(m_system);
        m_system = nullptr;
        return false;
    }

    m_isInitialized = true;
    std::cout << "Audio system initialized with " << maxChannels << " channels." << std::endl << std::endl;
    return true;
}

void AudioWrapper::shutdown()
{
    if (!m_isInitialized) return;

    // Stop tutti i canali
    stopAllChannels();

    // Rilascia tutti i suoni
    for (auto& pair : m_sounds)
    {
        if (pair.second)
        {
            FMOD_Sound_Release(pair.second);
        }
    }
    m_sounds.clear();
    m_channels.clear();

    // Rilascia il sistema
    if (m_system)
    {
        FMOD_System_Close(m_system);
        FMOD_System_Release(m_system);
        m_system = nullptr;
    }

    m_isInitialized = false;
    std::cout << "Audio system shutdown complete." << std::endl << std::endl;
}

bool AudioWrapper::loadSound(const std::string& soundId, const std::string& filepath, LoadMode mode)
{
    if (!m_isInitialized)
    {
        std::cerr << "Audio system not initialized!" << std::endl << std::endl;
        return false;
    }

    // Controlla se il suono è già caricato
    if (m_sounds.find(soundId) != m_sounds.end())
    {
        std::cout << "Sound " << soundId << " already loaded." << std::endl << std::endl;
        return true;
    }

    FMOD_SOUND* sound = nullptr;
    FMOD_MODE fmodMode = FMOD_DEFAULT;

    // Imposta la modalità di caricamento
    switch (mode)
    {
    case LoadMode::STATIC:
        fmodMode |= FMOD_CREATESAMPLE;
        break;
    case LoadMode::STREAMING:
        fmodMode |= FMOD_CREATESTREAM;
        break;
    }

    // Carica il suono
    FMOD_RESULT result = FMOD_System_CreateSound(m_system, filepath.c_str(), fmodMode, nullptr, &sound);
    if (!checkFMODResult(result, "CreateSound for " + soundId))
    {
        return false;
    }

    m_sounds[soundId] = sound;
    std::cout << "Loaded sound: " << soundId << " from " << filepath << std::endl << std::endl;
    return true;
}

void AudioWrapper::unloadSound(const std::string& soundId)
{
    auto it = m_sounds.find(soundId);
    if (it != m_sounds.end())
    {
        if (it->second)
        {
            FMOD_Sound_Release(it->second);
        }
        m_sounds.erase(it);
        std::cout << "Unloaded sound: " << soundId << std::endl << std::endl;
    }
}

int AudioWrapper::playSound(const std::string& soundId, PlayMode mode)
{
    if (!m_isInitialized)
    {
        std::cerr << "Audio system not initialized!" << std::endl << std::endl;
        return -1;
    }

    auto it = m_sounds.find(soundId);
    if (it == m_sounds.end())
    {
        std::cerr << "Sound not found: " << soundId << std::endl << std::endl;
        return -1;
    }

    FMOD_SOUND* sound = it->second;

    // Imposta il mode di loop se necessario
    if (mode == PlayMode::LOOP)
    {
        FMOD_Sound_SetMode(sound, FMOD_LOOP_NORMAL);
        FMOD_Sound_SetLoopCount(sound, -1); // Loop infinito
    }
    else
    {
        FMOD_Sound_SetMode(sound, FMOD_LOOP_OFF);
    }

    FMOD_CHANNEL* channel = nullptr;
    FMOD_RESULT result = FMOD_System_PlaySound(m_system, sound, nullptr, false, &channel);

    if (!checkFMODResult(result, "PlaySound for " + soundId))
    {
        return -1;
    }

    // Crea e registra il canale
    int channelId = m_nextChannelId++;
    auto audioChannel = std::make_unique<AudioChannel>();
    audioChannel->channel = channel;
    audioChannel->soundId = soundId;
    audioChannel->isPlaying = true;
    audioChannel->isPaused = false;

    m_channels[channelId] = std::move(audioChannel);

    std::cout << "Playing sound: " << soundId << " on channel " << channelId << std::endl << std::endl;

    return channelId;
}

bool AudioWrapper::pauseChannel(int channelId)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return false;

    FMOD_RESULT result = FMOD_Channel_SetPaused(it->second->channel, true);
    if (checkFMODResult(result, "PauseChannel"))
    {
        it->second->isPaused = true;
        return true;
    }
    return false;
}

bool AudioWrapper::resumeChannel(int channelId)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return false;

    FMOD_RESULT result = FMOD_Channel_SetPaused(it->second->channel, false);
    if (checkFMODResult(result, "ResumeChannel"))
    {
        it->second->isPaused = false;
        return true;
    }
    return false;
}

bool AudioWrapper::stopChannel(int channelId)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return false;

    FMOD_RESULT result = FMOD_Channel_Stop(it->second->channel);
    if (checkFMODResult(result, "StopChannel"))
    {
        it->second->isPlaying = false;
        m_channels.erase(it);
        return true;
    }
    return false;
}

bool AudioWrapper::setChannelVolume(int channelId, float volume)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return false;

    volume = std::max(0.0f, std::min(1.0f, volume)); // Clamp tra 0 e 1

    FMOD_RESULT result = FMOD_Channel_SetVolume(it->second->channel, volume);
    if (checkFMODResult(result, "SetChannelVolume"))
    {
        it->second->volume = volume;
        return true;
    }
    return false;
}

float AudioWrapper::getChannelVolume(int channelId)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return 0.0f;
    return it->second->volume;
}

bool AudioWrapper::setChannelPan(int channelId, float pan)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return false;

    pan = std::max(-1.0f, std::min(1.0f, pan)); // Clamp tra -1 e 1

    FMOD_RESULT result = FMOD_Channel_SetPan(it->second->channel, pan);
    if (checkFMODResult(result, "SetChannelPan"))
    {
        it->second->pan = pan;
        return true;
    }
    return false;
}

float AudioWrapper::getChannelPan(int channelId)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return 0.0f;
    return it->second->pan;
}

bool AudioWrapper::isChannelPlaying(int channelId)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return false;

    FMOD_BOOL isPlaying = false;
    FMOD_RESULT result = FMOD_Channel_IsPlaying(it->second->channel, &isPlaying);

    if (checkFMODResult(result, "IsChannelPlaying"))
    {
        return isPlaying != 0;
    }
    return false;
}

bool AudioWrapper::isChannelPaused(int channelId)
{
    auto it = m_channels.find(channelId);
    if (it == m_channels.end()) return false;
    return it->second->isPaused;
}

void AudioWrapper::update()
{
    if (!m_isInitialized) return;

    // Update del sistema FMOD
    FMOD_System_Update(m_system);

    // Rimuovi i canali che non stanno più suonando
    auto it = m_channels.begin();
    while (it != m_channels.end())
    {
        FMOD_BOOL isPlaying = false;
        FMOD_Channel_IsPlaying(it->second->channel, &isPlaying);

        if (!isPlaying)
        {
            it = m_channels.erase(it);
        }
        else
        {
            ++it;
        }
    }
}

int AudioWrapper::getActiveChannelsCount()
{
    return static_cast<int>(m_channels.size());
}

void AudioWrapper::stopAllChannels()
{
    for (auto& pair : m_channels)
    {
        if (pair.second->channel)
        {
            FMOD_Channel_Stop(pair.second->channel);
        }
    }
    m_channels.clear();
}