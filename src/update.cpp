#include "update.h"
#include "core.h"
#include <bcrypt.h>
#include <winhttp.h>
#include <algorithm>
#include <vector>

namespace snooze {
namespace {

struct Internet {
    HINTERNET value = nullptr;
    explicit Internet(HINTERNET handle = nullptr) : value(handle) {}
    ~Internet() {
        if (value)
            WinHttpCloseHandle(value);
    }
    Internet(const Internet&) = delete;
    Internet& operator=(const Internet&) = delete;
};

// Only GitHub hosts may serve an update. A redirected response is re-checked, so a tampered
// redirect cannot point the app at another server.
bool allowed_host(const std::wstring& host) {
    for (const wchar_t* allowed : {L"github.com", L"api.github.com",
                                   L"objects.githubusercontent.com",
                                   L"release-assets.githubusercontent.com"})
        if (equal(host, allowed))
            return true;
    return false;
}

std::wstring host_of(const std::wstring& url) {
    auto rest = url.rfind(L"https://", 0) == 0 ? url.substr(8) : std::wstring();
    auto slash = rest.find(L'/');
    return slash == std::wstring::npos ? rest : rest.substr(0, slash);
}

// One HTTPS GET with WinHTTP at TLS 1.2 or newer. The body is small (release metadata, installer).
std::string https_get(const std::wstring& url, std::wstring& problem) {
    auto rest = url.rfind(L"https://", 0) == 0 ? url.substr(8) : std::wstring();
    if (rest.empty()) {
        problem = say(L"Địa chỉ cập nhật phải là URL HTTPS.",
                       L"The update address must be an HTTPS URL.");
        return {};
    }
    auto slash = rest.find(L'/');
    auto host = slash == std::wstring::npos ? rest : rest.substr(0, slash);
    auto path = slash == std::wstring::npos ? std::wstring(L"/") : rest.substr(slash);
    if (!allowed_host(host)) {
        problem = say(L"Địa chỉ cập nhật không phải máy chủ GitHub.",
                       L"The update address is not a GitHub host.");
        return {};
    }
    Internet session(WinHttpOpen(L"ZaloSnooze", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                 WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session.value) {
        problem = say(L"Không mở được kết nối tới GitHub.", L"Cannot open a connection to GitHub.");
        return {};
    }
    DWORD protocols = WINHTTP_FLAG_SECURE_PROTOCOL_TLS1_2;
    if (!WinHttpSetOption(session.value, WINHTTP_OPTION_SECURE_PROTOCOLS, &protocols,
                          sizeof(protocols))) {
        problem = say(L"Không khóa được TLS 1.2 trở lên.", L"Cannot enforce TLS 1.2 or newer.");
        return {};
    }
    WinHttpSetTimeouts(session.value, 4000, 4000, 8000, 8000);
    Internet connection(WinHttpConnect(session.value, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection.value) {
        problem = say(L"Không kết nối được tới GitHub.", L"Cannot connect to GitHub.");
        return {};
    }
    Internet request(WinHttpOpenRequest(connection.value, L"GET", path.c_str(), nullptr,
                                       WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                       WINHTTP_FLAG_SECURE));
    if (!request.value) {
        problem = say(L"Không tạo được yêu cầu tới GitHub.", L"Cannot open the GitHub request.");
        return {};
    }
    DWORD policy = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    if (!WinHttpSetOption(request.value, WINHTTP_OPTION_REDIRECT_POLICY, &policy,
                          sizeof(policy))) {
        problem = say(L"Không khóa được chính sách chuyển hướng an toàn.",
                      L"Cannot enforce the safe redirect policy.");
        return {};
    }
    WinHttpAddRequestHeaders(request.value,
                            L"User-Agent: ZaloSnooze\r\nAccept: application/vnd.github+json\r\n",
                            static_cast<DWORD>(-1), WINHTTP_ADDREQ_FLAG_ADD);
    if (!WinHttpSendRequest(request.value, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA,
                            0, 0, 0) ||
        !WinHttpReceiveResponse(request.value, nullptr)) {
        problem = say(L"GitHub không phản hồi. Kiểm tra kết nối mạng.",
                      L"GitHub did not answer. Check your connection.");
        return {};
    }
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(request.value, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX)) {
        problem = say(L"Không đọc được phản hồi của GitHub.", L"Cannot read the GitHub answer.");
        return {};
    }
    if (status != 200) {
        problem = say(L"GitHub phản hồi với mã trạng thái ", L"GitHub answered with status ") +
                  std::to_wstring(status) + L".";
        return {};
    }
    // A redirect lands on a different GitHub host; check the address that was really used, and
    // refuse the download when that address cannot be read.
    wchar_t final_url[2048]{};
    DWORD final_size = sizeof(final_url) - sizeof(wchar_t);
    if (!WinHttpQueryOption(request.value, WINHTTP_OPTION_URL, final_url, &final_size)) {
        problem = say(L"Không đọc được địa chỉ cuối cùng của phần tải về.",
                      L"Cannot read the final download address.");
        return {};
    }
    auto final_host = host_of(std::wstring(final_url));
    if (!allowed_host(final_host)) {
        problem = say(L"Tải về bị chuyển hướng ra khỏi GitHub. Chưa cài đặt gì.",
                      L"The download was redirected away from GitHub. Nothing was installed.");
        return {};
    }
    std::string body;
    for (;;) {
        DWORD available = 0;
        if (!WinHttpQueryDataAvailable(request.value, &available) || !available)
            break;
        std::string chunk(available, '\0');
        DWORD read = 0;
        if (!WinHttpReadData(request.value, chunk.data(), available, &read) || !read)
            break;
        body.append(chunk.data(), read);
        if (body.size() > 64u * 1024u * 1024u)
            break;
    }
    return body;
}

std::wstring string_value(const std::wstring& json, const std::wstring& key, size_t from) {
    auto start = json.find(L"\"" + key + L"\":\"", from);
    if (start == std::wstring::npos)
        return {};
    start += key.size() + 4;
    auto end = json.find(L'"', start);
    return end == std::wstring::npos ? std::wstring() : json.substr(start, end - start);
}

std::vector<unsigned long> numbers(const std::wstring& version) {
    std::vector<unsigned long> parts;
    unsigned long current = 0;
    bool digit = false;
    for (wchar_t c : version) {
        if (c >= L'0' && c <= L'9') {
            current = std::min<unsigned long>(current * 10 + (c - L'0'), 1000000);
            digit = true;
        } else if (c == L'.' || c == L'-') {
            parts.push_back(current);
            current = 0;
            digit = false;
        } else
            return {};
    }
    if (digit)
        parts.push_back(current);
    return parts;
}

} // namespace

bool newer_version(const std::wstring& candidate, const std::wstring& current) {
    auto a = numbers(candidate), b = numbers(current);
    if (a.empty() || b.empty())
        return false;
    for (size_t i = 0; i < std::max(a.size(), b.size()); ++i) {
        auto left = i < a.size() ? a[i] : 0;
        auto right = i < b.size() ? b[i] : 0;
        if (left != right)
            return left > right;
    }
    return false;
}

std::string sha256_hex(const std::string& data) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        return {};
    struct Close {
        BCRYPT_ALG_HANDLE& handle;
        ~Close() {
            BCryptCloseAlgorithmProvider(handle, 0);
        }
    } close{algorithm};
    DWORD object_size = 0, digest_size = 0, written = 0;
    if (BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
                          reinterpret_cast<PUCHAR>(&object_size), sizeof(object_size), &written,
                          0) < 0 ||
        BCryptGetProperty(algorithm, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&digest_size),
                          sizeof(digest_size), &written, 0) < 0)
        return {};
    std::vector<BYTE> object(object_size), digest(digest_size);
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptCreateHash(algorithm, &hash, object.data(), object_size, nullptr, 0, 0) < 0)
        return {};
    struct Free {
        BCRYPT_HASH_HANDLE& handle;
        ~Free() {
            BCryptDestroyHash(handle);
        }
    } free_hash{hash};
    if (BCryptHashData(hash, reinterpret_cast<PUCHAR>(const_cast<char*>(data.data())),
                       static_cast<ULONG>(data.size()), 0) < 0 ||
        BCryptFinishHash(hash, digest.data(), digest_size, 0) < 0)
        return {};
    const char* digits = "0123456789abcdef";
    std::string text;
    for (BYTE byte : digest) {
        text += digits[byte >> 4];
        text += digits[byte & 15];
    }
    return text;
}
// The temporary folder is shared by everything running as this user, so the installer name must
// be unguessable: a predictable "ZaloSnooze-<version>-Setup.exe" could be pre-planted as a
// symlink or swapped in between the checksum match and the launch.
std::wstring random_installer_name() {
    BYTE random[8] = {};
    if (BCryptGenRandom(nullptr, random, sizeof(random), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0)
        fail(say(L"Không tạo được tên tệp ngẫu nhiên.", L"Cannot create a random file name."));
    const wchar_t* digits = L"0123456789abcdef";
    std::wstring name = L"ZaloSnooze-";
    for (BYTE byte : random) {
        name += digits[byte >> 4];
        name += digits[byte & 15];
    }
    return name + L"-Setup.exe";
}

Update check_update(const std::wstring& project_url, const std::wstring& current_version) {
    Update update;
    constexpr wchar_t prefix[] = L"https://github.com/";
    if (project_url.rfind(prefix, 0) != 0) {
        update.problem =
            say(L"Bản build này không có địa chỉ dự án GitHub nên không kiểm tra cập nhật được.",
                L"This build has no GitHub project address, so it cannot check for updates.");
        return update;
    }
    auto slug = project_url.substr(std::wstring(prefix).size());
    while (!slug.empty() && slug.back() == L'/')
        slug.pop_back();
    auto json_bytes = https_get(L"https://api.github.com/repos/" + slug + L"/releases/latest",
                                update.problem);
    if (json_bytes.empty()) {
        if (update.problem.empty())
            update.problem = say(L"GitHub trả về phản hồi rỗng.", L"GitHub returned an empty answer.");
        return update;
    }
    std::wstring json;
    try {
        json = wide(json_bytes);
    } catch (const std::exception&) {
        update.problem = say(L"GitHub trả về nội dung mà bản build này đọc không được.",
                             L"GitHub returned text this build cannot read.");
        return update;
    }
    auto tag = string_value(json, L"tag_name", 0);
    if (tag.empty()) {
        update.problem = say(L"Kho mã này chưa có bản phát hành nào.",
                             L"This repository has no published release yet.");
        return update;
    }
    if (tag.front() == L'v' || tag.front() == L'V')
        tag.erase(0, 1);
    update.version = tag;
    auto position = json.find(L"\"assets\"");
    while (position != std::wstring::npos) {
        auto name_at = json.find(L"\"name\":", position);
        if (name_at == std::wstring::npos)
            break;
        auto name = string_value(json, L"name", name_at);
        auto next = json.find(L"\"name\":", name_at + 7);
        if (name.size() > 10 && name.compare(name.size() - 10, 10, L"-Setup.exe") == 0) {
            update.installer = string_value(json, L"browser_download_url", name_at);
            auto digest_at = json.find(L"\"digest\":", name_at);
            if (digest_at != std::wstring::npos && (next == std::wstring::npos || digest_at < next))
                update.digest = string_value(json, L"digest", digest_at);
            break;
        }
        position = next;
    }
    update.available = newer_version(update.version, current_version);
    return update;
}

bool install_update(const Update& update, std::wstring& problem) {
    if (update.installer.empty()) {
        problem = say(L"Bản phát hành này không có tệp cài đặt để tải.",
                      L"This release has no installer to download.");
        return false;
    }
    auto colon = update.digest.find(L':');
    auto expected = lower(colon == std::wstring::npos ? update.digest
                                                      : update.digest.substr(colon + 1));
    if (expected.empty()) {
        problem =
            say(L"Bản phát hành không công khai mã kiểm tra. Hãy mở trang phát hành và tự cài đặt.",
                L"This release publishes no checksum. Open the release page and install it "
                L"yourself.");
        return false;
    }
    auto body = https_get(update.installer, problem);
    if (body.empty()) {
        if (problem.empty())
            problem = say(L"Phần tải về bị rỗng.", L"The download was empty.");
        return false;
    }
    if (!equal(expected, wide(sha256_hex(body)))) {
        problem = say(L"Phần tải về không khớp mã kiểm tra đã công bố. Chưa cài đặt gì.",
                      L"The download does not match the published checksum. Nothing was installed.");
        return false;
    }
    // The asset must actually be an Inno Setup installer, not just a file with a matching hash.
    if (body.find("Inno Setup Setup Data") == std::string::npos) {
        problem = say(L"Phần tải về không phải trình cài đặt ZaloSnooze. Chưa cài đặt gì.",
                      L"The download is not a ZaloSnooze installer. Nothing was installed.");
        return false;
    }
    // Best effort: remove installers left behind by earlier updates; a running installer is
    // locked and simply stays.
    std::error_code ignored;
    for (const auto& leftover : fs::directory_iterator(fs::temp_directory_path(), ignored)) {
        auto name = leftover.path().filename().wstring();
        if (name.size() == 37 && name.compare(0, 11, L"ZaloSnooze-") == 0 &&
            name.compare(27, 10, L"-Setup.exe") == 0)
            fs::remove(leftover, ignored);
    }
    auto target = fs::temp_directory_path() / random_installer_name();
    // The file is created fresh under its unguessable name and opened for reading only, so nothing
    // can pre-plant, swap, or follow anything instead of the verified bytes while they are
    // written, and the installer launches with that handle still open: the loader needs read
    // access only, and once the installer runs, its own image handle keeps the file locked.
    bool launched = false;
    try {
        Handle file(CreateFileW(target.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW,
                                FILE_ATTRIBUTE_NORMAL, nullptr));
        if (file.value == INVALID_HANDLE_VALUE)
            fail(error_text(say(L"Ghi bản cập nhật", L"Write the update")));
        DWORD written = 0;
        if (!WriteFile(file.value, body.data(), static_cast<DWORD>(body.size()), &written,
                       nullptr) ||
            written != body.size() || !FlushFileBuffers(file.value))
            fail(error_text(say(L"Ghi bản cập nhật", L"Write the update")));
        auto started = reinterpret_cast<INT_PTR>(ShellExecuteW(
            nullptr, L"open", target.c_str(), L"/SILENT /SUPPRESSMSGBOXES /NORESTART", nullptr,
            SW_SHOWNORMAL));
        if (started > 32)
            launched = true;
        else
            problem = say(L"Windows không khởi chạy được trình cài đặt.",
                          L"Windows could not start the installer.");
    } catch (const std::exception& error) {
        problem = wide(error.what());
    }
    if (!launched)
        DeleteFileW(target.c_str()); // The handle is closed by now; a locked file just stays.
    return launched;
}
} // namespace snooze
