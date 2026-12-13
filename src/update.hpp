// update.hpp - self-update: check a small manifest over HTTPS, offer the new
// version, download it to a temp file and swap it in on exit.
#pragma once

#include <windows.h>

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace updater
{
// Bump this when building a release. The manifest is compared against it.
constexpr const char* kVersion = "1.3.0";

// Override with the DOTA2_LAUNCHER_UPDATE_URL environment variable when
// publishing your own build, or pass --update-url=<url> to the exe.
constexpr const char* kDefaultManifestUrl =
    "https://raw.githubusercontent.com/poluspupsik-a11y/Dota2ModLauncher/main/update.txt";

enum class Event
{
    None,
    Available,
    Downloaded,
    Error,
};

class Updater
{
public:
    ~Updater();

    void SetManifestUrl(const std::string& url) { manifestUrl_ = url; }

    // Starts a background check. Safe to call repeatedly while idle.
    void Check();

    // Downloads the announced build. Called after the user accepts.
    void Download();

    // Drains worker results. Returns Available once when a newer version is
    // found, Downloaded once the replacement file is ready, Error on failures.
    Event Poll();

    int Progress() const { return progress_.load(); }
    const std::string& AvailableVersion() const { return availableVersion_; }
    const std::string& ErrorMessage() const { return message_; }

    // Writes a tiny script that replaces the running exe after this process
    // exits, then starts the new build. Returns false if it could not be staged.
    bool Apply(const std::filesystem::path& exePath, DWORD processId);

    void Shutdown();

private:
    void RunCheck();
    void RunDownload();

    std::string manifestUrl_ = kDefaultManifestUrl;
    std::string downloadUrl_;
    std::string availableVersion_;
    std::string message_;
    std::atomic<int> progress_{0};
    std::atomic<int> result_{0}; // 0 none, 1 available, 2 downloaded, 3 error
    std::atomic<bool> busy_{false};
    std::atomic<bool> cancel_{false};
    std::thread worker_;
    std::mutex mutex_;
};
} // namespace updater
