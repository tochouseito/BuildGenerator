#pragma once

namespace build_generator
{

/// @brief プロジェクトの種類
enum class ProjectType
{
    k_application,    // 実行ファイル (.exe)
    k_staticLibrary,  // 静的ライブラリ (.lib)
    k_dynamicLibrary  // 動的ライブラリ (.dll)
};

/// @brief ビルド構成情報
struct BuildConfig
{
    std::string name;                        // Debug, Develop, Release
    std::string platform;                    // x64
    bool isDebug = false;
    bool hasOptimization = false;
    std::vector<std::string> preprocessorDefinitions;
    std::vector<std::string> additionalIncludeDirs;
    std::string languageStandardCpp;         // stdcpp20
    std::string languageStandardC;           // stdc17
};

/// @brief プロジェクト情報
struct ProjectInfo
{
    std::string name;                        // プロジェクト名
    std::string guid;                        // プロジェクトGUID
    fs::path vcxprojPath;                    // .vcxprojのパス
    fs::path projectDir;                     // プロジェクトディレクトリ
    ProjectType type = ProjectType::k_application;

    std::vector<fs::path> sourceFiles;       // .cpp, .c
    std::vector<fs::path> headerFiles;       // .h, .hpp
    std::vector<fs::path> shaderFiles;       // .hlsl, .hlsli
    std::vector<fs::path> otherFiles;        // その他

    std::vector<BuildConfig> configs;        // ビルド構成
    std::vector<std::string> dependencies;   // 依存プロジェクト

    bool usePrecompiledHeader = false;
    std::string pchHeader;                   // pch.h
    std::string pchSource;                   // pch.cpp
};

/// @brief ソリューション情報
struct SolutionInfo
{
    std::string name;                        // ソリューション名
    fs::path solutionDir;                    // ソリューションディレクトリ
    std::vector<ProjectInfo> projects;       // プロジェクト一覧
    std::vector<std::string> configurations; // Debug, Develop, Release
    std::vector<std::string> platforms;      // x64
};

} // namespace build_generator
