#include <QFileInfo>
#include "ProfileStore.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QStandardPaths>

QJsonObject MacroEvent::toJson() const
{
    return {
        {"keyCode", keyCode},
        {"pressed", pressed},
        {"delayMs", delayMs}
    };
}

MacroEvent MacroEvent::fromJson(const QJsonObject &json)
{
    MacroEvent event;
    event.keyCode = json.value("keyCode").toInt();
    event.pressed = json.value("pressed").toBool(true);
    event.delayMs = qBound(0, json.value("delayMs").toInt(), 60000);
    return event;
}

QJsonObject Macro::toJson() const
{
    QJsonArray array;
    for (const auto &event : events)
        array.append(event.toJson());

    return {
        {"name", name},
        {"events", array}
    };
}

Macro Macro::fromJson(const QJsonObject &json)
{
    Macro macro;
    macro.name = json.value("name").toString();

    for (const auto &value : json.value("events").toArray()) {
        if (value.isObject())
            macro.events.append(MacroEvent::fromJson(value.toObject()));
    }

    return macro;
}

QJsonObject ButtonBinding::toJson() const
{
    return {
        {"type", type},
        {"keyCode", keyCode},
        {"macroName", macroName}
    };
}

ButtonBinding ButtonBinding::fromJson(const QJsonObject &json)
{
    ButtonBinding binding;
    binding.type = json.value("type").toString("key");
    binding.keyCode = json.value("keyCode").toInt();
    binding.macroName = json.value("macroName").toString();
    return binding;
}

QJsonObject MouseProfile::toJson() const
{
    QJsonArray apps;
    for (const auto &pattern : applicationPatterns)
        apps.append(pattern);

    QJsonArray macroArray;
    for (const auto &macro : macros)
        macroArray.append(macro.toJson());

    return {
        {"name", name},
        {"applicationPatterns", apps},
        {"buttonBindings", buttonBindings},
        {"macros", macroArray}
    };
}

MouseProfile MouseProfile::fromJson(const QJsonObject &json)
{
    MouseProfile profile;
    profile.name = json.value("name").toString("Nowy profil");

    for (const auto &value :
         json.value("applicationPatterns").toArray()) {
        if (value.isString())
            profile.applicationPatterns.append(value.toString());
    }

    profile.buttonBindings =
        json.value("buttonBindings").toObject();

    for (const auto &value : json.value("macros").toArray()) {
        if (value.isObject())
            profile.macros.append(Macro::fromJson(value.toObject()));
    }

    return profile;
}

QString ProfileStore::configPath() const
{
    return QStandardPaths::writableLocation(
        QStandardPaths::AppConfigLocation) + "/profiles.json";
}

bool ProfileStore::load(QString *error)
{
    QFile file(configPath());

    if (!file.exists()) {
        createDefaultIfEmpty();
        return save(error);
    }

    if (!file.open(QIODevice::ReadOnly)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    QJsonParseError parseError;
    const auto document = QJsonDocument::fromJson(
        file.readAll(), &parseError);

    if (parseError.error != QJsonParseError::NoError ||
        !document.isObject()) {
        if (error)
            *error = "Nieprawidłowy plik profiles.json: "
                     + parseError.errorString();
        return false;
    }

    const auto root = document.object();
    QVector<MouseProfile> loadedProfiles;

    for (const auto &value : root.value("profiles").toArray()) {
        if (value.isObject())
            loadedProfiles.append(
                MouseProfile::fromJson(value.toObject()));
    }

    m_profiles = loadedProfiles;
    m_activeProfile = root.value("activeProfile").toString();

    createDefaultIfEmpty();

    if (m_activeProfile.isEmpty())
        m_activeProfile = m_profiles.first().name;

    return true;
}

bool ProfileStore::save(QString *error) const
{
    const QString path = configPath();

    if (!QDir().mkpath(QFileInfo(path).absolutePath())) {
        if (error)
            *error = "Nie można utworzyć katalogu konfiguracji.";
        return false;
    }

    QJsonArray profilesArray;
    for (const auto &profile : m_profiles)
        profilesArray.append(profile.toJson());

    QJsonObject root{
        {"version", 1},
        {"activeProfile", m_activeProfile},
        {"profiles", profilesArray}
    };

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        if (error)
            *error = file.errorString();
        return false;
    }

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
    return true;
}

QVector<MouseProfile> &ProfileStore::profiles()
{
    return m_profiles;
}

const QVector<MouseProfile> &ProfileStore::profiles() const
{
    return m_profiles;
}

QString ProfileStore::activeProfile() const
{
    return m_activeProfile;
}

void ProfileStore::setActiveProfile(const QString &name)
{
    m_activeProfile = name;
}

void ProfileStore::createDefaultIfEmpty()
{
    if (!m_profiles.isEmpty())
        return;

    MouseProfile profile;
    profile.name = "Domyślny";
    profile.buttonBindings["275"] = ButtonBinding{
        "key", 115, {}
    }.toJson();
    profile.buttonBindings["276"] = ButtonBinding{
        "key", 114, {}
    }.toJson();

    m_profiles.append(profile);
    m_activeProfile = profile.name;
}
