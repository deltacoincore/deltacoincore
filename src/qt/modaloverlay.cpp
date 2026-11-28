// Copyright (c) 2016-2018 The Bitcoin Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <qt/modaloverlay.h>
#include <qt/forms/ui_modaloverlay.h>

#include <qt/guiutil.h>

#include <chainparams.h>

#include <QTimer>
#include <QResizeEvent>
#include <QPropertyAnimation>

ModalOverlay::ModalOverlay(QWidget *parent) :
QWidget(parent),
ui(new Ui::ModalOverlay),
bestHeaderHeight(0),
bestHeaderDate(QDateTime()),
layerIsVisible(false),
userClosed(false)
{
    ui->setupUi(this);
    connect(ui->closeButton, &QPushButton::clicked, this, &ModalOverlay::closeClicked);
    if (parent) {
        parent->installEventFilter(this);
        raise();
    }

    sampleClock.start();
    QTimer *refreshTimer = new QTimer(this);
    connect(refreshTimer, &QTimer::timeout, this, &ModalOverlay::refreshProgress);
    refreshTimer->start(1000);
    setVisible(false);
}

ModalOverlay::~ModalOverlay()
{
    delete ui;
}

bool ModalOverlay::eventFilter(QObject * obj, QEvent * ev) {
    if (obj == parent()) {
        if (ev->type() == QEvent::Resize) {
            QResizeEvent * rev = static_cast<QResizeEvent*>(ev);
            resize(rev->size());
            if (!layerIsVisible)
                setGeometry(0, height(), width(), height());

        }
        else if (ev->type() == QEvent::ChildAdded) {
            raise();
        }
    }
    return QWidget::eventFilter(obj, ev);
}

//! Tracks parent widget changes
bool ModalOverlay::event(QEvent* ev) {
    if (ev->type() == QEvent::ParentAboutToChange) {
        if (parent()) parent()->removeEventFilter(this);
    }
    else if (ev->type() == QEvent::ParentChange) {
        if (parent()) {
            parent()->installEventFilter(this);
            raise();
        }
    }
    return QWidget::event(ev);
}

void ModalOverlay::setKnownBestHeight(int count, const QDateTime& blockDate)
{
    if (count != lastBlockCount) fullySynced = false;
    bestHeaderHeight = std::max(0, count);
    bestHeaderDate = blockDate;
    refreshProgress();
}

void ModalOverlay::tipUpdate(int count, const QDateTime& blockDate, double verification)
{
    fullySynced = false;
    lastBlockCount = count;
    lastBlockDate = blockDate;
    lastVerification = verification;
    blockRate.observe(sampleClock.elapsed(), count);
    refreshProgress();
}

void ModalOverlay::setSynced(bool synced)
{
    fullySynced = synced;
    refreshProgress();
}

void ModalOverlay::refreshProgress()
{
    if (fullySynced && lastBlockCount >= 0) {
        ui->progressBar->setRange(0, 10000);
        ui->progressBar->setValue(10000);
        ui->percentageProgress->setText(tr("100% (%1 blocks validated)").arg(lastBlockCount));
        ui->numberOfBlocksLeft->setText("0");
        ui->progressIncreasePerH->setText(tr("Up to date"));
        ui->expectedTimeLeft->setText(tr("Up to date"));
        ui->newestBlockDate->setText(lastBlockDate.toString());
        return;
    }
    const qint64 now = sampleClock.elapsed();
    const qint64 spacing = std::max<int64_t>(1, Params().GetConsensus().nPowTargetSpacing);
    const bool targetKnown = bestHeaderDate.isValid() && bestHeaderHeight > 0 &&
        bestHeaderHeight >= lastBlockCount &&
        bestHeaderDate.secsTo(QDateTime::currentDateTime()) >= -7200 &&
        bestHeaderDate.secsTo(QDateTime::currentDateTime()) < 24 * spacing;
    ui->newestBlockDate->setText(lastBlockDate.isValid() ? lastBlockDate.toString() : tr("Waiting for blocks"));
    ui->numberOfBlocksLeft->setText(targetKnown && lastBlockCount >= 0
        ? QString::number(bestHeaderHeight - lastBlockCount)
        : tr("Downloading headers (%1 received)").arg(bestHeaderHeight));
    if (lastBlockCount >= 0 && targetKnown) {
        const double fraction = WalletSync::fraction(lastBlockCount, bestHeaderHeight, lastVerification);
        ui->progressBar->setRange(0, 10000);
        ui->progressBar->setValue(static_cast<int>(fraction * 10000));
        ui->percentageProgress->setText(tr("%1% (%2 / %3 blocks)").arg(QString::number(fraction * 100, 'f', 1)).arg(lastBlockCount).arg(bestHeaderHeight));
    } else {
        ui->progressBar->setRange(0, 0);
        ui->percentageProgress->setText(tr("%1 blocks validated; waiting for header target").arg(std::max(0, lastBlockCount)));
    }
    const double rate = blockRate.blocksPerSecond(now);
    ui->progressIncreasePerH->setText(rate > 0 ? tr("%1 blocks/hour").arg(QString::number(rate * 3600, 'f', 0)) : tr("Measuring block speed..."));
    const int64_t remaining = targetKnown ? blockRate.secondsLeft(now, lastBlockCount, bestHeaderHeight) : -1;
    if (blockRate.stalled(now)) {
        ui->expectedTimeLeft->setText(tr("Waiting for blocks"));
    } else if (!targetKnown) {
        ui->expectedTimeLeft->setText(tr("Waiting for header target"));
    } else if (lastBlockCount >= bestHeaderHeight) {
        ui->expectedTimeLeft->setText(tr("Checking chain status..."));
    } else {
        ui->expectedTimeLeft->setText(remaining >= 0 ? tr("About %1").arg(GUIUtil::formatNiceTimeOffset(remaining)) : tr("Measuring block speed..."));
    }
}

void ModalOverlay::toggleVisibility()
{
    showHide(layerIsVisible, true);
    if (!layerIsVisible)
        userClosed = true;
}

void ModalOverlay::showHide(bool hide, bool userRequested)
{
    if ( (layerIsVisible && !hide) || (!layerIsVisible && hide) || (!hide && userClosed && !userRequested))
        return;

    if (!isVisible() && !hide)
        setVisible(true);

    setGeometry(0, hide ? 0 : height(), width(), height());

    QPropertyAnimation* animation = new QPropertyAnimation(this, "pos");
    animation->setDuration(300);
    animation->setStartValue(QPoint(0, hide ? 0 : this->height()));
    animation->setEndValue(QPoint(0, hide ? this->height() : 0));
    animation->setEasingCurve(QEasingCurve::OutQuad);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
    layerIsVisible = !hide;
}

void ModalOverlay::closeClicked()
{
    showHide(true);
    userClosed = true;
}
