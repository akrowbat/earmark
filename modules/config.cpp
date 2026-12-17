#include "config.hpp"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <system_error>

std::string Config::get_config_dir() {
    const char* home_env = std::getenv("HOME");
    std::string home = (home_env && *home_env) ? home_env : "";
    if (home.empty()) {
        // Fall back to the working directory if HOME is not set.
        return ".";
    }

    std::string config_dir = home + "/.config/earmark";
    std::error_code ec;
    std::filesystem::create_directories(config_dir, ec);
    if (ec) {
        std::cerr << "Warning: Could not create config directory " << config_dir
                  << ": " << ec.message() << std::endl;
    }
    return config_dir;
}

Config::Config() {
    config_path = get_config_dir() + "/config.conf";
    load_config();
    set_defaults();
}

void Config::set_defaults() {
    if (settings.find("default_cover_dir") == settings.end()) {
        settings["default_cover_dir"] = "./covers";
    }
    if (settings.find("confirm_operations") == settings.end()) {
        settings["confirm_operations"] = "true";
    }
    if (settings.find("verbose_output") == settings.end()) {
        settings["verbose_output"] = "false";
    }
    if (settings.find("log_operations") == settings.end()) {
        settings["log_operations"] = "false";
    }
    if (settings.find("default_log_file") == settings.end()) {
        settings["default_log_file"] = get_config_dir() + "/earmark.log";
    }
    if (settings.find("auto_backup") == settings.end()) {
        settings["auto_backup"] = "false";
    }
    if (settings.find("backup_dir") == settings.end()) {
        settings["backup_dir"] = "./backups";
    }
}

void Config::load_config() {
    std::ifstream file(config_path);
    if (!file.is_open()) {
        return; // Config file doesn't exist yet, use defaults
    }

    std::string line;
    while (std::getline(file, line)) {
        // Strip trailing CR from CRLF files as well as surrounding whitespace.
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        // Skip comments and empty lines
        if (line.empty() || line[0] == '#') continue;

        size_t equals = line.find('=');
        if (equals == std::string::npos) continue;

        std::string key = line.substr(0, equals);
        std::string value = line.substr(equals + 1);

        // Trim whitespace
        key.erase(0, key.find_first_not_of(" \t"));
        key.erase(key.find_last_not_of(" \t") + 1);
        value.erase(0, value.find_first_not_of(" \t"));
        value.erase(value.find_last_not_of(" \t") + 1);

        if (key.empty()) continue;

        // Remove surrounding quotes if present. Guard against empty values.
        if (value.size() >= 2 && value.front() == '"' && value.back() == '"') {
            value = value.substr(1, value.length() - 2);
        }

        settings[key] = value;
    }
}

void Config::save_config() {
    std::ofstream file(config_path);
    if (!file.is_open()) {
        std::cerr << "Warning: Could not save config to " << config_path << std::endl;
        return;
    }

    file << "# Earmark Configuration File\n";
    file << "# Generated automatically - edit with care\n\n";

    file << "# Default directory for extracted cover art\n";
    file << "default_cover_dir = \"" << settings["default_cover_dir"] << "\"\n\n";

    file << "# Ask for confirmation before modifying files\n";
    file << "confirm_operations = \"" << settings["confirm_operations"] << "\"\n\n";

    file << "# Enable verbose output by default\n";
    file << "verbose_output = \"" << settings["verbose_output"] << "\"\n\n";

    file << "# Enable logging by default\n";
    file << "log_operations = \"" << settings["log_operations"] << "\"\n\n";

    file << "# Default log file location\n";
    file << "default_log_file = \"" << settings["default_log_file"] << "\"\n\n";

    file << "# Create backups before modifying files\n";
    file << "auto_backup = \"" << settings["auto_backup"] << "\"\n\n";

    file << "# Directory for backup files\n";
    file << "backup_dir = \"" << settings["backup_dir"] << "\"\n\n";

    if (!file.good()) {
        std::cerr << "Warning: Error while writing config to " << config_path << std::endl;
    }
}

std::string Config::get(const std::string& key) {
    auto it = settings.find(key);
    return (it != settings.end()) ? it->second : "";
}

bool Config::get_bool(const std::string& key) {
    std::string value = get(key);
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return (value == "true" || value == "1" || value == "yes" || value == "on");
}

void Config::set(const std::string& key, const std::string& value) {
    settings[key] = value;
}

void Config::print_config() {
    std::cout << "Current Configuration:\n";
    std::cout << "Config file: " << config_path << "\n\n";

    for (const auto& [key, value] : settings) {
        std::cout << key << " = " << value << "\n";
    }
}

void Config::create_sample_config() {
    std::error_code ec;
    if (std::filesystem::exists(config_path, ec) && !ec) {
        std::cout << "Configuration file already exists at: " << config_path << std::endl;
        std::cout << "Remove it first if you want to regenerate the sample configuration." << std::endl;
        return;
    }
    save_config();
    std::cout << "Sample configuration file created at: " << config_path << std::endl;
    std::cout << "Edit this file to customize earmark's behavior." << std::endl;
}

std::vector<Config::OperationTemplate> Config::get_templates() {
    return {
        {
            "classical_album",
            "Classical album metadata template",
            {
                {"genre", "Classical"},
                {"confirm", "true"},
                {"print", "true"}
            }
        },
        {
            "rock_album",
            "Rock album metadata template",
            {
                {"genre", "Rock"},
                {"confirm", "true"},
                {"extract_covers", "true"}
            }
        },
        {
            "podcast_episode",
            "Podcast episode template",
            {
                {"genre", "Podcast"},
                {"autonumber", "1"},
                {"print", "true"}
            }
        }
    };
}
