#include "pch/Pch.h"
#include "parser/VcxprojParser.h"

namespace build_generator
{

bool VcxprojParser::parse(const fs::path& vcxprojPath, ProjectInfo& outInfo)
{
    if (!fs::exists(vcxprojPath))
    {
        m_lastError = "ファイルが見つかりません: " + vcxprojPath.string();
        return false;
    }

    tinyxml2::XMLDocument doc;
    if (doc.LoadFile(vcxprojPath.string().c_str()) != tinyxml2::XML_SUCCESS)
    {
        m_lastError = "XMLのパースに失敗: " + vcxprojPath.string();
        return false;
    }

    auto* root = doc.FirstChildElement("Project");
    if (root == nullptr)
    {
        m_lastError = "Projectルート要素が見つかりません";
        return false;
    }

    outInfo.vcxprojPath = vcxprojPath;
    outInfo.projectDir = vcxprojPath.parent_path();
    outInfo.name = vcxprojPath.stem().string();

    if (!parse_project_configurations(root, outInfo)) return false;
    if (!parse_globals(root, outInfo)) return false;
    if (!parse_configuration_properties(root, outInfo)) return false;
    if (!parse_item_definition_groups(root, outInfo)) return false;
    if (!parse_source_files(root, outInfo)) return false;

    return true;
}

bool VcxprojParser::parse_directory(const fs::path& searchDir, std::vector<ProjectInfo>& outProjects)
{
    if (!fs::exists(searchDir))
    {
        m_lastError = "ディレクトリが見つかりません: " + searchDir.string();
        return false;
    }

    for (const auto& entry : fs::recursive_directory_iterator(searchDir))
    {
        if (entry.path().extension() == ".vcxproj")
        {
            // BuildGenerator自身は除外
            if (entry.path().stem().string() == "BuildGenerator")
            {
                continue;
            }

            ProjectInfo info;
            if (parse(entry.path(), info))
            {
                outProjects.push_back(std::move(info));
            }
            else
            {
                std::cerr << "警告: パース失敗 - " << entry.path() << "\n";
                std::cerr << "  理由: " << m_lastError << "\n";
            }
        }
    }

    return !outProjects.empty();
}

bool VcxprojParser::parse_project_configurations(tinyxml2::XMLElement* root, ProjectInfo& outInfo)
{
    for (auto* itemGroup = root->FirstChildElement("ItemGroup");
         itemGroup != nullptr;
         itemGroup = itemGroup->NextSiblingElement("ItemGroup"))
    {
        const char* label = itemGroup->Attribute("Label");
        if (label != nullptr && std::string(label) == "ProjectConfigurations")
        {
            for (auto* projConfig = itemGroup->FirstChildElement("ProjectConfiguration");
                 projConfig != nullptr;
                 projConfig = projConfig->NextSiblingElement("ProjectConfiguration"))
            {
                BuildConfig config;

                auto* configElem = projConfig->FirstChildElement("Configuration");
                auto* platformElem = projConfig->FirstChildElement("Platform");

                if (configElem != nullptr && configElem->GetText())
                {
                    config.name = configElem->GetText();
                    config.isDebug = (config.name == "Debug");
                    config.hasOptimization = (config.name != "Debug");
                }

                if (platformElem != nullptr && platformElem->GetText())
                {
                    config.platform = platformElem->GetText();
                }

                outInfo.configs.push_back(std::move(config));
            }
            break;
        }
    }

    return true;
}

bool VcxprojParser::parse_globals(tinyxml2::XMLElement* root, ProjectInfo& outInfo)
{
    for (auto* propGroup = root->FirstChildElement("PropertyGroup");
         propGroup != nullptr;
         propGroup = propGroup->NextSiblingElement("PropertyGroup"))
    {
        const char* label = propGroup->Attribute("Label");
        if (label != nullptr && std::string(label) == "Globals")
        {
            auto* guidElem = propGroup->FirstChildElement("ProjectGuid");
            if (guidElem != nullptr && guidElem->GetText())
            {
                outInfo.guid = guidElem->GetText();
            }

            auto* rootNsElem = propGroup->FirstChildElement("RootNamespace");
            if (rootNsElem != nullptr && rootNsElem->GetText())
            {
                outInfo.name = rootNsElem->GetText();
            }
            break;
        }
    }

    return true;
}

bool VcxprojParser::parse_configuration_properties(tinyxml2::XMLElement* root, ProjectInfo& outInfo)
{
    for (auto* propGroup = root->FirstChildElement("PropertyGroup");
         propGroup != nullptr;
         propGroup = propGroup->NextSiblingElement("PropertyGroup"))
    {
        const char* label = propGroup->Attribute("Label");
        if (label != nullptr && std::string(label) == "Configuration")
        {
            auto* configTypeElem = propGroup->FirstChildElement("ConfigurationType");
            if (configTypeElem != nullptr && configTypeElem->GetText())
            {
                outInfo.type = convert_configuration_type(configTypeElem->GetText());
            }
            break;
        }
    }

    return true;
}

bool VcxprojParser::parse_item_definition_groups(tinyxml2::XMLElement* root, ProjectInfo& outInfo)
{
    for (auto* itemDefGroup = root->FirstChildElement("ItemDefinitionGroup");
         itemDefGroup != nullptr;
         itemDefGroup = itemDefGroup->NextSiblingElement("ItemDefinitionGroup"))
    {
        const char* condition = itemDefGroup->Attribute("Condition");
        if (condition == nullptr) continue;

        std::string condStr(condition);

        // 対応するBuildConfigを探す
        for (auto& config : outInfo.configs)
        {
            std::string searchStr = "'" + config.name + "|" + config.platform + "'";
            if (condStr.find(searchStr) != std::string::npos)
            {
                auto* clCompile = itemDefGroup->FirstChildElement("ClCompile");
                if (clCompile != nullptr)
                {
                    // プリプロセッサ定義
                    auto* preprocElem = clCompile->FirstChildElement("PreprocessorDefinitions");
                    if (preprocElem != nullptr && preprocElem->GetText())
                    {
                        config.preprocessorDefinitions = split_string(preprocElem->GetText(), ';');
                        // %(PreprocessorDefinitions) を除去
                        auto& defs = config.preprocessorDefinitions;
                        defs.erase(
                            std::remove_if(defs.begin(), defs.end(),
                                [](const std::string& s) { return s.find('%') != std::string::npos || s.empty(); }),
                            defs.end());
                    }

                    // インクルードディレクトリ
                    auto* includeElem = clCompile->FirstChildElement("AdditionalIncludeDirectories");
                    if (includeElem != nullptr && includeElem->GetText())
                    {
                        config.additionalIncludeDirs = split_string(includeElem->GetText(), ';');
                        auto& dirs = config.additionalIncludeDirs;
                        dirs.erase(
                            std::remove_if(dirs.begin(), dirs.end(),
                                [](const std::string& s) { return s.find('%') != std::string::npos || s.empty(); }),
                            dirs.end());
                    }

                    // 言語標準
                    auto* cppStdElem = clCompile->FirstChildElement("LanguageStandard");
                    if (cppStdElem != nullptr && cppStdElem->GetText())
                    {
                        config.languageStandardCpp = cppStdElem->GetText();
                    }

                    auto* cStdElem = clCompile->FirstChildElement("LanguageStandard_C");
                    if (cStdElem != nullptr && cStdElem->GetText())
                    {
                        config.languageStandardC = cStdElem->GetText();
                    }

                    // プリコンパイルヘッダ
                    auto* pchElem = clCompile->FirstChildElement("PrecompiledHeader");
                    if (pchElem != nullptr && pchElem->GetText())
                    {
                        std::string pchValue = pchElem->GetText();
                        if (pchValue == "Use" || pchValue == "Create")
                        {
                            outInfo.usePrecompiledHeader = true;

                            auto* pchFileElem = clCompile->FirstChildElement("PrecompiledHeaderFile");
                            if (pchFileElem != nullptr && pchFileElem->GetText())
                            {
                                outInfo.pchHeader = pchFileElem->GetText();
                            }
                        }
                    }
                }
                break;
            }
        }
    }

    return true;
}

bool VcxprojParser::parse_source_files(tinyxml2::XMLElement* root, ProjectInfo& outInfo)
{
    for (auto* itemGroup = root->FirstChildElement("ItemGroup");
         itemGroup != nullptr;
         itemGroup = itemGroup->NextSiblingElement("ItemGroup"))
    {
        // ラベルがないItemGroupがファイル一覧
        const char* label = itemGroup->Attribute("Label");
        if (label != nullptr) continue;

        // ソースファイル (.cpp, .c)
        for (auto* clCompile = itemGroup->FirstChildElement("ClCompile");
             clCompile != nullptr;
             clCompile = clCompile->NextSiblingElement("ClCompile"))
        {
            const char* include = clCompile->Attribute("Include");
            if (include != nullptr)
            {
                fs::path filePath(include);
                outInfo.sourceFiles.push_back(filePath);

                // PCHソースファイルを検出
                auto* pchElem = clCompile->FirstChildElement("PrecompiledHeader");
                if (pchElem != nullptr && pchElem->GetText())
                {
                    if (std::string(pchElem->GetText()) == "Create")
                    {
                        outInfo.pchSource = include;
                    }
                }
            }
        }

        // ヘッダファイル (.h, .hpp)
        for (auto* clInclude = itemGroup->FirstChildElement("ClInclude");
             clInclude != nullptr;
             clInclude = clInclude->NextSiblingElement("ClInclude"))
        {
            const char* include = clInclude->Attribute("Include");
            if (include != nullptr)
            {
                outInfo.headerFiles.emplace_back(include);
            }
        }

        // シェーダファイル
        for (auto* none = itemGroup->FirstChildElement("None");
             none != nullptr;
             none = none->NextSiblingElement("None"))
        {
            const char* include = none->Attribute("Include");
            if (include != nullptr)
            {
                fs::path filePath(include);
                std::string ext = filePath.extension().string();
                if (ext == ".hlsl" || ext == ".hlsli")
                {
                    outInfo.shaderFiles.emplace_back(include);
                }
                else
                {
                    outInfo.otherFiles.emplace_back(include);
                }
            }
        }
    }

    return true;
}

ProjectType VcxprojParser::convert_configuration_type(const std::string& type)
{
    if (type == "Application")
    {
        return ProjectType::k_application;
    }
    else if (type == "StaticLibrary")
    {
        return ProjectType::k_staticLibrary;
    }
    else if (type == "DynamicLibrary")
    {
        return ProjectType::k_dynamicLibrary;
    }
    return ProjectType::k_application;
}

std::vector<std::string> VcxprojParser::split_string(const std::string& str, char delimiter)
{
    std::vector<std::string> result;
    std::stringstream ss(str);
    std::string item;

    while (std::getline(ss, item, delimiter))
    {
        if (!item.empty())
        {
            result.push_back(item);
        }
    }

    return result;
}

} // namespace build_generator
