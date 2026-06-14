#include "ArtworkService.h"
#include <fstream>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <cctype>

static void getNow(char* buf) {
    time_t t = time(0);
    strftime(buf, 20, "%Y-%m-%d %H:%M:%S", localtime(&t));
}

bool ArtworkService::containsCI(const char* hay, const char* needle) {
    if (!hay || !needle) return false;
    char h[2048] = {}, n[512] = {};
    for (int i = 0; hay[i] && i < 2047; i++)   h[i] = tolower((unsigned char)hay[i]);
    for (int i = 0; needle[i] && i < 511; i++)  n[i] = tolower((unsigned char)needle[i]);
    return strstr(h, n) != nullptr;
}


int ArtworkService::getNextArtId() {
    std::ifstream f(artFile, std::ios::binary);
    if (!f) return 1;
    int mx = 0; Artwork t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Artwork)))
        if (t.id > mx) mx = t.id;
    return mx + 1;
}

bool ArtworkService::findByIdInternal(int id, Artwork& out) {
    std::ifstream f(artFile, std::ios::binary);
    if (!f) return false;
    Artwork t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Artwork)))
        if (t.id == id) { out = t; return true; }
    return false;
}

bool ArtworkService::updateArtworkRecord(const Artwork& a) {
    std::fstream f(artFile, std::ios::binary | std::ios::in | std::ios::out);
    if (!f) return false;
    Artwork t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Artwork)))
        if (t.id == a.id) {
            f.seekp(-(int)sizeof(Artwork), std::ios::cur);
            f.write(reinterpret_cast<const char*>(&a), sizeof(Artwork));
            return true;
        }
    return false;
}

bool ArtworkService::updateArtwork(const Artwork& a) {
    return updateArtworkRecord(a);
}

bool ArtworkService::createArtwork(int userId, const char* authorName, const char* title,
                                    const char* desc, const char* imageUrl,
                                    const char* category, const char* tags,
                                    bool isDraft, Artwork& result) {
    result.id = getNextArtId();
    result.user_id = userId;
    strncpy(result.author_name,  authorName, 50);   result.author_name[50]   = 0;
    strncpy(result.title,        title,      255);  result.title[255]        = 0;
    strncpy(result.description,  desc,       2000); result.description[2000] = 0;
    strncpy(result.image_url,    imageUrl,   255);  result.image_url[255]    = 0;
    strncpy(result.category,     category,   49);   result.category[49]      = 0;
    strncpy(result.tags,         tags,       499);  result.tags[499]         = 0;
    result.likes_count    = 0;
    result.comments_count = 0;
    result.is_draft       = isDraft;
    getNow(result.created_at);
    std::ofstream f(artFile, std::ios::binary | std::ios::app);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(&result), sizeof(Artwork));
    return true;
}

int ArtworkService::getAll(Artwork* out, int max) {
    std::ifstream f(artFile, std::ios::binary);
    if (!f) return 0;
    int c = 0;
    while (c < max && f.read(reinterpret_cast<char*>(&out[c]), sizeof(Artwork))) c++;
    return c;
}

int ArtworkService::getByUserId(int uid, Artwork* out, int max) {
    std::ifstream f(artFile, std::ios::binary);
    if (!f) return 0;
    int c = 0; Artwork t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Artwork)))
        if (t.user_id == uid && c < max) out[c++] = t;
    return c;
}

bool ArtworkService::getById(int id, Artwork& out) {
    return findByIdInternal(id, out);
}

int ArtworkService::searchByTitle(const char* q, Artwork* out, int max) {
    std::ifstream f(artFile, std::ios::binary);
    if (!f) return 0;
    int c = 0; Artwork t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Artwork)))
        if (!t.is_draft && containsCI(t.title, q) && c < max) out[c++] = t;
    return c;
}

bool ArtworkService::deleteArtwork(int id) {
    std::string tmp = baseDir + "data/artworks_tmp.dat";
    std::ifstream fin(artFile, std::ios::binary);
    std::ofstream fout(tmp, std::ios::binary);
    if (!fin || !fout) return false;
    bool found = false; Artwork t;
    while (fin.read(reinterpret_cast<char*>(&t), sizeof(Artwork))) {
        if (t.id == id) { found = true; continue; }
        fout.write(reinterpret_cast<const char*>(&t), sizeof(Artwork));
    }
    fin.close(); fout.close();
    std::remove(artFile.c_str()); std::rename(tmp.c_str(), artFile.c_str());
    return found;
}


int ArtworkService::getNextLikeId() {
    std::ifstream f(likeFile, std::ios::binary);
    if (!f) return 1;
    int mx = 0; Like t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Like)))
        if (t.id > mx) mx = t.id;
    return mx + 1;
}

bool ArtworkService::isLiked(int userId, int artId) {
    std::ifstream f(likeFile, std::ios::binary);
    if (!f) return false;
    Like t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Like)))
        if (t.user_id == userId && t.artwork_id == artId) return true;
    return false;
}

bool ArtworkService::toggleLike(int userId, int artId, bool& liked) {
    Artwork a;
    if (!findByIdInternal(artId, a)) return false;
    if (isLiked(userId, artId)) {
        std::string tmp = baseDir + "data/likes_tmp.dat";
        std::ifstream fin(likeFile, std::ios::binary);
        std::ofstream fout(tmp, std::ios::binary);
        Like t;
        while (fin.read(reinterpret_cast<char*>(&t), sizeof(Like)))
            if (!(t.user_id == userId && t.artwork_id == artId))
                fout.write(reinterpret_cast<const char*>(&t), sizeof(Like));
        fin.close(); fout.close();
        std::remove(likeFile.c_str()); std::rename(tmp.c_str(), likeFile.c_str());
        if (a.likes_count > 0) a.likes_count--;
        liked = false;
    } else {
        Like l; l.id = getNextLikeId(); l.user_id = userId; l.artwork_id = artId;
        getNow(l.created_at);
        std::ofstream f(likeFile, std::ios::binary | std::ios::app);
        f.write(reinterpret_cast<const char*>(&l), sizeof(Like));
        a.likes_count++;
        liked = true;
    }
    return updateArtworkRecord(a);
}


int ArtworkService::getNextCommentId() {
    std::ifstream f(commentFile, std::ios::binary);
    if (!f) return 1;
    int mx = 0; Comment t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Comment)))
        if (t.id > mx) mx = t.id;
    return mx + 1;
}

bool ArtworkService::addComment(int userId, int artId, const char* username,
                                 const char* content, Comment& result) {
    if (!content || strlen(content) == 0) return false;
    result.id = getNextCommentId();
    result.user_id    = userId;
    result.artwork_id = artId;
    strncpy(result.username, username, 50);   result.username[50]   = 0;
    strncpy(result.content,  content,  1000); result.content[1000]  = 0;
    getNow(result.created_at);
    Artwork a;
    if (findByIdInternal(artId, a)) { a.comments_count++; updateArtworkRecord(a); }
    std::ofstream f(commentFile, std::ios::binary | std::ios::app);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(&result), sizeof(Comment));
    return true;
}

int ArtworkService::getComments(int artId, Comment* out, int max) {
    std::ifstream f(commentFile, std::ios::binary);
    if (!f) return 0;
    int c = 0; Comment t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Comment)))
        if (t.artwork_id == artId && c < max) out[c++] = t;
    return c;
}

// NEW: look up a single comment by its id (for ownership check before delete)
bool ArtworkService::getCommentById(int id, Comment& out) {
    std::ifstream f(commentFile, std::ios::binary);
    if (!f) return false;
    Comment t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Comment)))
        if (t.id == id) { out = t; return true; }
    return false;
}

bool ArtworkService::deleteComment(int id) {
    std::string tmp = baseDir + "data/comments_tmp.dat";
    std::ifstream fin(commentFile, std::ios::binary);
    std::ofstream fout(tmp, std::ios::binary);
    if (!fin || !fout) return false;
    bool found = false; Comment t;
    while (fin.read(reinterpret_cast<char*>(&t), sizeof(Comment))) {
        if (t.id == id) { found = true; continue; }
        fout.write(reinterpret_cast<const char*>(&t), sizeof(Comment));
    }
    fin.close(); fout.close();
    std::remove(commentFile.c_str()); std::rename(tmp.c_str(), commentFile.c_str());

    if (found) {
    }
    return found;
}


int CollectionService::getNextId() {
    std::ifstream f(filename, std::ios::binary);
    if (!f) return 1;
    int mx = 0; Collection t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Collection)))
        if (t.id > mx) mx = t.id;
    return mx + 1;
}

bool CollectionService::createCollection(int userId, const char* title,
                                          const char* desc, bool isPrivate, Collection& result) {
    result.id = getNextId(); result.user_id = userId;
    strncpy(result.title,       title, 255);  result.title[255]        = 0;
    strncpy(result.description, desc,  1000); result.description[1000] = 0;
    result.is_private = isPrivate;
    time_t t = time(0); strftime(result.created_at, 20, "%Y-%m-%d %H:%M:%S", localtime(&t));
    std::ofstream f(filename, std::ios::binary | std::ios::app);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(&result), sizeof(Collection));
    return true;
}

int CollectionService::getByUserId(int uid, Collection* out, int max) {
    std::ifstream f(filename, std::ios::binary);
    if (!f) return 0;
    int c = 0; Collection t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Collection)))
        if (t.user_id == uid && c < max) out[c++] = t;
    return c;
}

bool CollectionService::getById(int id, Collection& out) {
    std::ifstream f(filename, std::ios::binary);
    if (!f) return false;
    Collection t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(Collection)))
        if (t.id == id) { out = t; return true; }
    return false;
}

bool CollectionService::deleteCollection(int id) {
    std::string tmp = filename.substr(0, filename.rfind('/') + 1) + "collections_tmp.dat";
    std::ifstream fin(filename, std::ios::binary);
    std::ofstream fout(tmp, std::ios::binary);
    if (!fin || !fout) return false;
    bool found = false; Collection t;
    while (fin.read(reinterpret_cast<char*>(&t), sizeof(Collection))) {
        if (t.id == id) { found = true; continue; }
        fout.write(reinterpret_cast<const char*>(&t), sizeof(Collection));
    }
    fin.close(); fout.close();
    std::remove(filename.c_str()); std::rename(tmp.c_str(), filename.c_str());
    return found;
}
