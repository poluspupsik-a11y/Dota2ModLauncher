// update.cpp - HTTPS manifest check and the swap-on-exit installer.
#include "update.hpp"

#include <winhttp.h>

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace
{
namespace fs = std::filesystem;

std::vector<int> ParseVersion(const std::string& text)
{
    std::vector<int> parts;
    std::stringstream stream(text);
    std::string part;
    while (std::getline(stream, part, '.'))
    {
        parts.push_back(std::atoi(part.c_str()));
        if (parts.size() == 4) break;
    }
    while (parts.size() < 3) parts.push_back(0);
    return parts;
}

bool IsNewer(const std::string& candidate, const std::string& current)
{
    const std::vector<int> a = ParseVersion(candidate);
    const std::vector<int> b = ParseVersion(current);
    for (std::size_t i = 0; i < 3; ++i)
        if (a[i] != b[i]) return a[i] > b[i];
    return false;
}

bool HttpGet(const std::string& url, std::vector<unsigned char>& out, std::string& error)
{
    URL_COMPONENTSW parts{};
    parts.dwStructSize = sizeof(parts);
    wchar_t scheme[32]{};
    wchar_t host[256]{};
    wchar_t path[2048]{};
    parts.lpszScheme = scheme;
    parts.dwSchemeLength = 32;
    parts.lpszHostName = host;
    parts.dwHostNameLength = 256;
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = 2048;
    std::wstring wide(url.begin(), url.end());
    if (!WinHttpCrackUrl(wide.c_str(), 0, 0, &parts))
    {
        error = "Invalid update URL";
        return false;
    }

    HINTERNET session = WinHttpOpen(L"Dota2ModLauncher-Updater/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (session == nullptr)
    {
        error = "Could not open HTTP session";
        return false;
    }
    WinHttpSetTimeouts(session, 5000, 5000, 15000, 60000);

    HINTERNET connection = WinHttpConnect(session, host, parts.nPort, 0);
    if (connection == nullptr)
    {
        error = "Could not reach update host";
        WinHttpCloseHandle(session);
        return false;
    }

    const DWORD flags = parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET request = WinHttpOpenRequest(connection, L"GET", path, nullptr, WINHTTP_NO_REFERER,
                                           WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (request != nullptr)
    {
        // GitHub and most CDNs answer with a redirect; follow it the same way the
        // catalog downloader does, and accept a compressed body.
        DWORD redirect = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
        WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &redirect, sizeof(redirect));
        DWORD decompress = WINHTTP_DECOMPRESSION_FLAG_ALL;
        WinHttpSetOption(request, WINHTTP_OPTION_DECOMPRESSION, &decompress, sizeof(decompress));
    }
    if (request == nullptr || !WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, nullptr, 0, 0, 0) ||
        !WinHttpReceiveResponse(request, nullptr))
    {
        error = "Update request failed";
        if (request != nullptr) WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        return false;
    }

    DWORD status = 0;
    DWORD statusSize = sizeof(status);
    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &statusSize, WINHTTP_NO_HEADER_INDEX);
    if (status != 200)
    {
        error = "Update server returned " + std::to_string(status);
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connection);
        WinHttpCloseHandle(session);
        return false;
    }

    out.clear();
    DWORD available = 0;
    do
    {
        available = 0;
        if (!WinHttpQueryDataAvailable(request, &available)) break;
        if (available == 0) break;
        std::vector<unsigned char> chunk(available);
        DWORD read = 0;
        if (!WinHttpReadData(request, chunk.data(), available, &read) || read == 0) break;
        out.insert(out.end(), chunk.begin(), chunk.begin() + read);
    } while (available > 0);

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connection);
    WinHttpCloseHandle(session);
    if (out.empty())
    {
        error = "Update response was empty";
        return false;
    }
    return true;
}

fs::path TempExecutable()
{
    return fs::temp_directory_path() / L"Dota2ModLauncher-Update.exe";
}

// A downloaded update must be a real Windows program before it can replace the
// launcher: a captive portal or an error page can answer 200 with HTML, and that
// must never be copied over the exe.
bool LooksLikeExecutable(const std::vector<unsigned char>& bytes)
{
    if (bytes.size() < 64 * 1024) return false;
    if (bytes[0] != 'M' || bytes[1] != 'Z') return false;
    const std::size_t header = static_cast<std::size_t>(bytes[0x3C]) | (static_cast<std::size_t>(bytes[0x3D]) << 8) |
                               (static_cast<std::size_t>(bytes[0x3E]) << 16) |
                               (static_cast<std::size_t>(bytes[0x3F]) << 24);
    if (header + 4 > bytes.size()) return false;
    return bytes[header] == 'P' && bytes[header + 1] == 'E' && bytes[header + 2] == 0 && bytes[header + 3] == 0;
}
} // namespace

updater::Updater::~Updater()
{
    Shutdown();
}

void updater::Updater::Shutdown()
{
    cancel_.store(true);
    if (worker_.joinable()) worker_.join();
}

void updater::Updater::Check()
{
    if (busy_.load()) return;
    busy_.store(true);
    result_.store(0);
    progress_.store(0);
    worker_ = std::thread([this] { RunCheck(); });
}

void updater::Updater::RunCheck()
{
    std::vector<unsigned char> bytes;
    std::string error;
    const bool ok = HttpGet(manifestUrl_, bytes, error);
    if (cancel_.load())
    {
        busy_.store(false);
        return;
    }
    if (!ok)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = error;
        result_.store(3);
        busy_.store(false);
        return;
    }

    const std::string text(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    std::string version;
    std::string download;
    std::stringstream stream(text);
    std::string line;
    while (std::getline(stream, line))
    {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::size_t separator = line.find('|');
        if (separator == std::string::npos) continue;
        const std::string key = line.substr(0, separator);
        const std::string value = line.substr(separator + 1);
        if (key == "version") version = value;
        else if (key == "url") download = value;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    if (version.empty() || download.empty())
    {
        message_ = "Update manifest is malformed";
        result_.store(3);
    }
    else if (!IsNewer(version, kVersion))
    {
        result_.store(0);
    }
    else
    {
        availableVersion_ = version;
        downloadUrl_ = download;
        result_.store(1);
    }
    busy_.store(false);
}

void updater::Updater::Download()
{
    if (busy_.load() || downloadUrl_.empty()) return;
    busy_.store(true);
    result_.store(0);
    progress_.store(0);
    worker_ = std::thread([this] { RunDownload(); });
}

void updater::Updater::RunDownload()
{
    std::vector<unsigned char> bytes;
    std::string error;
    const bool ok = HttpGet(downloadUrl_, bytes, error);
    progress_.store(100);
    if (!ok || bytes.empty())
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = error;
        result_.store(3);
        busy_.store(false);
        return;
    }
    if (!LooksLikeExecutable(bytes))
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = "The update is not a valid executable";
        result_.store(3);
        busy_.store(false);
        return;
    }

    const fs::path target = TempExecutable();
    {
        std::ofstream output(target, std::ios::binary | std::ios::trunc);
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    }
    std::error_code fileError;
    if (!fs::is_regular_file(target, fileError))
    {
        std::lock_guard<std::mutex> lock(mutex_);
        message_ = "Could not save the update";
        result_.store(3);
        busy_.store(false);
        return;
    }

    std::lock_guard<std::mutex> lock(mutex_);
    result_.store(2);
    busy_.store(false);
}

updater::Event updater::Updater::Poll()
{
    const int result = result_.exchange(0);
    if (result == 0) return Event::None;
    if (worker_.joinable()) worker_.join();
    if (result == 1) return Event::Available;
    if (result == 2) return Event::Downloaded;
    return Event::Error;
}

bool updater::Updater::Apply(const fs::path& exePath, DWORD processId)
{
    const fs::path source = TempExecutable();
    if (!fs::is_regular_file(source)) return false;

    // A running image cannot be overwritten, but it can be renamed: Windows keeps
    // the executable mapped from the old name. Stage the new build next to it, move
    // the live exe aside, then move the new one into place. Every step is a rename
    // on the same volume, so a failure leaves a working launcher behind.
    std::error_code error;
    const fs::path staged = exePath.parent_path() / (exePath.filename().wstring() + L".new");
    const fs::path previous = exePath.parent_path() / (exePath.filename().wstring() + L".old");
    fs::remove(staged, error);
    fs::remove(previous, error);
    fs::copy_file(source, staged, fs::copy_options::overwrite_existing, error);
    if (error) return false;

    fs::rename(exePath, previous, error);
    if (error)
    {
        fs::remove(staged, error);
        return false;
    }
    fs::rename(staged, exePath, error);
    if (error)
    {
        std::error_code ignored;
        fs::rename(previous, exePath, ignored);
        return false;
    }

    fs::remove(source, error);

    // The replacement starts with --wait-pid so it never opens a second window
    // while this process is still saving settings and closing its handles.
    std::wstring command =
        L"\"" + exePath.wstring() + L"\" --wait-pid=" + std::to_wstring(static_cast<unsigned long>(processId));
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, exePath.parent_path().c_str(),
                        &startup, &process))
        return false;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return true;
}
