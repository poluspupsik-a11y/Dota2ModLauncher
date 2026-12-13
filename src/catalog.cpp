// catalog.cpp - one WinHTTP download, one tar unpack, one copy into mods/, all on a
// worker thread so the window keeps animating while a 40 MB archive arrives.
#include "catalog.hpp"
#include "embedded_previews.hpp"
#include "embedded_resources.hpp"

#include "i18n.hpp"
#include "theme.hpp"

#include <winhttp.h>

#include <algorithm>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>

namespace
{
constexpr wchar_t kRawBase[] = L"https://raw.githubusercontent.com/h6rd/Dota2PornFxWeb/main/assets/files/";
constexpr wchar_t kCdnBase[] = L"https://cdn.dota2modmanager.com/assets/files/";
// Nothing in the catalog is close to this; the cap only exists so a bad server or a
// rewritten URL cannot fill the disk while the launcher waits.
constexpr std::uint64_t kMaxArchiveBytes = 512ull * 1024ull * 1024ull;

std::wstring QuoteSegment(const std::string& text)
{
    static const char* hex = "0123456789ABCDEF";
    std::wstring out;
    for (unsigned char c : text)
    {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
            c == '_' || c == '.' || c == '~')
        {
            out.push_back(static_cast<wchar_t>(c));
        }
        else
        {
            out.push_back(L'%');
            out.push_back(static_cast<wchar_t>(hex[c >> 4]));
            out.push_back(static_cast<wchar_t>(hex[c & 0x0F]));
        }
    }
    return out;
}

std::wstring BuildUrl(const wchar_t* base, const std::string& category, const std::string& file)
{
    return std::wstring(base) + QuoteSegment(category) + L"/" + QuoteSegment(file);
}

// Saves one URL to disk. Returns false and leaves the partial file removed on failure.
bool Download(const std::wstring& url, const std::filesystem::path& destination, std::atomic<int>& progress,
              std::atomic<bool>& cancel)
{
    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    parts.dwSchemeLength = static_cast<DWORD>(-1);
    parts.dwHostNameLength = static_cast<DWORD>(-1);
    parts.dwUrlPathLength = static_cast<DWORD>(-1);
    parts.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.size()), 0, &parts))
        return false;

    const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
    std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
    if (parts.dwExtraInfoLength > 0)
        path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);

    HINTERNET session = WinHttpOpen(L"Dota2ModLauncher/1.0", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == nullptr)
        session = WinHttpOpen(L"Dota2ModLauncher/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                              WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == nullptr)
        return false;

    WinHttpSetTimeouts(session, 15000, 15000, 30000, 60000);

    const bool secure = parts.nScheme == INTERNET_SCHEME_HTTPS;
    HINTERNET connect = WinHttpConnect(session, host.c_str(), parts.nPort, 0);
    if (connect == nullptr)
    {
        WinHttpCloseHandle(session);
        return false;
    }

    HINTERNET request = WinHttpOpenRequest(connect, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, secure ? WINHTTP_FLAG_SECURE : 0);
    if (request == nullptr)
    {
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &policy, sizeof(policy));
    DWORD decompress = WINHTTP_DECOMPRESSION_FLAG_ALL;
    WinHttpSetOption(request, WINHTTP_OPTION_DECOMPRESSION, &decompress, sizeof(decompress));

    bool ok = WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) != FALSE;
    if (ok)
        ok = WinHttpReceiveResponse(request, nullptr) != FALSE;

    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    if (ok)
        ok = WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                                 WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, WINHTTP_NO_HEADER_INDEX) != FALSE;
    if (!ok || status != 200)
    {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    std::uint64_t total = 0;
    wchar_t lengthText[32]{};
    DWORD lengthSize = sizeof(lengthText);
    DWORD lengthIndex = 0;
    if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CONTENT_LENGTH, WINHTTP_HEADER_NAME_BY_INDEX, lengthText,
                            &lengthSize, &lengthIndex))
        total = _wcstoui64(lengthText, nullptr, 10);
    if (total > kMaxArchiveBytes)
    {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    std::ofstream output(destination, std::ios::binary | std::ios::trunc);
    if (!output)
    {
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
        return false;
    }

    std::uint64_t received = 0;
    char buffer[65536];
    bool complete = true;
    while (!cancel.load())
    {
        DWORD read = 0;
        if (!WinHttpReadData(request, buffer, sizeof(buffer), &read))
        {
            complete = false;
            break;
        }
        if (read == 0)
            break;
        output.write(buffer, read);
        received += read;
        if (received > kMaxArchiveBytes)
        {
            complete = false;
            break;
        }
        if (total > 0)
            progress.store(static_cast<int>(std::min<std::uint64_t>(99, received * 100 / total)));
    }
    output.close();

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);

    if (!complete || cancel.load())
    {
        std::error_code error;
        std::filesystem::remove(destination, error);
        return false;
    }
    if (total > 0 && received < total)
    {
        std::error_code error;
        std::filesystem::remove(destination, error);
        return false;
    }
    progress.store(100);
    return true;
}

// bsdtar has shipped in Windows since 10 1803 and reads zips; using it keeps the
// launcher free of a second unzip library.
bool Extract(const std::filesystem::path& archive, const std::filesystem::path& folder)
{
    std::error_code error;
    std::filesystem::remove_all(folder, error);
    std::filesystem::create_directories(folder, error);

    std::wstring command = L"\"C:\\Windows\\System32\\tar.exe\" -xf \"" + archive.wstring() + L"\" -C \"" +
                            folder.wstring() + L"\"";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESHOWWINDOW;
    startup.wShowWindow = SW_HIDE;
    PROCESS_INFORMATION process{};
    std::wstring mutableCommand = command;
    if (!CreateProcessW(nullptr, mutableCommand.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr,
                        &startup, &process))
        return false;
    const DWORD wait = WaitForSingleObject(process.hProcess, 180000);
    if (wait != WAIT_OBJECT_0)
        TerminateProcess(process.hProcess, 1);
    DWORD code = 1;
    GetExitCodeProcess(process.hProcess, &code);
    CloseHandle(process.hProcess);
    CloseHandle(process.hThread);
    return wait == WAIT_OBJECT_0 && code == 0;
}

std::string SafeFileName(const std::string& title)
{
    std::string safe = title;
    for (char& c : safe)
    {
        if (c == '<' || c == '>' || c == ':' || c == '"' || c == '/' || c == '\\' || c == '|' || c == '?' || c == '*')
            c = ' ';
    }
    safe.erase(std::unique(safe.begin(), safe.end(), [](char a, char b) { return a == ' ' && b == ' '; }), safe.end());
    while (!safe.empty() && safe.back() == ' ')
        safe.pop_back();
    while (!safe.empty() && safe.front() == ' ')
        safe.erase(safe.begin());
    if (safe.size() > 70)
        safe.resize(70);
    if (safe.empty())
        safe = "catalog mod";
    return safe;
}

// A single exe has no catalog\previews folder: decode the embedded picture into a
// temp folder so the store still shows thumbnails.
std::filesystem::path StorePreviewPath(const std::filesystem::path& folder, const std::string& preview)
{
    namespace fs = std::filesystem;
    std::error_code error;
    const fs::path source = folder / L"previews" / ui::ToWide(preview);
    if (fs::is_regular_file(source, error))
        return source;

    std::vector<unsigned char> bytes;
    if (!GetEmbeddedStorePreview(preview, bytes))
        return {};

    const fs::path cache = fs::temp_directory_path() / L"Dota2ModLauncher-previews" / L"catalog";
    fs::create_directories(cache, error);
    const fs::path target = cache / ui::ToWide(preview);
    std::ofstream output(target, std::ios::binary | std::ios::trunc);
    if (output)
    {
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        output.close();
        if (!output.fail())
            return target;
    }
    return {};
}
} // namespace

Store::~Store()
{
    Shutdown();
}

bool Store::Load(const std::filesystem::path& exeDir)
{
    folder_ = exeDir / L"catalog";
    std::ifstream input(folder_ / L"catalog.txt");
    if (input)
    {
        std::string line;
        while (std::getline(input, line))
            ParseCatalogLine(line);
    }
    else
    {
        // No catalog next to the exe: use the one embedded in the build.
        std::istringstream input(kEmbeddedCatalogTxt);
        std::string line;
        while (std::getline(input, line))
            ParseCatalogLine(line);
    }
    return !entries_.empty();
}

void Store::ParseCatalogLine(const std::string& line)
{
    if (line.empty())
        return;
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, '|'))
        fields.push_back(field);
    if (fields.size() < 5)
        return;
    StoreEntry entry;
    entry.id = fields[0];
    entry.catalogCategory = fields[1];
    entry.categoryId = ui::CategoryFromCatalog(fields[1]);
    entry.title = fields[2];
    entry.file = fields[3];
    entry.preview = fields[4];
    entries_.push_back(std::move(entry));
}

void Store::LoadThumbnails(ID3D11Device* device, int budget)
{
    if (device == nullptr)
        return;
    for (StoreEntry& entry : entries_)
    {
        if (budget <= 0)
            break;
        if (entry.thumbnailTried)
            continue;
        entry.thumbnailTried = true;
        --budget;
        const std::filesystem::path preview = StorePreviewPath(folder_, entry.preview);
        entry.thumbnail = LoadTexture(device, preview.wstring());
    }
}

void Store::MarkInstalled(const std::vector<std::string>& titles)
{
    std::set<std::string> known(titles.begin(), titles.end());
    for (StoreEntry& entry : entries_)
    {
        if (entry.state == 1 || entry.state == 3)
            continue;
        // Both directions: a mod removed from the library is downloadable again.
        entry.state = known.count(entry.title) != 0 ? 2 : 0;
    }
}

bool Store::Start(std::size_t index, const std::filesystem::path& modsFolder)
{
    if (busy_.load() || index >= entries_.size())
        return false;
    if (worker_.joinable())
        worker_.join();

    busy_.store(true);
    cancel_.store(false);
    progress_.store(0);
    result_.store(0);
    current_ = index;
    entries_[index].state = 1;
    entries_[index].progress = 0;
    entries_[index].message.clear();

    StoreEntry job = entries_[index];
    const std::filesystem::path mods = modsFolder;
    worker_ = std::thread([this, index, mods, job]() { Run(index, mods, job); });
    return true;
}

void Store::Run(std::size_t index, std::filesystem::path modsFolder, StoreEntry job)
{
    std::error_code error;
    const std::filesystem::path cache = folder_ / L"cache";
    std::filesystem::create_directories(cache, error);
    std::filesystem::create_directories(modsFolder, error);

    const std::filesystem::path archive = cache / (job.id + ".zip");
    const std::filesystem::path unpack = cache / job.id;

    std::wstring url = BuildUrl(kRawBase, job.catalogCategory, job.file);
    bool downloaded = Download(url, archive, progress_, cancel_);
    if (!downloaded && !cancel_.load())
    {
        url = BuildUrl(kCdnBase, job.catalogCategory, job.file);
        downloaded = Download(url, archive, progress_, cancel_);
    }

    if (!downloaded)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = ui::Format("%s (%s)", Tr("Download failed"), job.file.c_str());
        result_.store(2);
        busy_.store(false);
        return;
    }

    progress_.store(100);

    if (!Extract(archive, unpack))
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = std::string(Tr("Download failed")) + ": " + Tr("The archive could not be unpacked.");
        result_.store(2);
        busy_.store(false);
        return;
    }

    std::filesystem::path vpk;
    int found = 0;
    for (const std::filesystem::directory_entry& item :
         std::filesystem::recursive_directory_iterator(unpack, std::filesystem::directory_options::skip_permission_denied, error))
    {
        if (error)
            break;
        if (!item.is_regular_file())
            continue;
        if (item.path().extension() != L".vpk")
            continue;
        const std::string name = ui::Lowercase(item.path().filename().string());
        if (name.size() > 8 && name.compare(name.size() - 8, 8, "_dir.vpk") == 0)
        {
            vpk = item.path();
            ++found;
        }
    }

    if (found != 1)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = std::string(Tr("Download failed")) + ": " + Tr("The archive does not hold one installable .vpk.");
        result_.store(2);
        busy_.store(false);
        return;
    }

    const std::string safe = SafeFileName(job.title);
    const std::filesystem::path target = modsFolder / (safe + ".vpk");
    std::filesystem::copy_file(vpk, target, std::filesystem::copy_options::overwrite_existing, error);
    if (error)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = std::string(Tr("Download failed")) + ": " + error.message();
        result_.store(2);
        busy_.store(false);
        return;
    }

    const std::filesystem::path previewSource = StorePreviewPath(folder_, job.preview);
    if (std::filesystem::is_regular_file(previewSource, error))
        std::filesystem::copy_file(previewSource, modsFolder / (safe + ".jpg"),
                                   std::filesystem::copy_options::overwrite_existing, error);

    std::ofstream meta(modsFolder / (safe + ".meta"), std::ios::trunc);
    meta << job.categoryId << '\n';
    meta.close();

    std::filesystem::remove(archive, error);
    std::filesystem::remove_all(unpack, error);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        finished_ = safe;
    }
    result_.store(1);
    busy_.store(false);
}

std::string Store::Poll(bool& failed)
{
    failed = false;
    const int result = result_.exchange(0);
    if (result == 0)
        return {};
    if (worker_.joinable())
        worker_.join();

    std::lock_guard<std::mutex> lock(mutex_);
    if (result == 2)
    {
        failed = true;
        return message_;
    }
    return finished_;
}

void Store::Shutdown()
{
    cancel_.store(true);
    if (worker_.joinable())
        worker_.join();
}
