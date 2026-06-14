#ifndef ARTWORKSERVICE_H
#define ARTWORKSERVICE_H

#include <string>

struct Artwork {
    int  id;
    int  user_id;
    char author_name[51];
    char title[256];
    char description[2001];
    char image_url[256];
    char category[50];
    char tags[500];
    int  likes_count;
    int  comments_count;
    bool is_draft;
    char created_at[20];
};

struct Comment {
    int  id;
    int  user_id;
    int  artwork_id;
    char username[51];
    char content[1001];
    char created_at[20];
};

struct Like {
    int  id;
    int  user_id;
    int  artwork_id;
    char created_at[20];
};

struct Collection {
    int  id;
    int  user_id;
    char title[256];
    char description[1001];
    bool is_private;
    char created_at[20];
};

// ---- ArtworkService ----
class ArtworkService {
private:
    std::string baseDir;
    std::string artFile;
    std::string commentFile;
    std::string likeFile;
    int  getNextArtId();
    int  getNextCommentId();
    int  getNextLikeId();
    bool findByIdInternal(int id, Artwork& out);
    bool updateArtworkRecord(const Artwork& a);
    bool containsCI(const char* hay, const char* needle);
public:
    void init(const std::string& dir) {
        baseDir     = dir;
        artFile     = dir + "data/artworks.dat";
        commentFile = dir + "data/comments.dat";
        likeFile    = dir + "data/likes.dat";
    }
    bool createArtwork(int userId, const char* authorName, const char* title,
                       const char* desc, const char* imageUrl,
                       const char* category, const char* tags,
                       bool isDraft, Artwork& result);
    bool updateArtwork(const Artwork& a);
    int  getAll(Artwork* out, int max);
    int  getByUserId(int uid, Artwork* out, int max);
    bool getById(int id, Artwork& out);
    int  searchByTitle(const char* q, Artwork* out, int max);
    bool deleteArtwork(int id);

    bool toggleLike(int userId, int artId, bool& liked);
    bool isLiked(int userId, int artId);

    bool addComment(int userId, int artId, const char* username,
                    const char* content, Comment& result);
    int  getComments(int artId, Comment* out, int max);
    bool getCommentById(int id, Comment& out);
    bool deleteComment(int id);
};

// ---- CollectionService ----
class CollectionService {
private:
    std::string filename;
    int getNextId();
public:
    void init(const std::string& dir) {
        filename = dir + "data/collections.dat";
    }
    bool createCollection(int userId, const char* title,
                          const char* desc, bool isPrivate, Collection& result);
    int  getByUserId(int uid, Collection* out, int max);
    bool getById(int id, Collection& out);
    bool deleteCollection(int id);
};

#endif
