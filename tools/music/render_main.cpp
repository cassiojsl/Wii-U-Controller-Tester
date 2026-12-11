// Renders the app's songs to WAV files so they can be heard without a Wii U.
//   make music  ->  build/music/<n>_<name>.wav (two loops each)
#include <cctype>
#include <cstdio>
#include <string>
#include <vector>
#include "core/music.hpp"

namespace {
void put32(FILE* f, uint32_t v) { std::fwrite(&v, 4, 1, f); }
void put16(FILE* f, uint16_t v) { std::fwrite(&v, 2, 1, f); }

bool writeWav(const std::string& path, const std::vector<int16_t>& pcm, int rate) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return false;
    const uint32_t bytes = (uint32_t)(pcm.size() * 2);
    std::fwrite("RIFF", 1, 4, f); put32(f, 36 + bytes); std::fwrite("WAVE", 1, 4, f);
    std::fwrite("fmt ", 1, 4, f); put32(f, 16); put16(f, 1); put16(f, 2);
    put32(f, rate); put32(f, rate * 4); put16(f, 4); put16(f, 16);
    std::fwrite("data", 1, 4, f); put32(f, bytes);
    std::fwrite(pcm.data(), 2, pcm.size(), f);
    std::fclose(f);
    return true;
}

// "Neon Forge" -> "neon_forge"
std::string fileName(const char* name) {
    std::string s;
    for (const char* p = name; *p; ++p) s += *p == ' ' ? '_' : (char)std::tolower((unsigned char)*p);
    return s;
}
}  // namespace

int main() {
    const int rate = 48000;
    const std::vector<const Song*>& songs = playlistSongs();
    for (size_t i = 0; i < songs.size(); ++i) {
        const int frames = (int)(songSeconds(*songs[i]) * 2 * rate);
        std::vector<int16_t> pcm((size_t)frames * 2);
        Synth(*songs[i], rate).render(pcm.data(), frames);
        const std::string path = "build/music/" + std::to_string(i + 1) + "_" + fileName(songs[i]->name) + ".wav";
        if (!writeWav(path, pcm, rate)) return 1;
        std::printf("wrote %s (%.1f s)\n", path.c_str(), frames / (double)rate);
    }
    return 0;
}
