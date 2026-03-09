#include <iostream>
#include <filesystem>
#include <vector>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <map>
#include <chrono>
#include <sstream>

#include <cxxopts.hpp>

#include <taglib/fileref.h>
#include <taglib/tag.h>
#include <taglib/tpropertymap.h>
#include <taglib/attachedpictureframe.h>
#include <taglib/id3v2tag.h>
#include <taglib/mpegfile.h>
#include <taglib/mp4file.h>
#include <taglib/flacfile.h>
#include <taglib/vorbisfile.h>

#include "modules/filetype.cpp"
#include "modules/interactive.cpp"
#include "modules/config.cpp"

// Global flags
static bool dry_run_flag = false;
static bool print_flag = false;
static bool verbose_flag = false;
static bool interactive_flag = false;
static bool force_flag = false;
static bool confirm_flag = true;  // Default to asking for confirmation
static std::string log_file = "";

// Logging function
void log_message(const std::string& message, const std::string& level = "INFO") {
    auto now = std::chrono::system_clock::now();
    auto time_t = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream log_entry;
    log_entry << "[" << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S") 
              << "] [" << level << "] " << message;
    
    if (verbose_flag) {
        std::cout << log_entry.str() << std::endl;
    }
    
    if (!log_file.empty()) {
        std::ofstream logf(log_file, std::ios::app);
        if (logf.is_open()) {
            logf << log_entry.str() << std::endl;
            logf.close();
        }
    }
}

void print_help_info() {
    std::cout << "Usage: earmark [OPTION]... [FILE]..." << "\n";
    std::cout << "Modify or print metadata from audio files" << "\n" << "\n";
    std::cout << "Tag Options:" << "\n";
    std::cout << "  -a, --artist      set artist tag for input files" << "\n";
    std::cout << "  -g, --genre       set genre tag for input files" << "\n";
    std::cout << "  -l, --album       set album tag for input files" << "\n";
    std::cout << "  -k, --track       set track tag for input files" << "\n";
    std::cout << "  -t, --title       set title tag for input files" << "\n";
    std::cout << "  -y, --year        set year tag for input files" << "\n";
    std::cout << "      --autonumber  autonumber tracks from specified number" << "\n";
    std::cout << "\nCover Art Options:" << "\n";
    std::cout << "      --extract-cover DIR  extract cover art to directory" << "\n";
    std::cout << "      --strip-cover        remove cover art from files" << "\n";
    std::cout << "      --add-cover FILE     add cover art from image file" << "\n";
    std::cout << "\nData Options:" << "\n";
    std::cout << "      --export-json FILE   export metadata to JSON file" << "\n";
    std::cout << "      --import-json FILE   import metadata from JSON file" << "\n";
    std::cout << "      --strip              remove all tag data before processing" << "\n";
    std::cout << "\nBehavior Options:" << "\n";
    std::cout << "  -p, --print           print out audio metadata after processing" << "\n";
    std::cout << "  -i, --interactive     interactive mode for individual files" << "\n";
    std::cout << "      --dry-run         simulate changes without modifying files" << "\n";
    std::cout << "      --force           skip confirmation prompts" << "\n";
    std::cout << "  -v, --verbose         more detailed output" << "\n";
    std::cout << "      --log FILE        write operations to log file" << "\n";
    std::cout << "\nConfiguration Options:" << "\n";
    std::cout << "      --config          show current configuration" << "\n";
    std::cout << "      --create-config   create sample configuration file" << "\n";
    std::cout << "  -h, --help            display this help and exit" << "\n";

    std::cout << "\nExamples:" << "\n";
    std::cout << "  earmark -pa \"Led Zeppelin\" \"Stairway to Heaven.mp3\"" << "\n";
    std::cout << "  earmark --genre Rock *.flac" << "\n";
    std::cout << "  earmark --export-json metadata.json *.mp3" << "\n";
    std::cout << "  earmark --extract-cover ./covers *.flac" << "\n";
    std::cout << "  earmark --interactive *.ogg" << "\n";
}

void print_tags(const char* filename) {
    TagLib::FileRef input_file(filename);
    if (!input_file.isNull() && input_file.tag()) {
        TagLib::PropertyMap properties = input_file.properties();
        std::cout << "\n" << "File: " << filename << "\n";
        std::cout << std::string(strlen(filename) + 6, '-') << "\n";
        
        // Print basic tags first
        auto tag = input_file.tag();
        std::cout << "Title: " << tag->title() << "\n";
        std::cout << "Artist: " << tag->artist() << "\n";
        std::cout << "Album: " << tag->album() << "\n";
        std::cout << "Genre: " << tag->genre() << "\n";
        std::cout << "Year: " << tag->year() << "\n";
        std::cout << "Track: " << tag->track() << "\n";
        
        // Print additional properties
        if (verbose_flag) {
            std::cout << "\nAdditional Properties:\n";
            for (const auto& property : properties) {
                std::cout << property.first << ": ";
                bool first = true;
                for (const auto& value : property.second) {
                    if (!first) std::cout << ", ";
                    std::cout << value;
                    first = false;
                }
                std::cout << "\n";
            }
        }
        
        // Print audio properties if available
        if (input_file.audioProperties()) {
            auto props = input_file.audioProperties();
            std::cout << "\nAudio Properties:\n";
            std::cout << "Length: " << props->lengthInSeconds() << "s\n";
            std::cout << "Bitrate: " << props->bitrate() << " kbps\n";
            std::cout << "Sample Rate: " << props->sampleRate() << " Hz\n";
            std::cout << "Channels: " << props->channels() << "\n";
        }
    } else {
        std::cerr << "ERROR: Cannot read tags from: " << filename << "\n";
    }
}

bool extract_cover_art(const std::string& filename, const std::string& output_dir) {
    // Create output directory if it doesn't exist
    std::filesystem::create_directories(output_dir);
    
    TagLib::FileRef file(filename.c_str());
    if (file.isNull()) {
        log_message("Failed to open file: " + filename, "ERROR");
        return false;
    }
    
    // Try different file types for cover art extraction
    std::string base_name = std::filesystem::path(filename).stem();
    bool extracted = false;
    
    // Handle MP3 files
    if (auto* mpeg_file = dynamic_cast<TagLib::MPEG::File*>(file.file())) {
        if (mpeg_file->ID3v2Tag()) {
            auto frame_list = mpeg_file->ID3v2Tag()->frameList("APIC");
            for (auto* frame : frame_list) {
                if (auto* pic_frame = dynamic_cast<TagLib::ID3v2::AttachedPictureFrame*>(frame)) {
                    std::string ext = ".jpg";  // Default
                    if (pic_frame->mimeType() == "image/png") ext = ".png";
                    else if (pic_frame->mimeType() == "image/gif") ext = ".gif";
                    
                    std::string output_path = output_dir + "/" + base_name + ext;
                    std::ofstream out(output_path, std::ios::binary);
                    if (out.is_open()) {
                        out.write(pic_frame->picture().data(), pic_frame->picture().size());
                        out.close();
                        log_message("Extracted cover art to: " + output_path);
                        extracted = true;
                    }
                    break;  // Take first image
                }
            }
        }
    }
    
    // Handle MP4 files
    else if (auto* mp4_file = dynamic_cast<TagLib::MP4::File*>(file.file())) {
        if (mp4_file->tag()) {
            auto item_map = mp4_file->tag()->itemMap();
            if (item_map.contains("covr")) {
                auto cover_list = item_map["covr"].toCoverArtList();
                if (!cover_list.isEmpty()) {
                    auto cover = cover_list.front();
                    std::string ext = (cover.format() == TagLib::MP4::CoverArt::PNG) ? ".png" : ".jpg";
                    std::string output_path = output_dir + "/" + base_name + ext;
                    std::ofstream out(output_path, std::ios::binary);
                    if (out.is_open()) {
                        out.write(cover.data().data(), cover.data().size());
                        out.close();
                        log_message("Extracted cover art to: " + output_path);
                        extracted = true;
                    }
                }
            }
        }
    }
    
    // Handle FLAC files
    else if (auto* flac_file = dynamic_cast<TagLib::FLAC::File*>(file.file())) {
        auto pic_list = flac_file->pictureList();
        if (!pic_list.isEmpty()) {
            auto pic = pic_list.front();
            std::string ext = ".jpg";  // Default
            if (pic->mimeType() == "image/png") ext = ".png";
            else if (pic->mimeType() == "image/gif") ext = ".gif";
            
            std::string output_path = output_dir + "/" + base_name + ext;
            std::ofstream out(output_path, std::ios::binary);
            if (out.is_open()) {
                out.write(pic->data().data(), pic->data().size());
                out.close();
                log_message("Extracted cover art to: " + output_path);
                extracted = true;
            }
        }
    }
    
    if (!extracted) {
        log_message("No cover art found in: " + filename, "WARN");
    }
    
    return extracted;
}

bool strip_cover_art(const std::string& filename) {
    TagLib::FileRef file(filename.c_str());
    if (file.isNull()) {
        log_message("Failed to open file: " + filename, "ERROR");
        return false;
    }
    
    bool stripped = false;
    
    // Handle MP3 files
    if (auto* mpeg_file = dynamic_cast<TagLib::MPEG::File*>(file.file())) {
        if (mpeg_file->ID3v2Tag()) {
            mpeg_file->ID3v2Tag()->removeFrames("APIC");
            stripped = true;
        }
    }
    
    // Handle MP4 files  
    else if (auto* mp4_file = dynamic_cast<TagLib::MP4::File*>(file.file())) {
        if (mp4_file->tag()) {
            auto item_map = mp4_file->tag()->itemMap();
            if (item_map.contains("covr")) {
                item_map.erase("covr");
                stripped = true;
            }
        }
    }
    
    // Handle FLAC files
    else if (auto* flac_file = dynamic_cast<TagLib::FLAC::File*>(file.file())) {
        flac_file->removePictures();
        stripped = true;
    }
    
    if (stripped && !dry_run_flag) {
        if (file.save()) {
            log_message("Stripped cover art from: " + filename);
        } else {
            log_message("Failed to save after stripping cover art from: " + filename, "ERROR");
            return false;
        }
    } else if (stripped && dry_run_flag) {
        log_message("Would strip cover art from: " + filename);
    }
    
    return stripped;
}

std::map<std::string, std::map<std::string, std::string>> export_to_json(const std::vector<std::string>& files) {
    std::map<std::string, std::map<std::string, std::string>> file_data;
    
    for (const auto& filename : files) {
        TagLib::FileRef file(filename.c_str());
        if (!file.isNull() && file.tag()) {
            auto tag = file.tag();
            std::map<std::string, std::string> metadata;
            
            metadata["title"] = tag->title().to8Bit(true);
            metadata["artist"] = tag->artist().to8Bit(true);
            metadata["album"] = tag->album().to8Bit(true);
            metadata["genre"] = tag->genre().to8Bit(true);
            metadata["year"] = std::to_string(tag->year());
            metadata["track"] = std::to_string(tag->track());
            
            file_data[filename] = metadata;
            log_message("Exported metadata for: " + filename);
        }
    }
    
    return file_data;
}

bool write_json_file(const std::string& json_file, const std::map<std::string, std::map<std::string, std::string>>& data) {
    std::ofstream file(json_file);
    if (!file.is_open()) {
        log_message("Failed to create JSON file: " + json_file, "ERROR");
        return false;
    }
    
    file << "{\n";
    bool first_file = true;
    for (const auto& [filename, metadata] : data) {
        if (!first_file) file << ",\n";
        file << "  \"" << filename << "\": {\n";
        
        bool first_field = true;
        for (const auto& [key, value] : metadata) {
            if (!first_field) file << ",\n";
            file << "    \"" << key << "\": \"" << value << "\"";
            first_field = false;
        }
        
        file << "\n  }";
        first_file = false;
    }
    file << "\n}\n";
    
    file.close();
    log_message("Exported metadata to: " + json_file);
    return true;
}

bool confirm_changes(const std::vector<std::string>& files, const std::string& operation) {
    if (force_flag || !confirm_flag) return true;
    
    std::cout << "About to " << operation << " for " << files.size() << " file(s):\n";
    for (const auto& file : files) {
        std::cout << "  - " << file << "\n";
    }
    
    std::cout << "Continue? (y/N): ";
    std::string response;
    std::getline(std::cin, response);
    
    return (response == "y" || response == "Y" || response == "yes" || response == "Yes");
}

struct FileOperations {
    std::string album;
    std::string artist;
    std::string genre;
    std::string title;
    int track = 0;
    int year = 0;
    int autonumber = 0;
    bool album_set = false;
    bool artist_set = false;
    bool genre_set = false;
    bool title_set = false;
    bool track_set = false;
    bool year_set = false;
    bool autonumber_set = false;
    bool strip_metadata = false;
    bool extract_covers = false;
    bool strip_covers = false;
    std::string cover_dir = "";
    std::string export_json_file = "";
};

int main(int argc, char **argv) {
    FileOperations operations;
    Config config;
    
    TagLib::FileRef::addFileTypeResolver(new MimeResolver());

    cxxopts::Options options("earmark", "Edit audio metadata");

    options.add_options()
        // Tag section
        ("a,artist",        "Set artist tag", cxxopts::value<std::string>())
        ("g,genre",         "Set genre tag", cxxopts::value<std::string>())
        ("k,track",         "Set track number", cxxopts::value<int>())
        ("l,album",         "Set album tag", cxxopts::value<std::string>())
        ("t,title",         "Set title tag", cxxopts::value<std::string>())
        ("y,year",          "Set year tag", cxxopts::value<int>())
        ("autonumber",      "Number tracks from starting value", cxxopts::value<int>())
        
        // Cover art options
        ("extract-cover",   "Extract cover art to directory", cxxopts::value<std::string>())
        ("strip-cover",     "Remove cover art", cxxopts::value<bool>())
        ("add-cover",       "Add cover art from image file", cxxopts::value<std::string>())
        
        // Data options
        ("export-json",     "Export metadata to JSON file", cxxopts::value<std::string>())
        ("import-json",     "Import metadata from JSON file", cxxopts::value<std::string>())
        ("strip",           "Remove all metadata", cxxopts::value<bool>())
        
        // Behavior options
        ("p,print",         "Print tags after processing", cxxopts::value<bool>())
        ("i,interactive",   "Interactive mode", cxxopts::value<bool>())
        ("dry-run",         "Simulate changes")
        ("force",           "Skip confirmation prompts")
        ("v,verbose",       "Verbose output")
        ("log",             "Log file path", cxxopts::value<std::string>())
        
        // Configuration options
        ("config",          "Show current configuration")
        ("create-config",   "Create sample configuration file")
        ("h,help",          "Show help")
        
        // Positional
        ("input_files",     "Input files", cxxopts::value<std::vector<std::string>>())
    ;

    options.parse_positional({"input_files"});
    auto result = options.parse(argc, argv);
    
    if (result.count("help")) {
        print_help_info();
        return 0;
    }
    
    if (result.count("config")) {
        config.print_config();
        return 0;
    }
    
    if (result.count("create-config")) {
        config.create_sample_config();
        return 0;
    }

    std::vector<std::string> input_files;
    if (result.count("input_files")) {
        input_files = result["input_files"].as<std::vector<std::string>>();
    }
    
    if (input_files.empty()) {
        std::cerr << "earmark: missing file operand" << "\n";
        std::cerr << "Try 'earmark --help' for more information." << "\n";
        return 1;
    }

    // Set flags with config defaults
    if (result.count("dry-run")) dry_run_flag = true;
    if (result.count("print")) print_flag = true;
    if (result.count("verbose")) verbose_flag = true;
    else verbose_flag = config.get_bool("verbose_output");
    
    if (result.count("interactive")) interactive_flag = true;
    if (result.count("force")) force_flag = true;
    else confirm_flag = config.get_bool("confirm_operations");
    
    if (result.count("log")) {
        log_file = result["log"].as<std::string>();
    } else if (config.get_bool("log_operations")) {
        log_file = config.get("default_log_file");
    }

    // Parse tag operations
    if (result.count("artist")) {
        operations.artist_set = true;
        operations.artist = result["artist"].as<std::string>();
    }
    if (result.count("album")) {
        operations.album_set = true;
        operations.album = result["album"].as<std::string>();
    }
    if (result.count("genre")) {
        operations.genre_set = true;
        operations.genre = result["genre"].as<std::string>();
    }
    if (result.count("title")) {
        operations.title_set = true;
        operations.title = result["title"].as<std::string>();
    }
    if (result.count("track")) {
        operations.track_set = true;
        operations.track = result["track"].as<int>();
    }
    if (result.count("year")) {
        operations.year_set = true;
        operations.year = result["year"].as<int>();
    }
    if (result.count("autonumber")) {
        if (operations.track_set) {
            std::cerr << "ERROR: Track and autonumber cannot both be used at the same time." << "\n";
            return 1;
        }
        operations.autonumber_set = true;
        operations.autonumber = result["autonumber"].as<int>();
    }

    // Fallback: some shells expand wildcards into positional files which can leave
    // options after positional arguments. If cxxopts didn't pick up --autonumber
    // because it was placed after filenames, scan argv manually for it.
    if (!operations.autonumber_set) {
        for (int i = 1; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg.rfind("--autonumber=", 0) == 0) {
                try {
                    operations.autonumber = std::stoi(arg.substr(13));
                    operations.autonumber_set = true;
                    break;
                } catch (...) {}
            }
            if (arg == "--autonumber" && i + 1 < argc) {
                try {
                    operations.autonumber = std::stoi(argv[i+1]);
                    operations.autonumber_set = true;
                    break;
                } catch (...) {}
            }
        }
    }

    // Parse other operations
    if (result.count("strip")) operations.strip_metadata = true;
    if (result.count("extract-cover")) {
        operations.extract_covers = true;
        operations.cover_dir = result["extract-cover"].as<std::string>();
    } else if (operations.extract_covers && operations.cover_dir.empty()) {
        operations.cover_dir = config.get("default_cover_dir");
    }
    if (result.count("strip-cover")) operations.strip_covers = true;
    if (result.count("export-json")) {
        operations.export_json_file = result["export-json"].as<std::string>();
    }

    // Verify files exist
    bool file_error = false;
    for (const auto& file : input_files) {
        if (!std::filesystem::exists(file)) {
            std::cerr << "File not found: " << file << "\n";
            file_error = true;
        }
    }
    if (file_error) return 1;

    log_message("Starting earmark operation on " + std::to_string(input_files.size()) + " files");

    // Handle export operation first (read-only)
    if (!operations.export_json_file.empty()) {
        auto metadata = export_to_json(input_files);
        if (!write_json_file(operations.export_json_file, metadata)) {
            return 1;
        }
    }

    // Handle cover extraction (read-only)
    if (operations.extract_covers) {
        if (!confirm_changes(input_files, "extract cover art")) {
            log_message("Operation cancelled by user");
            return 0;
        }
        
        for (const auto& file : input_files) {
            extract_cover_art(file, operations.cover_dir);
        }
    }

    // Handle interactive mode
    if (interactive_flag) {
        // Build presets map from the command-line-provided operations so interactive mode
        // only prompts for fields that were NOT specified on the command line.
        std::map<std::string,std::string> presets;
        if (operations.title_set) presets["title"] = operations.title;
        if (operations.artist_set) presets["artist"] = operations.artist;
        if (operations.album_set) presets["album"] = operations.album;
        if (operations.genre_set) presets["genre"] = operations.genre;
        if (operations.year_set) presets["year"] = std::to_string(operations.year);
        if (operations.track_set) presets["track"] = std::to_string(operations.track);
        // autonumber is handled as track during processing; if autonumber is set, provide starting track
        if (operations.autonumber_set) {
            // provide autonumber start separately so interactive can increment per-file
            presets["__autonumber"] = std::to_string(operations.autonumber);
        } else if (operations.track_set) {
            presets["track"] = std::to_string(operations.track);
        }

        InteractiveMode::run_interactive_mode(input_files, presets);
        // After interactive mode, skip the batch operations
        if (print_flag) {
            for (const auto& file : input_files) {
                print_tags(file.c_str());
            }
        }
        log_message("Interactive mode completed");
        return 0;
    }

    // Prepare file operations that modify files
    std::vector<TagLib::FileRef> verified_files;
    for (const auto& file : input_files) {
        verified_files.push_back(TagLib::FileRef(file.c_str()));
    }

    // Check if any modification operations are requested
    bool has_modifications = (operations.artist_set || operations.album_set || 
                             operations.genre_set || operations.title_set ||
                             operations.track_set || operations.year_set ||
                             operations.autonumber_set || operations.strip_metadata ||
                             operations.strip_covers);

    if (has_modifications) {
        std::string operation_desc = "modify metadata";
        if (operations.strip_covers) operation_desc += " and strip cover art";
        
        if (!confirm_changes(input_files, operation_desc)) {
            log_message("Operation cancelled by user");
            return 0;
        }

        // Process files
        for (size_t i = 0; i < verified_files.size(); ++i) {
            auto& verified_file = verified_files[i];
            const auto& filename = input_files[i];
            bool modified = false;

            if (verified_file.isNull() || !verified_file.tag()) {
                log_message("Cannot process file: " + filename, "ERROR");
                continue;
            }

            log_message("Processing: " + filename);

            if (operations.strip_metadata) {
                // Clear all tags first if requested
                verified_file.tag()->setTitle("");
                verified_file.tag()->setArtist("");
                verified_file.tag()->setAlbum("");
                verified_file.tag()->setGenre("");
                verified_file.tag()->setYear(0);
                verified_file.tag()->setTrack(0);
                modified = true;
                log_message("Stripped metadata from: " + filename);
            }

            if (operations.artist_set) {
                verified_file.tag()->setArtist(operations.artist);
                modified = true;
            }
            if (operations.album_set) {
                verified_file.tag()->setAlbum(operations.album);
                modified = true;
            }
            if (operations.genre_set) {
                verified_file.tag()->setGenre(operations.genre);
                modified = true;
            }
            if (operations.title_set) {
                verified_file.tag()->setTitle(operations.title);
                modified = true;
            }
            if (operations.track_set) {
                verified_file.tag()->setTrack(operations.track);
                modified = true;
            }
            if (operations.year_set) {
                verified_file.tag()->setYear(operations.year);
                modified = true;
            }
            if (operations.autonumber_set) {
                verified_file.tag()->setTrack(operations.autonumber);
                modified = true;
                operations.autonumber++;
            }

            // Handle cover stripping
            if (operations.strip_covers) {
                strip_cover_art(filename);
            }

            // Save changes
            if (!dry_run_flag && modified) {
                if (!verified_file.save()) {
                    log_message("Failed to save metadata for: " + filename, "ERROR");
                } else {
                    log_message("Saved changes to: " + filename);
                }
            } else if (dry_run_flag && modified) {
                log_message("Would save changes to: " + filename);
            }
        }
    }

    // Print tags if requested
    if (print_flag) {
        for (const auto& file : input_files) {
            print_tags(file.c_str());
        }
    }

    log_message("Operation completed successfully");
    return 0;
}