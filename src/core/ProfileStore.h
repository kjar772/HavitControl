#pragma once

#include <QJsonObject>
#include <QString>
#include <QStringList>
#include <QVector>

struct MacroEvent
{
    int keyCode = 0;
    bool pressed = true;
    int delayMs = 0;

    QJsonObject toJson() const;
    static MacroEvent fromJson(const QJsonObject &json);
};

struct Macro
{
    QString name;
    QVector<MacroEvent> events;

    QJsonObject toJson() const;
    static Macro fromJson(const QJsonObject &json);
};

struct ButtonBinding
{
    QString type = "key";
    int keyCode = 0;
    QString macroName;

    QJsonObject toJson() const;
    static ButtonBinding fromJson(const QJsonObject &json);
};

struct RgbSettings
{
    bool enabled = true;
    int effect = 2;
    int brightness = 100;
    int speed = 50;
    int red = 255;
    int green = 0;
    int blue = 0;
    bool customColor = false;

    QJsonObject toJson() const;
    static RgbSettings fromJson(const QJsonObject &json);
};

struct MouseProfile
{
    QString name;
    QStringList applicationPatterns;
    QJsonObject buttonBindings;
    QVector<Macro> macros;
    RgbSettings rgb;
    int dpi = 1000;
    int pollingRate = 500;

    QJsonObject toJson() const;
    static MouseProfile fromJson(const QJsonObject &json);
};

class ProfileStore
{
public:
    bool load(QString *error = nullptr);
    bool save(QString *error = nullptr) const;

    QVector<MouseProfile> &profiles();
    const QVector<MouseProfile> &profiles() const;

    QString activeProfile() const;
    void setActiveProfile(const QString &name);

    QString configPath() const;
    void createDefaultIfEmpty();

private:
    QVector<MouseProfile> m_profiles;
    QString m_activeProfile;
};
