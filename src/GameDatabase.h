#ifndef GAMEDATABASE_H
#define GAMEDATABASE_H

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <iostream>

// Structure to hold game statistics
struct GameStats {
    int totalGamesPlayed;
    int totalKills;
    int totalScore;
    int highestWave;

    GameStats() : totalGamesPlayed(0), totalKills(0), totalScore(0), highestWave(0) {}
};

// Structure to hold a single highscore entry
struct HighscoreEntry {
    int score;
    int wave;
    int kills;
    std::string difficulty;
    std::string date;

    HighscoreEntry() : score(0), wave(0), kills(0), difficulty(""), date("") {}

    HighscoreEntry(int s, int w, int k, const std::string& diff, const std::string& d)
        : score(s), wave(w), kills(k), difficulty(diff), date(d) {}
};

// Class to manage game statistics
class StatsManager {
private:
    std::string filename;
    GameStats stats;

public:
    StatsManager(const std::string& file) : filename(file) {
        loadStats();
    }

    void loadStats() {
        std::ifstream inFile(filename);
        if (inFile.is_open()) {
            std::string line;
            if (std::getline(inFile, line)) {
                std::stringstream ss(line);
                ss >> stats.totalGamesPlayed >> stats.totalKills
                   >> stats.totalScore >> stats.highestWave;
            }
            inFile.close();
        } else {
            // If file doesn't exist or is empty, initialize with zeros
            stats = GameStats();
            saveStats();
        }
    }

    void saveStats() {
        std::ofstream outFile(filename);
        if (outFile.is_open()) {
            outFile << stats.totalGamesPlayed << " " << stats.totalKills << " "
                    << stats.totalScore << " " << stats.highestWave;
            outFile.close();
        } else {
            std::cout << "Failed to save stats to " << filename << "\n";
        }
    }

    void updateStats(int score, int kills, int wave) {
        stats.totalGamesPlayed++;
        stats.totalKills += kills;
        stats.totalScore += score;
        if (wave > stats.highestWave) {
            stats.highestWave = wave;
        }
        saveStats();
    }

    const GameStats& getStats() const {
        return stats;
    }

    void resetStats() {
        stats = GameStats();
        saveStats();
    }
};

// Class to manage highscores
class HighscoreManager {
private:
    std::string filename;
    std::vector<HighscoreEntry> highscores;
    const size_t maxEntries = 10;

public:
    HighscoreManager(const std::string& file) : filename(file) {
        loadHighscores();
    }

    void loadHighscores() {
        highscores.clear();
        std::ifstream inFile(filename);
        if (inFile.is_open()) {
            std::string line;
            while (std::getline(inFile, line)) {
                std::stringstream ss(line);
                HighscoreEntry entry;
                ss >> entry.score >> entry.wave >> entry.kills >> entry.difficulty;
                std::getline(ss, entry.date);
                // Remove leading space from date
                if (!entry.date.empty() && entry.date[0] == ' ') {
                    entry.date = entry.date.substr(1);
                }
                highscores.push_back(entry);
            }
            inFile.close();
        }
    }

    void saveHighscores() {
        std::ofstream outFile(filename);
        if (outFile.is_open()) {
            for (const auto& entry : highscores) {
                outFile << entry.score << " " << entry.wave << " "
                        << entry.kills << " " << entry.difficulty << " "
                        << entry.date << "\n";
            }
            outFile.close();
        } else {
            std::cout << "Failed to save highscores to " << filename << "\n";
        }
    }

    bool isHighscore(int score) const {
        if (highscores.size() < maxEntries) {
            return true;
        }
        return score > highscores.back().score;
    }

    void addHighscore(int score, int wave, int kills, const std::string& difficulty) {
        // Get current date/time (simple format)
        time_t now = time(0);
        tm* ltm = localtime(&now);
        std::stringstream dateStream;
        dateStream << (1900 + ltm->tm_year) << "-"
                   << (1 + ltm->tm_mon) << "-"
                   << ltm->tm_mday;

        HighscoreEntry newEntry(score, wave, kills, difficulty, dateStream.str());
        highscores.push_back(newEntry);

        // Sort by score (descending)
        std::sort(highscores.begin(), highscores.end(),
            [](const HighscoreEntry& a, const HighscoreEntry& b) {
                return a.score > b.score;
            });

        // Keep only top entries
        if (highscores.size() > maxEntries) {
            highscores.resize(maxEntries);
        }

        saveHighscores();
    }

    const std::vector<HighscoreEntry>& getHighscores() const {
        return highscores;
    }

    void clearHighscores() {
        highscores.clear();
        saveHighscores();
    }
};

#endif // GAMEDATABASE_H
