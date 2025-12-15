#ifndef PLAYERPROFILE_H
#define PLAYERPROFILE_H

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

// Player profile settings
struct PlayerSettings {
    std::string playerName;
    int selectedShipSkin;      // 0-3 (4 ship skins)
    int selectedBackground;     // 0-2 (3 backgrounds)
    float masterVolume;         // 0.0 - 100.0
    int selectedMusicTrack;     // 0-2 (3 music tracks)

    PlayerSettings()
        : playerName("Player"),
          selectedShipSkin(0),
          selectedBackground(0),
          masterVolume(50.0f),
          selectedMusicTrack(0) {}
};

// Class to manage player profiles
class PlayerProfileManager {
private:
    PlayerSettings currentProfile;
    std::string profilesDirectory;

    std::string getProfileFilename(const std::string& playerName) const {
        // Create filename from player name (sanitized)
        std::string filename = "player_";
        for (char c : playerName) {
            if (std::isalnum(c)) {
                filename += std::tolower(c);
            } else if (c == ' ') {
                filename += '_';
            }
        }
        filename += ".txt";
        return filename;
    }

public:
    PlayerProfileManager(const std::string& profileDir = "")
        : profilesDirectory(profileDir) {}

    // Load player profile from file
    bool loadProfile(const std::string& playerName) {
        std::string filename = getProfileFilename(playerName);
        std::ifstream inFile(filename);

        if (inFile.is_open()) {
            std::string line;

            // Read player name
            if (std::getline(inFile, line)) {
                currentProfile.playerName = line;
            }

            // Read ship skin
            if (std::getline(inFile, line)) {
                currentProfile.selectedShipSkin = std::stoi(line);
            }

            // Read background
            if (std::getline(inFile, line)) {
                currentProfile.selectedBackground = std::stoi(line);
            }

            // Read master volume
            if (std::getline(inFile, line)) {
                currentProfile.masterVolume = std::stof(line);
            }

            // Read music track
            if (std::getline(inFile, line)) {
                currentProfile.selectedMusicTrack = std::stoi(line);
            }

            inFile.close();
            std::cout << "Loaded profile for: " << currentProfile.playerName << "\n";
            return true;
        }

        // Profile doesn't exist, create new with defaults
        currentProfile = PlayerSettings();
        currentProfile.playerName = playerName;
        saveProfile();
        std::cout << "Created new profile for: " << playerName << "\n";
        return false;
    }

    // Save player profile to file
    void saveProfile() {
        std::string filename = getProfileFilename(currentProfile.playerName);
        std::ofstream outFile(filename);

        if (outFile.is_open()) {
            outFile << currentProfile.playerName << "\n";
            outFile << currentProfile.selectedShipSkin << "\n";
            outFile << currentProfile.selectedBackground << "\n";
            outFile << currentProfile.masterVolume << "\n";
            outFile << currentProfile.selectedMusicTrack << "\n";
            outFile.close();
            std::cout << "Saved profile for: " << currentProfile.playerName << "\n";
        } else {
            std::cout << "Failed to save profile to " << filename << "\n";
        }
    }

    // Getters
    const PlayerSettings& getSettings() const {
        return currentProfile;
    }

    std::string getPlayerName() const {
        return currentProfile.playerName;
    }

    int getShipSkin() const {
        return currentProfile.selectedShipSkin;
    }

    int getBackground() const {
        return currentProfile.selectedBackground;
    }

    float getMasterVolume() const {
        return currentProfile.masterVolume;
    }

    int getMusicTrack() const {
        return currentProfile.selectedMusicTrack;
    }

    // Setters
    void setPlayerName(const std::string& name) {
        currentProfile.playerName = name;
        saveProfile();
    }

    void setShipSkin(int skinIndex) {
        if (skinIndex >= 0 && skinIndex < 4) {
            currentProfile.selectedShipSkin = skinIndex;
            saveProfile();
        }
    }

    void setBackground(int bgIndex) {
        if (bgIndex >= 0 && bgIndex < 3) {
            currentProfile.selectedBackground = bgIndex;
            saveProfile();
        }
    }

    void setMasterVolume(float volume) {
        if (volume >= 0.0f && volume <= 100.0f) {
            currentProfile.masterVolume = volume;
            saveProfile();
        }
    }

    void setMusicTrack(int trackIndex) {
        if (trackIndex >= 0 && trackIndex < 3) {
            currentProfile.selectedMusicTrack = trackIndex;
            saveProfile();
        }
    }
};

#endif // PLAYERPROFILE_H
