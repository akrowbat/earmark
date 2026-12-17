#pragma once

#include <string>

#include <taglib/fileref.h>

enum class MimeType
{
	AIFF,
	APE,
	ASF,
	DSDIFF,
	DSF,
	FLAC,
	IT,
	MOD,
	M4A,
	MP4,
	MP4_VIDEO,
	MPC,
	MPEG,
	OCTET,
	OGG,
	OGG_FLAC,
	OGG_OPUS,
	OGG_SPEEX,
	OGG_VORBIS,
	// RIFF,
	S3M,
	SHORTEN,
	TrueAudio,
	WAV,
	WAVPACK,
	WMA,
	XM,
	UNKNOWN,
	// Ignore types
	Directory,
	Image,
	PlainText,
};

MimeType mime_from_string(const std::string& mime);
std::string detect_mime(const char* fileName);
MimeType detect_ogg_codec(const char* fileName);
MimeType detect_octet_codec(const char* fileName);

class MimeResolver : public TagLib::FileRef::FileTypeResolver
{
	public:
		TagLib::File* createFile(const char* fileName,
									 bool readAudioProperties,
									 TagLib::AudioProperties::ReadStyle style) const override;
};
