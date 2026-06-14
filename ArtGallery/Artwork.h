#ifndef ARTWORK_H
#define ARTWORK_H

#define _CRT_SECURE_NO_WARNINGS
#include <string>

struct Artwork {
    std::string id;
    std::string title;
    std::string author;
    std::string description;
    std::string category;
    std::string style;
    std::string mood;
    std::string image; 
    int likes = 0;
    double rating = 0.0;
};

#endif
