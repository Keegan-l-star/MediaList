#ifndef MEDIA_H
#define MEDIA_H

#include <string>
#include <unordered_map>
#include "Category.h"

class Media{
    private:
        std::string title;
        std::unordered_map<std::string, int> collective;
        Category* category;
    public:
        Media(std::string title, std::unordered_map<std::string, int> collective, Category* category);
        ~Media();
        bool remove();
        bool setTitle(std::string title);
        void updateCollection(std::string key, int newVal);
        bool removeCollection(std::string key);
        bool addCollection(std::string key);
        std::string getTitle() const;
        const std::unordered_map<std::string, int>& getCollective() const;                             
        Category* getCategory() const;                                                                   
        std::string view();
};

#endif