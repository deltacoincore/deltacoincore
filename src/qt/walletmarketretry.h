// Copyright (c) 2026 The wallet developers
// Distributed under the MIT software license; see COPYING.
#ifndef BITCOIN_QT_WALLETMARKETRETRY_H
#define BITCOIN_QT_WALLETMARKETRETRY_H
#include <QCoreApplication>
#include <QDateTime>
#include <QElapsedTimer>
#include <QMap>
#include <QRegExp>
#include <QSettings>
#include <QStringList>
#include <limits>

namespace WalletMarketRetry {
// Large numeric headers saturate without wrapping into an immediate retry.
inline qint64 maximumDelay() { return std::numeric_limits<qint64>::max()/4; }
inline int monthNumber(const QString& text)
{
    const QStringList months={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};
    return months.indexOf(text)+1;
}
inline QTime httpTime(const QString& text)
{
    return QTime(text.left(2).toInt(),text.mid(3,2).toInt(),text.mid(6,2).toInt());
}
inline qint64 retryAfter(const QByteArray& header, const QDateTime& now)
{
    const QByteArray value=header.trimmed();
    if (value.isEmpty() || !now.isValid()) return -1;
    bool digits=true;
    for (char c:value) if (c<'0' || c>'9') { digits=false; break; }
    if (digits) {
        qint64 seconds=0;
        for (char c:value) {
            if (seconds>(maximumDelay()/1000-(c-'0'))/10) return maximumDelay();
            seconds=seconds*10+(c-'0');
        }
        return seconds*1000;
    }
    if (value.size()>128) return -1;
    const QString text=QString::fromLatin1(value);
    QDate parsedDate;
    QTime parsedTime;
    // All three HTTP-date forms; parsing is independent of the user's locale.
    if (QRegExp("(Mon|Tue|Wed|Thu|Fri|Sat|Sun), [0-9]{2} [A-Za-z]{3} [0-9]{4} [0-9]{2}:[0-9]{2}:[0-9]{2} GMT").exactMatch(text))
    {
        parsedDate=QDate(text.mid(12,4).toInt(),monthNumber(text.mid(8,3)),text.mid(5,2).toInt());
        parsedTime=httpTime(text.mid(17,8));
    }
    else if (QRegExp("(Monday|Tuesday|Wednesday|Thursday|Friday|Saturday|Sunday), [0-9]{2}-[A-Za-z]{3}-[0-9]{2} [0-9]{2}:[0-9]{2}:[0-9]{2} GMT").exactMatch(text)) {
        const QString value=text.mid(text.indexOf(',')+2);
        parsedDate=QDate(2000,monthNumber(value.mid(3,3)),value.left(2).toInt());
        parsedTime=httpTime(value.mid(10,8));
        if (parsedDate.isValid()) {
            int year=((now.date().year()+50)/100)*100+value.mid(7,2).toInt();
            if (QDateTime(QDate(year,parsedDate.month(),parsedDate.day()),parsedTime,Qt::UTC)>now.toUTC().addYears(50)) year-=100;
            parsedDate=QDate(year,parsedDate.month(),parsedDate.day());
        }
    } else if (QRegExp("(Mon|Tue|Wed|Thu|Fri|Sat|Sun) [A-Za-z]{3} [ 0-9][0-9] [0-9]{2}:[0-9]{2}:[0-9]{2} [0-9]{4}").exactMatch(text)) {
        const QStringList parts=text.mid(4).simplified().split(' ');
        if (parts.size()!=4) return -1;
        parsedDate=QDate(parts[3].toInt(),monthNumber(parts[0]),parts[1].toInt());
        parsedTime=httpTime(parts[2]);
    }
    // Never parse a GMT header through LocalTime: DST gaps are valid UTC times.
    const QDateTime date(parsedDate,parsedTime,Qt::UTC);
    if (!date.isValid()) return -1;
    return qMax(qint64(0),now.toUTC().msecsTo(date));
}
struct State {
    bool loaded{false};
    int strikes{0};
    qint64 until{0},duration{0};
    QElapsedTimer elapsed;
};
inline QMap<QString,State>& states() { static QMap<QString,State> value; return value; }
inline QString key(const QString& host)
{
    return QCoreApplication::organizationName()+"/"+QCoreApplication::applicationName()+"/"+host;
}
inline QString setting(const QString& host) { return "walletMarketCooldown/"+host; }
inline State& state(const QString& host)
{
    State& result=states()[key(host)];
    if (!result.loaded) {
        QSettings settings;
        result.until=qMax(qint64(0),settings.value(setting(host)+"/until",0).toLongLong());
        result.strikes=qBound(0,settings.value(setting(host)+"/strikes",0).toInt(),8);
        result.loaded=true;
    }
    return result;
}
inline qint64 remaining(const QString& host, const QDateTime& now=QDateTime::currentDateTimeUtc())
{
    State& current=state(host);
    const qint64 wall=qMax(qint64(0),current.until-now.toMSecsSinceEpoch());
    const qint64 monotonic=current.elapsed.isValid() ? qMax(qint64(0),current.duration-current.elapsed.elapsed()) : 0;
    return qMax(wall,monotonic);
}
inline qint64 limited(const QString& host, const QByteArray& header,
    const QDateTime& now=QDateTime::currentDateTimeUtc(), int jitter=-1)
{
    State& current=state(host);
    current.strikes=qMin(8,current.strikes+1);
    qint64 backoff=300000;
    for (int i=1;i<current.strikes;++i) backoff=qMin(qint64(21600000),backoff*2);
    if (jitter<0) jitter=int(now.toMSecsSinceEpoch()%30001);
    backoff+=qBound(0,jitter,30000);
    const qint64 delay=qMax(remaining(host,now),qMax(backoff,retryAfter(header,now)));
    current.duration=delay;
    current.until=now.toMSecsSinceEpoch()+delay;
    current.elapsed.restart();
    QSettings settings;
    settings.setValue(setting(host)+"/until",current.until);
    settings.setValue(setting(host)+"/strikes",current.strikes);
    return delay;
}
inline void success(const QString& host)
{
    // A concurrent successful response must not erase a newer provider cooldown.
    if (remaining(host)>0) return;
    State& current=state(host);
    current=State();current.loaded=true;
    QSettings().remove(setting(host));
}
inline int timerDelay(qint64 normal,qint64 cooldown)
{
    // Recheck long waits in safe chunks; request() checks the deadline again.
    return int(qMin(qint64(86400000),qMax(normal,cooldown)));
}
}
#endif
