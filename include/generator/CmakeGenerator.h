#pragma once
#include "core/ProjectInfo.h"

namespace build_generator
{

/// @brief CMakeLists.txtを生成するクラス
class CmakeGenerator
{
public:
    CmakeGenerator() = default;
    ~CmakeGenerator() = default;

    // コピー禁止
    CmakeGenerator(const CmakeGenerator&) = delete;
    CmakeGenerator& operator=(const CmakeGenerator&) = delete;

    /// @brief ソリューション全体のCMakeLists.txtを生成
    /// @param solutionInfo ソリューション情報
    /// @param outputDir 出力ディレクトリ
    /// @return 成功した場合true
    [[nodiscard]] bool generate(const SolutionInfo& solutionInfo, const fs::path& outputDir);

    /// @brief 最後のエラーメッセージを取得
    [[nodiscard]] const std::string& get_last_error() const { return m_lastError; }

private:
    [[nodiscard]] bool generate_root_cmake(const SolutionInfo& solutionInfo, const fs::path& outputDir);
    [[nodiscard]] bool generate_project_cmake(const ProjectInfo& projectInfo, const fs::path& outputDir);

    [[nodiscard]] std::string convert_project_type(ProjectType type);
    [[nodiscard]] std::string convert_cpp_standard(const std::string& vcStandard);
    [[nodiscard]] std::string convert_c_standard(const std::string& vcStandard);
    [[nodiscard]] std::string normalize_path(const fs::path& path);

    std::string m_lastError;
};

} // namespace build_generator
