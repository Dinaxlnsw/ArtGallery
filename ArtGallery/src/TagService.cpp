#include "TagService.h"
#include <fstream>
#include <cstring>
#include <cctype>
#include <sstream>
#include <vector>

TagService::TagService(ArtworkService& svc) : artSvc(svc) {}

void TagService::init(const std::string& dir) {
    baseDir  = dir;
    tagsFile = dir + "data/tags.dat";
}

// ── helpers ───────────────────────────────────────────────────

static void trimStr(std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    s = (a == std::string::npos) ? "" : s.substr(a, b - a + 1);
}

bool TagService::eqCI(const char* a, const char* b) {
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return false;
        ++a; ++b;
    }
    return *a == '\0' && *b == '\0';
}

bool TagService::tagListContains(const char* hay, const char* needle) {
    if (!hay || !needle || !*needle) return false;
    std::istringstream ss(hay);
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        trimStr(tok);
        if (eqCI(tok.c_str(), needle)) return true;
    }
    return false;
}

// ── saveTags ──────────────────────────────────────────────────

void TagService::saveTags(const std::string& tagsStr) {
    if (tagsStr.empty()) return;

    std::vector<std::string> incoming;
    {
        std::istringstream ss(tagsStr);
        std::string tok;
        while (std::getline(ss, tok, ',')) {
            trimStr(tok);
            if (!tok.empty() && tok.size() <= 63)
                incoming.push_back(tok);
        }
    }
    if (incoming.empty()) return;

    std::vector<std::string> existing;
    {
        std::ifstream fin(tagsFile);
        std::string line;
        while (std::getline(fin, line)) {
            trimStr(line);
            if (!line.empty()) existing.push_back(line);
        }
    }

    bool changed = false;
    for (const std::string& t : incoming) {
        bool dup = false;
        for (const std::string& e : existing)
            if (eqCI(t.c_str(), e.c_str())) { dup = true; break; }
        if (!dup) { existing.push_back(t); changed = true; }
    }

    if (!changed) return;
    std::ofstream fout(tagsFile, std::ios::trunc);
    for (const std::string& e : existing) fout << e << "\n";
}

// ── getAllTags ────────────────────────────────────────────────

int TagService::getAllTags(char result[][64], int maxTags) {
    std::ifstream fin(tagsFile);
    if (!fin) return 0;
    int count = 0;
    std::string line;
    while (count < maxTags && std::getline(fin, line)) {
        trimStr(line);
        if (!line.empty() && line.size() <= 63) {
            strncpy(result[count], line.c_str(), 63);
            result[count][63] = '\0';
            ++count;
        }
    }
    return count;
}

// ── searchByTag ───────────────────────────────────────────────

int TagService::searchByTag(const char* tag, Artwork* out, int max) {
    if (!tag || !*tag) return 0;

    std::string cleanTag = tag;
    trimStr(cleanTag);
    if (cleanTag.empty()) return 0;

    std::vector<Artwork> all(500);
    int cnt = artSvc.getAll(all.data(), 500);
    int c = 0;
    for (int i = 0; i < cnt && c < max; i++) {
        if (all[i].is_draft) continue;
        if (tagListContains(all[i].tags, cleanTag.c_str()))
            out[c++] = all[i];
    }
    return c;
}
