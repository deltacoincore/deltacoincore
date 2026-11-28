// Copyright (c) 2011-2018 The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#ifndef BITCOIN_QT_GUICONSTANTS_H
#define BITCOIN_QT_GUICONSTANTS_H

#include <QApplication>
#include <QPalette>

/* Milliseconds between model updates */
static const int MODEL_UPDATE_DELAY = 250;

/* AskPassphraseDialog -- Maximum passphrase length */
static const int MAX_PASSPHRASE_SIZE = 1024;

/* BitcoinGUI -- Size of icons in status bar */
static const int STATUSBAR_ICONSIZE = 16;

static const bool DEFAULT_SPLASHSCREEN = true;

/* Invalid field background style */
#define STYLE_INVALID "background:#FF8080;color:#000000"

/* Transaction list -- unconfirmed transaction */
#define COLOR_UNCONFIRMED (QApplication::palette().color(QPalette::Window).lightness() < 128 ? QColor(170, 179, 194) : QColor(128, 128, 128))
/* Transaction list -- negative amount */
#define COLOR_NEGATIVE (QApplication::palette().color(QPalette::Window).lightness() < 128 ? QColor(255, 142, 142) : QColor(255, 0, 0))
/* Transaction list -- bare address (without label) */
#define COLOR_BAREADDRESS QColor(140, 140, 140)
/* Transaction list -- TX status decoration - open until date */
#define COLOR_TX_STATUS_OPENUNTILDATE (QApplication::palette().color(QPalette::Window).lightness() < 128 ? QColor(142, 188, 255) : QColor(64, 64, 255))
/* Transaction list -- TX status decoration - danger, tx needs attention */
#define COLOR_TX_STATUS_DANGER QColor(200, 100, 100)
/* Transaction list -- TX status decoration - default color */
#define COLOR_BLACK QApplication::palette().color(QPalette::Text)

/* Tooltips longer than this (in characters) are converted into rich text,
   so that they can be word-wrapped.
 */
static const int TOOLTIP_WRAP_THRESHOLD = 80;

/* Maximum allowed URI length */
static const int MAX_URI_LENGTH = 255;

/* QRCodeDialog -- size of exported QR Code image */
#define QR_IMAGE_SIZE 300

/* Number of frames in spinner animation */
#define SPINNER_FRAMES 36

#define QAPP_ORG_NAME "Deltacoin"
#define QAPP_ORG_DOMAIN "deltacoin.org"
#define QAPP_APP_NAME_DEFAULT "Deltacoin-Qt"
#define QAPP_APP_NAME_TESTNET "Deltacoin-Qt-testnet"
#define QAPP_APP_NAME_REGTEST "Deltacoin-Qt-regtest"

/* One gigabyte (GB) in bytes */
static constexpr uint64_t GB_BYTES{1000000000};

#endif // BITCOIN_QT_GUICONSTANTS_H
