#pragma once

#include "SDL_compat.h"
#include "utils.h"
#include <QCoreApplication>

namespace Hotkey {
enum KeyCombo {
    KeyComboQuit, KeyComboUngrabInput, KeyComboToggleFullScreen, KeyComboToggleStatsOverlay,
    KeyComboToggleMic, KeyComboToggleMouseMode, KeyComboToggleCursorHide, KeyComboToggleMinimize,
    KeyComboPasteText, KeyComboTogglePointerRegionLock, KeyComboQuitAndExit, KeyComboToggleKeyboardGrab,
#ifdef DEBUG_MIC_AB_CAPTURE
    KeyComboMicABCapture,
#endif
    KeyComboMax
};

constexpr int Chord = KMOD_CTRL | KMOD_ALT | KMOD_SHIFT;

inline int modifiers(int mod)
{
    return ((mod & KMOD_CTRL) ? KMOD_CTRL : 0) | ((mod & KMOD_SHIFT) ? KMOD_SHIFT : 0) |
           ((mod & KMOD_ALT) ? KMOD_ALT : 0) | (mod & (KMOD_GUI | KMOD_MODE));
}

inline KeyCombo special(SDL_Keycode key, SDL_Scancode scan, int mods, bool desktop, bool mic)
{
    if ((modifiers(mods) & Chord) != Chord) return KeyComboMax;
    const struct { KeyCombo action; SDL_Keycode key; SDL_Scancode scan; bool enabled; } combos[] = {
        {KeyComboQuit, SDLK_q, SDL_SCANCODE_Q, true},
        {KeyComboUngrabInput, SDLK_z, SDL_SCANCODE_Z, desktop},
        {KeyComboToggleFullScreen, SDLK_x, SDL_SCANCODE_X, desktop},
        {KeyComboToggleStatsOverlay, SDLK_s, SDL_SCANCODE_S, true},
        {KeyComboToggleMic, SDLK_b, SDL_SCANCODE_B, mic},
        {KeyComboToggleMouseMode, SDLK_m, SDL_SCANCODE_M, true},
        {KeyComboToggleCursorHide, SDLK_c, SDL_SCANCODE_C, true},
        {KeyComboToggleMinimize, SDLK_d, SDL_SCANCODE_D, desktop},
        {KeyComboPasteText, SDLK_v, SDL_SCANCODE_V, true},
        {KeyComboTogglePointerRegionLock, SDLK_l, SDL_SCANCODE_L, true},
        {KeyComboQuitAndExit, SDLK_e, SDL_SCANCODE_E, true},
        {KeyComboToggleKeyboardGrab, SDLK_k, SDL_SCANCODE_K, desktop},
#ifdef DEBUG_MIC_AB_CAPTURE
        {KeyComboMicABCapture, SDLK_r, SDL_SCANCODE_R, true},
#endif
    };
    // All symbols take precedence over physical fallback on non-US layouts.
    for (auto c : combos) if (c.enabled && key == c.key) return c.action;
    for (auto c : combos) if (c.enabled && scan == c.scan) return c.action;
    return KeyComboMax;
}

inline int modifierKey(SDL_Scancode scan)
{
    switch (scan) {
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_RCTRL: return KMOD_CTRL;
    case SDL_SCANCODE_LALT: case SDL_SCANCODE_RALT: return KMOD_ALT;
    case SDL_SCANCODE_LSHIFT: case SDL_SCANCODE_RSHIFT: return KMOD_SHIFT;
    default: return 0;
    }
}

struct Shortcut {
    SDL_Keycode key = SDLK_UNKNOWN;
    SDL_Scancode scan = SDL_SCANCODE_UNKNOWN;
    int mods = 0;
    int singleModifier = 0;
    int mouse = 0;
    int pad = -1;

    explicit Shortcut(QString name)
    {
        if (name.startsWith("Pad:")) {
            auto button = SDL_GameControllerGetButtonFromString(name.mid(4).toLatin1());
            if (button >= 0 && button < SDL_CONTROLLER_BUTTON_MAX &&
                    name.mid(4) == SDL_GameControllerGetStringForButton(button)) pad = button;
            return;
        }
        if (name == "Mouse:4" || name == "Mouse:5") {
            mouse = name == "Mouse:4" ? SDL_BUTTON_X1 : SDL_BUTTON_X2;
            return;
        }
        if (name == "Ctrl") singleModifier = KMOD_CTRL;
        if (name == "Alt") singleModifier = KMOD_ALT;
        if (name == "Shift") singleModifier = KMOD_SHIFT;
        if (singleModifier) return;
        if (name.startsWith("Ctrl+")) { mods |= KMOD_CTRL; name.remove(0, 5); }
        if (name.startsWith("Alt+")) { mods |= KMOD_ALT; name.remove(0, 4); }
        if (name.startsWith("Shift+")) { mods |= KMOD_SHIFT; name.remove(0, 6); }
        const auto code = SDL_GetKeyFromName(name.toUtf8());
        if (code == SDLK_UNKNOWN || QString::fromUtf8(SDL_GetKeyName(code)) != name) return;
        const auto position = SDL_GetScancodeFromName(name.toUtf8());
        if ((code >= SDLK_a && code <= SDLK_z) || (code >= SDLK_0 && code <= SDLK_9) ||
                (code >= SDLK_F1 && code <= SDLK_F12) || (code >= SDLK_F13 && code <= SDLK_F24) ||
                code == SDLK_SPACE || code == SDLK_TAB || code == SDLK_RETURN || code == SDLK_BACKSPACE ||
                (position >= SDL_SCANCODE_INSERT && position <= SDL_SCANCODE_UP)) {
            key = code;
            scan = position;
        }
    }

    bool valid() const {
        return mouse || pad >= 0 || singleModifier || key != SDLK_UNKNOWN;
    }

    bool reserved() const {
        return mods == Chord && special(key, SDL_GetScancodeFromKey(key), mods,
                                         WMUtils::isRunningDesktopEnvironment(), true) != KeyComboMax;
    }

    bool matches(const SDL_Keysym& k) const {
        if (k.scancode == SDL_SCANCODE_UNKNOWN || (k.mod & KMOD_MODE) || ((k.mod & KMOD_RALT) && (k.mod & KMOD_CTRL))) return false;
        if (singleModifier)
            return modifierKey(k.scancode) == singleModifier && !(modifiers(k.mod) & ~singleModifier);
        if (!key || modifiers(k.mod) != mods) return false;
        return k.sym == key || (scan != SDL_SCANCODE_UNKNOWN && k.scancode == scan &&
                               (k.sym == SDLK_UNKNOWN || k.sym > 127));
    }
};

inline QString label(QString name)
{
    if (name.startsWith("Pad:"))
        return QCoreApplication::translate("Hotkey", "Gamepad %1").arg(name.mid(4).toUpper());
    if (name.startsWith("Mouse:")) return "Mouse " + name.right(1);
    return name.replace("Space", QCoreApplication::translate("Hotkey", "Space"));
}

inline QByteArray holdPrompt(const QString& name)
{
    // ModeSeven has no cedilla glyph. Keep the accented name in the Qt controls.
    return QCoreApplication::translate("Hotkey", "HOLD %1").arg(label(name).replace(QChar(0xe7), 'c')).toUtf8();
}
}
