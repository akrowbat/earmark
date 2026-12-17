#include "interactive.hpp"

#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <taglib/fileref.h>
#include <taglib/tag.h>

namespace {

bool parse_int_strict(const std::string& input, int& value) {
    try {
        size_t pos = 0;
        int parsed = std::stoi(input, &pos);
        if (pos != input.size()) return false;
        value = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

} // namespace

void InteractiveMode::run_interactive_mode(const std::vector<std::string>& files,
                                           const std::map<std::string, std::string>& presets,
                                           bool dry_run) {
    std::cout << "\n=== Interactive Mode ===" << std::endl;
    std::cout << "You can modify tags for each file individually." << std::endl;
    std::cout << "Press Enter to keep current, type 'q' to quit, 'n' for next file." << std::endl;

    // Collect files that have pending modifications and save them in one confirmation step.
    std::vector<TagLib::FileRef> pending_saves;
    std::vector<std::string> pending_filenames;
    bool stdin_eof = false;

    auto read_field = [](const std::string& label, const TagLib::String& current,
                         std::string& out) -> bool {
        std::cout << label << " [" << current << "]: ";
        if (!std::getline(std::cin, out)) return false;
        if (!out.empty() && out.back() == '\r') out.pop_back();
        return true;
    };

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
        else if (presets.count("__autonumber")) {
            int start = 0;
            if (parse_int_strict(presets.at("__autonumber"), start)) {
                int tracknum = start + static_cast<int>(i);
                std::cout << "  (autonumber) " << tracknum << std::endl;
            }
        }

        // Get user input for each field
        std::string input;
        bool modified = false;
        bool skip_file = false;

        std::cout << "\nEnter new values (or press Enter to keep current):\n" << std::endl;

        // Title
        if (!presets.count("title")) {
            if (!read_field("Title", tag->title(), input)) { stdin_eof = true; break; }
            if (input == "q") break;
            if (input == "n") skip_file = true;
            if (!input.empty() && !skip_file) {
                tag->setTitle(input);
                modified = true;
            }
            if (skip_file) continue;
        }

        // Artist
        if (!presets.count("artist")) {
            if (!read_field("Artist", tag->artist(), input)) { stdin_eof = true; break; }
            if (input == "q") break;
            if (input == "n") skip_file = true;
            if (!input.empty() && !skip_file) {
                tag->setArtist(input);
                modified = true;
            }
            if (skip_file) continue;
        }

        // Album
        if (!presets.count("album")) {
            if (!read_field("Album", tag->album(), input)) { stdin_eof = true; break; }
            if (input == "q") break;
            if (input == "n") skip_file = true;
            if (!input.empty() && !skip_file) {
                tag->setAlbum(input);
                modified = true;
            }
            if (skip_file) continue;
        }

        // Genre
        if (!presets.count("genre")) {
            if (!read_field("Genre", tag->genre(), input)) { stdin_eof = true; break; }
            if (input == "q") break;
            if (input == "n") skip_file = true;
            if (!input.empty() && !skip_file) {
                tag->setGenre(input);
                modified = true;
            }
            if (skip_file) continue;
        }

        // Year
        if (!presets.count("year")) {
            if (!read_field("Year", TagLib::String(std::to_string(tag->year())), input)) {
                stdin_eof = true;
                break;
            }
            if (input == "q") break;
            if (input == "n") skip_file = true;
            if (!input.empty() && !skip_file) {
                int year = 0;
                if (parse_int_strict(input, year)) {
                    tag->setYear(year);
                    modified = true;
                } else {
                    std::cout << "Invalid year format, skipping..." << std::endl;
                }
            }
            if (skip_file) continue;
        }

        // Track
        // If user provided an explicit track preset OR an autonumber start, we should not prompt.
        if (!presets.count("track") && !presets.count("__autonumber")) {
            if (!read_field("Track", TagLib::String(std::to_string(tag->track())), input)) {
                stdin_eof = true;
                break;
            }
            if (input == "q") break;
            if (input == "n") skip_file = true;
            if (!input.empty() && !skip_file) {
                int track = 0;
                if (parse_int_strict(input, track)) {
                    tag->setTrack(track);
                    modified = true;
                } else {
                    std::cout << "Invalid track format, skipping..." << std::endl;
                }
            }
            if (skip_file) continue;
        }

        // Apply presets if present. Support autonumbering via __autonumber key.
        if (presets.count("title")) { tag->setTitle(presets.at("title")); modified = true; }
        if (presets.count("artist")) { tag->setArtist(presets.at("artist")); modified = true; }
        if (presets.count("album")) { tag->setAlbum(presets.at("album")); modified = true; }
        if (presets.count("genre")) { tag->setGenre(presets.at("genre")); modified = true; }
        if (presets.count("year")) {
            int year = 0;
            if (parse_int_strict(presets.at("year"), year)) {
                tag->setYear(year);
                modified = true;
            }
        }
        if (presets.count("__autonumber")) {
            int start = 0;
            if (parse_int_strict(presets.at("__autonumber"), start)) {
                int tracknum = start + static_cast<int>(i);
                tag->setTrack(tracknum);
                modified = true;
            }
        } else if (presets.count("track")) {
            int track = 0;
            if (parse_int_strict(presets.at("track"), track)) {
                tag->setTrack(track);
                modified = true;
            }
        }

        // Queue changes for a single confirmation at the end
        if (modified) {
            pending_saves.push_back(file);
            pending_filenames.push_back(filename);
            std::cout << "Changes queued for: " << filename << " (will ask to save after all files)." << std::endl;
        } else {
            std::cout << "No changes made." << std::endl;
        }
    }

    // If there are pending saves, confirm once and apply
    if (!pending_saves.empty()) {
        std::cout << "\nThe following files have queued changes:\n";
        for (const auto& fname : pending_filenames) std::cout << "  - " << fname << "\n";

        if (stdin_eof) {
            std::cout << "No more input available; discarding all queued changes." << std::endl;
            std::cout << "\nInteractive mode completed." << std::endl;
            return;
        }

        // Require an explicit yes/no answer. Do not accept blank input as 'no'.
        std::string resp;
        while (true) {
            std::cout << "\nSave all changes? (y/n): ";
            if (!std::getline(std::cin, resp)) {
                std::cout << "\nNo input available; discarding all queued changes." << std::endl;
                break;
            }
            if (!resp.empty() && resp.back() == '\r') resp.pop_back();
            std::string lower = resp;
            std::transform(lower.begin(), lower.end(), lower.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (lower == "y" || lower == "yes") {
                if (dry_run) {
                    for (const auto& fname : pending_filenames) {
                        std::cout << "Would save: " << fname << std::endl;
                    }
                } else {
                    for (size_t i = 0; i < pending_saves.size(); ++i) {
                        if (pending_saves[i].save()) {
                            std::cout << "Saved: " << pending_filenames[i] << std::endl;
                        } else {
                            std::cerr << "Failed to save: " << pending_filenames[i] << std::endl;
                        }
                    }
                }
                break;
            } else if (lower == "n" || lower == "no") {
                std::cout << "Discarded all queued changes." << std::endl;
                break;
            } else {
                std::cout << "Please answer 'y' or 'n'." << std::endl;
            }
        }
    }

    std::cout << "\nInteractive mode completed." << std::endl;
}

std::vector<std::string> InteractiveMode::get_genre_suggestions() {
    return {
        "Rock", "Pop", "Jazz", "Classical", "Electronic", "Hip Hop",
        "R&B", "Country", "Folk", "Blues", "Reggae", "Punk",
        "Metal", "Alternative", "Indie", "Dance", "Techno", "House",
        "Ambient", "World", "Latin", "Gospel", "Soundtrack"
    };
}

void InteractiveMode::show_genre_suggestions() {
    auto genres = get_genre_suggestions();
    std::cout << "\nCommon genres: ";
    for (size_t i = 0; i < genres.size(); ++i) {
        if (i > 0) std::cout << ", ";
        std::cout << genres[i];
    }
    std::cout << std::endl;
}
