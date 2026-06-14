#ifndef TAGSERVICE_H
#define TAGSERVICE_H

#include "ArtworkService.h"
#include <string>

class TagService {
private:
    ArtworkService& artSvc;
    std::string tagsFile;
    std::string baseDir;

    static bool eqCI(const char* a, const char* b);
    static bool tagListContains(const char* hay, const char* needle);

public:
    explicit TagService(ArtworkService& svc);

    void init(const std::string& dir);

    void saveTags(const std::string& tagsStr);

    int getAllTags(char result[][64], int maxTags);

    int searchByTag(const char* tag, Artwork* out, int max);
};

#endif
