// Copyright (c) 2026 The wallet developers
// Distributed under the MIT software license; see COPYING.
#ifndef BITCOIN_QT_WALLETMARKET_H
#define BITCOIN_QT_WALLETMARKET_H
#include <qt/walletmarketretry.h>
#include <QActionGroup>
#include <QDateTime>
#include <QElapsedTimer>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QMenu>
#include <QNetworkAccessManager>
#include <QNetworkCookieJar>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QRegExp>
#include <QSettings>
#include <QStringList>
#include <QTimer>
#include <QUrlQuery>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>

namespace WalletMarket {
inline QStringList currencies() { return {"USD", "GBP", "EUR", "CAD", "AUD", "JPY", "INR", "BRL"}; }
inline QString selectedCurrency()
{
    const QString value = QSettings().value("walletDisplayCurrency", "USD").toString();
    return currencies().contains(value) ? value : QString("USD");
}
inline void addSettings(QMenu *settings, bool automatic)
{
    QAction *estimates = settings->addAction(automatic
        ? QObject::tr("Automatic market estimates (restart required)")
        : QObject::tr("Market estimates (restart required)"));
    estimates->setCheckable(true);
    estimates->setChecked(QSettings().value("walletUsdEstimates", true).toBool());
    QObject::connect(estimates, &QAction::toggled, settings, [](bool enabled) { QSettings().setValue("walletUsdEstimates", enabled); });
    QMenu *menu = settings->addMenu(QObject::tr("Display currency (restart required)"));
    QActionGroup *group = new QActionGroup(menu);
    group->setExclusive(true);
    for (const QString& code : currencies()) {
        QAction *action = menu->addAction(code);
        action->setCheckable(true);
        group->addAction(action);
        action->setChecked(code == selectedCurrency());
        QObject::connect(action, &QAction::triggered, menu, [code] { QSettings().setValue("walletDisplayCurrency", code); });
    }
}
struct Quote {
    double price{0};
    QDateTime updated;
    QString currency{"USD"};
};
inline bool object(const QByteArray& bytes, QJsonObject& out)
{
    if (bytes.size() > 65536) return false;
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) return false;
    out = doc.object();
    return true;
}
inline bool quoteValue(double price, const QString& updatedText, const QString& currency, const QDateTime& now, Quote& out)
{
    const auto updated = QDateTime::fromString(updatedText, Qt::ISODate);
    if (!currencies().contains(currency) || !std::isfinite(price) || price <= 0 || price > 1000000000.0 ||
        !updatedText.endsWith("Z") || !updated.isValid() || !now.isValid() || updated.secsTo(now) < -120) return false;
    out.price = price;
    out.updated = updated.toUTC();
    out.currency = currency;
    return true;
}
inline bool parse(const QByteArray& bytes, const QString& id, const QString& symbol, const QDateTime& now, Quote& out, const QString& currency = "USD")
{
    QJsonObject root;
    if (id.isEmpty() || symbol.isEmpty() || !object(bytes, root) || root.value("id").toString() != id || root.value("symbol").toString() != symbol) return false;
    return quoteValue(root.value("quotes").toObject().value(currency).toObject().value("price").toDouble(-1), root.value("last_updated").toString(), currency, now, out);
}
inline bool fresh(const Quote& quote, const QDateTime& now, int64_t receivedMs)
{
    return currencies().contains(quote.currency) && quote.price > 0 && std::isfinite(quote.price) && quote.updated.isValid() && now.isValid() &&
        receivedMs >= 0 && receivedMs <= 900000 && quote.updated.secsTo(now) >= -120 && quote.updated.secsTo(now) <= 900;
}
inline bool total(std::initializer_list<int64_t> parts, int64_t& out)
{
    int64_t sum = 0;
    for (const int64_t part : parts) {
        if (part < 0 || part > std::numeric_limits<int64_t>::max() - sum) return false;
        sum += part;
    }
    out = sum;
    return true;
}
inline QString money(double value, bool perCoin, const QString& currency)
{
    if (!currencies().contains(currency) || !std::isfinite(value) || value < 0) return QString();
    QString prefix = "$";
    if (currency == "GBP") prefix = QChar(0x00a3);
    else if (currency == "EUR") prefix = QChar(0x20ac);
    else if (currency == "CAD") prefix = "CA$";
    else if (currency == "AUD") prefix = "A$";
    else if (currency == "JPY") prefix = QChar(0x00a5);
    else if (currency == "INR") prefix = QChar(0x20b9);
    else if (currency == "BRL") prefix = "R$";
    if (value > 0 && value < 0.00000001) return "< " + prefix + "0.00000001";
    return prefix + QString::number(value, 'f', perCoin || (value > 0 && value < 0.01) ? 8 : 2);
}
// Metadata is checked locally. URLs from provider responses are never followed.
inline bool officialWebsite(const QJsonArray& urls)
{
    for (const auto& value : urls) {
        const QUrl url(value.toString());
        if ((url.scheme() == "https" || url.scheme() == "http") && url.userInfo().isEmpty() &&
            (url.host() == "deltacoincore.com" || url.host() == "www.deltacoincore.com")) return true;
    }
    return false;
}
inline bool officialRepository(const QJsonArray& urls)
{
    for (const auto& value : urls) {
        const QUrl url(value.toString());
        QString path = url.path();
        if (path.endsWith('/')) path.chop(1);
        if (path.endsWith(".git")) path.chop(4);
        if (url.scheme() == "https" && url.host() == "github.com" && url.userInfo().isEmpty() &&
            path == "/deltacoincore/deltacoincore") return true;
    }
    return false;
}
inline bool deltaIdentity(const QJsonObject& root, const QString& id, bool gecko)
{
    if (root.value("id").toString() != id || root.value("symbol").toString().toUpper() != "DECO" ||
        root.value("name").toString().toLower() != "deltacoin") return false;
    const auto links = root.value("links").toObject();
    return officialWebsite(links.value(gecko ? "homepage" : "website").toArray()) &&
        officialRepository(gecko ? links.value("repos_url").toObject().value("github").toArray() : links.value("source_code").toArray()) &&
        (gecko || root.value("is_active").toBool(false));
}
inline bool parseGecko(const QByteArray& bytes, const QString& id, const QString& currency, const QDateTime& now, Quote& out)
{
    QJsonObject root;
    if (!object(bytes, root) || !deltaIdentity(root, id, true)) return false;
    const auto market = root.value("market_data").toObject();
    return quoteValue(market.value("current_price").toObject().value(currency.toLower()).toDouble(-1), market.value("last_updated").toString(), currency, now, out);
}
inline QString listingId(const char *setting, const char *fallback)
{
    const QString value = QSettings().value(setting, fallback).toString();
    return QRegExp("[a-z0-9][a-z0-9-]{0,63}").exactMatch(value) ? value : QString(fallback);
}
// Pure local formatting: transaction details never fetch prices or submit data.
inline QString transactionHtml(const Quote& quote, const QDateTime& now, int64_t receivedMs,
    bool cached, int64_t credit, int64_t debit, bool staking, bool complete)
{
    const QString label = (staking
        ? QObject::tr("Approximate %1 value at current price (staking reward only)")
        : QObject::tr("Approximate %1 value at current price (net amount)")).arg(quote.currency);
    const bool validAmount = complete && credit >= 0 && debit >= 0 && (!staking || credit >= debit);
    QString value = QObject::tr("Unavailable");
    if (validAmount && fresh(quote, now, receivedMs)) {
        const int64_t amount = credit - debit;
        const QString formatted = money(std::fabs(amount / 100000000.0) * quote.price, false, quote.currency);
        if (!formatted.isEmpty()) value = (amount < 0 ? "-" : "") + formatted + " " + quote.currency;
    }
    QString html = "<b>" + label.toHtmlEscaped() + ":</b> " + value.toHtmlEscaped() + "<br>";
    if (quote.updated.isValid()) {
        html += QObject::tr("Quote updated: %1 UTC.").arg(quote.updated.toUTC().toString("yyyy-MM-dd HH:mm:ss")).toHtmlEscaped();
        if (cached) html += " " + QObject::tr("Cached quote.").toHtmlEscaped();
        html += "<br>";
    }
    html += QObject::tr("Uses the quote available when these details were opened, not the price at the time of the transaction. Market estimate only; not a guaranteed sale value.").toHtmlEscaped() + "<br>";
    if (!staking) html += QObject::tr("Based on the net amount, including fees for outgoing transactions.").toHtmlEscaped() + "<br>";
    return html;
}

// Only public coin IDs/currency codes leave the wallet. Amounts stay local.
class Display : public QObject {
    enum Request { FixedQuote, PaprikaIdentity, PaprikaQuote, GeckoQuote };
#ifdef WALLET_MARKET_TESTING
    friend struct DisplayFixture;
#endif
    QLabel *unitLabel;
    QLabel *totalLabel;
    const bool configured;
    const QUrl endpoint;
    const QString coinId;
    const QString symbol;
    const bool autoWake;
    const QString currency;
    const QString paprikaId;
    const QString geckoId;
    bool enabled{false};
    bool running{false};
    bool fetchFailed{false};
    bool balanceValid{false};
    bool overviewPrivate{false};
    int64_t balance{0};
    Quote quote;
    QElapsedTimer received;
    QElapsedTimer identityChecked;
    Request provider{PaprikaIdentity};
    QString source;
    QNetworkAccessManager *manager{nullptr};
    QPointer<QNetworkReply> pending;
    QTimer *poll;
    QTimer *freshness;
    QByteArray body;
    bool hasFreshQuote() const { return received.isValid() && fresh(quote, QDateTime::currentDateTimeUtc(), received.elapsed()); }
    void render()
    {
        const bool current = hasFreshQuote();
        const bool visible = enabled && current;
        unitLabel->setVisible(visible);
        totalLabel->setVisible(visible);
        if (!visible) { unitLabel->clear(); totalLabel->clear(); return; }
        const bool hasQuote = quote.price > 0 && quote.updated.isValid();
        if (!hasQuote) {
            unitLabel->setText(tr("%1 quote unavailable").arg(currency));
            totalLabel->setText(tr("Estimated total: unavailable"));
        } else {
            unitLabel->setText(tr("1 %1 ≈ %2 %3%4").arg(symbol).arg(money(quote.price, true, currency)).arg(currency).arg(!current ? tr(" (stale)") : fetchFailed ? tr(" (cached)") : QString()));
            const double value = (balance / 100000000.0) * quote.price;
            totalLabel->setText(current && balanceValid && std::isfinite(value)
                ? tr("Estimated total ≈ %1 %2").arg(money(value, false, currency)).arg(currency) : tr("Estimated total: unavailable"));
        }
        if (overviewPrivate) totalLabel->setText(tr("Estimated total: hidden"));
        const QString detail = tr("%1 public market estimate; not a guaranteed sale value. Total includes pending, immature and staking amounts, excludes watch-only funds. No addresses or balances are sent. Disable in Settings (restart required).").arg(source.isEmpty() ? QString("CoinPaprika") : source) +
            (hasQuote ? tr(" Quote updated: %1 UTC.").arg(quote.updated.toString("yyyy-MM-dd HH:mm:ss")) : QString());
        unitLabel->setToolTip(detail);
        totalLabel->setToolTip(detail);
    }
    QUrl quoteUrl(const QUrl& url) const
    {
        QUrl result(url);
        QUrlQuery query;
        query.addQueryItem("quotes", currency);
        result.setQuery(query);
        return result;
    }
    void schedule()
    {
        const qint64 cooldown=autoWake
            ? qMin(WalletMarketRetry::remaining("api.coinpaprika.com"),WalletMarketRetry::remaining("api.coingecko.com"))
            : WalletMarketRetry::remaining(endpoint.host());
        poll->start(WalletMarketRetry::timerDelay(autoWake && !hasFreshQuote() ? 43200000 : 300000,cooldown));
        render();
    }
    void request(Request kind)
    {
        if (!running || !manager || pending) return;
        QUrl url;
        if (kind == FixedQuote) url = quoteUrl(endpoint);
        else if (kind == PaprikaIdentity) url = QUrl("https://api.coinpaprika.com/v1/coins/" + paprikaId);
        else if (kind == PaprikaQuote) url = quoteUrl(QUrl("https://api.coinpaprika.com/v1/tickers/" + paprikaId));
        else url = QUrl("https://api.coingecko.com/api/v3/coins/" + geckoId + "?localization=false&tickers=false&market_data=true&community_data=false&developer_data=false&sparkline=false");
        // All endpoints on a throttled provider share its cooldown, including
        // identity requests and additional open wallet overviews.
        if (WalletMarketRetry::remaining(url.host())>0) {
            fetchFailed=true;
            if (autoWake && kind!=GeckoQuote && WalletMarketRetry::remaining("api.coingecko.com")==0) {
                render();
                QTimer::singleShot(0,this,[this] { this->request(GeckoQuote); });
            } else {
                if (autoWake) provider=PaprikaIdentity;
                schedule();
            }
            return;
        }
        QNetworkRequest request(url);
        request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        request.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
        request.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
        request.setAttribute(QNetworkRequest::AuthenticationReuseAttribute, QNetworkRequest::Manual);
        request.setRawHeader("Accept", "application/json");
        request.setRawHeader("User-Agent", "WalletMarket/1.1");
        body.clear();
        QNetworkReply *reply = manager->get(request);
        pending = reply;
        reply->setReadBufferSize(65537);
        QTimer *timeout = new QTimer(reply);
        timeout->setSingleShot(true);
        connect(timeout, &QTimer::timeout, reply, &QNetworkReply::abort);
        connect(reply, &QNetworkReply::readyRead, this, [this, reply] {
            body += reply->readAll();
            if (body.size() > 65536) reply->abort();
        });
        connect(reply, &QNetworkReply::finished, this, [this, reply, timeout, kind] {
            timeout->stop();
            body += reply->readAll();
            const int status=reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            const QByteArray retryAfter=reply->rawHeader("Retry-After");
            const QString host=reply->url().host();
            const bool ok = reply->error() == QNetworkReply::NoError && status == 200 && body.size() <= 65536;
            Quote next;
            bool valid = false;
            if (kind == PaprikaIdentity) {
                QJsonObject identity;
                valid = ok && object(body, identity) && deltaIdentity(identity, paprikaId, false);
                if (valid) identityChecked.restart();
            } else if (kind == GeckoQuote) {
                valid = ok && parseGecko(body, geckoId, currency, QDateTime::currentDateTimeUtc(), next) && fresh(next, QDateTime::currentDateTimeUtc(), 0);
            } else {
                valid = ok && parse(body, kind == FixedQuote ? coinId : paprikaId, kind == FixedQuote ? symbol : QString("DECO"), QDateTime::currentDateTimeUtc(), next, currency) && fresh(next, QDateTime::currentDateTimeUtc(), 0);
            }
            body.clear();
            pending.clear();
            reply->deleteLater();
            if (status==429) {
                WalletMarketRetry::limited(host,retryAfter);
                fetchFailed=true;
                if (autoWake) provider=PaprikaIdentity;
                if (autoWake && kind!=GeckoQuote && WalletMarketRetry::remaining("api.coingecko.com")==0) {
                    render();
                    QTimer::singleShot(0,this,[this] { this->request(GeckoQuote); });
                } else schedule();
                return;
            }
            if (kind == PaprikaIdentity) {
                QTimer::singleShot(0, this, [this, valid] { this->request(valid ? PaprikaQuote : GeckoQuote); });
                return;
            }
            if (valid) {
                WalletMarketRetry::success(host);
                quote = next;
                received.restart();
                enabled = true;
                provider = kind;
                source = kind == GeckoQuote ? "CoinGecko" : "CoinPaprika";
                fetchFailed = false;
                schedule();
            } else if (kind == PaprikaQuote) {
                identityChecked.invalidate();
                QTimer::singleShot(0, this, [this] { this->request(GeckoQuote); });
            } else {
                fetchFailed = true;
                if (autoWake) provider = PaprikaIdentity;
                schedule();
            }
        });
        timeout->start(10000);
    }
    void fetch()
    {
        if (!running || pending) return;
        if (!autoWake) request(FixedQuote);
        else if (provider == GeckoQuote) request(GeckoQuote);
        else request(identityChecked.isValid() && identityChecked.elapsed() < 86400000 ? PaprikaQuote : PaprikaIdentity);
    }
public:
    Display(QLabel *unit, QLabel *total, bool available, const QUrl& url, const QString& id, const QString& ticker, QObject *parent, bool automatic = false)
        : QObject(parent), unitLabel(unit), totalLabel(total), configured(available && url.scheme() == "https" && !id.isEmpty() && !ticker.isEmpty()),
          endpoint(url), coinId(id), symbol(ticker), autoWake(automatic), currency(selectedCurrency()),
          paprikaId(listingId("walletMarketPaprikaId", "deco-deltacoin")), geckoId(listingId("walletMarketGeckoId", "deltacoin")), poll(new QTimer(this)), freshness(new QTimer(this))
    {
        quote.currency = currency;
        poll->setSingleShot(true);
        connect(poll, &QTimer::timeout, this, [this] { fetch(); });
        connect(freshness, &QTimer::timeout, this, [this] { render(); });
        render();
    }
    void start(const QNetworkProxy& proxy, bool mainNetwork)
    {
        if ((!configured && !autoWake) || !mainNetwork || manager || !QSettings().value("walletUsdEstimates", true).toBool()) return;
        running = true;
        enabled = !autoWake;
        manager = new QNetworkAccessManager(this);
        manager->setProxy(proxy);
        freshness->start(1000);
        render();
        if (autoWake) poll->start(30000); else fetch();
    }
    void setPrivacy(bool hidden) { overviewPrivate = hidden; render(); }
    bool isEnabled() const { return enabled && hasFreshQuote(); }
    QString transactionDetails(int64_t credit, int64_t debit, bool staking, bool complete) const
    {
        if (!isEnabled()) return QString();
        return transactionHtml(quote, QDateTime::currentDateTimeUtc(), received.isValid() ? received.elapsed() : -1, fetchFailed, credit, debit, staking, complete);
    }
    QString inlineEstimate(int64_t credit, int64_t debit, bool staking) const
    {
        if (!isEnabled() || overviewPrivate || (staking && (credit < 0 || debit != 0))) return QString();
        if ((debit > 0 && credit > std::numeric_limits<int64_t>::max()-debit) ||
            (debit < 0 && credit < std::numeric_limits<int64_t>::min()-debit)) return QString();
        const int64_t amount = credit + debit;
        const QString value = money(std::fabs(amount/100000000.0)*quote.price,false,currency);
        return value.isEmpty() ? QString() : tr("(≈ %1)").arg((amount<0?"-":"")+value);
    }
    QString inlineTooltip(bool staking) const
    {
        if (!isEnabled() || overviewPrivate) return QString();
        QString text = tr("Approximate %1 value at the current market price, not the price at the time of the transaction. Quote updated: %2 UTC.")
            .arg(currency).arg(quote.updated.toUTC().toString("yyyy-MM-dd HH:mm:ss"));
        if (fetchFailed) text += " " + tr("Cached quote.");
        if (staking) text += " " + tr("Staking reward only; returned principal is excluded.");
        return text;
    }
    QByteArray inlineState() const
    {
        if (!isEnabled() || overviewPrivate) return QByteArray("hidden");
        return QByteArray::number(quote.price,'g',17)+'|'+currency.toUtf8()+'|'+
            QByteArray::number(quote.updated.toMSecsSinceEpoch())+'|'+QByteArray::number(fetchFailed);
    }
    void setBalance(std::initializer_list<int64_t> parts)
    {
        balanceValid = total(parts, balance);
        render();
    }
};
}
#endif
