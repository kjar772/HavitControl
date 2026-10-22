#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QSaveFile>
#include <QStandardPaths>
#include <QStringList>
#include <QDebug>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusError>

class WindowTracker : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.havitcontrol.WindowTracker")

public slots:
    void SetActiveWindow(const QString &resourceClass,
                         const QString &caption)
    {
        const QString runtimeDir =
            QStandardPaths::writableLocation(
                QStandardPaths::RuntimeLocation);

        if (runtimeDir.isEmpty()) {
            qWarning() << "Brak katalogu runtime.";
            return;
        }

        QDir().mkpath(runtimeDir);

        QSaveFile file(runtimeDir + "/havitcontrol-active-window");
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qWarning() << "Nie można zapisać aktywnego okna:"
                       << file.errorString();
            return;
        }

        const QByteArray data =
            (resourceClass + "\n" + caption + "\n").toUtf8();

        if (file.write(data) != data.size() || !file.commit()) {
            qWarning() << "Nie udało się zapisać aktywnego okna.";
            return;
        }

        qInfo().noquote() << "Aktywna aplikacja:" << resourceClass
                          << "| Tytuł:" << caption;
    }
};

#include "windowtracker.moc"

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName("HavitControlWindowTracker");

    WindowTracker tracker;
    auto bus = QDBusConnection::sessionBus();

    if (!bus.registerService("org.havitcontrol.WindowTracker")) {
        qCritical() << "Nie można zarejestrować usługi D-Bus:"
                    << bus.lastError().message();
        return 1;
    }

    if (!bus.registerObject(
            "/WindowTracker",
            &tracker,
            QDBusConnection::ExportAllSlots)) {
        qCritical() << "Nie można zarejestrować obiektu D-Bus:"
                    << bus.lastError().message();
        return 1;
    }

    qInfo() << "Odbiornik aktywnego okna HavitControl działa.";
    return app.exec();
}
