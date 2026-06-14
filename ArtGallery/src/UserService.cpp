#include "UserService.h"
#include <fstream>
#include <cstring>
#include <cstdio>
#include <ctime>

static void getNow(char* buf) {
    time_t t = time(0);
    strftime(buf, 20, "%Y-%m-%d %H:%M:%S", localtime(&t));
}

int UserService::getNextId() {
    std::ifstream f(filename, std::ios::binary);
    if (!f) return 1;
    int mx = 0; User t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(User)))
        if (t.id > mx) mx = t.id;
    return mx + 1;
}

void UserService::hashPassword(const char* pass, char* out) {
    unsigned long h = 5381;
    for (int i = 0; pass[i]; i++)
        h = ((h << 5) + h) + (unsigned char)pass[i];
    sprintf(out, "h%lu", h);
}

bool UserService::findByEmail(const char* email, User& out) {
    std::ifstream f(filename, std::ios::binary);
    if (!f) return false;
    User t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(User)))
        if (strcmp(t.email, email) == 0) { out = t; return true; }
    return false;
}

bool UserService::updateRecord(const User& u) {
    std::fstream f(filename, std::ios::binary | std::ios::in | std::ios::out);
    if (!f) return false;
    User t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(User)))
        if (t.id == u.id) {
            f.seekp(-(int)sizeof(User), std::ios::cur);
            f.write(reinterpret_cast<const char*>(&u), sizeof(User));
            return true;
        }
    return false;
}

bool UserService::registerUser(const char* username, const char* email,
                                const char* password, User& result) {
    User ex;
    if (findByEmail(email, ex)) return false;
    result.id = getNextId();
    strncpy(result.username, username, 50);  result.username[50]  = 0;
    strncpy(result.email,    email,    255); result.email[255]    = 0;
    hashPassword(password, result.password_hash);
    result.bio[0]    = 0;
    result.avatar[0] = 0;
    strcpy(result.role, strcmp(email, "admin@gmail.com") == 0 ? "admin" : "user");
    getNow(result.created_at);
    std::ofstream f(filename, std::ios::binary | std::ios::app);
    if (!f) return false;
    f.write(reinterpret_cast<const char*>(&result), sizeof(User));
    return true;
}

bool UserService::login(const char* email, const char* password, User& result) {
    User u;
    if (!findByEmail(email, u)) return false;
    if (strcmp(u.role, "blocked") == 0) return false;
    char h[256]; hashPassword(password, h);
    if (strcmp(u.password_hash, h) != 0) return false;
    result = u; return true;
}

bool UserService::getProfile(int id, User& result) {
    std::ifstream f(filename, std::ios::binary);
    if (!f) return false;
    User t;
    while (f.read(reinterpret_cast<char*>(&t), sizeof(User)))
        if (t.id == id) { result = t; return true; }
    return false;
}

bool UserService::updateProfile(int id, const char* bio, const char* avatar, User& result) {
    if (!getProfile(id, result)) return false;
    strncpy(result.bio, bio, 500); result.bio[500] = 0;
    if (avatar && strlen(avatar) > 0) {
        strncpy(result.avatar, avatar, 255); result.avatar[255] = 0;
    }
    return updateRecord(result);
}

bool UserService::blockUser(int id) {
    User u;
    if (!getProfile(id, u)) return false;
    strcpy(u.role, "blocked");
    return updateRecord(u);
}

bool UserService::deleteUser(int id) {
    const char* tmp = "data/users_tmp.dat";
    std::ifstream fin(filename, std::ios::binary);
    std::ofstream fout(tmp, std::ios::binary);
    if (!fin || !fout) return false;
    bool found = false; User t;
    while (fin.read(reinterpret_cast<char*>(&t), sizeof(User))) {
        if (t.id == id) { found = true; continue; }
        fout.write(reinterpret_cast<const char*>(&t), sizeof(User));
    }
    fin.close(); fout.close();
    std::remove(filename); std::rename(tmp, filename);
    return found;
}

int UserService::getAllUsers(User* out, int max) {
    std::ifstream f(filename, std::ios::binary);
    if (!f) return 0;
    int c = 0;
    while (c < max && f.read(reinterpret_cast<char*>(&out[c]), sizeof(User))) c++;
    return c;
}
