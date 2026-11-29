#include <engine/core.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <json.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#if defined(__APPLE__)
#include <OpenGL/gl.h>
#else
#include <GL/gl.h>
#endif

using json = nlohmann::json;

unsigned int AssetManager::loadTexture(const std::string& filePath)
{
    if (filePath.empty()) return 0;

    auto it = textureCache.find(filePath);
    if (it != textureCache.end())
    {
        return it->second;
    }

    // Comprehensive search paths including player sprites & root assets
    std::vector<std::string> pathsToTry = {
        filePath,
        "assets/players/" + filePath,
        "assets/world/" + filePath,
        "assets/" + filePath,
        "../" + filePath,
        "../assets/players/" + filePath,
        "../assets/world/" + filePath,
        "../assets/" + filePath,
        "front-end/" + filePath,
        "../front-end/" + filePath
    };

    int width = 0, height = 0, channels = 0;
    stbi_set_flip_vertically_on_load(false);
    unsigned char* data = nullptr;
    std::string resolvedPath = "";

    for (const auto& path : pathsToTry)
    {
        data = stbi_load(path.c_str(), &width, &height, &channels, 4);
        if (data)
        {
            resolvedPath = path;
            break;
        }
    }

    if (!data)
    {
        std::cerr << "[AssetManager Error] Could not find texture: " << filePath << std::endl;
        return 0;
    }

    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    stbi_image_free(data);

    std::cout << "[AssetManager] Uploaded '" << resolvedPath << "' (" << width << "x" << height << ") -> GPU ID: " << textureID << "\n";

    textureCache[filePath] = textureID;
    return textureID;
}

void AssetManager::loadWorldTextures(WorldStaticAssets& assets)
{
    for (std::size_t i = 0; i < assets.count; ++i)
    {
        if (!assets.texturePath[i].empty())
        {
            assets.textureID[i] = loadTexture(assets.texturePath[i]);
        }
        else
        {
            assets.textureID[i] = 0;
        }
    }
}

bool AssetManager::loadWorldStaticAssets(const std::string& filePath, WorldStaticAssets& outAssets)
{
    std::ifstream file(filePath);
    std::string loadedPath = filePath;

    if (!file.is_open())
    {
        std::vector<std::string> searchPaths = {
            filePath,
            "assets/world/" + filePath,
            "assets/" + filePath,
            "../" + filePath,
            "../assets/world/" + filePath,
            "../assets/" + filePath,
            "front-end/" + filePath,
            "../front-end/" + filePath
        };

        for (const auto& p : searchPaths)
        {
            file.open(p);
            if (file.is_open())
            {
                loadedPath = p;
                break;
            }
            file.clear();
        }
    }

    if (!file.is_open())
    {
        std::cerr << "[AssetManager Error] Could not open JSON file: " << filePath << std::endl;
        return false;
    }

    std::cout << "[AssetManager] Loaded JSON file from: " << loadedPath << std::endl;

    json j;
    try
    {
        file >> j;
    }
    catch (const json::parse_error& e)
    {
        std::cerr << "JSON Parse Error: " << e.what() << "\n";
        return false;
    }

    outAssets.count = 0;

    if (!j.is_array()) return false;

    for (const auto& item : j)
    {
        if (outAssets.count >= MAX_ASSETS) break;

        std::size_t idx = outAssets.count;

        if (item.contains("position") && item["position"].is_object())
        {
            outAssets.position[idx].x = item["position"].value("x", 0.0f);
            outAssets.position[idx].y = item["position"].value("y", 0.0f);
        }
        else
        {
            outAssets.position[idx].x = 0.0f;
            outAssets.position[idx].y = 0.0f;
        }

        outAssets.scale[idx]  = item.value("scale", 1.0f);
        outAssets.meshId[idx] = item.value("meshId", 0);
        outAssets.type[idx]   = item.value("type", 1);

        if (item.contains("textureId"))
        {
            outAssets.texturePath[idx] = item.value("textureId", "");
        }
        else
        {
            outAssets.texturePath[idx] = item.value("texturePath", "");
        }

        outAssets.count++;
    }

    return true;
}

bool AssetManager::loadAnimations(const std::string& jsonFilePath) {
    std::ifstream file(jsonFilePath);
    std::string resolvedJson = jsonFilePath;

    if (!file.is_open()) {
        std::vector<std::string> searchPaths = {
            jsonFilePath,
            "assets/" + jsonFilePath,
            "../" + jsonFilePath,
            "../assets/" + jsonFilePath
        };
        for (const auto& sp : searchPaths) {
            file.open(sp);
            if (file.is_open()) {
                resolvedJson = sp;
                break;
            }
            file.clear();
        }
    }

    if (!file.is_open()) {
        std::cerr << "[AssetManager Error] Could not open animations file: " << jsonFilePath << std::endl;
        return false;
    }

    nlohmann::json jsonData;
    try {
        file >> jsonData;
    } catch (const nlohmann::json::parse_error& e) {
        std::cerr << "[AssetManager Error] JSON Parse Error in " << resolvedJson << ": " << e.what() << "\n";
        return false;
    }

    auto parseAnimEntry = [&](const std::string& animKey, const nlohmann::json& animData) {
        AnimationConfig config;
        config.filename      = animData.value("filename", "");
        config.startFrame    = animData.value("startFrame", 0);
        config.endFrame      = animData.value("endFrame", 0);
        config.sheetColumns  = animData.value("sheetColumns", 1);
        config.sheetRows     = animData.value("sheetRows", 1);
        config.frameDuration = animData.value("frameDuration", 0.1f);
        config.looping       = animData.value("looping", true);

        config.textureID = loadTexture(config.filename);
        animationCache[animKey] = config;
        std::cout << "[AssetManager] Registered Animation: '" << animKey << "' [" << config.filename << "] frames " << config.startFrame << "-" << config.endFrame << "\n";
    };

    if (jsonData.is_object()) {
        // Preferred dictionary schema: { "walk": { ... }, "idle": { ... } }
        for (auto& [animName, animData] : jsonData.items()) {
            parseAnimEntry(animName, animData);
        }
    } else if (jsonData.is_array()) {
        // Fallback array schema: [ { "name": "walk", "filename": ... } ]
        int index = 0;
        for (const auto& item : jsonData) {
            std::string name = item.value("name", "");
            if (name.empty()) {
                name = item.value("filename", "anim_" + std::to_string(index));
            }
            parseAnimEntry(name, item);
            if (index == 0) {
                animationCache["default"] = animationCache[name];
                if (!animationCache.count("walk")) {
                    animationCache["walk"] = animationCache[name];
                }
            }
            index++;
        }
    }

    std::cout << "[AssetManager] Successfully loaded " << animationCache.size() << " animations.\n";
    return true;
}

Animation AssetManager::getAnimation(const std::string& name) const {
    auto it = animationCache.find(name);
    if (it != animationCache.end()) {
        return it->second.toAnimation();
    }
    // Fallback: check "walk" or first available animation
    if (!animationCache.empty()) {
        auto fallback = animationCache.find("walk");
        if (fallback != animationCache.end()) return fallback->second.toAnimation();
        return animationCache.begin()->second.toAnimation();
    }
    Animation emptyAnim;
    return emptyAnim;
}

bool AssetManager::hasAnimation(const std::string& name) const {
    return animationCache.find(name) != animationCache.end();
}

void AssetManager::unloadAll()
{
    for (auto& pair : textureCache)
    {
        GLuint id = pair.second;
        glDeleteTextures(1, &id);
    }
    textureCache.clear();
    animationCache.clear();
    std::cout << "[AssetManager] All GPU textures released.\n";
}

void AssetManager::printWorldStaticAssets(const WorldStaticAssets& assets) const
{
    std::cout << "[AssetManager] Total Static Assets Parsed: " << assets.count << "\n";
}
