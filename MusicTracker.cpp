#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include "MusicItem.h"
#include "Song.h"
#include "Album.h"
#include "Artist.h"
#include "MusicPersistence.h"
#include "ui_MusicTracker.h"

// Add example entries shown when the application starts.
void loadSampleMusic(MusicLibrary& entries) {
    entries.push_back(std::make_unique<Song>("Blinding Lights", "The Weeknd", 10));
    entries.push_back(std::make_unique<Song>("Hello", "Adele", 9));
    entries.push_back(std::make_unique<Song>("Love Story", "Taylor Swift", 8));
    entries.push_back(std::make_unique<Song>("God's Plan", "Drake", 6));
    entries.push_back(std::make_unique<Album>("After Hours", "The Weeknd", 9, 14));
    entries.push_back(std::make_unique<Album>("Folklore", "Taylor Swift", 8, 16));
    entries.push_back(std::make_unique<Artist>("The Weeknd", "Pop", 10));
    entries.push_back(std::make_unique<Artist>("Adele", "Soul", 9));
}

class MainWindow final : public QMainWindow {
public:
    // Build the window and connect its controls.
    MainWindow() {
        ui_.setupUi(this);
        ui_.tableWidget->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

        // Connect UI actions to the functions that handle them.
        connect(ui_.filterComboBox, &QComboBox::currentTextChanged, this, [this](const QString&) { refresh(); });
        connect(ui_.addSongButton, &QPushButton::clicked, this, [this] {
            ::addSong(entries_, this);
            refresh();
        });
        connect(ui_.addAlbumButton, &QPushButton::clicked, this, [this] {
            ::addAlbum(entries_, this);
            refresh();
        });
        connect(ui_.addArtistButton, &QPushButton::clicked, this, [this] {
            ::addArtist(entries_, this);
            refresh();
        });
        connect(ui_.saveButton, &QPushButton::clicked, this, [this] {
            if (activeProfile_.isEmpty()) {
                bool ok = false;
                const QString name = QInputDialog::getText(
                    this, "New Profile", "Profile name:", QLineEdit::Normal, {}, &ok);
                if (!ok || name.trimmed().isEmpty())
                    return;

                activeProfile_ = profileFileName(name).chopped(5);
            }

            QString errorMessage;
            if (saveMusicProfile(entries_, activeProfile_, errorMessage)) {
                QMessageBox::information(this, "Profile saved",
                    "Profile '" + activeProfile_ + "' was saved.");
            }
            else {
                QMessageBox::warning(this, "Unable to save library", errorMessage);
            }
        });
        connect(ui_.loadButton, &QPushButton::clicked, this, [this] {
            QDialog dialog(this);
            dialog.setWindowTitle("Load Profile");

            auto* layout = new QVBoxLayout(&dialog);
            layout->addWidget(new QLabel("Select a saved profile:", &dialog));

            auto* profiles = new QListWidget(&dialog);
            profiles->addItems(savedProfiles());
            layout->addWidget(profiles);

            auto* newProfileButton = new QPushButton("New Profile", &dialog);
            auto* profileActionsLayout = new QHBoxLayout;
            profileActionsLayout->addWidget(newProfileButton);

            auto* deleteProfileButton = new QPushButton("Delete Profile", &dialog);
            profileActionsLayout->addWidget(deleteProfileButton);
            layout->addLayout(profileActionsLayout);

            auto* buttons = new QDialogButtonBox(
                QDialogButtonBox::Open | QDialogButtonBox::Cancel, &dialog);
            layout->addWidget(buttons);

            connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
            connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
            connect(profiles, &QListWidget::itemDoubleClicked,
                &dialog, &QDialog::accept);
            connect(newProfileButton, &QPushButton::clicked, &dialog, [this, &dialog] {
                bool ok = false;
                const QString inputName = QInputDialog::getText(
                    this, "New Profile", "Profile name:", QLineEdit::Normal, {}, &ok);
                if (!ok || inputName.trimmed().isEmpty())
                    return;

                const QString profileName = profileFileName(inputName).chopped(5);
                if (savedProfiles().contains(profileName)) {
                    QMessageBox::warning(this, "Profile already exists",
                        "Choose a different profile name.");
                    return;
                }

                MusicLibrary newEntries;
                QString errorMessage;
                if (!saveMusicProfile(newEntries, profileName, errorMessage)) {
                    QMessageBox::warning(this, "Unable to create profile", errorMessage);
                    return;
                }

                if (!loadMusicProfile(entries_, profileName, errorMessage)) {
                    QMessageBox::warning(this, "Unable to load new profile", errorMessage);
                    return;
                }

                activeProfile_ = profileName;
                refresh();
                dialog.accept();
            });
            connect(deleteProfileButton, &QPushButton::clicked, &dialog,
                [this, profiles] {
                    if (!profiles->currentItem()) {
                        QMessageBox::warning(this, "No profile selected",
                            "Select a profile to delete first.");
                        return;
                    }

                    const QString profileName = profiles->currentItem()->text();
                    const QMessageBox::StandardButton confirmation = QMessageBox::question(
                        this, "Delete Profile",
                        "Are you sure you want to delete profile '" + profileName + "'?",
                        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
                    if (confirmation != QMessageBox::Yes)
                        return;

                    if (!QFile::remove(profileFilePath(profileName))) {
                        QMessageBox::warning(this, "Unable to delete profile",
                            "The profile could not be deleted.");
                        return;
                    }

                    if (activeProfile_ == profileName) {
                        activeProfile_.clear();
                        entries_.clear();
                        refresh();
                    }

                    delete profiles->takeItem(profiles->currentRow());
                });

            if (dialog.exec() != QDialog::Accepted || !profiles->currentItem())
                return;

            const QString selectedProfile = profiles->currentItem()->text();
            QString errorMessage;
            if (loadMusicProfile(entries_, selectedProfile, errorMessage)) {
                activeProfile_ = selectedProfile;
                refresh();
                QMessageBox::information(this, "Profile loaded",
                    "Profile '" + activeProfile_ + "' was loaded.");
            }
            else {
                QMessageBox::warning(this, "Unable to load profile", errorMessage);
            }
        });
        connect(ui_.artistsButton, &QPushButton::clicked, this, [this] { showRanking("Artist"); });
        connect(ui_.songsButton, &QPushButton::clicked, this, [this] { showRanking("Song"); });
        connect(ui_.albumsButton, &QPushButton::clicked, this, [this] { showRanking("Album"); });

        const QStringList profiles = savedProfiles();
        QString errorMessage;
        if (!profiles.isEmpty()) {
            activeProfile_ = profiles.first();
            if (!loadMusicProfile(entries_, activeProfile_, errorMessage))
                loadSampleMusic(entries_);
        }
        else if (QFile::exists(saveFileName())
            && loadMusicLibrary(entries_, saveFileName(), errorMessage)) {
            activeProfile_ = "default";
        }
        else {
            loadSampleMusic(entries_);
        }
        refresh();
    }

private:
    MusicLibrary entries_;
    Ui::MainWindow ui_;
    QString activeProfile_;

    static QString saveFileName() {
        return "music_library.json";
    }

    // Rebuild the table using the selected type filter.
    void refresh() {
        const QString selected = ui_.filterComboBox->currentText();
        ui_.tableWidget->setRowCount(0);
        for (const auto& entry : entries_) {
            if (selected != "All" && QString::fromStdString(entry->type()) != selected)
                continue;

            const int row = ui_.tableWidget->rowCount();
            ui_.tableWidget->insertRow(row);
            ui_.tableWidget->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(entry->type())));
            ui_.tableWidget->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(entry->title())));
            ui_.tableWidget->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(entry->artistName())));
            ui_.tableWidget->setItem(row, 3, new QTableWidgetItem(QString::number(entry->rating()) + "/10"));
            ui_.tableWidget->setItem(row, 4, new QTableWidgetItem(entry->trackCount() ? QString::number(entry->trackCount()) : "-"));
        }
    }

    // Display entries of one type ordered by rating.
    void showRanking(const QString& type) {
        auto items = getRankedItems(entries_, type.toStdString());

        QString text;
        for (const auto* item : items)
            text += QString("%1 — %2 (%3/10)\n").arg(QString::fromStdString(item->title()),
                QString::fromStdString(item->artistName())).arg(item->rating());
        
        QString message = text.isEmpty()
            ? "No " + type.toLower() + " entries found. Add one to see rankings."
            : text;
        
        QMessageBox::information(this, "Top " + type + "s", message);
    }
};

// Start the Qt application and show the main window.
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    MainWindow window;
    window.show();
    return app.exec();
}
