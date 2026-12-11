#pragma once
#include <filesystem>
#include <string>

namespace nova {
inline std::filesystem::path physicalPath(const std::filesystem::path &path)
{
#ifdef _WIN32
    const std::wstring absolute = std::filesystem::absolute(path).lexically_normal().native();
    if (absolute.compare(0, 4, L"\\\\?\\") == 0) return absolute;
    if (absolute.compare(0, 2, L"\\\\") == 0) return L"\\\\?\\UNC\\" + absolute.substr(2);
    return L"\\\\?\\" + absolute;
#else
    return path;
#endif
}
}
