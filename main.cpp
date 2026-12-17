#include <iostream>
#include <filesystem>
#include <vector>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <exception>
#include <iterator>
#include <map>
#include <chrono>
#include <sstream>
#include <string>
#include <system_error>

#include <cxxopts.hpp>

#include <taglib/fileref.h>
#include <taglib/tag.h>
#include <taglib/tpropertymap.h>
#include <taglib/tstring.h>
#include <taglib/tbytevector.h>
#include <taglib/attachedpictureframe.h>
#include <taglib/id3v2tag.h>
#include <taglib/mpegfile.h>
#include <taglib/mp4file.h>
#include <taglib/mp4tag.h>
#include <taglib/mp4item.h>
#include <taglib/mp4coverart.h>
#include <taglib/flacfile.h>
#include <taglib/flacpicture.h>
#include <taglib/vorbisfile.h>
#include <taglib/wavfile.h>
#include <taglib/aifffile.h>

#include "modules/filetype.hpp"
#include "modules/interactive.hpp"
#include "modules/config.hpp"

#ifndef EARMARK_VERSION
#define EARMARK_VERSION "0.1.0"
#endif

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
    std::cout << "      --version         show version information" << "\n";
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

namespace {

TagLib::String to_tl_string(const std::string& value) {
    return TagLib::String(value, TagLib::String::UTF8);
}

bool read_binary_file(const std::string& path, std::string& out) {
    std::ifstream file(path, std::ios::binary);
    if (!file) return false;
    out.assign(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
    return !file.bad();
}

bool write_binary_file(const std::string& path, const char* data, size_t size) {
    std::ofstream out(path, std::ios::binary);
    if (!out.is_open()) return false;
    out.write(data, static_cast<std::streamsize>(size));
    if (!out.good()) return false;
    out.close();
    return !out.fail();
}

std::string extension_for_mime(const std::string& mime) {
    if (mime == "image/png") return ".png";
    if (mime == "image/gif") return ".gif";
    if (mime == "image/webp") return ".webp";
    if (mime == "image/bmp") return ".bmp";
    return ".jpg";
}

std::string image_mime_type(const std::string& path) {
    std::string mime = detect_mime(path.c_str());
    if (mime.rfind("image/", 0) == 0) return mime;

    std::string ext = std::filesystem::path(path).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (ext == ".png") return "image/png";
    if (ext == ".gif") return "image/gif";
    if (ext == ".webp") return "image/webp";
    if (ext == ".bmp") return "image/bmp";
    if (ext == ".jpg" || ext == ".jpeg") return "image/jpeg";
    return "";
}

std::string safe_stem(const std::string& filename) {
    std::string stem = std::filesystem::path(filename).stem().string();
    if (stem.empty() || stem == "." || stem == "..") return "cover";
    for (char& c : stem) {
        if (c == '/' || c == '\\' || c == '\0') c = '_';
    }
    return stem;
}

bool extract_from_id3v2(TagLib::ID3v2::Tag* tag, const std::string& base_name,
                        const std::string& output_dir) {
    if (!tag) return false;
    auto frame_list = tag->frameList("APIC");
    for (auto* frame : frame_list) {
        auto* pic_frame = dynamic_cast<TagLib::ID3v2::AttachedPictureFrame*>(frame);
        if (!pic_frame) continue;
        std::string mime = pic_frame->mimeType().to8Bit(true);
        std::string ext = extension_for_mime(mime);
        std::filesystem::path output_path =
            std::filesystem::path(output_dir) / (base_name + ext);
        if (write_binary_file(output_path.string(), pic_frame->picture().data(),
                              pic_frame->picture().size())) {
            log_message("Extracted cover art to: " + output_path.string());
            return true;
        }
        log_message("Failed to write cover art to: " + output_path.string(), "ERROR");
        return false;
    }
    return false;
}

bool add_apic_frame(TagLib::ID3v2::Tag* tag, const std::string& mime,
                    const TagLib::ByteVector& bytes) {
    if (!tag) return false;
    tag->removeFrames("APIC");
    auto* frame = new TagLib::ID3v2::AttachedPictureFrame();
    frame->setMimeType(to_tl_string(mime));
    frame->setType(TagLib::ID3v2::AttachedPictureFrame::FrontCover);
    frame->setDescription(to_tl_string("Cover"));
    frame->setPicture(bytes);
    tag->addFrame(frame);
    return true;
}

bool strip_apic_frames(TagLib::ID3v2::Tag* tag) {
    if (!tag) return false;
    if (tag->frameList("APIC").isEmpty()) return false;
    tag->removeFrames("APIC");
    return true;
}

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

std::string json_escape(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 8);
    for (unsigned char c : input) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[7];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

class JsonMetadataParser {
public:
    explicit JsonMetadataParser(const std::string& text) : text_(text) {}

    bool parse(std::map<std::string, std::map<std::string, std::string>>& out,
               std::string& error) {
        skip_ws();
        if (!consume('{')) return fail(error, "expected '{'");
        skip_ws();
        if (consume('}')) return check_end(error);

        while (true) {
            skip_ws();
            std::string filename;
            if (!parse_string(filename, error)) return false;
            skip_ws();
            if (!consume(':')) return fail(error, "expected ':' after file name");
            skip_ws();
            if (!consume('{')) return fail(error, "expected '{' for file metadata");
            skip_ws();

            auto& fields = out[filename];
            if (!consume('}')) {
                while (true) {
                    skip_ws();
                    std::string key;
                    if (!parse_string(key, error)) return false;
                    skip_ws();
                    if (!consume(':')) return fail(error, "expected ':' after field name");
                    skip_ws();
                    std::string value;
                    if (peek() == '"') {
                        if (!parse_string(value, error)) return false;
                    } else if (!parse_scalar(value, error)) {
                        return false;
                    }
                    fields[key] = value;
                    skip_ws();
                    if (consume(',')) continue;
                    if (consume('}')) break;
                    return fail(error, "expected ',' or '}'");
                }
            }

            skip_ws();
            if (consume(',')) continue;
            if (consume('}')) break;
            return fail(error, "expected ',' or '}'");
        }
        return check_end(error);
    }

private:
    bool fail(std::string& error, const char* message) const {
        error = std::string(message) + " at byte " + std::to_string(pos_);
        return false;
    }

    bool check_end(std::string& error) {
        skip_ws();
        if (pos_ != text_.size()) return fail(error, "trailing characters");
        return true;
    }

    void skip_ws() {
        while (pos_ < text_.size()) {
            char c = text_[pos_];
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') ++pos_;
            else break;
        }
    }

    char peek() const {
        return pos_ < text_.size() ? text_[pos_] : '\0';
    }

    bool consume(char expected) {
        if (pos_ < text_.size() && text_[pos_] == expected) {
            ++pos_;
            return true;
        }
        return false;
    }

    bool parse_hex4(unsigned int& value) {
        if (pos_ + 4 > text_.size()) return false;
        value = 0;
        for (int i = 0; i < 4; ++i) {
            char c = text_[pos_++];
            value <<= 4;
            if (c >= '0' && c <= '9') value |= static_cast<unsigned int>(c - '0');
            else if (c >= 'a' && c <= 'f') value |= static_cast<unsigned int>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') value |= static_cast<unsigned int>(c - 'A' + 10);
            else return false;
        }
        return true;
    }

    static void append_utf8(std::string& out, unsigned int cp) {
        if (cp <= 0x7F) {
            out += static_cast<char>(cp);
        } else if (cp <= 0x7FF) {
            out += static_cast<char>(0xC0 | (cp >> 6));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp <= 0xFFFF) {
            out += static_cast<char>(0xE0 | (cp >> 12));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            out += static_cast<char>(0xF0 | (cp >> 18));
            out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            out += static_cast<char>(0x80 | (cp & 0x3F));
        }
    }

    bool parse_string(std::string& out, std::string& error) {
        if (peek() != '"') return fail(error, "expected string");
        ++pos_;
        out.clear();
        while (pos_ < text_.size()) {
            unsigned char c = static_cast<unsigned char>(text_[pos_++]);
            if (c == '"') return true;
            if (c == '\\') {
                if (pos_ >= text_.size()) return fail(error, "unterminated escape");
                char esc = text_[pos_++];
                switch (esc) {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u': {
                        unsigned int cp = 0;
                        if (!parse_hex4(cp)) return fail(error, "invalid \\u escape");
                        if (cp >= 0xD800 && cp <= 0xDBFF) {
                            if (pos_ + 1 < text_.size() && text_[pos_] == '\\' &&
                                text_[pos_ + 1] == 'u') {
                                pos_ += 2;
                                unsigned int low = 0;
                                if (!parse_hex4(low) || low < 0xDC00 || low > 0xDFFF) {
                                    return fail(error, "invalid surrogate pair");
                                }
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                            } else {
                                return fail(error, "invalid surrogate pair");
                            }
                        } else if (cp >= 0xDC00 && cp <= 0xDFFF) {
                            return fail(error, "unexpected low surrogate");
                        }
                        append_utf8(out, cp);
                        break;
                    }
                    default: return fail(error, "invalid escape sequence");
                }
            } else if (c < 0x20) {
                return fail(error, "unescaped control character in string");
            } else {
                out += static_cast<char>(c);
            }
        }
        return fail(error, "unterminated string");
    }

    bool parse_scalar(std::string& out, std::string& error) {
        size_t start = pos_;
        while (pos_ < text_.size()) {
            char c = text_[pos_];
            if (c == ',' || c == '}' || c == ']' || c == ' ' || c == '\t' ||
                c == '\n' || c == '\r') {
                break;
            }
            ++pos_;
        }
        if (pos_ == start) return fail(error, "expected value");
        out = text_.substr(start, pos_ - start);
        if (out == "null") out.clear();
        return true;
    }

    const std::string& text_;
    size_t pos_ = 0;
};

bool parse_metadata_json(const std::string& text,
                         std::map<std::string, std::map<std::string, std::string>>& out,
                         std::string& error) {
    JsonMetadataParser parser(text);
    return parser.parse(out, error);
}

bool apply_imported_metadata(TagLib::Tag* tag,
                             const std::map<std::string, std::string>& fields) {
    if (!tag) return false;
    bool applied = false;

    auto it = fields.find("title");
    if (it != fields.end()) { tag->setTitle(to_tl_string(it->second)); applied = true; }
    it = fields.find("artist");
    if (it != fields.end()) { tag->setArtist(to_tl_string(it->second)); applied = true; }
    it = fields.find("album");
    if (it != fields.end()) { tag->setAlbum(to_tl_string(it->second)); applied = true; }
    it = fields.find("genre");
    if (it != fields.end()) { tag->setGenre(to_tl_string(it->second)); applied = true; }

    it = fields.find("year");
    if (it != fields.end()) {
        int year = 0;
        if (it->second.empty()) {
            tag->setYear(0);
            applied = true;
        } else if (parse_int_strict(it->second, year) && year >= 0) {
            tag->setYear(year);
            applied = true;
        } else {
            log_message("Ignoring invalid imported year value: " + it->second, "WARN");
        }
    }

    it = fields.find("track");
    if (it != fields.end()) {
        int track = 0;
        if (it->second.empty()) {
            tag->setTrack(0);
            applied = true;
        } else if (parse_int_strict(it->second, track) && track >= 0) {
            tag->setTrack(track);
            applied = true;
        } else {
            log_message("Ignoring invalid imported track value: " + it->second, "WARN");
        }
    }

    return applied;
}

} // namespace

bool extract_cover_art(const std::string& filename, const std::string& output_dir) {
    // Create output directory if it doesn't exist
    std::error_code ec;
    std::filesystem::create_directories(output_dir, ec);
    if (ec) {
        log_message("Failed to create output directory " + output_dir + ": " + ec.message(),
                    "ERROR");
        return false;
    }

    TagLib::FileRef file(filename.c_str());
    if (file.isNull()) {
        log_message("Failed to open file: " + filename, "ERROR");
        return false;
    }

    std::string base_name = safe_stem(filename);
    bool extracted = false;

    // Handle MP3 files
    if (auto* mpeg_file = dynamic_cast<TagLib::MPEG::File*>(file.file())) {
        if (mpeg_file->ID3v2Tag(false)) {
            extracted = extract_from_id3v2(mpeg_file->ID3v2Tag(false), base_name, output_dir);
        }
    }
    // Handle MP4 files
    else if (auto* mp4_file = dynamic_cast<TagLib::MP4::File*>(file.file())) {
        if (mp4_file->tag() && mp4_file->tag()->itemMap().contains("covr")) {
            auto cover_list = mp4_file->tag()->itemMap()["covr"].toCoverArtList();
            if (!cover_list.isEmpty()) {
                auto cover = cover_list.front();
                std::string ext = (cover.format() == TagLib::MP4::CoverArt::PNG) ? ".png" : ".jpg";
                std::filesystem::path output_path =
                    std::filesystem::path(output_dir) / (base_name + ext);
                if (write_binary_file(output_path.string(), cover.data().data(),
                                      cover.data().size())) {
                    log_message("Extracted cover art to: " + output_path.string());
                    extracted = true;
                } else {
                    log_message("Failed to write cover art to: " + output_path.string(), "ERROR");
                }
            }
        }
    }
    // Handle FLAC files
    else if (auto* flac_file = dynamic_cast<TagLib::FLAC::File*>(file.file())) {
        auto pic_list = flac_file->pictureList();
        if (!pic_list.isEmpty()) {
            auto pic = pic_list.front();
            std::string ext = extension_for_mime(pic->mimeType().to8Bit(true));
            std::filesystem::path output_path =
                std::filesystem::path(output_dir) / (base_name + ext);
            if (write_binary_file(output_path.string(), pic->data().data(),
                                  pic->data().size())) {
                log_message("Extracted cover art to: " + output_path.string());
                extracted = true;
            } else {
                log_message("Failed to write cover art to: " + output_path.string(), "ERROR");
            }
        }
    }
    // Handle WAV files
    else if (auto* wav_file = dynamic_cast<TagLib::RIFF::WAV::File*>(file.file())) {
        if (wav_file->hasID3v2Tag()) {
            extracted = extract_from_id3v2(wav_file->ID3v2Tag(), base_name, output_dir);
        }
    }
    // Handle AIFF files
    else if (auto* aiff_file = dynamic_cast<TagLib::RIFF::AIFF::File*>(file.file())) {
        extracted = extract_from_id3v2(aiff_file->tag(), base_name, output_dir);
    }

    if (!extracted) {
        log_message("No cover art found in: " + filename, "WARN");
    }

    return extracted;
}

// Strip cover art in memory without saving; the caller saves once after all edits.
bool strip_cover_art(TagLib::FileRef& file, const std::string& filename) {
    if (file.isNull()) {
        log_message("Failed to open file: " + filename, "ERROR");
        return false;
    }

    bool stripped = false;

    if (auto* mpeg_file = dynamic_cast<TagLib::MPEG::File*>(file.file())) {
        stripped = strip_apic_frames(mpeg_file->ID3v2Tag(false));
    }
    else if (auto* mp4_file = dynamic_cast<TagLib::MP4::File*>(file.file())) {
        if (mp4_file->tag() && mp4_file->tag()->itemMap().contains("covr")) {
            mp4_file->tag()->removeItem("covr");
            stripped = true;
        }
    }
    else if (auto* flac_file = dynamic_cast<TagLib::FLAC::File*>(file.file())) {
        if (!flac_file->pictureList().isEmpty()) {
            flac_file->removePictures();
            stripped = true;
        }
    }
    else if (auto* wav_file = dynamic_cast<TagLib::RIFF::WAV::File*>(file.file())) {
        if (wav_file->hasID3v2Tag()) {
            stripped = strip_apic_frames(wav_file->ID3v2Tag());
        }
    }
    else if (auto* aiff_file = dynamic_cast<TagLib::RIFF::AIFF::File*>(file.file())) {
        stripped = strip_apic_frames(aiff_file->tag());
    }

    if (!stripped) {
        log_message("No cover art found to strip in: " + filename, "WARN");
    }
    return stripped;
}

// Add cover art in memory without saving; the caller saves once after all edits.
bool add_cover_art(TagLib::FileRef& file, const std::string& filename,
                   const std::string& image_path) {
    if (file.isNull()) {
        log_message("Failed to open file: " + filename, "ERROR");
        return false;
    }

    std::string image_data;
    if (!read_binary_file(image_path, image_data) || image_data.empty()) {
        log_message("Failed to read cover image: " + image_path, "ERROR");
        return false;
    }

    std::string mime = image_mime_type(image_path);
    if (mime.empty()) {
        log_message("Unsupported cover image type: " + image_path, "ERROR");
        return false;
    }

    TagLib::ByteVector bytes(image_data.data(),
                             static_cast<unsigned int>(image_data.size()));

    if (auto* mpeg_file = dynamic_cast<TagLib::MPEG::File*>(file.file())) {
        return add_apic_frame(mpeg_file->ID3v2Tag(true), mime, bytes);
    }
    if (auto* mp4_file = dynamic_cast<TagLib::MP4::File*>(file.file())) {
        auto* tag = mp4_file->tag();
        if (!tag) {
            log_message("Failed to read MP4 tag: " + filename, "ERROR");
            return false;
        }
        if (mime != "image/png" && mime != "image/jpeg") {
            log_message("MP4 cover art only supports JPEG and PNG images", "ERROR");
            return false;
        }
        auto format = (mime == "image/png") ? TagLib::MP4::CoverArt::PNG
                                            : TagLib::MP4::CoverArt::JPEG;
        TagLib::MP4::CoverArtList covers;
        covers.append(TagLib::MP4::CoverArt(format, bytes));
        tag->setItem("covr", TagLib::MP4::Item(covers));
        return true;
    }
    if (auto* flac_file = dynamic_cast<TagLib::FLAC::File*>(file.file())) {
        flac_file->removePictures();
        auto* picture = new TagLib::FLAC::Picture();
        picture->setMimeType(to_tl_string(mime));
        picture->setType(TagLib::FLAC::Picture::FrontCover);
        picture->setDescription(to_tl_string("Cover"));
        picture->setData(bytes);
        flac_file->addPicture(picture);
        return true;
    }
    if (auto* wav_file = dynamic_cast<TagLib::RIFF::WAV::File*>(file.file())) {
        return add_apic_frame(wav_file->ID3v2Tag(), mime, bytes);
    }
    if (auto* aiff_file = dynamic_cast<TagLib::RIFF::AIFF::File*>(file.file())) {
        return add_apic_frame(aiff_file->tag(), mime, bytes);
    }

    log_message("Unsupported file type for adding cover art: " + filename, "ERROR");
    return false;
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
        } else {
            log_message("Cannot read metadata from: " + filename, "ERROR");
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
        file << "  \"" << json_escape(filename) << "\": {\n";

        bool first_field = true;
        for (const auto& [key, value] : metadata) {
            if (!first_field) file << ",\n";
            file << "    \"" << json_escape(key) << "\": \"" << json_escape(value) << "\"";
            first_field = false;
        }

        file << "\n  }";
        first_file = false;
    }
    file << "\n}\n";
    file.close();

    if (file.fail()) {
        log_message("Failed to write JSON file: " + json_file, "ERROR");
        return false;
    }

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
    if (!std::getline(std::cin, response)) return false;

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
    std::string import_json_file = "";
    std::string add_cover_file = "";
};

static int run(int argc, char** argv) {
    FileOperations operations;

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
        ("version",         "Show version information")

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

    if (result.count("version")) {
        std::cout << "earmark " << EARMARK_VERSION << std::endl;
        return 0;
    }

    Config config;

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

    if (operations.track_set && operations.track < 0) {
        std::cerr << "ERROR: Track number must not be negative." << "\n";
        return 1;
    }
    if (operations.year_set && operations.year < 0) {
        std::cerr << "ERROR: Year must not be negative." << "\n";
        return 1;
    }
    if (operations.autonumber_set && operations.autonumber < 0) {
        std::cerr << "ERROR: Autonumber start must not be negative." << "\n";
        return 1;
    }

    // Parse other operations
    if (result.count("strip")) operations.strip_metadata = true;
    if (result.count("extract-cover")) {
        operations.extract_covers = true;
        operations.cover_dir = result["extract-cover"].as<std::string>();
    }
    if (result.count("strip-cover")) operations.strip_covers = true;
    if (result.count("add-cover")) {
        operations.add_cover_file = result["add-cover"].as<std::string>();
    }
    if (result.count("export-json")) {
        operations.export_json_file = result["export-json"].as<std::string>();
    }
    if (result.count("import-json")) {
        operations.import_json_file = result["import-json"].as<std::string>();
    }

    if (operations.extract_covers && operations.cover_dir.empty()) {
        operations.cover_dir = config.get("default_cover_dir");
    }

    if (operations.strip_covers && !operations.add_cover_file.empty()) {
        std::cerr << "ERROR: --strip-cover and --add-cover cannot both be used at the same time." << "\n";
        return 1;
    }

    // Verify files exist
    bool file_error = false;
    for (const auto& file : input_files) {
        if (!std::filesystem::exists(file)) {
            std::cerr << "File not found: " << file << "\n";
            file_error = true;
        }
    }
    if (!operations.add_cover_file.empty() &&
        !std::filesystem::exists(operations.add_cover_file)) {
        std::cerr << "Cover image not found: " << operations.add_cover_file << "\n";
        file_error = true;
    }
    if (!operations.import_json_file.empty() &&
        !std::filesystem::exists(operations.import_json_file)) {
        std::cerr << "Import JSON file not found: " << operations.import_json_file << "\n";
        file_error = true;
    }
    if (file_error) return 1;

    // Load imported metadata before processing
    std::map<std::string, std::map<std::string, std::string>> imported_metadata;
    if (!operations.import_json_file.empty()) {
        std::string json_text;
        if (!read_binary_file(operations.import_json_file, json_text)) {
            std::cerr << "ERROR: Failed to read JSON file: " << operations.import_json_file << "\n";
            return 1;
        }
        std::string parse_error;
        if (!parse_metadata_json(json_text, imported_metadata, parse_error)) {
            std::cerr << "ERROR: Failed to parse JSON file " << operations.import_json_file
                      << ": " << parse_error << "\n";
            return 1;
        }
        if (imported_metadata.empty()) {
            log_message("No metadata entries found in JSON file: " + operations.import_json_file,
                        "WARN");
        }
    }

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
        for (const auto& file : input_files) {
            extract_cover_art(file, operations.cover_dir);
        }
    }

    // Handle interactive mode
    if (interactive_flag) {
        if (!operations.add_cover_file.empty() || !operations.import_json_file.empty()) {
            std::cerr << "Warning: --add-cover and --import-json are ignored in interactive mode."
                      << "\n";
        }

        // Build presets map from the command-line-provided operations so interactive mode
        // only prompts for fields that were NOT specified on the command line.
        std::map<std::string, std::string> presets;
        if (operations.title_set) presets["title"] = operations.title;
        if (operations.artist_set) presets["artist"] = operations.artist;
        if (operations.album_set) presets["album"] = operations.album;
        if (operations.genre_set) presets["genre"] = operations.genre;
        if (operations.year_set) presets["year"] = std::to_string(operations.year);
        if (operations.track_set) presets["track"] = std::to_string(operations.track);
        if (operations.autonumber_set) {
            presets["__autonumber"] = std::to_string(operations.autonumber);
        }

        InteractiveMode::run_interactive_mode(input_files, presets, dry_run_flag);
        // After interactive mode, skip the batch operations
        if (print_flag) {
            for (const auto& file : input_files) {
                print_tags(file.c_str());
            }
        }
        log_message("Interactive mode completed");
        return 0;
    }

    // Check if any modification operations are requested
    bool has_modifications = (operations.artist_set || operations.album_set ||
                             operations.genre_set || operations.title_set ||
                             operations.track_set || operations.year_set ||
                             operations.autonumber_set || operations.strip_metadata ||
                             operations.strip_covers || !operations.add_cover_file.empty() ||
                             !imported_metadata.empty());

    if (has_modifications) {
        // Prepare file operations that modify files
        std::vector<TagLib::FileRef> verified_files;
        verified_files.reserve(input_files.size());
        for (const auto& file : input_files) {
            verified_files.push_back(TagLib::FileRef(file.c_str()));
        }

        std::string operation_desc = "modify metadata";
        if (operations.strip_covers) operation_desc += " and strip cover art";
        if (!operations.add_cover_file.empty()) operation_desc += " and add cover art";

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

            if (!operations.import_json_file.empty()) {
                auto it = imported_metadata.find(filename);
                if (it != imported_metadata.end()) {
                    if (apply_imported_metadata(verified_file.tag(), it->second)) {
                        modified = true;
                        log_message("Imported metadata for: " + filename);
                    }
                } else {
                    log_message("No imported metadata entry for: " + filename, "WARN");
                }
            }

            if (operations.artist_set) {
                verified_file.tag()->setArtist(to_tl_string(operations.artist));
                modified = true;
            }
            if (operations.album_set) {
                verified_file.tag()->setAlbum(to_tl_string(operations.album));
                modified = true;
            }
            if (operations.genre_set) {
                verified_file.tag()->setGenre(to_tl_string(operations.genre));
                modified = true;
            }
            if (operations.title_set) {
                verified_file.tag()->setTitle(to_tl_string(operations.title));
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

            // Handle cover stripping and adding on the same FileRef so a single save
            // persists both tag edits and cover changes.
            if (operations.strip_covers) {
                if (strip_cover_art(verified_file, filename)) modified = true;
            }
            if (!operations.add_cover_file.empty()) {
                if (add_cover_art(verified_file, filename, operations.add_cover_file)) {
                    modified = true;
                }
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

int main(int argc, char **argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception& e) {
        std::cerr << "earmark: error: " << e.what() << "\n";
        return 1;
    }
}
