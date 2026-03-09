# earmark

Earmark is a powerful command line program to edit audio file metadata. Built on the [TagLib](http://taglib.org/) C++ library with libmagic for robust filetype verification, earmark provides comprehensive metadata editing capabilities for your audio collection.

## ✨ Features

- **Complete Tag Support**: Edit all standard tags (artist, album, title, genre, year, track)
- **Cover Art Management**: Extract, strip, and manage embedded cover art
- **JSON Import/Export**: Backup and batch-process metadata using JSON files  
- **Interactive Mode**: Edit files individually with guided prompts
- **Safety First**: Dry-run mode, confirmation prompts, and logging
- **Configuration System**: Customize default behavior with config files
- **Robust File Detection**: Uses libmagic to prevent file corruption
- **Extensive Format Support**: Handles MP3, FLAC, MP4, Ogg, and many more formats
- **Auto-numbering**: Automatically number tracks in sequence
- **Verbose Output**: Detailed operation reporting and logging

# Build
Building earmark requires libmagic, TagLib, and [cxxopts](https://github.com/jarro2783/cxxopts).
If you're on a Debian based system, you can run `sudo apt update && sudo apt install zlib1g-dev libutfcpp-dev libmagic-dev` to install the basic dependencies. Then you'll need to [build TagLib](https://github.com/taglib/taglib/blob/master/INSTALL.md) and install it (your distribution may have TagLib in the repositories; mine does not). You'll also need to install the cxxopts headers into your include directory (you just need the include/cxxopts.hpp file). The easiest way to install it is running `sudo wget -O /usr/local/include/cxxopts.hpp https://raw.githubusercontent.com/jarro2783/cxxopts/refs/heads/master/include/cxxopts.hpp`

Once all of that's done, you can build by running this in the repository directory: `mkdir build; cd build; cmake ..; make`

# Usage

See docs/INTERACTIVE.md for interactive-mode details.

## Quick Start

```bash
# Set basic tags
earmark --artist "Led Zeppelin" --album "IV" *.mp3
earmark -a "The Beatles" -g "Rock" *.flac

# Interactive mode for precise editing
earmark --interactive *.ogg

# Extract cover art to a directory
earmark --extract-cover ./covers *.mp3

# Export metadata to JSON for backup
earmark --export-json backup.json *.flac

# Safe mode - see what would change first
earmark --dry-run --artist "New Artist" *.wav
```

## Quick Start

```bash
# Set basic tags
earmark --artist "Led Zeppelin" --album "IV" *.mp3
earmark -a "The Beatles" -g "Rock" *.flac

# Interactive mode for precise editing
earmark --interactive *.ogg

# Extract cover art to a directory
earmark --extract-cover ./covers *.mp3

# Export metadata to JSON for backup
earmark --export-json backup.json *.flac

# Safe mode - see what would change first
earmark --dry-run --artist "New Artist" *.wav
```

## Comprehensive Examples

```bash
# Complete album processing
earmark --artist "Pink Floyd" \
        --album "Dark Side of the Moon" \
        --genre "Progressive Rock" \
        --year 1973 \
        --autonumber 1 \
        --extract-cover ./covers \
        --print --verbose \
        *.flac

# Clean up and reorganize
earmark --strip-cover --export-json old-metadata.json *.mp3
```

See [USAGE.md](USAGE.md) for detailed documentation and examples.

# Known Issues
* Some filetypes (such as TTA) that share a mimetype with other filetypes need parsing code
* Cover art manipulation limited to FLAC, MP3, and MP4 formats currently
* Batch JSON import not yet implemented (export works)

# Recently Implemented ✅
* ✅ Cover art extraction and stripping
* ✅ Comprehensive logging with timestamps
* ✅ Interactive mode for individual file editing
* ✅ Configuration file system with user preferences
* ✅ JSON metadata export capability
* ✅ User confirmation and safety features (dry-run, force, etc.)
* ✅ Verbose output with detailed operation reporting
* ✅ Auto-numbering tracks from starting value

# TODO
* Add cover art insertion from image files
* Add filename/tag conversion features (filename ↔ tags)
* Implement JSON import functionality
* Add NFO file support
* Add autocompletion features for bash/zsh
* Write proper man page
* Add batch operation templates
* Add support for more cover art formats and edge cases
