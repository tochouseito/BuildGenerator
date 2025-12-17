#include "pch/Pch.h"
#include "parser/VcxprojParser.h"
#include "generator/CmakeGenerator.h"
#include "generator/PremakeGenerator.h"

using namespace build_generator;

namespace
{

void print_usage()
{
    std::cout << "BuildGenerator - CMake/Premake生成ツール\n";
    std::cout << "使用方法:\n";
    std::cout << "  BuildGenerator.exe [オプション]\n\n";
    std::cout << "オプション:\n";
    std::cout << "  -h, --help     このヘルプを表示\n";
    std::cout << "  -c, --cmake    CMakeLists.txtのみ生成\n";
    std::cout << "  -p, --premake  premake5.luaのみ生成\n";
    std::cout << "  (オプションなし) 両方生成\n";
}

void print_project_info(const ProjectInfo& info)
{
    std::cout << "  プロジェクト: " << info.name << "\n";
    std::cout << "    種類: ";
    switch (info.type)
    {
    case ProjectType::k_application:
        std::cout << "Application\n";
        break;
    case ProjectType::k_staticLibrary:
        std::cout << "StaticLibrary\n";
        break;
    case ProjectType::k_dynamicLibrary:
        std::cout << "DynamicLibrary\n";
        break;
    }
    std::cout << "    ソース: " << info.sourceFiles.size() << " files\n";
    std::cout << "    ヘッダ: " << info.headerFiles.size() << " files\n";
    if (!info.shaderFiles.empty())
    {
        std::cout << "    シェーダ: " << info.shaderFiles.size() << " files\n";
    }
    if (info.usePrecompiledHeader)
    {
        std::cout << "    PCH: " << info.pchHeader << "\n";
    }
}

} // anonymous namespace

int main(int argc, char* argv[])
{
    // コンソール出力をUTF-8に設定
    SetConsoleOutputCP(CP_UTF8);

    bool generateCmake = true;
    bool generatePremake = true;

    // コマンドライン引数の解析
    for (int i = 1; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help")
        {
            print_usage();
            return 0;
        }
        else if (arg == "-c" || arg == "--cmake")
        {
            generatePremake = false;
        }
        else if (arg == "-p" || arg == "--premake")
        {
            generateCmake = false;
        }
    }

    // 実行ファイルのディレクトリからソリューションルートを探索
    fs::path exePath = fs::absolute(argv[0]).parent_path();
    fs::path solutionDir = exePath;

    // ソリューションディレクトリを探索（.slnxまたはmyProjectsフォルダを探す）
    for (int i = 0; i < 5; ++i)
    {
        if (fs::exists(solutionDir / "myProjects") ||
            fs::exists(solutionDir / "DramaEngine.slnx"))
        {
            break;
        }
        solutionDir = solutionDir.parent_path();
    }

    // カレントディレクトリからも探索
    fs::path currentDir = fs::current_path();
    for (int i = 0; i < 5; ++i)
    {
        if (fs::exists(currentDir / "myProjects") ||
            fs::exists(currentDir / "DramaEngine.slnx"))
        {
            solutionDir = currentDir;
            break;
        }
        currentDir = currentDir.parent_path();
    }

    fs::path projectsDir = solutionDir / "myProjects";

    if (!fs::exists(projectsDir))
    {
        std::cerr << "エラー: myProjectsディレクトリが見つかりません\n";
        std::cerr << "検索パス: " << solutionDir << "\n";
        return 1;
    }

    std::cout << "========================================\n";
    std::cout << "BuildGenerator\n";
    std::cout << "========================================\n";
    std::cout << "ソリューションディレクトリ: " << solutionDir << "\n\n";

    // vcxprojをパース
    VcxprojParser parser;
    std::vector<ProjectInfo> projects;

    std::cout << "[1/3] プロジェクトをスキャン中...\n";
    if (!parser.parse_directory(projectsDir, projects))
    {
        std::cerr << "エラー: プロジェクトのパースに失敗\n";
        std::cerr << parser.get_last_error() << "\n";
        return 1;
    }

    std::cout << "検出されたプロジェクト: " << projects.size() << "\n";
    for (const auto& proj : projects)
    {
        print_project_info(proj);
    }
    std::cout << "\n";

    // SolutionInfo作成
    SolutionInfo solutionInfo;
    solutionInfo.name = "DramaEngine";
    solutionInfo.solutionDir = solutionDir;
    solutionInfo.projects = std::move(projects);
    solutionInfo.configurations = { "Debug", "Develop", "Release" };
    solutionInfo.platforms = { "x64" };

    // CMake生成
    if (generateCmake)
    {
        std::cout << "[2/3] CMakeLists.txtを生成中...\n";
        CmakeGenerator cmakeGen;
        if (!cmakeGen.generate(solutionInfo, solutionDir))
        {
            std::cerr << "エラー: CMake生成に失敗\n";
            std::cerr << cmakeGen.get_last_error() << "\n";
            return 1;
        }
    }

    // Premake生成
    if (generatePremake)
    {
        std::cout << "[3/3] premake5.luaを生成中...\n";
        PremakeGenerator premakeGen;
        if (!premakeGen.generate(solutionInfo, solutionDir))
        {
            std::cerr << "エラー: Premake生成に失敗\n";
            std::cerr << premakeGen.get_last_error() << "\n";
            return 1;
        }
    }

    std::cout << "\n========================================\n";
    std::cout << "完了！\n";
    std::cout << "========================================\n";

    return 0;
}
