#include "Shader.hpp"
#ifdef _WIN32
    #include "Geode/cocos/platform/win32/CCGL.h"
#endif
#include "common.hpp"
#include <Geode/Geode.hpp>
#include <vector>
#include <optional>
#include <memory>
#include <sstream>
#include <cctype>

#ifndef BISMUTH_ANDROID
    #include "glslang/MachineIndependent/Versions.h"
    #include <glslang/Public/ShaderLang.h>
    #include <SPIRV/GlslangToSpv.h>
#endif

using namespace geode;

Shader::~Shader() {
    if (program)
        glDeleteProgram(program);
}

void printErrorLog(std::string str) {
    char* log = str.data();
    char* start = log;

    while (*log) {
        if (*log == '\n') {
            *log = 0;
            log::error("    {}", start);
            start = log + 1;
        }
        log++;
    }
    if (*start != 0)
        log::error("    {}", start);
}

static void removeLinesStartingWith(std::string& string, const std::string& start) {
    usize index;
    while ((index = string.find("\n" + start)) != std::string::npos) {
        index++;

        usize afterIndex = index;
        while (afterIndex < string.size() && string[afterIndex] != '\r' && string[afterIndex] != '\n')
            afterIndex++;

        std::string newCode = string.substr(0, index);
        if (afterIndex < string.size())
            newCode += string.substr(afterIndex, string.size() - afterIndex);

        string = newCode;
    }
}

#ifdef BISMUTH_ANDROID

static std::string stripCppBlocks(const std::string& src) {
    std::istringstream stream(src);
    std::string line;
    std::string out;

    std::vector<int> stateStack;

    auto isSkipping = [&]() {
        for (int s : stateStack) {
            if (s == 1) return true;
        }
        return false;
    };

    while (std::getline(stream, line)) {
        std::string trimmed = line;
        size_t first = trimmed.find_first_not_of(" \t\r");
        if (first != std::string::npos)
            trimmed = trimmed.substr(first);
        else
            trimmed.clear();

        if (trimmed.starts_with("#ifdef __cplusplus") ||
            trimmed.starts_with("#if defined(__cplusplus)") ||
            trimmed.starts_with("#ifndef GLSL")) {
            stateStack.push_back(1);
            continue;
        }
        if (trimmed.starts_with("#ifndef __cplusplus") ||
            trimmed.starts_with("#if !defined(__cplusplus)") ||
            trimmed.starts_with("#ifdef GLSL")) {
            stateStack.push_back(2);
            continue;
        }
        if (trimmed.starts_with("#if")) {
            stateStack.push_back(0);
            if (!isSkipping()) out += line + "\n";
            continue;
        }
        if (trimmed.starts_with("#else")) {
            if (!stateStack.empty() && (stateStack.back() == 1 || stateStack.back() == 2)) {
                stateStack.back() = (stateStack.back() == 1) ? 2 : 1;
                continue;
            }
            if (!isSkipping()) out += line + "\n";
            continue;
        }
        if (trimmed.starts_with("#endif")) {
            if (!stateStack.empty()) {
                int prev = stateStack.back();
                stateStack.pop_back();
                if (prev == 1 || prev == 2) continue;
            }
            if (!isSkipping()) out += line + "\n";
            continue;
        }

        if (!isSkipping()) {
            out += line + "\n";
        }
    }

    return out;
}

static std::string fixGLESBitwiseLiterals(const std::string& src) {
    std::string res;
    res.reserve(src.size() + 512);
    size_t i = 0;
    while (i < src.size()) {
        if (i + 2 < src.size() && src[i] == '0' && (src[i + 1] == 'x' || src[i + 1] == 'X')) {
            res += src[i++];
            res += src[i++];
            while (i < src.size() && std::isxdigit(static_cast<unsigned char>(src[i]))) {
                res += src[i++];
            }
            if (i >= src.size() || (src[i] != 'u' && src[i] != 'U')) {
                res += 'u';
            }
        }
        else if (i + 1 < src.size() && (src[i] == '!' || src[i] == '=') && src[i + 1] == '=') {
            res += src[i++];
            res += src[i++];
            while (i < src.size() && (src[i] == ' ' || src[i] == '\t')) {
                res += src[i++];
            }
            if (i < src.size() && src[i] == '0' &&
                (i + 1 >= src.size() || (!std::isalnum(static_cast<unsigned char>(src[i + 1])) && src[i + 1] != '.' && src[i + 1] != '_'))) {
                res += "0u";
                i++;
            }
        } else {
            res += src[i++];
        }
    }
    return res;
}
static std::optional<std::string> resolveIncludesSimple(const std::string& code, const asp::fs::Path& currentDir, int depth = 0) {
    if (depth > 16) {
        log::error("Shader #include depth exceeded");
        return std::nullopt;
    }

    std::istringstream stream(code);
    std::string line;
    std::string out;

    while (std::getline(stream, line)) {
        std::string trimmed = line;
        size_t firstNonSpace = trimmed.find_first_not_of(" \t\r");
        if (firstNonSpace != std::string::npos)
            trimmed = trimmed.substr(firstNonSpace);

        if (trimmed.starts_with("#include")) {
            size_t q1 = trimmed.find('"');
            size_t q2 = (q1 != std::string::npos) ? trimmed.find('"', q1 + 1) : std::string::npos;
            if (q1 != std::string::npos && q2 != std::string::npos) {
                std::string incName = trimmed.substr(q1 + 1, q2 - q1 - 1);
                asp::fs::Path incPath = incName;

                auto incSource = readResourceFile(incPath);
                if (!incSource && !currentDir.empty()) {
                    incPath = currentDir / incName;
                    incSource = readResourceFile(incPath);
                }

                if (!incSource) {
                    log::error("could not include header file at: {}", incName);
                    return std::nullopt;
                }

                auto resolved = resolveIncludesSimple(incSource.value(), incPath.parent_path(), depth + 1);
                if (!resolved)
                    return std::nullopt;

                out += resolved.value() + "\n";
                continue;
            }
        }
        out += line + "\n";
    }

    return out;
}

static std::optional<std::string> preprocessShaderFile(const asp::fs::Path& path, std::string preCode, int) {
    auto source = readResourceFile(path);
    if (!source) {
        geode::log::error("could not find shader at path: {}", path);
        return std::nullopt;
    }

    auto resolved = resolveIncludesSimple(preCode + source.value(), path.parent_path());
    if (!resolved)
        return std::nullopt;

    std::string codeOut = "\n" + resolved.value();
    codeOut = stripCppBlocks(codeOut);
    removeLinesStartingWith(codeOut, "#extension GL_ARB_shading_language_include");
    removeLinesStartingWith(codeOut, "#version");
    removeLinesStartingWith(codeOut, "#line");
    removeLinesStartingWith(codeOut, "#pragma");

    codeOut = fixGLESBitwiseLiterals(codeOut);

    return "#version 310 es\n"
           "#define BISMUTH_ANDROID 1\n"
           "precision highp float;\n"
           "precision highp int;\n"
           "precision highp sampler2D;\n" + codeOut;
}

#else

class CustomIncluder : public glslang::TShader::Includer {
public:
    ~CustomIncluder() {
        for (auto res : results)
            delete res;
    }

    IncludeResult* includeLocal(
        const char* headerName,
        const char* includerName,
        size_t inclusionDepth
    ) override {
        auto res = readResourceFile(headerName);
        if (!res) {
            geode::log::error("could not include header file at: {}", headerName);
            return nullptr;
        }

        headerSources.push_back(res.value());
        results.push_back(new IncludeResult(headerName, headerSources.back().c_str(), headerSources.back().size(), nullptr));
        return results.back();
    }

    void releaseInclude(IncludeResult*) override {}

private:
    std::vector<IncludeResult*> results;
    std::vector<std::string> headerSources;
};

static TBuiltInResource getDefaultResources();

static std::optional<std::string> preprocessShader(EShLanguage stage, std::string code, std::string name) {
    auto shader = std::make_unique<glslang::TShader>(stage);

    const char* str   = code.c_str();
    const char* sname = name.c_str();
    int length = code.size();

    shader->setStringsWithLengthsAndNames(&str, &length, &sname, 1);

    shader->setEnvInput(glslang::EShSourceGlsl, stage, glslang::EShClientOpenGL, 450);
    shader->setEnvClient(glslang::EShClientOpenGL, glslang::EShTargetOpenGL_450);
    shader->setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_3);
    shader->setOverrideVersion(450);
    shader->setEntryPoint("main");
    shader->setAutoMapLocations(true);
    shader->setAutoMapBindings(true);

    CustomIncluder includer;
    auto res = getDefaultResources();

    std::string codeOut;
    if (!shader->preprocess(&res, 110, ENoProfile, false, false, EShMsgDefault, &codeOut, includer)) {
        const char* shaderType;
        switch (stage) {
        case EShLangVertex:   shaderType = "vertex"; break;
        case EShLangFragment: shaderType = "fragment"; break;
        case EShLangCompute:  shaderType = "compute"; break;
        default:              shaderType = "<unknown>"; break;
        }
        log::error("failed to preprocess {} shader (glslang):", shaderType);
        printErrorLog(shader->getInfoLog());
        return std::nullopt;
    }

    return codeOut;
}

static std::optional<std::string> preprocessShaderFile(const asp::fs::Path& path, std::string preCode, EShLanguage stage) {
    auto source = readResourceFile(path);
    if (!source) {
        geode::log::error("could not find shader at path: {}", path);
        return std::nullopt;
    }

    auto shader = preprocessShader(stage, preCode + source.value(), path.string());
    if (!shader) return std::nullopt;

    std::string codeOut = shader.value();
    removeLinesStartingWith(codeOut, "#extension GL_ARB_shading_language_include");
    if (!isNVidiaGPU())
        removeLinesStartingWith(codeOut, "#line");

    return "#version 430\n" + codeOut;
}

#endif
