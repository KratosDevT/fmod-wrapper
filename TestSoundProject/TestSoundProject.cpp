#include "AudioWrapper.h"
#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <iomanip>

class AudioMenu
{
private:
    AudioWrapper audio;
    std::vector<std::string> audioFiles;
    std::map<std::string, std::string> loadedSounds; // soundId -> filepath
    std::map<int, std::string> activeChannels; // channelId -> soundId

    // Supporta questi formati audio
    const std::vector<std::string> supportedExtensions = {
        ".mp3", ".wav", ".ogg", ".flac", ".m4a", ".aac"
    };

    bool isSupportedFormat(const std::string& filename)
    {
        std::string ext = filename.substr(filename.find_last_of("."));
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        return std::find(supportedExtensions.begin(), supportedExtensions.end(), ext)
            != supportedExtensions.end();
    }

    void scanAudioFiles()
    {
        audioFiles.clear();
        std::string assetsPath = "assets";

        try
        {
            if (std::filesystem::exists(assetsPath))
            {
                for (const auto& entry : std::filesystem::directory_iterator(assetsPath))
                {
                    if (entry.is_regular_file())
                    {
                        std::string filename = entry.path().filename().string();
                        if (isSupportedFormat(filename))
                        {
                            audioFiles.push_back(entry.path().string());
                        }
                    }
                }
            }
            else
            {
                std::cout << "Assets folder not found. Creating it..." << std::endl;
                std::filesystem::create_directory(assetsPath);
            }
        }
        catch (const std::exception& e)
        {
            std::cout << "Error scanning files: " << e.what() << std::endl;
        }

        std::sort(audioFiles.begin(), audioFiles.end());
    }

    void displayAudioFiles()
    {
        std::cout << "\n=== AUDIO FILES DISPONIBILI ===" << std::endl;
        if (audioFiles.empty())
        {
            std::cout << "Nessun file audio trovato nella cartella 'assets'" << std::endl;
            std::cout << "Formati supportati: ";
            for (const auto& ext : supportedExtensions)
            {
                std::cout << ext << " ";
            }
            std::cout << std::endl;
            return;
        }

        for (size_t i = 0; i < audioFiles.size(); ++i)
        {
            std::string filename = std::filesystem::path(audioFiles[i]).filename().string();
            std::cout << std::setw(2) << (i + 1) << ". " << filename;

            // Mostra se è già caricato
            auto it = std::find_if(loadedSounds.begin(), loadedSounds.end(),
                [&](const auto& pair)
                {
                    return pair.second == audioFiles[i];
                });
            if (it != loadedSounds.end())
            {
                std::cout << " [CARICATO]";
            }
            std::cout << std::endl;
        }
    }

    void displayLoadedSounds()
    {
        std::cout << "\n=== SUONI CARICATI ===" << std::endl;
        if (loadedSounds.empty())
        {
            std::cout << "Nessun suono caricato in memoria." << std::endl;
            return;
        }

        int index = 1;
        for (const auto& pair : loadedSounds)
        {
            std::string filename = std::filesystem::path(pair.second).filename().string();
            std::cout << std::setw(2) << index++ << ". " << pair.first
                << " (" << filename << ")" << std::endl;
        }
    }

    void displayActiveChannels()
    {
        std::cout << "\n=== CANALI ATTIVI ===" << std::endl;

        // Aggiorna la lista dei canali attivi
        auto it = activeChannels.begin();
        while (it != activeChannels.end())
        {
            if (!audio.isChannelPlaying(it->first))
            {
                it = activeChannels.erase(it);
            }
            else
            {
                ++it;
            }
        }

        if (activeChannels.empty())
        {
            std::cout << "Nessun canale attivo." << std::endl;
            return;
        }

        for (const auto& pair : activeChannels)
        {
            int channelId = pair.first;
            std::string soundId = pair.second;
            float volume = audio.getChannelVolume(channelId);
            float pan = audio.getChannelPan(channelId);
            bool isPaused = audio.isChannelPaused(channelId);

            std::cout << "Canale " << channelId << ": " << soundId;
            if (isPaused) std::cout << " [PAUSED]";
            std::cout << " | Vol: " << std::fixed << std::setprecision(2) << volume
                << " | Pan: " << pan << std::endl;
        }
    }

    std::string getSoundIdFromFile(const std::string& filepath)
    {
        std::string filename = std::filesystem::path(filepath).filename().string();
        // Rimuove l'estensione per creare l'ID
        size_t lastDot = filename.find_last_of(".");
        if (lastDot != std::string::npos)
        {
            filename = filename.substr(0, lastDot);
        }
        return filename;
    }

    int getUserChoice(int min, int max)
    {
        int choice;
        while (true)
        {
            std::cout << "Scelta (" << min << "-" << max << "): ";
            if (std::cin >> choice && choice >= min && choice <= max)
            {
                return choice;
            }
            else
            {
                std::cout << "Input non valido. Riprova." << std::endl;
                std::cin.clear();
                std::cin.ignore(10000, '\n');
            }
        }
    }

    float getFloatInput(float min, float max, const std::string& prompt)
    {
        float value;
        while (true)
        {
            std::cout << prompt << " (" << min << "-" << max << "): ";
            if (std::cin >> value && value >= min && value <= max)
            {
                return value;
            }
            else
            {
                std::cout << "Valore non valido. Riprova." << std::endl;
                std::cin.clear();
                std::cin.ignore(10000, '\n');
            }
        }
    }

public:
    AudioMenu()
    {
        if (!audio.initSystem(32))
        {
            std::cerr << "Errore nell'inizializzazione del sistema audio!" << std::endl;
            exit(1);
        }
        scanAudioFiles();
    }

    void showMainMenu()
    {
        audio.update(); // Importante: aggiorna il sistema FMOD
        PrintMenuInputs();
        
        while (true)
        {
            std::cout << std::string(50, '-') << std::endl;
            std::cout << "Scegli una funzione, inserisci 12 per il menu" << std::endl;
            int choice = getUserChoice(0, 12);
            switch (choice)
			{
                case 0: Exit(); return;
                case 1: handleShowFiles(); break;
                case 2: handleLoadSound(); break;
                case 3: handleShowLoadedSounds(); break;
                case 4: handlePlaySound(); break;
                case 5: handleShowChannels(); break;
                case 6: handleControlChannel(); break;
                case 7: handleVolumeControl(); break;
                case 8: handlePanControl(); break;
                case 9: handleStopAll(); break;
                case 10: handleReloadFiles(); break;
                case 11: handleUnloadSound(); break;
                case 12: PrintMenuInputs(); break;
                default: break;
            }
        }
    }

    void Exit()
    {
        std::cout << "Arrivederci!" << std::endl;
    }

    void PrintMenuInputs()
    {
        std::cout << "\n" << std::string(50, '=') << std::endl;
        std::cout << "           AUDIO WRAPPER MENU" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        std::cout << " 1. Mostra file audio disponibili" << std::endl;
        std::cout << " 2. Carica suono (Static/Streaming)" << std::endl;
        std::cout << " 3. Mostra suoni caricati" << std::endl;
        std::cout << " 4. Riproduci suono" << std::endl;
        std::cout << " 5. Mostra canali attivi" << std::endl;
        std::cout << " 6. Controlla canale (Pause/Resume/Stop)" << std::endl;
        std::cout << " 7. Modifica volume canale" << std::endl;
        std::cout << " 8. Modifica pan canale (Left/Right)" << std::endl;
        std::cout << " 9. Stop tutti i canali" << std::endl;
        std::cout << "10. Ricarica lista file" << std::endl;
        std::cout << "11. Scarica suono dalla memoria" << std::endl;
        std::cout << "12. Stampa menu" << std::endl;
        std::cout << " 0. Esci" << std::endl;
        std::cout << std::string(50, '=') << std::endl;
        std::cout << "Canali attivi: " << audio.getActiveChannelsCount() << std::endl;
        std::cout << std::endl;
    }

private:
    void handleShowFiles()
    {
        displayAudioFiles();
    }

    void handleLoadSound()
    {
        displayAudioFiles();
        if (audioFiles.empty()) return;

        std::cout << "\nSeleziona file da caricare:" << std::endl;
        int fileChoice = getUserChoice(1, static_cast<int>(audioFiles.size()));

        std::string filepath = audioFiles[fileChoice - 1];
        std::string soundId = getSoundIdFromFile(filepath);

        std::cout << "\nModalità di caricamento:" << std::endl;
        std::cout << "1. Static (tutto in memoria - per effetti sonori)" << std::endl;
        std::cout << "2. Streaming (dal disco - per musica)" << std::endl;

        int modeChoice = getUserChoice(1, 2);
        AudioWrapper::LoadMode mode = (modeChoice == 1) ?
            AudioWrapper::LoadMode::STATIC : AudioWrapper::LoadMode::STREAMING;

        if (audio.loadSound(soundId, filepath, mode))
        {
            loadedSounds[soundId] = filepath;
            std::cout << "Suono caricato con successo: " << soundId << std::endl;
        }
        else
        {
            std::cout << "Errore nel caricamento del suono." << std::endl;
        }
    }

    void handleShowLoadedSounds()
    {
        displayLoadedSounds();
    }

    void handlePlaySound()
    {
        displayLoadedSounds();
        if (loadedSounds.empty()) return;

        std::cout << "\nSeleziona suono da riprodurre:" << std::endl;
        int soundChoice = getUserChoice(1, static_cast<int>(loadedSounds.size()));

        auto it = loadedSounds.begin();
        std::advance(it, soundChoice - 1);
        std::string soundId = it->first;

        std::cout << "\nModalità di riproduzione:" << std::endl;
        std::cout << "1. One-shot (una volta)" << std::endl;
        std::cout << "2. Loop (continuo)" << std::endl;

        int playModeChoice = getUserChoice(1, 2);
        AudioWrapper::PlayMode playMode = (playModeChoice == 1) ?
            AudioWrapper::PlayMode::ONE_SHOT : AudioWrapper::PlayMode::LOOP;

        int channelId = audio.playSound(soundId, playMode);
        if (channelId != -1)
        {
            activeChannels[channelId] = soundId;
            std::cout << "Suono in riproduzione su canale " << channelId << std::endl;
        }
        else
        {
            std::cout << "Errore nella riproduzione." << std::endl;
        }
    }

    void handleShowChannels()
    {
        displayActiveChannels();
    }

    void handleControlChannel()
    {
        displayActiveChannels();
        if (activeChannels.empty()) return;

        std::cout << "\nInserisci ID del canale da controllare: ";
        int channelId;
        std::cin >> channelId;

        if (activeChannels.find(channelId) == activeChannels.end())
        {
            std::cout << "Canale non trovato o non attivo." << std::endl;
            return;
        }

        std::cout << "\nControllo:" << std::endl;
        std::cout << "1. Pause" << std::endl;
        std::cout << "2. Resume" << std::endl;
        std::cout << "3. Stop" << std::endl;

        int controlChoice = getUserChoice(1, 3);

        switch (controlChoice)
        {
        case 1:
            if (audio.pauseChannel(channelId))
            {
                std::cout << "Canale " << channelId << " in pausa." << std::endl;
            }
            else
            {
                std::cout << "Errore nel mettere in pausa il canale." << std::endl;
            }
            break;
        case 2:
            if (audio.resumeChannel(channelId))
            {
                std::cout << "Canale " << channelId << " ripreso." << std::endl;
            }
            else
            {
                std::cout << "Errore nel riprendere il canale." << std::endl;
            }
            break;
        case 3:
            if (audio.stopChannel(channelId))
            {
                activeChannels.erase(channelId);
                std::cout << "Canale " << channelId << " fermato." << std::endl;
            }
            else
            {
                std::cout << "Errore nel fermare il canale." << std::endl;
            }
            break;
        }
    }

    void handleVolumeControl()
    {
        displayActiveChannels();
        if (activeChannels.empty()) return;

        std::cout << "\nInserisci ID del canale: ";
        int channelId;
        std::cin >> channelId;

        if (activeChannels.find(channelId) == activeChannels.end())
        {
            std::cout << "Canale non trovato." << std::endl;
            return;
        }

        float currentVolume = audio.getChannelVolume(channelId);
        std::cout << "Volume attuale: " << currentVolume << std::endl;

        float newVolume = getFloatInput(0.0f, 1.0f, "Nuovo volume");

        if (audio.setChannelVolume(channelId, newVolume))
        {
            std::cout << "Volume impostato a " << newVolume << std::endl;
        }
        else
        {
            std::cout << "Errore nell'impostazione del volume." << std::endl;
        }
    }

    void handlePanControl()
    {
        displayActiveChannels();
        if (activeChannels.empty()) return;

        std::cout << "\nInserisci ID del canale: ";
        int channelId;
        std::cin >> channelId;

        if (activeChannels.find(channelId) == activeChannels.end())
        {
            std::cout << "Canale non trovato." << std::endl;
            return;
        }

        float currentPan = audio.getChannelPan(channelId);
        std::cout << "Pan attuale: " << currentPan << " (-1.0=Left, 0.0=Center, 1.0=Right)" << std::endl;

        float newPan = getFloatInput(-1.0f, 1.0f, "Nuovo pan");

        if (audio.setChannelPan(channelId, newPan))
        {
            std::cout << "Pan impostato a " << newPan << std::endl;
        }
        else
        {
            std::cout << "Errore nell'impostazione del pan." << std::endl;
        }
    }

    void handleStopAll()
    {
        audio.stopAllChannels();
        activeChannels.clear();
        std::cout << "Tutti i canali fermati." << std::endl;
    }

    void handleReloadFiles()
    {
        scanAudioFiles();
        std::cout << "Lista file ricaricata. Trovati " << audioFiles.size() << " file audio." << std::endl;
    }

    void handleUnloadSound()
    {
        displayLoadedSounds();
        if (loadedSounds.empty()) return;

        std::cout << "\nSeleziona suono da scaricare:" << std::endl;
        int soundChoice = getUserChoice(1, static_cast<int>(loadedSounds.size()));

        auto it = loadedSounds.begin();
        std::advance(it, soundChoice - 1);
        std::string soundId = it->first;

        audio.unloadSound(soundId);
        loadedSounds.erase(it);
        std::cout << "Suono scaricato dalla memoria: " << soundId << std::endl;
    }
};

int main()
{
    std::cout << "=== FMOD Audio Wrapper Demo ===" << std::endl;
    std::cout << "Assicurati di avere file audio nella cartella 'assets'" << std::endl;

    try
    {
        AudioMenu menu;
        menu.showMainMenu();
    }
    catch (const std::exception& e)
    {
        std::cerr << "Errore: " << e.what() << std::endl;
        return -1;
    }

    return 0;
}