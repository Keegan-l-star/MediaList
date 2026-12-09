#include "Media.h"

Media::Media(std::string title, std::unordered_map<std::string, int> collective, Category* category){
    this->title=title;
    this->collective=collective;
    this->category=nullptr;
    this->category=category;
}

Media::~Media(){

}
