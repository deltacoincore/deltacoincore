// Copyright (c) 2026 The wallet developers
// Distributed under the MIT software license; see COPYING.
#ifndef BITCOIN_QT_WALLETTHEME_H
#define BITCOIN_QT_WALLETTHEME_H
#include <QApplication>
#include <QPalette>
#include <QSettings>
#include <QStyleFactory>
#include <QWidget>
#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#endif
namespace WalletTheme {
inline bool dark() { return QApplication::palette().color(QPalette::Window).lightness() < 128; }
inline bool available() { return QStyleFactory::keys().contains("Fusion", Qt::CaseInsensitive); }
inline QString navigationStyle(const QString& name, const QString& accent)
{
    const QString border = dark() ? "#3f4147" : "#d6cbd0";
    const QString hover = dark() ? "#3f4147" : "#e7edf5";
    const QString checked = dark() ? "#404249" : "#dce7f4";
    // All states keep identical borders/padding/font metrics. In particular,
    // checked buttons must not acquire an extra border and shift their text.
    return QString("QToolBar#%1 { border-top: 1px solid %2; border-bottom: 1px solid %2; padding: 1px 0; spacing: 0; } "
        "QToolBar#%1 QToolButton { background: transparent; color: palette(button-text); border: 1px solid transparent; border-radius: 2px; padding: 6px 10px; margin: 1px; font-weight: normal; } "
        "QToolBar#%1 QToolButton:hover { background: %3; border-color: %4; } "
        "QToolBar#%1 QToolButton:checked, QToolBar#%1 QToolButton:pressed { background: %5; border-color: %4; padding: 6px 10px; }")
        .arg(name).arg(border).arg(hover).arg(accent).arg(checked);
}
inline QColor splashText() { return dark() ? QApplication::palette().color(QPalette::WindowText) : QColor(100,100,100); }
inline QColor splashCenter() { return dark() ? QColor("#35373c") : QColor(Qt::white); }
inline QColor splashEdge() { return dark() ? QApplication::palette().color(QPalette::Window) : QColor(247,247,247); }
inline void applyTitleBar(QWidget *widget)
{
#ifdef Q_OS_WIN
    if (!widget || !dark()) return;
    // Load only the Windows system copy. Unsupported Windows versions simply
    // retain their native frame; no security or window-manager setting changes.
    typedef HRESULT (WINAPI *SetAttribute)(HWND, DWORD, LPCVOID, DWORD);
    static HMODULE library = []() -> HMODULE {
        wchar_t directory[MAX_PATH + 1] = {};
        const UINT length = GetSystemDirectoryW(directory, MAX_PATH);
        if (!length || length >= MAX_PATH) return nullptr;
        const std::wstring path = std::wstring(directory) + L"\\dwmapi.dll";
        return LoadLibraryW(path.c_str());
    }();
    static SetAttribute setAttribute = library ? reinterpret_cast<SetAttribute>(GetProcAddress(library, "DwmSetWindowAttribute")) : nullptr;
    if (!setAttribute) return;
    const BOOL enabled = TRUE;
    const HWND window = reinterpret_cast<HWND>(widget->winId());
    if (FAILED(setAttribute(window, 20, &enabled, sizeof(enabled)))) setAttribute(window, 19, &enabled, sizeof(enabled));
#else
    Q_UNUSED(widget);
#endif
}
inline void applyStartup()
{
    if (!available() || !QSettings().value("walletDarkTheme", false).toBool()) return;
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QPalette p;
    p.setColor(QPalette::Window, QColor("#2b2d31"));
    p.setColor(QPalette::WindowText, QColor("#dbdee1"));
    p.setColor(QPalette::Base, QColor("#1e1f22"));
    p.setColor(QPalette::AlternateBase, QColor("#35373c"));
    p.setColor(QPalette::Text, QColor("#dbdee1"));
    p.setColor(QPalette::Button, QColor("#313338"));
    p.setColor(QPalette::ButtonText, QColor("#dbdee1"));
    p.setColor(QPalette::ToolTipBase, QColor("#313338"));
    p.setColor(QPalette::ToolTipText, QColor("#ffffff"));
    p.setColor(QPalette::Highlight, QColor("#5865f2"));
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::Link, QColor("#00a8fc"));
    p.setColor(QPalette::LinkVisited, QColor("#b59be9"));
    p.setColor(QPalette::Light, QColor("#4e5058"));
    p.setColor(QPalette::Mid, QColor("#3f4147"));
    p.setColor(QPalette::Dark, QColor("#111214"));
    p.setColor(QPalette::Disabled, QPalette::Text, QColor("#949ba4"));
    p.setColor(QPalette::Disabled, QPalette::WindowText, QColor("#949ba4"));
    p.setColor(QPalette::Disabled, QPalette::ButtonText, QColor("#949ba4"));
    QApplication::setPalette(p);
    qApp->setStyleSheet("QToolTip { color: #ffffff; background: #313338; border: 1px solid #4e5058; }"
        "QMenu { border: 1px solid #4e5058; } QMenu::item:selected { background: #5865f2; }"
        "QHeaderView::section { background: #313338; color: #dbdee1; padding: 4px; border: 1px solid #3f4147; }"
        "QProgressBar { background: #1e1f22; color: #dbdee1; border: 1px solid #4e5058; text-align: center; }"
        "QProgressBar::chunk { background: #5865f2; } QLabel[walletHint=\"true\"] { color: #b5bac1; }");
}
}
#endif
