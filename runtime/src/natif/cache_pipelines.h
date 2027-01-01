// Cache de pipelines Vulkan gardé d'un lancement à l'autre (<données>/pipelines.cache) : moins d'à-coups au premier passage.
// Fichier : empreinte (8 octets) puis données du pilote. Illisible, abîmé, ou d'un autre GPU ou pilote : ignoré et refait.
#pragma once
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace wk::natif {

inline uint64_t EmpreinteCache(const uint8_t* p, size_t n) {   // FNV-1a : fichier abîmé, pas une protection contre un attaquant
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; i++) h = (h ^ p[i]) * 1099511628211ull;
    return h;
}
inline std::vector<uint8_t> LireCachePipelines(const std::string& chemin, const VkPhysicalDeviceProperties& gpu) {
    std::error_code ec;
    const auto taille = std::filesystem::file_size(chemin, ec);
    if (ec || taille < 8 + sizeof(VkPipelineCacheHeaderVersionOne) || taille > (256u << 20)) return {};
    std::ifstream f(chemin, std::ios::binary);
    std::vector<uint8_t> b(static_cast<size_t>(taille));
    if (!f.read(reinterpret_cast<char*>(b.data()), std::streamsize(b.size()))) return {};
    uint64_t h;
    memcpy(&h, b.data(), 8);
    b.erase(b.begin(), b.begin() + 8);
    VkPipelineCacheHeaderVersionOne e;
    memcpy(&e, b.data(), sizeof e);
    if (h != EmpreinteCache(b.data(), b.size()) || e.headerVersion != VK_PIPELINE_CACHE_HEADER_VERSION_ONE ||
        e.vendorID != gpu.vendorID || e.deviceID != gpu.deviceID || memcmp(e.pipelineCacheUUID, gpu.pipelineCacheUUID, VK_UUID_SIZE))
        return {};
    return b;
}
inline bool EcrireCachePipelines(const std::string& chemin, const std::vector<uint8_t>& b) {
    const std::string tmp = chemin + ".tmp";
    const uint64_t h = EmpreinteCache(b.data(), b.size());
    std::error_code ec;
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        f.write(reinterpret_cast<const char*>(&h), 8);
        f.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
        f.close();
        if (!f) { std::filesystem::remove(tmp, ec); return false; }
    }
    std::filesystem::rename(tmp, chemin, ec);
    return !ec;
}

}  // namespace wk::natif
