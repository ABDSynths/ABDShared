#pragma once

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

namespace abd::testing
{

inline std::string resolveWorkspaceBankPath(const char* modelFolder,
                                            const char* fileName,
                                            const char* fallbackPath = nullptr)
{
    std::vector<std::filesystem::path> candidates;
    if (const char* envDir = std::getenv("ABDSYNTHS_BANKS_DIR"); envDir && *envDir)
    {
        const std::filesystem::path base(envDir);
        candidates.push_back(base / "ABDSynths" / modelFolder / "Banks" / "Factory" / fileName);
        candidates.push_back(base / modelFolder / "Banks" / "Factory" / fileName);
        candidates.push_back(base / fileName);
    }
    if (fallbackPath && *fallbackPath)
    {
        candidates.emplace_back(fallbackPath);
    }
    candidates.push_back(std::filesystem::path("..") / "WORKING FOLDER" / "ABDSynths" / modelFolder / "Banks" / "Factory" / fileName);
    candidates.push_back(std::filesystem::path("..") / ".." / "WORKING FOLDER" / "ABDSynths" / modelFolder / "Banks" / "Factory" / fileName);
    candidates.push_back(std::filesystem::path("FactoryBanks") / modelFolder / fileName);
    candidates.push_back(std::filesystem::path(fileName));

    std::error_code ec;
    for (const auto& p : candidates)
    {
        if (std::filesystem::exists(p, ec) && std::filesystem::is_regular_file(p, ec))
            return p.string();
    }
    return {};
}

inline bool requireBankFile(const std::string& resolvedPath,
                            const char* productId,
                            const char* modelFolder,
                            const char* fileName,
                            bool localOnly = false)
{
    std::error_code ec;
    if (!resolvedPath.empty() && std::filesystem::exists(resolvedPath, ec)
        && std::filesystem::is_regular_file(resolvedPath, ec))
    {
        return true;
    }

    if (localOnly)
    {
        std::fprintf(stderr,
            "[BANK LOCAL-ONLY MISSING] %s no encontrado (PCM/ROM solo-local, no redistribuible). "
            "Colocalo en WORKING FOLDER/ABDSynths/%s/Banks/Factory/%s o define ABDSYNTHS_BANKS_DIR.\n",
            fileName, modelFolder, fileName);
        if (const char* allow = std::getenv("ABD_ALLOW_MISSING_LOCAL_BANKS"); allow && std::string(allow) == "1")
            return true;
        return false;
    }

    std::fprintf(stderr,
        "[BANK MISSING] %s no encontrado. Hidrata con: "
        "node ../ABDShared/Scripts/abd-tools.mjs banks:hydrate --product %s\n",
        fileName, productId);
    return false;
}

} // namespace abd::testing
