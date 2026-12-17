#pragma once

#include <map>
#include <string>
#include <vector>

class Config {
private:
    std::map<std::string, std::string> settings;
    std::string config_path;

    std::string get_config_dir();

public:
    Config();

    void set_defaults();
    void load_config();
    void save_config();

    std::string get(const std::string& key);
    bool get_bool(const std::string& key);
    void set(const std::string& key, const std::string& value);

    void print_config();
    void create_sample_config();

    // Predefined operation templates
    struct OperationTemplate {
        std::string name;
        std::string description;
        std::map<std::string, std::string> operations;
    };

    std::vector<OperationTemplate> get_templates();
};
