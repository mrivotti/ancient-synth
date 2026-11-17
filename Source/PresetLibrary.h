#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <vector>
#include "Presets.h"

// The preset library: the factory presets built into the plugin, and the presets the player has saved.
// Nothing here draws anything, so it can all be tested without a window.
namespace ancient
{
// One preset in the list. A factory preset is an index into presetList; a user preset is a file.
struct PresetEntry
{
    juce::String name;
    juce::String category;      // "" for the Default patch
    bool user = false;
    int factoryIndex = -1;      // factory presets: the index in presetList
    juce::File file;            // user presets: where it is saved

    // The same preset: a factory and a user preset may share a name, so the kind counts too.
    bool sameAs (const PresetEntry& other) const
    {
        return user == other.user && name.equalsIgnoreCase (other.name);
    }
};

inline const char* const userPresetExtension = ".ancientpreset";
inline const char* const userPresetTag = "AncientSynthPreset";

class PresetLibrary
{
public:
    explicit PresetLibrary (juce::File directory = defaultDirectory())
        : folder (std::move (directory))
    {
        rescan();
    }

    // Where saved presets go: the user's application data folder, in "Ancient Synth/Presets".
    static juce::File defaultDirectory()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Ancient Synth")
                   .getChildFile ("Presets");
    }

    juce::File getDirectory() const { return folder; }

    void setDirectory (juce::File directory)
    {
        folder = std::move (directory);
        rescan();
    }

    const std::vector<PresetEntry>& entries() const noexcept { return list; }

    // Lists the factory presets, then reads the saved ones from the folder. Call it again after anything
    // changes the folder, such as a save made by another copy of the plugin.
    void rescan()
    {
        list.clear();

        for (int i = 0; i < numPresets; ++i)
        {
            PresetEntry entry;
            entry.name = presetList[i].name;
            entry.category = presetList[i].category;
            entry.factoryIndex = i;
            list.push_back (std::move (entry));
        }

        if (! folder.isDirectory())
            return;

        std::vector<PresetEntry> saved;
        for (const auto& file : folder.findChildFiles (juce::File::findFiles, false, juce::String ("*") + userPresetExtension))
        {
            // Only the name and category are read here; the sound is read when the preset is loaded.
            if (auto xml = juce::XmlDocument::parse (file))
                if (xml->hasTagName (userPresetTag) && xml->getStringAttribute ("name").isNotEmpty())
                {
                    PresetEntry entry;
                    entry.name = xml->getStringAttribute ("name");
                    entry.category = xml->getStringAttribute ("category");
                    entry.user = true;
                    entry.file = file;
                    saved.push_back (std::move (entry));
                }
        }

        std::sort (saved.begin(), saved.end(), [] (const PresetEntry& a, const PresetEntry& b)
                   { return a.name.compareIgnoreCase (b.name) < 0; });
        list.insert (list.end(), saved.begin(), saved.end());
    }

    // The index of a preset in entries(), or -1.
    int find (bool user, const juce::String& name) const
    {
        for (size_t i = 0; i < list.size(); ++i)
            if (list[i].user == user && list[i].name.equalsIgnoreCase (name))
                return (int) i;
        return -1;
    }

    // The categories to choose from when saving: the factory ones in their order, then any others in use.
    std::vector<juce::String> categories() const
    {
        std::vector<juce::String> result;
        auto add = [&result] (const juce::String& category)
        {
            if (category.isNotEmpty() && std::find (result.begin(), result.end(), category) == result.end())
                result.push_back (category);
        };

        for (const auto& entry : list)
            if (! entry.user)
                add (entry.category);

        std::vector<juce::String> extra;
        for (const auto& entry : list)
            if (entry.user && entry.category.isNotEmpty()
                && std::find (result.begin(), result.end(), entry.category) == result.end()
                && std::find (extra.begin(), extra.end(), entry.category) == extra.end())
                extra.push_back (entry.category);

        std::sort (extra.begin(), extra.end(), [] (const juce::String& a, const juce::String& b) { return a.compareIgnoreCase (b) < 0; });
        result.insert (result.end(), extra.begin(), extra.end());
        return result;
    }

    // A name that is safe as a file name, or an empty string if nothing is left of it.
    static juce::String cleanName (const juce::String& name)
    {
        auto cleaned = name.trim();
        for (auto c : juce::String ("/\\:*?\"<>|"))
            cleaned = cleaned.replaceCharacter (c, '-');
        while (cleaned.startsWithChar ('.'))
            cleaned = cleaned.substring (1);
        return cleaned.substring (0, 64).trim();
    }

    juce::File fileFor (const juce::String& name) const
    {
        return folder.getChildFile (cleanName (name) + userPresetExtension);
    }

    // Writes a preset file. `body` is the whole <AncientSynthPreset> element, with its name and category.
    bool writeUser (const juce::XmlElement& body, juce::String& error)
    {
        const auto name = cleanName (body.getStringAttribute ("name"));
        if (name.isEmpty())
        {
            error = "A preset needs a name.";
            return false;
        }

        if (! folder.createDirectory().wasOk())
        {
            error = "Could not create the preset folder:\n" + folder.getFullPathName();
            return false;
        }

        // Write beside the target and move it into place, so a failed write can't leave a half-written preset.
        const auto target = fileFor (name);
        const auto temporary = folder.getChildFile (target.getFileNameWithoutExtension() + ".tmp");
        if (! temporary.replaceWithText (body.toString()) || ! temporary.moveFileTo (target))
        {
            temporary.deleteFile();
            error = "Could not write " + target.getFullPathName();
            return false;
        }

        rescan();
        return true;
    }

    std::unique_ptr<juce::XmlElement> read (const PresetEntry& entry) const
    {
        if (! entry.user)
            return nullptr;
        auto xml = juce::XmlDocument::parse (entry.file);
        return xml != nullptr && xml->hasTagName (userPresetTag) ? std::move (xml) : nullptr;
    }

    bool remove (const PresetEntry& entry)
    {
        if (! entry.user || ! entry.file.deleteFile())
            return false;
        rescan();
        return true;
    }

    // Gives a saved preset a new name. Fails if another preset already has it.
    bool rename (const PresetEntry& entry, const juce::String& newName, juce::String& error)
    {
        const auto cleaned = cleanName (newName);
        if (cleaned.isEmpty())
        {
            error = "A preset needs a name.";
            return false;
        }

        // Another saved preset already has the name (the same preset renamed in letter case is fine).
        const auto existing = find (true, cleaned);
        if (existing >= 0 && list[(size_t) existing].file != entry.file)
        {
            error = "There is already a preset called \"" + cleaned + "\".";
            return false;
        }

        auto xml = read (entry);
        if (xml == nullptr)
        {
            error = "Could not read the preset.";
            return false;
        }

        xml->setAttribute ("name", cleaned);
        const auto oldFile = entry.file;
        if (! writeUser (*xml, error))
            return false;

        if (oldFile != fileFor (cleaned))
            oldFile.deleteFile();
        rescan();
        return true;
    }

private:
    juce::File folder;
    std::vector<PresetEntry> list;
};

//==============================================================================
// What the browser shows: the presets that pass the search, grouped by type, and moving through them.
struct PresetGroup
{
    juce::String name;          // "Default", "Bass", "Pad", ...
    std::vector<int> entries;   // indexes into PresetLibrary::entries(), in the order they are listed
};

struct PresetBrowserModel
{
    // Every word of the search must be somewhere in the name, the type, or the word "user" or "factory".
    static bool matches (const PresetEntry& entry, const juce::String& query)
    {
        const auto haystack = (entry.name + " " + entry.category + " " + (entry.user ? "user" : "factory")).toLowerCase();
        for (const auto& word : juce::StringArray::fromTokens (query.trim().toLowerCase(), " ", ""))
            if (word.isNotEmpty() && ! haystack.contains (word))
                return false;
        return true;
    }

    // The groups in the order they are shown: the Default patch, the factory types in their order, then any
    // other types the player has made. Inside a group, the factory presets in order, then the saved ones by name.
    static std::vector<PresetGroup> group (const std::vector<PresetEntry>& entries, const juce::String& query)
    {
        std::vector<juce::String> order { "" };
        for (const auto& entry : entries)
            if (! entry.user && std::find (order.begin(), order.end(), entry.category) == order.end())
                order.push_back (entry.category);

        std::vector<juce::String> extra;
        for (const auto& entry : entries)
            if (std::find (order.begin(), order.end(), entry.category) == order.end()
                && std::find (extra.begin(), extra.end(), entry.category) == extra.end())
                extra.push_back (entry.category);
        std::sort (extra.begin(), extra.end(), [] (const juce::String& a, const juce::String& b) { return a.compareIgnoreCase (b) < 0; });
        order.insert (order.end(), extra.begin(), extra.end());

        std::vector<PresetGroup> groups;
        for (const auto& category : order)
        {
            PresetGroup g;
            g.name = category.isEmpty() ? "Default" : category;

            // The library lists the factory presets first, then the saved ones by name: that is the order wanted.
            for (size_t i = 0; i < entries.size(); ++i)
                if (entries[i].category == category && matches (entries[i], query))
                    g.entries.push_back ((int) i);

            if (! g.entries.empty())
                groups.push_back (std::move (g));
        }
        return groups;
    }

    // The preset after (direction 1) or before (-1) `current`, going down through the groups in order and
    // wrapping at the ends. With nothing current, or the current one hidden by the search, it starts at an end.
    static int step (const std::vector<PresetGroup>& groups, int current, int direction)
    {
        std::vector<int> flat;
        for (const auto& g : groups)
            flat.insert (flat.end(), g.entries.begin(), g.entries.end());

        if (flat.empty())
            return -1;

        const auto at = std::find (flat.begin(), flat.end(), current);
        if (at == flat.end())
            return direction >= 0 ? flat.front() : flat.back();

        const int n = (int) flat.size();
        const int position = (int) (at - flat.begin());
        return flat[(size_t) (((position + (direction >= 0 ? 1 : -1)) % n + n) % n)];
    }
};
}
