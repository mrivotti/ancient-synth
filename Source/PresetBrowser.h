#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <set>
#include "PluginProcessor.h"
#include "Theme.h"

// The preset browser, down the left of the synth: a search box, previous and next buttons, a tree of the
// presets grouped by type, and buttons to save the sound and manage saved presets. Clicking a preset loads it.
// Saved presets show in amber, in the type they were saved under; right-click one to rename it, overwrite it
// with the sound as it is now, delete it, or find its file.
//
// All the choosing, grouping and stepping is in PresetBrowserModel (PresetLibrary.h), which is tested; this
// class only draws it and turns clicks into calls.
class PresetBrowser : public juce::Component,
                      private juce::Timer
{
public:
    explicit PresetBrowser (AncientSynthProcessor& processor)
        : synth (processor),
          titleBox ("PRESETS", ancient::theme::phosphor, 14.0f)
    {
        addAndMakeVisible (titleBox);

        search.setTextToShowWhenEmpty ("search presets", ancient::theme::text.withAlpha (0.4f));
        search.setFont (ancient::theme::mono (13.0f));
        search.setColour (juce::TextEditor::backgroundColourId, ancient::theme::box.brighter (0.05f));
        search.setColour (juce::TextEditor::textColourId, ancient::theme::text);
        search.setColour (juce::TextEditor::outlineColourId, ancient::theme::boxOutline.brighter (0.2f));
        search.setColour (juce::TextEditor::focusedOutlineColourId, ancient::theme::phosphor);
        search.onTextChange = [this] { rebuild(); };
        search.onEscapeKey = [this] { search.clear(); rebuild(); };
        addAndMakeVisible (search);

        for (auto* button : { &previous, &next, &saveButton, &deleteButton, &folderButton })
        {
            button->setColour (juce::TextButton::buttonColourId, ancient::theme::box.brighter (0.05f));
            button->setColour (juce::TextButton::buttonOnColourId, ancient::theme::phosphor.darker (0.55f));
            button->setColour (juce::TextButton::textColourOffId, ancient::theme::text);
            button->setColour (juce::TextButton::textColourOnId, ancient::theme::background);
            addAndMakeVisible (*button);
        }
        previous.setButtonText ("<");
        next.setButtonText (">");
        saveButton.setButtonText ("SAVE");
        deleteButton.setButtonText ("DELETE");
        folderButton.setButtonText ("FOLDER");
        previous.onClick = [this] { step (-1); };
        next.onClick = [this] { step (1); };
        saveButton.onClick = [this] { promptSave(); };
        deleteButton.onClick = [this] { confirmDelete (currentIndex()); };
        folderButton.onClick = [this] { openFolder(); };

        nameLabel.setFont (ancient::theme::mono (13.0f));
        nameLabel.setJustificationType (juce::Justification::centred);
        nameLabel.setColour (juce::Label::textColourId, ancient::theme::text);
        nameLabel.setMinimumHorizontalScale (0.7f);
        addAndMakeVisible (nameLabel);

        tree.setRootItemVisible (false);
        tree.setIndentSize (14);
        tree.setDefaultOpenness (false);
        tree.setColour (juce::TreeView::backgroundColourId, ancient::theme::background);
        tree.setColour (juce::TreeView::linesColourId, ancient::theme::boxOutline);
        tree.setColour (juce::TreeView::selectedItemBackgroundColourId, ancient::theme::phosphor.withAlpha (0.22f));
        tree.setColour (juce::TreeView::dragAndDropIndicatorColourId, ancient::theme::phosphor);
        addAndMakeVisible (tree);

        synth.library.rescan();
        shownRevision = synth.getPresetRevision();
        openGroups.insert (synth.getCurrentPreset().category.isEmpty() ? "Default" : synth.getCurrentPreset().category);
        rebuild();
        startTimerHz (10);
    }

    ~PresetBrowser() override
    {
        stopTimer();
        tree.setRootItem (nullptr);
    }

    // Called after a preset is loaded from here, so the editor can show what changed (the effects page).
    std::function<void()> onPresetLoaded;

    // Loads the next (1) or previous (-1) preset in the list as it is shown, going down through the groups.
    void step (int direction)
    {
        const auto groups = ancient::PresetBrowserModel::group (synth.library.entries(), search.getText());
        const int target = ancient::PresetBrowserModel::step (groups, currentIndex(), direction);
        if (target >= 0)
            load (target);
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (ancient::theme::box);
        g.fillRect (b);
        g.setColour (ancient::theme::boxOutline);
        g.drawRect (b, 1.0f);
    }

    void resized() override
    {
        auto b = getLocalBounds().reduced (10);
        titleBox.setBounds (b.removeFromTop (30));
        b.removeFromTop (8);

        search.setBounds (b.removeFromTop (28));
        b.removeFromTop (6);

        auto stepRow = b.removeFromTop (30);
        previous.setBounds (stepRow.removeFromLeft (34));
        next.setBounds (stepRow.removeFromRight (34));
        nameLabel.setBounds (stepRow.reduced (4, 0));
        b.removeFromTop (8);

        auto buttons = b.removeFromBottom (30);
        const int third = buttons.getWidth() / 3;
        saveButton.setBounds (buttons.removeFromLeft (third).reduced (2, 0));
        deleteButton.setBounds (buttons.removeFromLeft (third).reduced (2, 0));
        folderButton.setBounds (buttons.reduced (2, 0));
        b.removeFromBottom (8);

        tree.setBounds (b);
    }

private:
    //==========================================================================
    // The invisible top of the tree, which the groups hang from.
    struct RootItem : juce::TreeViewItem
    {
        bool mightContainSubItems() override { return true; }
        juce::String getUniqueName() const override { return "root"; }
    };

    // A type of preset: a branch that opens and closes.
    struct GroupItem : juce::TreeViewItem
    {
        GroupItem (PresetBrowser& o, juce::String groupName, int count) : owner (o), name (std::move (groupName)), size (count) {}

        bool mightContainSubItems() override { return true; }
        juce::String getUniqueName() const override { return "group:" + name; }
        int getItemHeight() const override { return 24; }
        void itemOpennessChanged (bool isNowOpen) override { owner.groupToggled (name, isNowOpen); }

        void paintItem (juce::Graphics& g, int width, int height) override
        {
            g.setColour (ancient::theme::phosphor);
            g.setFont (ancient::theme::mono (13.0f));
            g.drawText (name.toUpperCase(), 4, 0, width - 40, height, juce::Justification::centredLeft, true);
            g.setColour (ancient::theme::text.withAlpha (0.45f));
            g.setFont (ancient::theme::mono (11.0f));
            g.drawText (juce::String (size), width - 36, 0, 32, height, juce::Justification::centredRight, false);
        }

        PresetBrowser& owner;
        juce::String name;
        int size;
    };

    // One preset: click it to load it.
    struct PresetItem : juce::TreeViewItem
    {
        PresetItem (PresetBrowser& o, int entryIndex, const ancient::PresetEntry& e) : owner (o), index (entryIndex), entry (e) {}

        bool mightContainSubItems() override { return false; }
        juce::String getUniqueName() const override { return (entry.user ? "user:" : "factory:") + entry.name; }
        int getItemHeight() const override { return 22; }

        void paintItem (juce::Graphics& g, int width, int height) override
        {
            g.setFont (ancient::theme::mono (13.0f, isSelected()));
            g.setColour (entry.user ? ancient::theme::amber : ancient::theme::text);
            g.drawText (entry.name, 4, 0, width - (entry.user ? 52 : 8), height, juce::Justification::centredLeft, true);

            if (entry.user)
            {
                g.setColour (ancient::theme::amber.withAlpha (0.55f));
                g.setFont (ancient::theme::mono (10.0f));
                g.drawText ("USER", width - 46, 0, 42, height, juce::Justification::centredRight, false);
            }
        }

        // A click, or the arrow keys, load the preset. A right-click only opens the menu.
        void itemSelectionChanged (bool isNowSelected) override
        {
            if (isNowSelected && ! owner.showing && ! juce::ModifierKeys::currentModifiers.isPopupMenu())
                owner.load (index);
        }

        void itemClicked (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu())
                owner.showMenu (index);
        }

        PresetBrowser& owner;
        int index;
        ancient::PresetEntry entry;
    };

    //==========================================================================
    int currentIndex() const
    {
        const auto current = synth.getCurrentPreset();
        return synth.library.find (current.user, current.name);
    }

    // Rebuilds the tree from the library and the search. While there is a search every group is open, so the
    // matches show; otherwise the groups open as the player left them.
    void rebuild()
    {
        const auto& entries = synth.library.entries();
        const auto query = search.getText().trim();
        const auto groups = ancient::PresetBrowserModel::group (entries, query);

        shownCount = (int) entries.size();
        tree.setRootItem (nullptr);
        auto top = std::make_unique<RootItem>();

        for (const auto& group : groups)
        {
            auto* item = new GroupItem (*this, group.name, (int) group.entries.size());
            for (int index : group.entries)
                item->addSubItem (new PresetItem (*this, index, entries[(size_t) index]));
            top->addSubItem (item);
        }

        rootItem = std::move (top);
        tree.setRootItem (rootItem.get());

        // Open the groups the player has open, or all of them while searching.
        for (int i = 0; i < rootItem->getNumSubItems(); ++i)
        {
            auto* group = static_cast<GroupItem*> (rootItem->getSubItem (i));
            group->setOpen (query.isNotEmpty() || openGroups.count (group->name) > 0);
        }

        showCurrent();
        refreshControls();
    }

    // Selects the loaded preset in the tree, opens its group and scrolls to it, without loading anything.
    void showCurrent()
    {
        if (rootItem == nullptr)
            return;

        const int wanted = currentIndex();
        showing = true;
        tree.clearSelectedItems();

        for (int g = 0; g < rootItem->getNumSubItems(); ++g)
            for (int p = 0; p < rootItem->getSubItem (g)->getNumSubItems(); ++p)
                if (auto* item = static_cast<PresetItem*> (rootItem->getSubItem (g)->getSubItem (p)); item->index == wanted)
                {
                    rootItem->getSubItem (g)->setOpen (true);
                    item->setSelected (true, true, juce::dontSendNotification);
                    tree.scrollToKeepItemVisible (item);
                }

        showing = false;
    }

    // The name above the tree, and whether the buttons that need a saved preset are usable.
    void refreshControls()
    {
        const auto current = synth.getCurrentPreset();
        nameLabel.setText ((current.category.isEmpty() ? juce::String() : current.category + ": ") + current.name,
                           juce::dontSendNotification);
        nameLabel.setColour (juce::Label::textColourId, current.user ? ancient::theme::amber : ancient::theme::text);
        deleteButton.setEnabled (current.user && currentIndex() >= 0);
    }

    void groupToggled (const juce::String& name, bool open)
    {
        // While searching, the groups are forced open and the player's choice is left alone.
        if (search.getText().trim().isEmpty())
        {
            if (open)
                openGroups.insert (name);
            else
                openGroups.erase (name);
        }
    }

    void load (int index)
    {
        const auto& entries = synth.library.entries();
        if (index < 0 || index >= (int) entries.size())
            return;

        if (! synth.loadEntry (entries[(size_t) index]))
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Could not load the preset",
                                                    "The file could not be read:\n" + entries[(size_t) index].file.getFullPathName());
            return;
        }

        shownRevision = synth.getPresetRevision();
        showCurrent();
        refreshControls();
        if (onPresetLoaded)
            onPresetLoaded();
    }

    // The host can change the program from its own menu, and a save changes the library: follow both.
    void timerCallback() override
    {
        const int revision = synth.getPresetRevision();
        if (revision == shownRevision)
            return;

        shownRevision = revision;

        // If the list itself changed (a preset saved or removed elsewhere), the tree is made again.
        if ((int) synth.library.entries().size() != shownCount)
            rebuild();
        else
            showCurrent();

        refreshControls();
        if (onPresetLoaded)
            onPresetLoaded();
    }

    //==========================================================================
    // The dialogs and the menu answer later, and the editor may have been closed by then. Their callbacks
    // check this before touching the browser.
    juce::Component::SafePointer<PresetBrowser> safeThis() { return this; }

    void promptSave()
    {
        const auto current = synth.getCurrentPreset();
        dialog = std::make_unique<juce::AlertWindow> ("Save preset", "Name the sound and choose its type.",
                                                      juce::MessageBoxIconType::NoIcon);
        dialog->addTextEditor ("name", current.user ? current.name : juce::String(), "Name");

        juce::StringArray types;
        for (const auto& category : synth.library.categories())
            types.add (category);
        dialog->addComboBox ("type", types, "Type");
        if (auto* box = dialog->getComboBoxComponent ("type"))
            box->setSelectedItemIndex (juce::jmax (0, types.indexOf (current.category)), juce::dontSendNotification);

        dialog->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey, 0, 0));
        dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey, 0, 0));

        dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this, safe = safeThis()] (int result)
        {
            if (safe == nullptr || result != 1 || dialog == nullptr)
                return;

            const auto name = ancient::PresetLibrary::cleanName (dialog->getTextEditorContents ("name"));
            const auto type = dialog->getComboBoxComponent ("type")->getText();
            dialog.reset();

            if (name.isEmpty())
            {
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Could not save", "A preset needs a name.");
                return;
            }

            // A saved preset of that name is replaced, after asking.
            if (synth.library.find (true, name) >= 0)
                askToReplace (name, type);
            else
                save (name, type);
        }));
    }

    void askToReplace (const juce::String& name, const juce::String& type)
    {
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Replace the preset?",
                                            "There is already a saved preset called \"" + name + "\". Replace it with this sound?",
                                            "Replace", "Cancel", this,
                                            juce::ModalCallbackFunction::create ([this, safe = safeThis(), name, type] (int result)
                                            {
                                                if (safe != nullptr && result == 1)
                                                    save (name, type);
                                            }));
    }

    void save (const juce::String& name, const juce::String& type)
    {
        juce::String error;
        if (! synth.saveUserPreset (name, type, error))
        {
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Could not save the preset", error);
            return;
        }

        openGroups.insert (type);
        shownRevision = synth.getPresetRevision();
        rebuild();
    }

    void promptRename (int index)
    {
        const auto& entries = synth.library.entries();
        if (index < 0 || index >= (int) entries.size() || ! entries[(size_t) index].user)
            return;

        const auto entry = entries[(size_t) index];
        dialog = std::make_unique<juce::AlertWindow> ("Rename preset", "Give \"" + entry.name + "\" a new name.",
                                                      juce::MessageBoxIconType::NoIcon);
        dialog->addTextEditor ("name", entry.name, "Name");
        dialog->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey, 0, 0));
        dialog->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey, 0, 0));

        dialog->enterModalState (true, juce::ModalCallbackFunction::create ([this, safe = safeThis(), entry] (int result)
        {
            if (safe == nullptr || result != 1 || dialog == nullptr)
                return;

            const auto newName = dialog->getTextEditorContents ("name");
            dialog.reset();

            juce::String error;
            if (! synth.library.rename (entry, newName, error))
            {
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Could not rename the preset", error);
                return;
            }

            // If it was the loaded one, it stays loaded under its new name.
            if (synth.getCurrentPreset().user && synth.getCurrentPreset().name.equalsIgnoreCase (entry.name))
            {
                const auto index2 = synth.library.find (true, ancient::PresetLibrary::cleanName (newName));
                if (index2 >= 0)
                    synth.loadEntry (synth.library.entries()[(size_t) index2]);
            }
            shownRevision = synth.getPresetRevision();
            rebuild();
        }));
    }

    void confirmDelete (int index)
    {
        const auto& entries = synth.library.entries();
        if (index < 0 || index >= (int) entries.size() || ! entries[(size_t) index].user)
            return;

        const auto entry = entries[(size_t) index];
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::WarningIcon, "Delete the preset?",
                                            "Delete \"" + entry.name + "\"? Its file is removed, and this can't be undone.",
                                            "Delete", "Cancel", this,
                                            juce::ModalCallbackFunction::create ([this, safe = safeThis(), entry] (int result)
                                            {
                                                if (safe == nullptr || result != 1)
                                                    return;

                                                if (! synth.library.remove (entry))
                                                    juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Could not delete the preset",
                                                                                            "The file could not be removed:\n" + entry.file.getFullPathName());
                                                rebuild();
                                            }));
    }

    void showMenu (int index)
    {
        const auto& entries = synth.library.entries();
        if (index < 0 || index >= (int) entries.size())
            return;

        const auto entry = entries[(size_t) index];
        juce::PopupMenu menu;
        menu.addItem (1, "Load");
        if (entry.user)
        {
            menu.addSeparator();
            menu.addItem (2, "Overwrite with the current sound");
            menu.addItem (3, "Rename...");
            menu.addItem (4, "Delete...");
            menu.addItem (5, "Show the file");
        }
        else
        {
            menu.addSeparator();
            menu.addItem (6, "Save a copy as a new preset...");
        }

        menu.showMenuAsync (juce::PopupMenu::Options(), [this, safe = safeThis(), entry, index] (int choice)
        {
            if (safe == nullptr)
                return;

            switch (choice)
            {
                case 1: load (index); break;
                case 2: askToReplace (entry.name, entry.category); break;
                case 3: promptRename (index); break;
                case 4: confirmDelete (index); break;
                case 5: entry.file.revealToUser(); break;
                case 6: load (index); promptSave(); break;
                default: break;
            }
        });
    }

    void openFolder()
    {
        const auto folder = synth.library.getDirectory();
        folder.createDirectory();
        folder.revealToUser();
    }

    //==========================================================================
    AncientSynthProcessor& synth;

    ancient::theme::Box titleBox;
    juce::TextEditor search;
    juce::TextButton previous, next, saveButton, deleteButton, folderButton;
    juce::Label nameLabel;
    juce::TreeView tree;
    std::unique_ptr<RootItem> rootItem;
    std::unique_ptr<juce::AlertWindow> dialog;

    std::set<juce::String> openGroups;   // the groups the player has open, when not searching
    int shownRevision = -1;
    int shownCount = 0;                  // how many presets the tree was built from
    bool showing = false;                // the tree is being set to the loaded preset: that is not a click

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowser)
};
