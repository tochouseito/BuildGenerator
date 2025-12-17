#include "pch/Pch.h"
#include "generator/CmakeGenerator.h"

namespace build_generator
{

bool CmakeGenerator::generate(const SolutionInfo& solutionInfo, const fs::path& outputDir)
{
    if (!generate_root_cmake(solutionInfo, outputDir))
    {
        return false;
    }

    for (const auto& project : solutionInfo.projects)
    {
        if (!generate_project_cmake(project, outputDir))
        {
            return false;
        }
    }

    return true;
}

bool CmakeGenerator::generate_root_cmake(const SolutionInfo& solutionInfo, const fs::path& outputDir)
{
    fs::path outputPath = outputDir / "CMakeLists.txt";
    std::ofstream ofs(outputPath);

    if (!ofs.is_open())
    {
        m_lastError = "ファイルを開けません: " + outputPath.string();
        return false;
    }

    // CMake最小バージョン
    ofs << "cmake_minimum_required(VERSION 3.20)\n\n";

    // プロジェクト名
    ofs << "project(" << solutionInfo.name << " LANGUAGES CXX C)\n\n";

    // C++/C標準の設定（最初のプロジェクトの設定を使用）
    if (!solutionInfo.projects.empty() && !solutionInfo.projects[0].configs.empty())
    {
        const auto& config = solutionInfo.projects[0].configs[0];
        std::string cppStd = convert_cpp_standard(config.languageStandardCpp);
        std::string cStd = convert_c_standard(config.languageStandardC);

        ofs << "# C++/C標準の設定\n";
        ofs << "set(CMAKE_CXX_STANDARD " << cppStd << ")\n";
        ofs << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n";
        ofs << "set(CMAKE_C_STANDARD " << cStd << ")\n";
        ofs << "set(CMAKE_C_STANDARD_REQUIRED ON)\n\n";
    }

    // 出力ディレクトリ設定
    ofs << "# 出力ディレクトリ設定\n";
    ofs << "set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/outputs/$<CONFIG>)\n";
    ofs << "set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/outputs/$<CONFIG>)\n";
    ofs << "set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/outputs/$<CONFIG>)\n\n";

    // Windows固有設定
    ofs << "# Windows固有設定\n";
    ofs << "if(WIN32)\n";
    ofs << "    add_definitions(-DWIN32_LEAN_AND_MEAN -DNOMINMAX -DUNICODE -D_UNICODE)\n";
    ofs << "endif()\n\n";

    // 外部ライブラリ用のディレクトリ（将来用）
    ofs << "# 外部ライブラリ (将来の拡張用)\n";
    ofs << "# add_subdirectory(external/assimp)\n";
    ofs << "# add_subdirectory(external/DirectXTex)\n\n";

    // サブプロジェクト追加
    ofs << "# サブプロジェクト\n";
    for (const auto& project : solutionInfo.projects)
    {
        fs::path relativePath = fs::relative(project.projectDir, solutionInfo.solutionDir);
        ofs << "add_subdirectory(" << normalize_path(relativePath) << ")\n";
    }

    ofs.close();
    std::cout << "生成: " << outputPath << "\n";
    return true;
}

bool CmakeGenerator::generate_project_cmake(const ProjectInfo& projectInfo,[[maybe_unused]] const fs::path& outputDir)
{
    fs::path projectCmakeDir = projectInfo.projectDir;
    fs::path outputPath = projectCmakeDir / "CMakeLists.txt";

    std::ofstream ofs(outputPath);
    if (!ofs.is_open())
    {
        m_lastError = "ファイルを開けません: " + outputPath.string();
        return false;
    }

    // ソースファイル一覧
    ofs << "# ソースファイル\n";
    ofs << "set(" << projectInfo.name << "_SOURCES\n";
    for (const auto& src : projectInfo.sourceFiles)
    {
        ofs << "    " << normalize_path(src) << "\n";
    }
    ofs << ")\n\n";

    // ヘッダファイル一覧
    ofs << "# ヘッダファイル\n";
    ofs << "set(" << projectInfo.name << "_HEADERS\n";
    for (const auto& hdr : projectInfo.headerFiles)
    {
        ofs << "    " << normalize_path(hdr) << "\n";
    }
    ofs << ")\n\n";

    // シェーダファイル一覧（あれば）
    if (!projectInfo.shaderFiles.empty())
    {
        ofs << "# シェーダファイル\n";
        ofs << "set(" << projectInfo.name << "_SHADERS\n";
        for (const auto& shader : projectInfo.shaderFiles)
        {
            ofs << "    " << normalize_path(shader) << "\n";
        }
        ofs << ")\n\n";
    }

    // ターゲット作成
    ofs << "# ターゲット作成\n";
    std::string targetType = convert_project_type(projectInfo.type);

    if (projectInfo.type == ProjectType::k_application)
    {
        ofs << "add_executable(" << projectInfo.name << " WIN32\n";
    }
    else if (projectInfo.type == ProjectType::k_staticLibrary)
    {
        ofs << "add_library(" << projectInfo.name << " STATIC\n";
    }
    else
    {
        ofs << "add_library(" << projectInfo.name << " SHARED\n";
    }

    ofs << "    ${" << projectInfo.name << "_SOURCES}\n";
    ofs << "    ${" << projectInfo.name << "_HEADERS}\n";
    if (!projectInfo.shaderFiles.empty())
    {
        ofs << "    ${" << projectInfo.name << "_SHADERS}\n";
    }
    ofs << ")\n\n";

    // インクルードディレクトリ
    ofs << "# インクルードディレクトリ\n";
    ofs << "target_include_directories(" << projectInfo.name << " PRIVATE\n";
    ofs << "    ${CMAKE_CURRENT_SOURCE_DIR}\n";
    ofs << "    ${CMAKE_CURRENT_SOURCE_DIR}/include\n";
    ofs << "    ${CMAKE_SOURCE_DIR}\n";
    ofs << ")\n\n";

    // プリプロセッサ定義
    if (!projectInfo.configs.empty())
    {
        ofs << "# プリプロセッサ定義\n";
        ofs << "target_compile_definitions(" << projectInfo.name << " PRIVATE\n";

        // Debug構成
        ofs << "    $<$<CONFIG:Debug>:_DEBUG>\n";
        // Release/Develop構成
        ofs << "    $<$<NOT:$<CONFIG:Debug>>:NDEBUG>\n";

        // 共通定義（最初の構成から取得）
        const auto& config = projectInfo.configs[0];
        for (const auto& def : config.preprocessorDefinitions)
        {
            if (def != "_DEBUG" && def != "NDEBUG" &&
                def != "_WINDOWS" && def != "_LIB")
            {
                ofs << "    " << def << "\n";
            }
        }
        ofs << ")\n\n";
    }

    // コンパイルオプション
    ofs << "# コンパイルオプション\n";
    ofs << "target_compile_options(" << projectInfo.name << " PRIVATE\n";
    ofs << "    /W4           # 警告レベル4\n";
    ofs << "    /WX           # 警告をエラーとして扱う\n";
    ofs << "    /utf-8        # UTF-8ソースファイル\n";
    ofs << "    /MP           # マルチプロセッサコンパイル\n";
    ofs << "    /permissive-  # 標準準拠モード\n";
    ofs << ")\n\n";

    // プリコンパイルヘッダ（CMake 3.16以降）
    if (projectInfo.usePrecompiledHeader && !projectInfo.pchHeader.empty())
    {
        ofs << "# プリコンパイルヘッダ\n";
        ofs << "target_precompile_headers(" << projectInfo.name << " PRIVATE\n";
        ofs << "    " << normalize_path(fs::path("include") / projectInfo.pchHeader) << "\n";
        ofs << ")\n\n";
    }

    // 依存関係
    if (projectInfo.type == ProjectType::k_application)
    {
        ofs << "# 依存ライブラリ\n";
        ofs << "target_link_libraries(" << projectInfo.name << " PRIVATE\n";
        ofs << "    Engine\n";
        ofs << ")\n";
    }

    ofs.close();
    std::cout << "生成: " << outputPath << "\n";
    return true;
}

std::string CmakeGenerator::convert_project_type(ProjectType type)
{
    switch (type)
    {
    case ProjectType::k_application:
        return "WIN32";
    case ProjectType::k_staticLibrary:
        return "STATIC";
    case ProjectType::k_dynamicLibrary:
        return "SHARED";
    default:
        return "WIN32";
    }
}

std::string CmakeGenerator::convert_cpp_standard(const std::string& vcStandard)
{
    if (vcStandard == "stdcpp20" || vcStandard == "stdcpplatest")
    {
        return "20";
    }
    else if (vcStandard == "stdcpp17")
    {
        return "17";
    }
    else if (vcStandard == "stdcpp14")
    {
        return "14";
    }
    return "20"; // デフォルト
}

std::string CmakeGenerator::convert_c_standard(const std::string& vcStandard)
{
    if (vcStandard == "stdc17")
    {
        return "17";
    }
    else if (vcStandard == "stdc11")
    {
        return "11";
    }
    return "17"; // デフォルト
}

std::string CmakeGenerator::normalize_path(const fs::path& path)
{
    std::string result = path.generic_string();
    return result;
}

} // namespace build_generator
