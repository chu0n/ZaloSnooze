#pragma once
#include <string>

namespace snooze {
struct Update {
    bool available = false;
    std::wstring version;   // release version without the leading "v"
    std::wstring installer; // HTTPS address of the Setup asset
    std::wstring digest;    // "sha256:<hex>" as published by GitHub
    std::wstring problem;   // set when the check itself failed
};

// Asks GitHub for the newest release of the repository behind project_url.
Update check_update(const std::wstring& project_url, const std::wstring& current_version);

// Downloads the installer, verifies it against the release digest, and starts it.
bool install_update(const Update& update, std::wstring& problem);

bool newer_version(const std::wstring& candidate, const std::wstring& current);
std::string sha256_hex(const std::string& data);
} // namespace snooze
