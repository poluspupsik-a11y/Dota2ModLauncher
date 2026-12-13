// catalog.hpp - the published Dota 2 mod catalog: the list that ships beside the
// exe, its preview pictures, and the one download that runs at a time.
#pragma once

#include <windows.h>
#include <d3d11.h>

#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "texture.hpp"

struct StoreEntry
{
    std::string id;
    std::string catalogCategory; // the catalog's own name, used to build the URL
    std::string categoryId;      // the shorter id the window filters by
    std::string title;
    std::string file;
    std::string preview;
    Texture thumbnail;
    bool thumbnailTried = false;
    int state = 0; // 0 available, 1 downloading, 2 in the library, 3 failed
    int progress = 0;
    std::string message;
};

class Store
{
public:
    ~Store();

    // Reads catalog/catalog.txt, which ships next to the exe. Returns false when the
    // file is missing or empty: the store then explains itself instead of crashing.
    bool Load(const std::filesystem::path& exeDir);
    void LoadThumbnails(ID3D11Device* device, int budget);

    std::vector<StoreEntry>& Entries() { return entries_; }
    const std::filesystem::path& Folder() const { return folder_; }

    bool Busy() const { return busy_.load(); }
    int Progress() const { return progress_.load(); }
    std::size_t Current() const { return current_; }

    // Downloads, unpacks and files one catalog mod into the mods folder on a worker
    // thread. False when a download is already running.
    bool Start(std::size_t index, const std::filesystem::path& modsFolder);

    // Called every frame. Returns the title of a mod that just landed in the mods
    // folder, and sets failed when that download did not make it.
    std::string Poll(bool& failed);

    void Shutdown();

    // Marks the entries whose titles are already in the library.
    void MarkInstalled(const std::vector<std::string>& titles);

private:
    void Run(std::size_t index, std::filesystem::path modsFolder, StoreEntry job);
    void ParseCatalogLine(const std::string& line);

    std::vector<StoreEntry> entries_;
    std::filesystem::path folder_;
    std::thread worker_;
    std::atomic<bool> busy_{false};
    std::atomic<bool> cancel_{false};
    std::atomic<int> progress_{0};
    std::atomic<int> result_{0}; // 0 running, 1 done, 2 failed
    std::mutex mutex_;
    std::string message_;
    std::string finished_;
    std::size_t current_ = 0;
};
