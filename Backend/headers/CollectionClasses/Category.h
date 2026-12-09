#ifndef CATEGORY_H
#define CATEGORY_H

#include <string>
#include <unordered_set>

class Category
{
private:
    std::string title;
    std::unordered_set<std::string> collective;
public:
    Category(/* args */);
    Category(std::string title);
    Category(std::string title, std::unordered_set<std::string> collective);
    ~Category();
    bool removeCollection(std::string key);
    bool addCollection(std::string key);
    void viewCollection();
    void viewMedia();
    bool addCollection(std::string key, std::string newKey);
    bool addMedia(std::string title);
    std::string getTitle() const;
    bool setTitle(std::string title);
    const std::unordered_set<std::string>& getCollective() const;
};

#endif
