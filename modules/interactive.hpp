#pragma once

#include <map>
#include <string>
#include <vector>

class InteractiveMode {
public:
    // presets: keys are "title", "artist", "album", "genre", "year", "track"
    static void run_interactive_mode(const std::vector<std::string>& files,
                                     const std::map<std::string, std::string>& presets = {},
                                     bool dry_run = false);

    static std::vector<std::string> get_genre_suggestions();
    static void show_genre_suggestions();
};
