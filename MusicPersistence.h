#pragma once

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>

#include <memory>
#include <stdexcept>

#include <algorithm>

#include "Album.h"
#include "Artist.h"
#include "Song.h"

inline QString profileDirectoryPath() {
	return "profiles";
}

inline QString profileFileName(const QString& profileName) {
	QString safeName;
	for (const QChar character : profileName.trimmed()) {
		if (character.isLetterOrNumber() || character == '_' || character == '-')
			safeName += character;
		else if (character.isSpace())
			safeName += '_';
	}

	if (safeName.isEmpty())
		safeName = "profile";

	return safeName + ".json";
}

inline QString profileFilePath(const QString& profileName) {
	return QDir(profileDirectoryPath()).filePath(profileFileName(profileName));
}

inline QStringList savedProfiles() {
	const QDir directory(profileDirectoryPath());
	QStringList profiles = directory.entryList({ "*.json" }, QDir::Files, QDir::Name);
	for (QString& profile : profiles)
		profile.chop(5);
	return profiles;
}

inline bool saveMusicLibrary(const MusicLibrary& entries, const QString& fileName,
	QString& errorMessage) {
	QJsonArray items;

	for (const auto& entry : entries) {
		QJsonObject item;
		item["type"] = QString::fromStdString(entry->type());
		item["title"] = QString::fromStdString(entry->title());
		item["rating"] = entry->rating();

		if (entry->type() == "Song" || entry->type() == "Album") {
			item["artist"] = QString::fromStdString(entry->artistName());
		}

		if (entry->type() == "Album") {
			item["tracks"] = entry->trackCount();
		}

		if (entry->type() == "Artist") {
			const auto* artist = dynamic_cast<const Artist*>(entry.get());
			item["genre"] = QString::fromStdString(artist->genre());
		}

		items.append(item);
	}

	QFile file(fileName);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
		errorMessage = file.errorString();
		return false;
	}

	if (file.write(QJsonDocument(items).toJson(QJsonDocument::Indented)) == -1) {
		errorMessage = file.errorString();
		return false;
	}

	return true;
}

inline bool saveMusicProfile(const MusicLibrary& entries, const QString& profileName,
	QString& errorMessage) {
	QDir directory;
	if (!directory.mkpath(profileDirectoryPath())) {
		errorMessage = "Unable to create the profiles directory.";
		return false;
	}

	return saveMusicLibrary(entries, profileFilePath(profileName), errorMessage);
}

inline bool loadMusicLibrary(MusicLibrary& entries, const QString& fileName,
	QString& errorMessage) {
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly)) {
		errorMessage = file.errorString();
		return false;
	}

	QJsonParseError parseError;
	const QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &parseError);
	if (parseError.error != QJsonParseError::NoError || !document.isArray()) {
		errorMessage = parseError.error == QJsonParseError::NoError
			? "The save file must contain a JSON array."
			: parseError.errorString();
		return false;
	}

	MusicLibrary loadedEntries;

	try {
		for (const QJsonValue& value : document.array()) {
			if (!value.isObject())
				throw std::invalid_argument("An item in the save file is not an object");

			const QJsonObject item = value.toObject();
			const QString type = item.value("type").toString();
			const std::string title = item.value("title").toString().toStdString();
			const int rating = item.value("rating").toInt();

			if (type == "Song") {
				loadedEntries.push_back(std::make_unique<Song>(
					title, item.value("artist").toString().toStdString(), rating));
			}
			else if (type == "Album") {
				loadedEntries.push_back(std::make_unique<Album>(
					title, item.value("artist").toString().toStdString(), rating,
					item.value("tracks").toInt()));
			}
			else if (type == "Artist") {
				loadedEntries.push_back(std::make_unique<Artist>(
					title, item.value("genre").toString().toStdString(), rating));
			}
			else {
				throw std::invalid_argument("The save file contains an unknown item type");
			}
		}
	}
	catch (const std::exception& exception) {
		errorMessage = exception.what();
		return false;
	}

	entries = std::move(loadedEntries);
	return true;
}

inline bool loadMusicProfile(MusicLibrary& entries, const QString& profileName,
	QString& errorMessage) {
	return loadMusicLibrary(entries, profileFilePath(profileName), errorMessage);
}
