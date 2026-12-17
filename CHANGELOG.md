# Changelog

All notable changes to this project should be documented in this file.

## [Unreleased]
- Added interactive-mode fixes: presets and autonumber support
- Queue saves and prompt once at end in interactive mode
- Documentation: INTERACTIVE.md and manpage
- Added packaging templates and CI bootstrapping
- Implemented `--add-cover` (MP3/MP4/FLAC/WAV/AIFF) and `--import-json`
- Added WAV and AIFF file type resolution; unsupported files no longer abort the batch
- Fixed cover stripping and tag edits fighting over separate saves
- Fixed interactive mode hanging on stdin EOF and honoring `--dry-run`
- Fixed config parsing crash on empty values; `--create-config` no longer overwrites existing config
- Fixed JSON export escaping and write error detection; UTF-8 tag values are now handled correctly
- Split modules into headers/sources and single-sourced version from CMake
- Expanded tests with runtime-generated fixtures and real assertions

## [0.1.0] - 2026-03-09
- Initial public feature set: tag editing, cover art extraction, JSON export, interactive mode, autonumbering
