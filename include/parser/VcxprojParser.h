#pragma once
#include "core/ProjectInfo.h"

namespace build_generator
{

/// @brief .vcxprojファイルをパースするクラス
class VcxprojParser
{
public:
    VcxprojParser() = default;
    ~VcxprojParser() = default;

    // コピー禁止
    VcxprojParser(const VcxprojParser&) = delete;
    VcxprojParser& operator=(const VcxprojParser&) = delete;

    /// @brief .vcxprojファイルをパース
    /// @param vcxprojPath .vcxprojファイルのパス
    /// @param outInfo パース結果を格納する構造体
    /// @return 成功した場合true
    [[nodiscard]] bool parse(const fs::path& vcxprojPath, ProjectInfo& outInfo);

    /// @brief ディレクトリ内の全.vcxprojをパース
    /// @param searchDir 検索ディレクトリ
    /// @param outProjects パース結果を格納するベクター
    /// @return 成功した場合true
    [[nodiscard]] bool parse_directory(const fs::path& searchDir, std::vector<ProjectInfo>& outProjects);

    /// @brief 最後のエラーメッセージを取得
    [[nodiscard]] const std::string& get_last_error() const { return m_lastError; }

private:
    [[nodiscard]] bool parse_project_configurations(tinyxml2::XMLElement* root, ProjectInfo& outInfo);
    [[nodiscard]] bool parse_globals(tinyxml2::XMLElement* root, ProjectInfo& outInfo);
    [[nodiscard]] bool parse_configuration_properties(tinyxml2::XMLElement* root, ProjectInfo& outInfo);
    [[nodiscard]] bool parse_item_definition_groups(tinyxml2::XMLElement* root, ProjectInfo& outInfo);
    [[nodiscard]] bool parse_source_files(tinyxml2::XMLElement* root, ProjectInfo& outInfo);

    [[nodiscard]] ProjectType convert_configuration_type(const std::string& type);
    [[nodiscard]] std::vector<std::string> split_string(const std::string& str, char delimiter);

    std::string m_lastError;
};

} // namespace build_generator
