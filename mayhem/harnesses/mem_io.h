// In-memory WzMap::IOProvider used by the wzmaplib fuzz harnesses: serves the fuzz input
// as one named file of a map folder, so the library's own public loaders read it.
#pragma once
#include <wzmaplib/map.h>
#include <wzmaplib/map_io.h>
#include <wzmaplib/map_debug.h>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace fuzz {

class SilentLogger : public WzMap::LoggingProtocol {
public:
	void printLog(LogLevel, const char *, int, const char *) override {}
};

class MemStream : public WzMap::BinaryIOStream {
public:
	explicit MemStream(const std::vector<char> &d) : data_(d) {}
	optional<size_t> readBytes(void *buffer, size_t len) override {
		size_t n = std::min(len, data_.size() - pos_);
		if (n) memcpy(buffer, data_.data() + pos_, n);
		pos_ += n;
		return n;
	}
	optional<size_t> writeBytes(const void *, size_t) override { return nullopt; }
	bool endOfStream() override { return pos_ >= data_.size(); }
	bool close() override { return true; }
private:
	const std::vector<char> &data_;
	size_t pos_ = 0;
};

class MemIO : public WzMap::IOProvider {
public:
	std::map<std::string, std::vector<char>> files;  // keyed by base name

	static std::string base(const std::string &p) {
		size_t s = p.find_last_of("/\\");
		return s == std::string::npos ? p : p.substr(s + 1);
	}
	const std::vector<char> *find(const std::string &p) const {
		auto it = files.find(base(p));
		return it == files.end() ? nullptr : &it->second;
	}
	std::unique_ptr<WzMap::BinaryIOStream> openBinaryStream(const std::string &filename, WzMap::BinaryIOStream::OpenMode mode) override {
		if (mode != WzMap::BinaryIOStream::OpenMode::READ) return nullptr;
		auto f = find(filename);
		if (!f) return nullptr;
		return std::unique_ptr<WzMap::BinaryIOStream>(new MemStream(*f));
	}
	LoadFullFileResult loadFullFile(const std::string &filename, std::vector<char> &fileData, uint32_t maxFileSize, bool appendNullCharacter) override {
		auto f = find(filename);
		if (!f) return LoadFullFileResult::FAILURE_OPEN;
		if (maxFileSize && f->size() > maxFileSize) return LoadFullFileResult::FAILURE_EXCEEDS_MAXFILESIZE;
		fileData = *f;
		if (appendNullCharacter) fileData.push_back('\0');
		return LoadFullFileResult::SUCCESS;
	}
	bool writeFullFile(const std::string &, const char *, uint32_t) override { return false; }
	bool makeDirectory(const std::string &) override { return false; }
	const char *pathSeparator() const override { return "/"; }
	bool fileExists(const std::string &filePath) override { return find(filePath) != nullptr; }
	bool enumerateFiles(const std::string &, const std::function<bool(const char *)> &enumFunc) override {
		for (auto &kv : files) if (!enumFunc(kv.first.c_str())) break;
		return true;
	}
	bool enumerateFolders(const std::string &, const std::function<bool(const char *)> &) override { return true; }
};

} // namespace fuzz
