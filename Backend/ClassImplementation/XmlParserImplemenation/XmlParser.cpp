#include "XmlParser.h"

#include <cctype>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

// ---------------------------------------------------------------------------
// Helpers (file-local)
// ---------------------------------------------------------------------------
namespace
{
    // Element children only (ignores text, comments, etc.)
    std::vector<pugi::xml_node> elementsOf(const pugi::xml_node& node)
    {
        std::vector<pugi::xml_node> result;
        for (pugi::xml_node child : node.children())
        {
            if (child.type() == pugi::node_element)
                result.push_back(child);
        }
        return result;
    }

    // xs:integer -> optional sign, digits only, surrounding whitespace allowed
    bool isInteger(const std::string& raw)
    {
        size_t start = 0, end = raw.size();
        while (start < end && std::isspace(static_cast<unsigned char>(raw[start]))) ++start;
        while (end > start && std::isspace(static_cast<unsigned char>(raw[end - 1]))) --end;
        if (start == end) return false;

        if (raw[start] == '+' || raw[start] == '-') ++start;
        if (start == end) return false;

        for (size_t i = start; i < end; ++i)
        {
            if (!std::isdigit(static_cast<unsigned char>(raw[i]))) return false;
        }
        return true;
    }

    // <Collective> with 1..n <quantitive>. If numeric, each needs @name and an integer value.
    bool validateCollective(const pugi::xml_node& collective, bool numeric,
                            const std::string& context, std::string& error)
    {
        std::vector<pugi::xml_node> items = elementsOf(collective);
        if (items.empty())
        {
            error = context + ": <Collective> must contain at least one <quantitive>";
            return false;
        }
        for (const pugi::xml_node& item : items)
        {
            if (std::string(item.name()) != "quantitive")
            {
                error = context + ": unexpected element <" + item.name() + "> in <Collective>";
                return false;
            }
            if (numeric)
            {
                if (!item.attribute("name"))
                {
                    error = context + ": <quantitive> is missing the required 'name' attribute";
                    return false;
                }
                if (!isInteger(item.text().as_string()))
                {
                    error = context + ": <quantitive name=\"" + item.attribute("name").value() +
                            "\"> must contain an integer";
                    return false;
                }
            }
        }
        return true;
    }

    bool validateMedia(const pugi::xml_node& media, const std::string& context, std::string& error)
    {
        std::vector<pugi::xml_node> parts = elementsOf(media);
        if (parts.size() != 2 ||
            std::string(parts[0].name()) != "title" ||
            std::string(parts[1].name()) != "Collective")
        {
            error = context + ": <Media> must contain exactly <title> followed by <Collective>";
            return false;
        }
        return validateCollective(parts[1], true, context + " / Media '" +
                                  parts[0].text().as_string() + "'", error);
    }

    bool validateCategory(const pugi::xml_node& category, std::string& error)
    {
        if (!category.attribute("title"))
        {
            error = "<Category> is missing the required 'title' attribute";
            return false;
        }
        const std::string context = std::string("Category '") + category.attribute("title").value() + "'";

        std::vector<pugi::xml_node> parts = elementsOf(category);
        if (parts.size() != 2 ||
            std::string(parts[0].name()) != "Collective" ||
            std::string(parts[1].name()) != "Medium")
        {
            error = context + ": <Category> must contain exactly <Collective> followed by <Medium>";
            return false;
        }

        if (!validateCollective(parts[0], false, context, error))
            return false;

        // <Media> is minOccurs="0" in the schema, so an empty <Medium> is valid
        for (const pugi::xml_node& media : elementsOf(parts[1]))
        {
            if (std::string(media.name()) != "Media")
            {
                error = context + ": unexpected element <" + media.name() + "> in <Medium>";
                return false;
            }
            if (!validateMedia(media, context, error))
                return false;
        }
        return true;
    }

    void clearChildren(pugi::xml_node node)
    {
        while (node.first_child())
            node.remove_child(node.first_child());
    }
}

// ---------------------------------------------------------------------------
// Singleton
// ---------------------------------------------------------------------------
XmlParser& XmlParser::getInstance()
{
    static XmlParser instance;   // created on first use, thread-safe in C++11+
    return instance;
}

// ---------------------------------------------------------------------------
// Filename
// ---------------------------------------------------------------------------
void XmlParser::setFilename(const std::string& newFilename)
{
    filename = newFilename;
    doc.reset();
    loaded = false;
}

const std::string& XmlParser::getFilename() const
{
    return filename;
}

const std::string& XmlParser::getLastError() const
{
    return lastError;
}

bool XmlParser::fail(const std::string& message)
{
    lastError = message;
    return false;
}

// ---------------------------------------------------------------------------
// Loading / validation
// ---------------------------------------------------------------------------
bool XmlParser::load()
{
    if (filename.empty())
        return fail("No filename set");

    doc.reset();
    loaded = false;

    pugi::xml_parse_result result = doc.load_file(filename.c_str());
    if (!result)
    {
        return fail("Could not parse '" + filename + "': " + result.description() +
                    " (offset " + std::to_string(result.offset) + ")");
    }

    std::string error;
    if (!validateDocument(doc, error))
    {
        doc.reset();
        return fail("'" + filename + "' does not match the schema: " + error);
    }

    loaded = true;
    lastError.clear();
    return true;
}

bool XmlParser::validate()
{
    if (filename.empty())
        return fail("No filename set");

    pugi::xml_document temp;
    pugi::xml_parse_result result = temp.load_file(filename.c_str());
    if (!result)
        return fail(std::string("Could not parse file: ") + result.description());

    std::string error;
    if (!validateDocument(temp, error))
        return fail(error);

    lastError.clear();
    return true;
}

bool XmlParser::ensureLoaded()
{
    return loaded || load();
}

// Mirrors schema.xsd. pugixml has no XSD support, so the rules are checked by hand.
bool XmlParser::validateDocument(const pugi::xml_document& document, std::string& error)
{
    pugi::xml_node root = document.document_element();
    if (!root || std::string(root.name()) != "document")
    {
        error = "root element must be <document>";
        return false;
    }

    for (const pugi::xml_node& child : elementsOf(root))
    {
        if (std::string(child.name()) != "Category")
        {
            error = std::string("unexpected element <") + child.name() + "> in <document>";
            return false;
        }
        if (!validateCategory(child, error))
            return false;
    }
    return true;
}

// Validate, then save. If invalid, roll back by reloading the file from disk.
bool XmlParser::commit()
{
    std::string error;
    if (!validateDocument(doc, error))
    {
        const std::string message = "Change rejected, it would make the document invalid: " + error;
        load();                       // roll back to what is on disk
        return fail(message);
    }

    if (!doc.save_file(filename.c_str(), "    "))
    {
        const std::string message = "Could not write '" + filename + "'";
        load();
        return fail(message);
    }

    lastError.clear();
    return true;
}

// ---------------------------------------------------------------------------
// Lookup helpers
// ---------------------------------------------------------------------------
pugi::xml_node XmlParser::findCategory(const std::string& title)
{
    for (pugi::xml_node category : doc.document_element().children("Category"))
    {
        if (title == category.attribute("title").value())
            return category;
    }
    return pugi::xml_node();
}

pugi::xml_node XmlParser::findMedia(pugi::xml_node categoryNode, const std::string& title)
{
    for (pugi::xml_node media : categoryNode.child("Medium").children("Media"))
    {
        if (title == media.child("title").text().as_string())
            return media;
    }
    return pugi::xml_node();
}

// ---------------------------------------------------------------------------
// Category
// ---------------------------------------------------------------------------
std::vector<std::string> XmlParser::getAllCategories()
{
    std::vector<std::string> titles;
    if (!ensureLoaded())
        return titles;

    for (pugi::xml_node category : doc.document_element().children("Category"))
        titles.push_back(category.attribute("title").value());

    return titles;
}

std::unique_ptr<Category> XmlParser::loadCategory(const std::string& categoryTitle)
{
    if (!ensureLoaded())
        return nullptr;

    pugi::xml_node categoryNode = findCategory(categoryTitle);
    if (!categoryNode)
    {
        fail("Category '" + categoryTitle + "' not found");
        return nullptr;
    }

    std::unordered_set<std::string> collective;
    for (pugi::xml_node item : categoryNode.child("Collective").children("quantitive"))
        collective.insert(item.text().as_string());

    return std::make_unique<Category>(categoryTitle, collective);
}

bool XmlParser::createCategory(const Category& category)
{
    if (!ensureLoaded())
        return false;

    const std::string categoryTitle = category.getTitle();
    if (findCategory(categoryTitle))
        return fail("Category '" + categoryTitle + "' already exists");

    const auto& collective = category.getCollective();
    if (collective.empty())
        return fail("Category '" + categoryTitle + "' must contain at least one collection value");

    pugi::xml_node categoryNode = doc.document_element().append_child("Category");
    categoryNode.append_attribute("title") = categoryTitle.c_str();

    pugi::xml_node collectiveNode = categoryNode.append_child("Collective");
    for (const std::string& key : collective)
        collectiveNode.append_child("quantitive").text().set(key.c_str());

    categoryNode.append_child("Medium");
    return commit();
}

bool XmlParser::removeCategory(const std::string& categoryTitle)
{
    if (!ensureLoaded())
        return false;

    pugi::xml_node categoryNode = findCategory(categoryTitle);
    if (!categoryNode)
        return fail("Category '" + categoryTitle + "' not found");

    doc.document_element().remove_child(categoryNode);
    return commit();
}

bool XmlParser::updateCategory(const Category& category)
{
    if (!ensureLoaded())
        return false;

    pugi::xml_node categoryNode = findCategory(const_cast<Category&>(category).getTitle());
    if (!categoryNode)
        return fail("Category '" + const_cast<Category&>(category).getTitle() + "' not found");

    pugi::xml_node collectiveNode = categoryNode.child("Collective");
    clearChildren(collectiveNode);
    for (const std::string& key : category.getCollective())
        collectiveNode.append_child("quantitive").text().set(key.c_str());

    return commit();
}

// ---------------------------------------------------------------------------
// Media
// ---------------------------------------------------------------------------
std::unique_ptr<Media> XmlParser::createMedia(Category* category, const std::string& mediaTitle)
{
    if (!category)
    {
        fail("createMedia: category is null");
        return nullptr;
    }
    if (!ensureLoaded())
        return nullptr;

    const std::string categoryTitle = category->getTitle();
    pugi::xml_node categoryNode = findCategory(categoryTitle);
    if (!categoryNode)
    {
        fail("Category '" + categoryTitle + "' not found");
        return nullptr;
    }

    pugi::xml_node mediaNode = findMedia(categoryNode, mediaTitle);
    if (!mediaNode)
    {
        fail("Media '" + mediaTitle + "' not found in category '" + categoryTitle + "'");
        return nullptr;
    }

    std::unordered_map<std::string, int> collective;
    for (pugi::xml_node item : mediaNode.child("Collective").children("quantitive"))
        collective[item.attribute("name").value()] = item.text().as_int();

    return std::make_unique<Media>(mediaTitle, collective, category);
}

bool XmlParser::removeMedia(const std::string& categoryTitle, const std::string& mediaTitle)
{
    if (!ensureLoaded())
        return false;

    pugi::xml_node categoryNode = findCategory(categoryTitle);
    if (!categoryNode)
        return fail("Category '" + categoryTitle + "' not found");

    pugi::xml_node mediaNode = findMedia(categoryNode, mediaTitle);
    if (!mediaNode)
        return fail("Media '" + mediaTitle + "' not found in category '" + categoryTitle + "'");

    // <Media> is minOccurs="0", so removing the last one is allowed.
    categoryNode.child("Medium").remove_child(mediaNode);
    return commit();
}

bool XmlParser::updateMedia(const Media& media)
{
    if (!ensureLoaded())
        return false;

    const Category* category = media.getCategory();
    if (!category)
        return fail("updateMedia: media has no category");

    const std::string categoryTitle = const_cast<Category*>(category)->getTitle();
    pugi::xml_node categoryNode = findCategory(categoryTitle);
    if (!categoryNode)
        return fail("Category '" + categoryTitle + "' not found");

    const std::string mediaTitle = const_cast<Media&>(media).getTitle();
    pugi::xml_node mediaNode = findMedia(categoryNode, mediaTitle);
    if (!mediaNode)
        mediaNode = categoryNode.child("Medium").append_child("Media");   // add if new

    // Rebuild in schema order: <title> then <Collective>
    clearChildren(mediaNode);
    mediaNode.append_child("title").text().set(mediaTitle.c_str());

    pugi::xml_node collectiveNode = mediaNode.append_child("Collective");
    for (const auto& entry : media.getCollective())
    {
        pugi::xml_node item = collectiveNode.append_child("quantitive");
        item.append_attribute("name") = entry.first.c_str();
        item.text().set(entry.second);
    }

    return commit();
}
