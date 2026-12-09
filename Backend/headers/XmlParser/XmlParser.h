#ifndef XMLPARSER_H
#define XMLPARSER_H

#include <memory>
#include <string>
#include <vector>

#include "pugixml.hpp"
#include "Category.h"
#include "Media.h"

/**
 * Singleton that reads/writes the media XML file (see schema.xsd).
 *
 * Every mutating function (remove*, update*) changes the in-memory DOM,
 * validates it against the schema rules and, if valid, writes it to disk.
 * If the change would make the document invalid, it is rolled back
 * (the file is reloaded) and the function returns false; the reason is
 * available from getLastError().
 */
class XmlParser
{
public:
    // ---- singleton ----
    static XmlParser& getInstance();
    XmlParser(const XmlParser&) = delete;
    XmlParser& operator=(const XmlParser&) = delete;

    // ---- filename (private member, accessed only through these) ----
    void setFilename(const std::string& filename);
    const std::string& getFilename() const;

    // ---- loading / validation ----
    bool load();                      // parse + validate the file, keep DOM in memory
    bool validate();                  // validate the file on disk without touching the DOM
    const std::string& getLastError() const;

    // ---- Category ----
    std::vector<std::string> getAllCategories();                   // e.g. {"books", "movies"}
    std::unique_ptr<Category> loadCategory(const std::string& categoryTitle); // loads an existing category
    bool createCategory(const Category& category);                           // adds a category if its title is new
    bool removeCategory(const std::string& categoryTitle);         // removes the Category element
    bool updateCategory(const Category& category);                 // rewrites its Collective list

    // ---- Media ----
    std::unique_ptr<Media> createMedia(Category* category, const std::string& mediaTitle);
    bool removeMedia(const std::string& categoryTitle, const std::string& mediaTitle);
    bool updateMedia(const Media& media);                          // updates, or adds if not present

private:
    XmlParser() = default;
    ~XmlParser() = default;

    bool ensureLoaded();
    bool commit();                                                  // validate + save, or roll back
    bool fail(const std::string& message);

    pugi::xml_node findCategory(const std::string& title);
    pugi::xml_node findMedia(pugi::xml_node categoryNode, const std::string& title);

    static bool validateDocument(const pugi::xml_document& document, std::string& error);

    std::string filename;
    pugi::xml_document doc;
    bool loaded = false;
    std::string lastError;
};

#endif
