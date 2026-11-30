#pragma once
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QWidget>
#include "MusicItem.h"

class Artist : public MusicItem {
private:
    std::string genre_;

public:
    Artist(std::string name, std::string genre, int rating)
        : MusicItem(std::move(name), rating),
        genre_(std::move(genre)) {

        if (genre_.empty())
            throw std::invalid_argument("Genre cannot be empty");
    }

    std::string type() const override {
        return "Artist";
    }

    std::string artistName() const override {
        return title_;
    }

    const std::string& genre() const {
        return genre_;
    }

    void displayInfo(std::ostream& out) const override {
        out << "[Artist] " << title_
            << " | Genre: " << genre_
            << " | Rating: " << rating_ << "/10";
    }
};

inline void addArtist(MusicLibrary& entries, const std::string& name,
    const std::string& genre, int rating) {
    auto artist = std::make_unique<Artist>(name, genre, rating);

    const bool duplicate = std::any_of(entries.begin(), entries.end(),
        [&](const std::unique_ptr<MusicItem>& entry) {
            return entry->type() == artist->type()
                && lowerCase(entry->title()) == lowerCase(artist->title());
        });

    if (duplicate)
        throw std::invalid_argument("That artist is already in the library");

    entries.push_back(std::move(artist));
}

inline void addArtist(MusicLibrary& entries, QWidget* parent) {
    bool ok = false;
    const QString name = QInputDialog::getText(
        parent, "Add Artist", "Artist name:", QLineEdit::Normal, {}, &ok);
    if (!ok) return;

    const QString genre = QInputDialog::getText(
        parent, "Add Artist", "Genre:", QLineEdit::Normal, {}, &ok);
    if (!ok) return;

    const int rating = QInputDialog::getInt(
        parent, "Add Artist", "Rating (1-10):", 5, 1, 10, 1, &ok);
    if (!ok) return;

    try {
        addArtist(entries, name.toStdString(), genre.toStdString(), rating);
    }
    catch (const std::invalid_argument& error) {
        QMessageBox::warning(parent, "Unable to add artist", error.what());
    }
}
