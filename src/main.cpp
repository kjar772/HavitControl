
#include <QApplication>
#include <QCheckBox>
#include <QColor>
#include <QColorDialog>
#include <QFormLayout>
#include <QComboBox>
#include <QFont>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QIcon>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QWidget>

#include "core/ProfileStore.h"

class HavitWindow : public QMainWindow
{
public:
    explicit HavitWindow(ProfileStore &profileStore)
        : store(profileStore)
    {
        setWindowTitle("HavitControl");
        setWindowIcon(QIcon::fromTheme("havitcontrol"));
        resize(850, 620);

        auto *root = new QWidget;
        auto *layout = new QVBoxLayout(root);

        auto *heading = new QLabel("HavitControl");
        heading->setObjectName("appTitle");
        QFont font = heading->font();
        font.setPointSize(18);
        font.setBold(true);
        heading->setFont(font);
        auto *subtitle = new QLabel("Sterowanie myszą  •  Havit MS814");
        subtitle->setObjectName("appSubtitle");

        profileCombo = new QComboBox;
        auto *profileRow = new QHBoxLayout;
        profileRow->addWidget(new QLabel("Profil:"));
        profileRow->addWidget(profileCombo, 1);
        auto *appPatternsRow = new QHBoxLayout;
        appPatternsRow->addWidget(new QLabel("Tylko dla aplikacji:"));
        appPatterns = new QLineEdit;
        appPatterns->setPlaceholderText(
            "Np. cs2, discord — puste = profil domyślny");
        appPatterns->setToolTip(
            "Wpisz fragment nazwy klasy lub tytułu okna. "
            "Profil będzie używany tylko dla pasujących aplikacji. "
            "Oddziel kilka wpisów przecinkami.");
        appPatternsRow->addWidget(appPatterns, 1);
        auto *newProfile = new QPushButton("Nowy");
        auto *renameProfile = new QPushButton("Zmień nazwę");
        auto *deleteProfile = new QPushButton("Usuń");

        auto *profileButtons = new QHBoxLayout;
        profileButtons->addWidget(newProfile);
        profileButtons->addWidget(renameProfile);
        profileButtons->addWidget(deleteProfile);
        profileButtons->addStretch();

        auto *tabs = new QTabWidget;

        // Tab: button assignments
        auto *buttonsPage = new QWidget;
        auto *buttonsLayout = new QVBoxLayout(buttonsPage);

        buttonLabels[0] = new QLabel;
        buttonLabels[1] = new QLabel;

        auto *editButton1 = new QPushButton("Zmień przypisanie…");
        auto *editButton2 = new QPushButton("Zmień przypisanie…");

        auto *buttonRow1 = new QHBoxLayout;
        buttonRow1->addWidget(new QLabel("Przycisk boczny 1:"));
        buttonRow1->addWidget(buttonLabels[0], 1);
        buttonRow1->addWidget(editButton1);

        auto *buttonRow2 = new QHBoxLayout;
        buttonRow2->addWidget(new QLabel("Przycisk boczny 2:"));
        buttonRow2->addWidget(buttonLabels[1], 1);
        buttonRow2->addWidget(editButton2);

        buttonsLayout->addLayout(buttonRow1);
        buttonsLayout->addLayout(buttonRow2);
        buttonsLayout->addWidget(new QLabel(
            "Przypisania są zapisywane w aktywnym profilu."));
        buttonsLayout->addStretch();

        // Tab: macro editor
        auto *macrosPage = new QWidget;
        auto *macrosLayout = new QVBoxLayout(macrosPage);

        macroList = new QComboBox;

        auto *newMacro = new QPushButton("Nowe makro");
        auto *renameMacro = new QPushButton("Zmień nazwę");
        auto *deleteMacro = new QPushButton("Usuń makro");

        auto *macroButtons = new QHBoxLayout;
        macroButtons->addWidget(newMacro);
        macroButtons->addWidget(renameMacro);
        macroButtons->addWidget(deleteMacro);
        macroButtons->addStretch();

        eventTable = new QTableWidget(0, 3);
        eventTable->setHorizontalHeaderLabels({
            "Kod klawisza", "Zdarzenie", "Opóźnienie (ms)"
        });
        eventTable->horizontalHeader()->setSectionResizeMode(
            QHeaderView::Stretch);
        eventTable->setSelectionBehavior(
            QAbstractItemView::SelectRows);
        eventTable->setSelectionMode(
            QAbstractItemView::SingleSelection);

        auto *addEvent = new QPushButton("Dodaj zdarzenie");
        auto *editEventButton = new QPushButton("Edytuj zdarzenie");
        auto *deleteEvent = new QPushButton("Usuń zdarzenie");
        auto *moveUp = new QPushButton("↑");
        auto *moveDown = new QPushButton("↓");

        auto *eventButtons = new QHBoxLayout;
        eventButtons->addWidget(addEvent);
        eventButtons->addWidget(editEventButton);
        eventButtons->addWidget(deleteEvent);
        eventButtons->addWidget(moveUp);
        eventButtons->addWidget(moveDown);

        macrosLayout->addWidget(new QLabel("Makro w aktywnym profilu:"));
        macrosLayout->addWidget(macroList);
        macrosLayout->addLayout(macroButtons);
        macrosLayout->addWidget(new QLabel(
            "Każdy wiersz to naciśnięcie lub zwolnienie klawisza. "
            "Opóźnienie jest podawane w milisekundach."));
        macrosLayout->addWidget(eventTable, 1);
        macrosLayout->addLayout(eventButtons);

        // Tab: RGB settings
        auto *rgbPage = new QWidget;
        auto *rgbLayout = new QVBoxLayout(rgbPage);
        auto *rgbForm = new QFormLayout;

        rgbEnabled = new QCheckBox("Włączone");
        rgbEffect = new QComboBox;
        rgbEffect->addItems({
            "Brak efektu",
            "Kolorowy przepływ",
            "Stały kolor",
            "Oddychanie",
            "Ogon",
            "Neon",
            "Stałe wielokolorowe",
            "Migotanie",
            "Przepływ",
            "Fala"
        });

        rgbBrightness = new QSpinBox;
        rgbBrightness->setRange(0, 100);
        rgbBrightness->setSuffix(" %");

        rgbSpeed = new QSpinBox;
        rgbSpeed->setRange(0, 100);
        rgbSpeed->setSuffix(" %");

        rgbColorButton = new QPushButton;
        rgbCustomColor = new QCheckBox("Użyj własnego koloru zamiast palety domyślnej");
        dpiLevel = new QComboBox;
        dpiLevel->addItems({"1000", "2000", "3000", "4000", "6000", "7000"});
        pollingRate = new QComboBox;
        pollingRate->addItems({"125 Hz", "250 Hz", "500 Hz", "1000 Hz"});
        rgbForm->addRow("Podświetlenie:", rgbEnabled);
        rgbForm->addRow("Efekt:", rgbEffect);
        rgbForm->addRow("Jasność:", rgbBrightness);
        rgbForm->addRow("Szybkość:", rgbSpeed);
        rgbForm->addRow("Kolor podstawowy:", rgbColorButton);
        rgbForm->addRow("Paleta:", rgbCustomColor);
        rgbForm->addRow("DPI sprzętowe:", dpiLevel);
        rgbForm->addRow("Polling rate:", pollingRate);

        rgbLayout->addLayout(rgbForm);
        rgbLayout->addWidget(new QLabel(
            "Efekt RGB i DPI są zapisywane w profilu i wysyłane do MS814 "
            "przez usługę. W tej wersji sterownik MS814 obsługuje pewnie "
            "wybór efektu; kolor, jasność i szybkość pozostają ustawieniami "
            "profilu do dalszego mapowania protokołu."));
        rgbLayout->addStretch();

        tabs->addTab(buttonsPage, "Przyciski");
        tabs->addTab(macrosPage, "Makra");
        tabs->addTab(rgbPage, "RGB");

        status = new QLabel;
        status->setWordWrap(true);

        layout->addWidget(heading);
        layout->addWidget(subtitle);
        layout->addLayout(profileRow);
        layout->addLayout(appPatternsRow);
	layout->addLayout(profileButtons);
        layout->addWidget(tabs, 1);
        layout->addWidget(status);

        setCentralWidget(root);

        connect(profileCombo, &QComboBox::currentTextChanged,
                this, [this](const QString &name) {
            if (name.isEmpty())
                return;
            store.setActiveProfile(name);
            saveStore();
            auto *profile = currentProfile();
            if (profile)
                appPatterns->setText(
                    profile->applicationPatterns.join(", "));
            refreshButtons();
            refreshMacros();
            refreshRgb();
        });
        connect(appPatterns, &QLineEdit::editingFinished,
                this, [this]() {
            auto *profile = currentProfile();
            if (!profile)
                return;

            profile->applicationPatterns.clear();

            const QStringList patterns =
                appPatterns->text().split(',', Qt::SkipEmptyParts);

            for (const QString &pattern : patterns) {
                const QString trimmed = pattern.trimmed();
                if (!trimmed.isEmpty())
                    profile->applicationPatterns.append(trimmed);
            }

            saveStore();
        });

        connect(newProfile, &QPushButton::clicked,
                this, [this]() { createProfile(); });
        connect(renameProfile, &QPushButton::clicked,
                this, [this]() { renameCurrentProfile(); });
        connect(deleteProfile, &QPushButton::clicked,
                this, [this]() { deleteCurrentProfile(); });

        connect(rgbEnabled, &QCheckBox::toggled,
                this, [this](bool) { saveRgbSettings(); });
        connect(rgbEffect, &QComboBox::currentIndexChanged,
                this, [this](int) { saveRgbSettings(); });
        connect(rgbBrightness, &QSpinBox::valueChanged,
                this, [this](int) { saveRgbSettings(); });
        connect(rgbSpeed, &QSpinBox::valueChanged,
                this, [this](int) { saveRgbSettings(); });
        connect(rgbCustomColor, &QCheckBox::toggled,
                this, [this](bool) { saveRgbSettings(); });
        connect(dpiLevel, &QComboBox::currentIndexChanged,
                this, [this](int) { saveDpiSettings(); });
        connect(pollingRate, &QComboBox::currentIndexChanged,
                this, [this](int) { savePollingRateSettings(); });
        connect(rgbColorButton, &QPushButton::clicked,
                this, [this]() {
            auto *profile = currentProfile();
            if (!profile)
                return;

            const auto &rgb = profile->rgb;
            const QColor initial(rgb.red, rgb.green, rgb.blue);
            const QColor chosen = QColorDialog::getColor(
                initial, this, "Wybierz kolor RGB");

            if (!chosen.isValid())
                return;

            profile->rgb.red = chosen.red();
            profile->rgb.green = chosen.green();
            profile->rgb.blue = chosen.blue();
            refreshRgb();
            saveStore();
        });

        connect(editButton1, &QPushButton::clicked,
                this, [this]() { editBinding("275"); });
        connect(editButton2, &QPushButton::clicked,
                this, [this]() { editBinding("276"); });

        connect(macroList, &QComboBox::currentIndexChanged,
                this, [this](int) { refreshEvents(); });
        connect(newMacro, &QPushButton::clicked,
                this, [this]() { createMacro(); });
        connect(renameMacro, &QPushButton::clicked,
                this, [this]() { renameCurrentMacro(); });
        connect(deleteMacro, &QPushButton::clicked,
                this, [this]() { deleteCurrentMacro(); });

        connect(addEvent, &QPushButton::clicked,
                this, [this]() { editEvent(-1); });
        connect(editEventButton, &QPushButton::clicked,
                this, [this]() {
            editEvent(eventTable->currentRow());
        });
        connect(deleteEvent, &QPushButton::clicked,
                this, [this]() { deleteCurrentEvent(); });
        connect(moveUp, &QPushButton::clicked,
                this, [this]() { moveEvent(-1); });
        connect(moveDown, &QPushButton::clicked,
                this, [this]() { moveEvent(1); });

        refreshProfiles();
        refreshButtons();
        refreshMacros();
    }

private:
    ProfileStore &store;
    QComboBox *profileCombo = nullptr;
    QLineEdit *appPatterns = nullptr;
    QComboBox *macroList = nullptr;
    QTableWidget *eventTable = nullptr;
    QLabel *buttonLabels[2] = {};
    QLabel *status = nullptr;
    QCheckBox *rgbEnabled = nullptr;
    QComboBox *rgbEffect = nullptr;
    QSpinBox *rgbBrightness = nullptr;
    QSpinBox *rgbSpeed = nullptr;
    QPushButton *rgbColorButton = nullptr;
    QCheckBox *rgbCustomColor = nullptr;
    QComboBox *dpiLevel = nullptr;
    QComboBox *pollingRate = nullptr;

    MouseProfile *currentProfile()
    {
        const int index = profileCombo->currentIndex();
        if (index < 0 || index >= store.profiles().size())
            return nullptr;
        return &store.profiles()[index];
    }

    Macro *currentMacro()
    {
        auto *profile = currentProfile();
        if (!profile)
            return nullptr;

        const int index = macroList->currentIndex();
        if (index < 0 || index >= profile->macros.size())
            return nullptr;

        return &profile->macros[index];
    }

    bool saveStore()
    {
        QString error;
        if (store.save(&error)) {
            status->setText("Zapisano konfigurację.");
            return true;
        }

        QMessageBox::warning(this, "HavitControl", error);
        return false;
    }

    static QString bindingText(const ButtonBinding &binding)
    {
        if (binding.type == "macro")
            return "Makro: " + binding.macroName;

        if (binding.type == "none")
            return "Brak przypisania";

        switch (binding.keyCode) {
        case 113: return "Wyciszenie";
        case 114: return "Głośność −";
        case 115: return "Głośność +";
        case 163: return "Następny utwór";
        case 164: return "Odtwarzaj / pauza";
        case 165: return "Poprzedni utwór";
        case 1: return "ESC";
        case 28: return "Enter";
        case 57: return "Spacja";
        case 105: return "Strzałka w lewo";
        case 106: return "Strzałka w prawo";
        default: return QString("Kod %1").arg(binding.keyCode);
        }
    }

    void refreshRgb()
    {
        auto *profile = currentProfile();
        if (!profile)
            return;

        const auto &rgb = profile->rgb;
        rgbEnabled->blockSignals(true);
        rgbEffect->blockSignals(true);
        rgbBrightness->blockSignals(true);
        rgbSpeed->blockSignals(true);
        rgbCustomColor->blockSignals(true);
        dpiLevel->blockSignals(true);
        pollingRate->blockSignals(true);

        rgbEnabled->setChecked(rgb.enabled);
        rgbEffect->setCurrentIndex(rgb.effect);
        rgbBrightness->setValue(rgb.brightness);
        rgbSpeed->setValue(rgb.speed);
        rgbCustomColor->setChecked(rgb.customColor);
        const int dpiIndex = dpiLevel->findText(QString::number(profile->dpi));
        dpiLevel->setCurrentIndex(dpiIndex >= 0 ? dpiIndex : 0);
        const int pollingIndex = pollingRate->findText(
            QString::number(profile->pollingRate) + " Hz");
        pollingRate->setCurrentIndex(pollingIndex >= 0 ? pollingIndex : 3);

        const QColor color(rgb.red, rgb.green, rgb.blue);
        rgbColorButton->setText(color.name().toUpper());
        rgbColorButton->setStyleSheet(
            QString("background-color: %1;").arg(color.name()));

        rgbEnabled->blockSignals(false);
        rgbEffect->blockSignals(false);
        rgbBrightness->blockSignals(false);
        rgbSpeed->blockSignals(false);
        rgbCustomColor->blockSignals(false);
        dpiLevel->blockSignals(false);
        pollingRate->blockSignals(false);
    }

    void saveRgbSettings()
    {
        auto *profile = currentProfile();
        if (!profile)
            return;

        profile->rgb.enabled = rgbEnabled->isChecked();
        profile->rgb.effect = rgbEffect->currentIndex();
        profile->rgb.brightness = rgbBrightness->value();
        profile->rgb.speed = rgbSpeed->value();
        profile->rgb.customColor = rgbCustomColor->isChecked();

        saveStore();
    }

    void saveDpiSettings()
    {
        auto *profile = currentProfile();
        if (!profile || dpiLevel->currentText().isEmpty())
            return;
        profile->dpi = dpiLevel->currentText().toInt();
        saveStore();
    }

    void savePollingRateSettings()
    {
        auto *profile = currentProfile();
        if (!profile || pollingRate->currentText().isEmpty())
            return;
        profile->pollingRate = pollingRate->currentText().split(' ').first().toInt();
        saveStore();
    }

    void refreshProfiles()
    {
        profileCombo->blockSignals(true);
        profileCombo->clear();

        for (const auto &profile : store.profiles())
            profileCombo->addItem(profile.name);

        int index = profileCombo->findText(store.activeProfile());
        if (index < 0 && profileCombo->count() > 0)
            index = 0;

        profileCombo->setCurrentIndex(index);
        profileCombo->blockSignals(false);
        store.setActiveProfile(profileCombo->currentText());
        auto *profile = currentProfile();
        if (profile) {
            appPatterns->setText(
                profile->applicationPatterns.join(", "));
        }
        refreshRgb();
    }

    void refreshButtons()
    {
        auto *profile = currentProfile();
        if (!profile)
            return;

        for (int i = 0; i < 2; ++i) {
            const QString id = i == 0 ? "275" : "276";
            const auto binding = ButtonBinding::fromJson(
                profile->buttonBindings.value(id).toObject());
            buttonLabels[i]->setText(bindingText(binding));
        }
    }

    void refreshMacros()
    {
        auto *profile = currentProfile();
        macroList->blockSignals(true);
        macroList->clear();

        if (profile) {
            for (const auto &macro : profile->macros)
                macroList->addItem(macro.name);
        }

        macroList->blockSignals(false);
        refreshEvents();
    }

    void refreshEvents()
    {
        eventTable->setRowCount(0);
        auto *macro = currentMacro();
        if (!macro)
            return;

        for (const auto &event : macro->events) {
            const int row = eventTable->rowCount();
            eventTable->insertRow(row);

            eventTable->setItem(row, 0,
                new QTableWidgetItem(QString::number(event.keyCode)));
            eventTable->setItem(row, 1,
                new QTableWidgetItem(
                    event.pressed ? "Naciśnięcie" : "Zwolnienie"));
            eventTable->setItem(row, 2,
                new QTableWidgetItem(QString::number(event.delayMs)));
        }
    }

    void createProfile()
    {
        bool ok = false;
        const QString name = QInputDialog::getText(
            this, "Nowy profil", "Nazwa profilu:",
            QLineEdit::Normal, "", &ok).trimmed();

        if (!ok || name.isEmpty())
            return;

        for (const auto &p : store.profiles()) {
            if (p.name.compare(name, Qt::CaseInsensitive) == 0) {
                QMessageBox::warning(this, "HavitControl",
                                     "Taki profil już istnieje.");
                return;
            }
        }

        MouseProfile profile;
        profile.name = name;
        profile.buttonBindings["275"] =
            ButtonBinding{"key", 115, {}}.toJson();
        profile.buttonBindings["276"] =
            ButtonBinding{"key", 114, {}}.toJson();

        store.profiles().append(profile);
        store.setActiveProfile(name);
        if (saveStore()) {
            refreshProfiles();
            refreshButtons();
            refreshMacros();
        }
    }

    void renameCurrentProfile()
    {
        auto *profile = currentProfile();
        if (!profile)
            return;

        const QString oldName = profile->name;
        bool ok = false;
        const QString name = QInputDialog::getText(
            this, "Zmień nazwę profilu", "Nowa nazwa:",
            QLineEdit::Normal, oldName, &ok).trimmed();

        if (!ok || name.isEmpty() || name == oldName)
            return;

        for (const auto &p : store.profiles()) {
            if (p.name.compare(name, Qt::CaseInsensitive) == 0) {
                QMessageBox::warning(this, "HavitControl",
                                     "Taki profil już istnieje.");
                return;
            }
        }

        profile->name = name;
        store.setActiveProfile(name);
        if (saveStore()) {
            refreshProfiles();
            refreshButtons();
            refreshMacros();
        }
    }

    void deleteCurrentProfile()
    {
        const int index = profileCombo->currentIndex();
        if (index < 0 || store.profiles().size() <= 1)
            return;

        if (QMessageBox::question(
                this, "Usuń profil",
                "Usunąć profil „" + store.profiles()[index].name + "”?")
            != QMessageBox::Yes)
            return;

        store.profiles().removeAt(index);
        store.setActiveProfile(store.profiles().first().name);

        if (saveStore()) {
            refreshProfiles();
            refreshButtons();
            refreshMacros();
        }
    }

    void editBinding(const QString &buttonId)
    {
        auto *profile = currentProfile();
        if (!profile)
            return;

        const auto current = ButtonBinding::fromJson(
            profile->buttonBindings.value(buttonId).toObject());

        QStringList choices = {
            "Brak przypisania",
            "Głośność +",
            "Głośność −",
            "Wyciszenie",
            "Następny utwór",
            "Poprzedni utwór",
            "Odtwarzaj / pauza",
            "ESC", "Enter", "Spacja",
            "Strzałka w lewo", "Strzałka w prawo",
            "Własny kod klawisza Linux"
        };

        for (const auto &macro : profile->macros)
            choices.append("Makro: " + macro.name);

        bool ok = false;
        const QString selected = QInputDialog::getItem(
            this, "Przypisanie przycisku",
            "Wybierz akcję:", choices, 0, false, &ok);

        if (!ok)
            return;

        ButtonBinding binding;

        if (selected == "Brak przypisania") {
            binding.type = "none";
        } else if (selected.startsWith("Makro: ")) {
            binding.type = "macro";
            binding.macroName = selected.mid(7);
        } else {
            binding.type = "key";

            if (selected == "Głośność +") binding.keyCode = 115;
            else if (selected == "Głośność −") binding.keyCode = 114;
            else if (selected == "Wyciszenie") binding.keyCode = 113;
            else if (selected == "Następny utwór") binding.keyCode = 163;
            else if (selected == "Poprzedni utwór") binding.keyCode = 165;
            else if (selected == "Odtwarzaj / pauza") binding.keyCode = 164;
            else if (selected == "ESC") binding.keyCode = 1;
            else if (selected == "Enter") binding.keyCode = 28;
            else if (selected == "Spacja") binding.keyCode = 57;
            else if (selected == "Strzałka w lewo") binding.keyCode = 105;
            else if (selected == "Strzałka w prawo") binding.keyCode = 106;
            else {
                binding.keyCode = QInputDialog::getInt(
                    this, "Kod klawisza Linux",
                    "Podaj kod EV_KEY:",
                    current.keyCode > 0 ? current.keyCode : 1,
                    1, 767, 1, &ok);
                if (!ok)
                    return;
            }
        }

        profile->buttonBindings[buttonId] = binding.toJson();
        if (saveStore())
            refreshButtons();
    }

    void createMacro()
    {
        auto *profile = currentProfile();
        if (!profile)
            return;

        bool ok = false;
        const QString name = QInputDialog::getText(
            this, "Nowe makro", "Nazwa makra:",
            QLineEdit::Normal, "", &ok).trimmed();

        if (!ok || name.isEmpty())
            return;

        for (const auto &m : profile->macros) {
            if (m.name.compare(name, Qt::CaseInsensitive) == 0) {
                QMessageBox::warning(this, "HavitControl",
                                     "Takie makro już istnieje.");
                return;
            }
        }

        Macro macro;
        macro.name = name;
        profile->macros.append(macro);

        if (saveStore())
            refreshMacros();

        macroList->setCurrentIndex(macroList->findText(name));
    }

    void renameCurrentMacro()
    {
        auto *profile = currentProfile();
        auto *macro = currentMacro();
        if (!profile || !macro)
            return;

        const QString oldName = macro->name;
        bool ok = false;
        const QString name = QInputDialog::getText(
            this, "Zmień nazwę makra", "Nowa nazwa:",
            QLineEdit::Normal, oldName, &ok).trimmed();

        if (!ok || name.isEmpty() || name == oldName)
            return;

        for (const auto &m : profile->macros) {
            if (&m != macro &&
                m.name.compare(name, Qt::CaseInsensitive) == 0) {
                QMessageBox::warning(this, "HavitControl",
                                     "Takie makro już istnieje.");
                return;
            }
        }

        macro->name = name;

        // Update button references to this macro.
        for (auto it = profile->buttonBindings.begin();
             it != profile->buttonBindings.end(); ++it) {
            auto binding = ButtonBinding::fromJson(it.value().toObject());
            if (binding.type == "macro" &&
                binding.macroName == oldName) {
                binding.macroName = name;
                it.value() = binding.toJson();
            }
        }

        if (saveStore()) {
            refreshButtons();
            refreshMacros();
        }
    }

    void deleteCurrentMacro()
    {
        auto *profile = currentProfile();
        const int index = macroList->currentIndex();

        if (!profile || index < 0)
            return;

        const QString name = profile->macros[index].name;

        if (QMessageBox::question(
                this, "Usuń makro",
                "Usunąć makro „" + name + "”?")
            != QMessageBox::Yes)
            return;

        profile->macros.removeAt(index);

        // Remove assignments that reference the deleted macro.
        for (auto it = profile->buttonBindings.begin();
             it != profile->buttonBindings.end(); ++it) {
            auto binding = ButtonBinding::fromJson(it.value().toObject());
            if (binding.type == "macro" && binding.macroName == name) {
                binding.type = "none";
                binding.macroName.clear();
                it.value() = binding.toJson();
            }
        }

        if (saveStore()) {
            refreshButtons();
            refreshMacros();
        }
    }

    void editEvent(int row)
    {
        auto *macro = currentMacro();
        if (!macro)
            return;

        const bool editing = row >= 0 && row < macro->events.size();
        MacroEvent event;

        if (editing)
            event = macro->events[row];

        struct KeyOption {
            QString name;
            int code;
        };

        const QVector<KeyOption> keys = {
            {"A", 30}, {"B", 48}, {"C", 46}, {"D", 32},
            {"E", 18}, {"F", 33}, {"G", 34}, {"H", 35},
            {"I", 23}, {"J", 36}, {"K", 37}, {"L", 38},
            {"M", 50}, {"N", 49}, {"O", 24}, {"P", 25},
            {"Q", 16}, {"R", 19}, {"S", 31}, {"T", 20},
            {"U", 22}, {"V", 47}, {"W", 17}, {"X", 45},
            {"Y", 21}, {"Z", 44},
            {"1", 2}, {"2", 3}, {"3", 4}, {"4", 5},
            {"5", 6}, {"6", 7}, {"7", 8}, {"8", 9},
            {"9", 10}, {"0", 11},
            {"Enter", 28}, {"Escape", 1}, {"Spacja", 57},
            {"Tab", 15}, {"Backspace", 14}, {"Delete", 111},
            {"Shift", 42}, {"Ctrl", 29}, {"Alt", 56},
            {"Strzałka w górę", 103},
            {"Strzałka w dół", 108},
            {"Strzałka w lewo", 105},
            {"Strzałka w prawo", 106},
            {"Home", 102}, {"End", 107},
            {"Page Up", 104}, {"Page Down", 109},
            {"F1", 59}, {"F2", 60}, {"F3", 61}, {"F4", 62},
            {"F5", 63}, {"F6", 64}, {"F7", 65}, {"F8", 66},
            {"F9", 67}, {"F10", 68}, {"F11", 87}, {"F12", 88},
            {"Wyciszenie", 113},
            {"Głośność −", 114}, {"Głośność +", 115},
            {"Odtwarzaj / pauza", 164},
            {"Następny utwór", 163},
            {"Poprzedni utwór", 165}
        };

        QStringList names;
        int selected = -1;

        for (int i = 0; i < keys.size(); ++i) {
            names.append(keys[i].name);
            if (keys[i].code == event.keyCode)
                selected = i;
        }

        bool ok = false;
        QString selectedName = QInputDialog::getItem(
            this, "Zdarzenie makra", "Wybierz klawisz:",
            names, selected >= 0 ? selected : 0, false, &ok);

        if (!ok)
            return;

        int code = 0;
        for (const auto &key : keys) {
            if (key.name == selectedName) {
                code = key.code;
                break;
            }
        }

        if (code == 0)
            return;

        const QStringList states = {"Naciśnięcie", "Zwolnienie"};
        const QString state = QInputDialog::getItem(
            this, "Zdarzenie makra", "Rodzaj zdarzenia:",
            states, event.pressed ? 0 : 1, false, &ok);

        if (!ok)
            return;

        const int delay = QInputDialog::getInt(
            this, "Zdarzenie makra",
            "Opóźnienie przed zdarzeniem (ms):",
            event.delayMs, 0, 60000, 10, &ok);

        if (!ok)
            return;

        event.keyCode = code;
        event.pressed = state == "Naciśnięcie";
        event.delayMs = delay;

        if (editing)
            macro->events[row] = event;
        else
            macro->events.append(event);

        if (saveStore())
            refreshEvents();
    }

    void deleteCurrentEvent()
    {
        auto *macro = currentMacro();
        const int row = eventTable->currentRow();

        if (!macro || row < 0 || row >= macro->events.size())
            return;

        macro->events.removeAt(row);
        if (saveStore())
            refreshEvents();
    }

    void moveEvent(int direction)
    {
        auto *macro = currentMacro();
        const int row = eventTable->currentRow();

        if (!macro || row < 0)
            return;

        const int destination = row + direction;
        if (destination < 0 || destination >= macro->events.size())
            return;

        macro->events.swapItemsAt(row, destination);

        if (saveStore()) {
            refreshEvents();
            eventTable->selectRow(destination);
        }
    }
};

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet(R"(
        QWidget {
            color: #e8edf7;
            background: #10131b;
            font-size: 13px;
        }
        QMainWindow > QWidget { background: #10131b; }
        QLabel#appTitle {
            color: #f3f7ff;
            padding-top: 6px;
        }
        QLabel#appSubtitle { color: #77839b; padding-bottom: 8px; }
        QComboBox, QLineEdit, QSpinBox, QTableWidget {
            background: #191e2a;
            border: 1px solid #30394d;
            border-radius: 7px;
            padding: 7px 9px;
            selection-background-color: #7857ff;
            selection-color: white;
        }
        QComboBox:hover, QLineEdit:hover, QSpinBox:hover,
        QTableWidget:hover { border-color: #5868a0; }
        QPushButton {
            background: #20283a;
            border: 1px solid #3d4965;
            border-radius: 7px;
            padding: 8px 13px;
            color: #e8edf7;
        }
        QPushButton:hover { background: #2b3650; border-color: #8a6cff; }
        QPushButton:pressed { background: #172033; }
        QTabWidget::pane {
            background: #151a25;
            border: 1px solid #30394d;
            border-radius: 9px;
            top: -1px;
        }
        QTabBar::tab {
            background: #191e2a;
            color: #8995ab;
            padding: 10px 20px;
            margin-right: 4px;
            border: 1px solid #30394d;
            border-bottom: none;
            border-top-left-radius: 7px;
            border-top-right-radius: 7px;
        }
        QTabBar::tab:selected {
            background: #26213f;
            color: #d9d0ff;
            border-color: #7857ff;
        }
        QCheckBox::indicator {
            width: 17px; height: 17px;
            border-radius: 4px;
            border: 1px solid #53617b;
            background: #191e2a;
        }
        QCheckBox::indicator:checked {
            background: #7857ff;
            border-color: #a28eff;
        }
        QHeaderView::section {
            background: #20283a;
            color: #aeb9ce;
            border: none;
            padding: 7px;
        }
        QTableWidget { gridline-color: #2b3447; }
        QScrollBar:vertical { background: #10131b; width: 11px; }
        QScrollBar::handle:vertical { background: #3a4660; border-radius: 5px; }
    )");
    QCoreApplication::setOrganizationName("HavitControl");
    QCoreApplication::setApplicationName("HavitControl");

    ProfileStore store;
    QString error;

    if (!store.load(&error)) {
        QMessageBox::critical(
            nullptr, "HavitControl",
            "Nie udało się wczytać profili:\n" + error);
        return 1;
    }

    HavitWindow window(store);
    window.show();

    return app.exec();
}
