#pragma once
#include "core/ProjectInfo.h"

namespace build_generator
{

/// @brief premake5.luaを生成するクラス
class PremakeGenerator
{
public:
    PremakeGenerator() = default;
    ~PremakeGenerator() = default;

    // コピー禁止
    PremakeGenerator(const PremakeGenerator&) = delete;
    PremakeGenerator& operator=(const PremakeGenerator&) = delete;

    /// @brief ソリューション全体のpremake5.luaを生成
    /// @param solutionInfo ソリューション情報
    /// @param outputDir 出力ディレクトリ
    /// @return 成功した場合true
    [[nodiscard]] bool generate(const SolutionInfo& solutionInfo, const fs::path& outputDir);

    /// @brief 最後のエラーメッセージを取得
    [[nodiscard]] const std::string& get_last_error() const { return m_lastError; }

private:
    void write_workspace(std::ofstream& ofs, const SolutionInfo& solutionInfo);
    void write_project(std::ofstream& ofs, const ProjectInfo& projectInfo, const fs::path& solutionDir);

    [[nodiscard]] std::string convert_project_type(ProjectType type);
    [[nodiscard]] std::string convert_cpp_standard(const std::string& vcStandard);
    [[nodiscard]] std::string convert_c_standard(const std::string& vcStandard);
    [[nodiscard]] std::string normalize_path(const fs::path& path);
    [[nodiscard]] std::string escape_lua_string(const std::string& str);

    std::string m_lastError;
};

} // namespace build_generator
