#pragma once
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <taglib/fileref.h>
#include <taglib/tag.h>

class InteractiveMode {
public:
    // presets: keys are "title", "artist", "album", "genre", "year", "track"
    static void run_interactive_mode(const std::vector<std::string>& files, const std::map<std::string,std::string>& presets = {}) {
        std::cout << "\n=== Interactive Mode ===" << std::endl;
        std::cout << "You can modify tags for each file individually." << std::endl;
        std::cout << "Press Enter to keep current, type 'q' to quit, 'n' for next file." << std::endl;
        
        for (size_t i = 0; i < files.size(); ++i) {
            const std::string& filename = files[i];
            std::cout << "\n" << std::string(60, '=') << std::endl;
            std::cout << "File " << (i + 1) << " of " << files.size() << ": " << filename << std::endl;
            std::cout << std::string(60, '=') << std::endl;
            
            TagLib::FileRef file(filename.c_str());
            if (file.isNull() || !file.tag()) {
                std::cerr << "Cannot open file: " << filename << std::endl;
                continue;
            }
            
            auto tag = file.tag();
            
            // Display current tags and any presets
            std::cout << "\nCurrent tags:" << std::endl;
            std::cout << "Title:  " << tag->title() << std::endl;
            if (presets.count("title")) std::cout << "  (preset) " << presets.at("title") << std::endl;
            std::cout << "Artist: " << tag->artist() << std::endl;
            if (presets.count("artist")) std::cout << "  (preset) " << presets.at("artist") << std::endl;
            std::cout << "Album:  " << tag->album() << std::endl;
            if (presets.count("album")) std::cout << "  (preset) " << presets.at("album") << std::endl;
            std::cout << "Genre:  " << tag->genre() << std::endl;
            if (presets.count("genre")) std::cout << "  (preset) " << presets.at("genre") << std::endl;
            std::cout << "Year:   " << tag->year() << std::endl;
            if (presets.count("year")) std::cout << "  (preset) " << presets.at("year") << std::endl;
            std::cout << "Track:  " << tag->track() << std::endl;
            if (presets.count("track")) std::cout << "  (preset) " << presets.at("track") << std::endl;
            
            // Get user input for each field
            std::string input;
            bool modified = false;
            bool skip_file = false;
            
            std::cout << "\nEnter new values (or press Enter to keep current):\n" << std::endl;
            
            // Title
            if (!presets.count("title")) {
                std::cout << "Title [" << tag->title() << "]: ";
                std::getline(std::cin, input);
                if (input == "q") break;
                if (input == "n") { skip_file = true; }
                if (!input.empty() && !skip_file) {
                    tag->setTitle(input);
                    modified = true;
                }
                if (skip_file) continue;
            }
            
            // Artist
            if (!presets.count("artist")) {
                std::cout << "Artist [" << tag->artist() << "]: ";
                std::getline(std::cin, input);
                if (input == "q") break;
                if (input == "n") { skip_file = true; }
                if (!input.empty() && !skip_file) {
                    tag->setArtist(input);
                    modified = true;
                }
                if (skip_file) continue;
            }
            
            // Album
            if (!presets.count("album")) {
                std::cout << "Album [" << tag->album() << "]: ";
                std::getline(std::cin, input);
                if (input == "q") break;
                if (input == "n") { skip_file = true; }
                if (!input.empty() && !skip_file) {
                    tag->setAlbum(input);
                    modified = true;
                }
                if (skip_file) continue;
            }
            
            // Genre
            if (!presets.count("genre")) {
                std::cout << "Genre [" << tag->genre() << "]: ";
                std::getline(std::cin, input);
                if (input == "q") break;
                if (input == "n") { skip_file = true; }
                if (!input.empty() && !skip_file) {
                    tag->setGenre(input);
                    modified = true;
                }
                if (skip_file) continue;
            }
            
            // Year
            if (!presets.count("year")) {
                std::cout << "Year [" << tag->year() << "]: ";
                std::getline(std::cin, input);
                if (input == "q") break;
                if (input == "n") { skip_file = true; }
                if (!input.empty() && !skip_file) {
                    try {
                        int year = std::stoi(input);
                        tag->setYear(year);
                        modified = true;
                    } catch (const std::exception&) {
                        std::cout << "Invalid year format, skipping..." << std::endl;
                    }
                }
                if (skip_file) continue;
            }
            
            // Track
            if (!presets.count("track")) {
                std::cout << "Track [" << tag->track() << "]: ";
                std::getline(std::cin, input);
                if (input == "q") break;
                if (input == "n") { skip_file = true; }
                if (!input.empty() && !skip_file) {
                    try {
                        int track = std::stoi(input);
                        tag->setTrack(track);
                        modified = true;
                    } catch (const std::exception&) {
                        std::cout << "Invalid track format, skipping..." << std::endl;
                    }
                }
                if (skip_file) continue;
            }
            
            // Apply presets if present (only for display; actual write happens below if user saves)
            if (presets.count("title")) { tag->setTitle(presets.at("title")); modified = true; }
            if (presets.count("artist")) { tag->setArtist(presets.at("artist")); modified = true; }
            if (presets.count("album")) { tag->setAlbum(presets.at("album")); modified = true; }
            if (presets.count("genre")) { tag->setGenre(presets.at("genre")); modified = true; }
            if (presets.count("year")) {
                try { tag->setYear(std::stoi(presets.at("year"))); modified = true; } catch (...) {}
            }
            if (presets.count("track")) {
                try { tag->setTrack(std::stoi(presets.at("track"))); modified = true; } catch (...) {}
            }
            
            // Save changes
            if (modified) {
                std::cout << "\nSave changes to this file? (y/N): ";
                std::getline(std::cin, input);
                if (input == "y" || input == "Y" || input == "yes") {
                    if (file.save()) {
                        std::cout << "Changes saved successfully!" << std::endl;
                    } else {
                        std::cerr << "Error saving changes!" << std::endl;
                    }
                } else {
                    std::cout << "Changes discarded." << std::endl;
                }
            } else {
                std::cout << "No changes made." << std::endl;
            }
        }
        
        std::cout << "\nInteractive mode completed." << std::endl;
    }

    static std::vector<std::string> get_genre_suggestions() {
        return {
            "Rock", "Pop", "Jazz", "Classical", "Electronic", "Hip Hop", 
            "R&B", "Country", "Folk", "Blues", "Reggae", "Punk",
            "Metal", "Alternative", "Indie", "Dance", "Techno", "House",
            "Ambient", "World", "Latin", "Gospel", "Soundtrack"
        };
    }
    
    static void show_genre_suggestions() {
        auto genres = get_genre_suggestions();
        std::cout << "\nCommon genres: ";
        for (size_t i = 0; i < genres.size(); ++i) {
            if (i > 0) std::cout << ", ";
            std::cout << genres[i];
        }
        std::cout << std::endl;
    }
};
