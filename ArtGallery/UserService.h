#ifndef USERSERVICE_H
#define USERSERVICE_H

struct User {
    int  id;
    char username[51];
    char email[256];
    char password_hash[256];
    char bio[501];
    char avatar[256];
    char role[10];      // "user" | "admin" | "blocked"
    char created_at[20];
};

class UserService {
private:
    const char* filename = "data/users.dat";
    int  getNextId();
    void hashPassword(const char* pass, char* out);
    bool findByEmail(const char* email, User& out);
    bool updateRecord(const User& u);
public:
    bool registerUser(const char* username, const char* email,
                      const char* password, User& result);
    bool login(const char* email, const char* password, User& result);
    bool getProfile(int id, User& result);
    bool updateProfile(int id, const char* bio, const char* avatar, User& result);
    bool blockUser(int id);
    bool deleteUser(int id);
    int  getAllUsers(User* out, int max);
};

#endif
