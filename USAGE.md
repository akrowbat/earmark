# Earmark Usage Guide

Earmark is a powerful command-line audio metadata editor with support for cover art, JSON import/export, interactive editing, and configuration management.

## Basic Usage

### Setting Tags

```bash
# Set single tag for multiple files
earmark --artist "Led Zeppelin" *.mp3
earmark --genre "Rock" --album "IV" *.flac

# Use short options
earmark -a "The Beatles" -l "Abbey Road" *.wav

# Auto-number tracks starting from 1
earmark --autonumber 1 track*.mp3

# Combine operations
earmark -ga "Pink Floyd" "Progressive Rock" --year 1973 *.ogg
```

### Viewing Metadata

```bash
# Print metadata after operations
earmark -p *.mp3

# Print verbose metadata (shows all properties and audio info)
earmark -pv *.flac

# Just view metadata without changes
earmark --print *.wav
```

## Cover Art Operations

### Extracting Cover Art

```bash
# Extract to default directory (./covers)
earmark --extract-cover ./album-art *.mp3

# Extract and view metadata
earmark --extract-cover ./covers --print *.flac
```

### Managing Cover Art

```bash
# Strip cover art from files
earmark --strip-cover *.mp3

# Strip all metadata including covers
earmark --strip --strip-cover *.ogg
```

## JSON Import/Export

### Exporting Metadata

```bash
# Export all metadata to JSON
earmark --export-json metadata.json *.mp3

# Export with verbose information
earmark --export-json album.json --verbose *.flac
```

### Example JSON Format

The exported JSON looks like this:

```json
{
  "song1.mp3": {
    "title": "Stairway to Heaven",
    "artist": "Led Zeppelin",
    "album": "Led Zeppelin IV",
    "genre": "Rock",
    "year": "1971",
    "track": "8"
  },
  "song2.mp3": {
    "title": "Black Dog",
    "artist": "Led Zeppelin",
    "album": "Led Zeppelin IV",
    "genre": "Rock", 
    "year": "1971",
    "track": "1"
  }
}
```

## Interactive Mode

For detailed, per-file editing:

```bash
earmark --interactive *.mp3
```

Interactive mode allows you to:
- See current metadata for each file
- Edit fields individually
- Skip files with 'n'
- Quit anytime with 'q'  
- Confirm changes before saving

Example session:
```
=== Interactive Mode ===
File 1 of 3: song.mp3

Current tags:
Title:  Unknown Song
Artist: Unknown Artist
Album:  
Genre:  
Year:   0
Track:  0

Enter new values (or press Enter to keep current):

Title [Unknown Song]: Bohemian Rhapsody
Artist [Unknown Artist]: Queen
Album []: A Night at the Opera
Genre []: Rock
Year [0]: 1975  
Track [0]: 11

Save changes to this file? (y/N): y
Changes saved successfully!
```

## Safety Features

### Dry Run Mode

Test operations without making changes:

```bash
earmark --dry-run --artist "Test Artist" *.mp3
earmark --dry-run --strip-cover *.flac
```

### Confirmation Prompts

By default, earmark asks before making changes:

```
About to modify metadata for 15 file(s):
  - song1.mp3
  - song2.mp3
  - ...
Continue? (y/N):
```

Skip prompts with `--force`:

```bash
earmark --force --genre "Electronic" *.wav
```

## Logging and Verbosity

### Verbose Output

See detailed information about operations:

```bash
earmark --verbose --artist "Radiohead" *.mp3
```

### Logging to File

Keep a record of all operations:

```bash
earmark --log operations.log --album "OK Computer" *.ogg
```

Log entries include timestamps and operation details:
```
[2024-02-15 10:30:15] [INFO] Starting earmark operation on 12 files
[2024-02-15 10:30:15] [INFO] Processing: paranoid.ogg
[2024-02-15 10:30:15] [INFO] Saved changes to: paranoid.ogg
```

## Configuration Management

### View Current Config

```bash
earmark --config
```

### Create Configuration File

```bash
earmark --create-config
```

This creates `~/.config/earmark/config.conf` with settings like:

```ini
# Earmark Configuration File

# Default directory for extracted cover art
default_cover_dir = "./covers"

# Ask for confirmation before modifying files  
confirm_operations = "true"

# Enable verbose output by default
verbose_output = "false"

# Enable logging by default
log_operations = "false"

# Default log file location
default_log_file = "/home/user/.config/earmark/earmark.log"

# Create backups before modifying files
auto_backup = "false"

# Directory for backup files
backup_dir = "./backups"
```

Edit this file to customize earmark's default behavior.

## Advanced Examples

### Complete Album Processing

```bash
# Extract covers, set metadata, auto-number, and verify
earmark --extract-cover ./album-covers \
        --artist "Pink Floyd" \
        --album "The Dark Side of the Moon" \
        --genre "Progressive Rock" \
        --year 1973 \
        --autonumber 1 \
        --print \
        --verbose \
        --log album-processing.log \
        *.flac
```

### Cleaning Up Files

```bash
# Remove all metadata and covers
earmark --strip --strip-cover --force *.mp3
```

### Batch Export and Organize

```bash
# Export metadata for backup
earmark --export-json backup-$(date +%Y%m%d).json music/*.mp3

# Extract all cover art for organization
earmark --extract-cover ./all-covers music/*/*.flac
```

### Interactive Cleanup

```bash
# Review and fix problematic files interactively
earmark --interactive --verbose problematic-files/*.ogg
```

## File Type Support

Earmark supports all major audio formats through TagLib:

- **MP3** (.mp3) - Full support including cover art
- **FLAC** (.flac) - Full support with picture blocks  
- **MP4/M4A** (.mp4, .m4a) - Full support
- **Ogg Vorbis** (.ogg) - Full support
- **Ogg Opus** (.opus) - Full support
- **WMA** (.wma) - Basic tag support
- **APE** (.ape) - Full support
- **MPC** (.mpc) - Full support
- **WavPack** (.wv) - Full support
- **TrueAudio** (.tta) - Full support
- And many more module formats

## Tips and Best Practices

1. **Always test first**: Use `--dry-run` on new operations
2. **Keep backups**: Use `--export-json` to backup metadata before major changes
3. **Use confirmation**: Don't use `--force` unless you're certain
4. **Enable logging**: Use `--log` for important batch operations
5. **Interactive for precision**: Use `-i` when files need individual attention
6. **Verbose for debugging**: Add `-v` when troubleshooting issues

## Troubleshooting

### File Not Supported
```
ERROR: Unknown MIME type: application/octet-stream
File: mystery.file
```
- The file type isn't recognized by libmagic
- Check if the file extension matches the actual format
- Some formats may need additional detection code

### Cannot Save Changes
```
ERROR: Failed to save metadata for: readonly.mp3
```
- Check file permissions
- Ensure the file isn't in use by another application
- Verify disk space is available

### Memory Issues with Large Collections
- Process files in smaller batches
- Use `--export-json` instead of `--print` for large collections
- Consider using `find` with `-exec` for very large operations

## Getting Help

- Use `earmark --help` for quick reference
- Check the GitHub repository for updates and bug reports
- Use `--verbose` and `--log` to diagnose issues
- Test with `--dry-run` before reporting problems