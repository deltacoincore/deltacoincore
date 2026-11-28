// Copyright (c) 2026 The wallet developers
// Distributed under the MIT software license; see COPYING.
#ifndef BITCOIN_QT_WALLETAMOUNTDELEGATE_H
#define BITCOIN_QT_WALLETAMOUNTDELEGATE_H
#include <QApplication>
#include <QFontMetrics>
#include <QIcon>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QStyle>
#include <QWidget>

namespace WalletAmounts {
struct Layout {
    QString coin, estimate;
    QRect coinRect, estimateRect;
    QFont estimateFont;
};
inline Layout layout(const QRect& rect, const QFont& font, const QString& coin, const QString& estimate, QPaintDevice *device = nullptr)
{
    Layout out;
    out.coin = coin;
    out.estimateFont = font;
    if (font.pointSizeF() > 0) out.estimateFont.setPointSizeF(font.pointSizeF() * 0.9);
    else if (font.pixelSize() > 0) out.estimateFont.setPixelSize(qMax(1, qRound(font.pixelSize() * 0.9)));
    const QFontMetrics primary(font,device), secondary(out.estimateFont,device);
    int coinWidth = primary.width(coin);
    const int estimateWidth = secondary.width(estimate);
    const int gap = 6;
    if (!estimate.isEmpty() && coinWidth + gap + estimateWidth <= rect.width()) {
        out.estimate = estimate;
        out.estimateRect = QRect(rect.right() + 1 - estimateWidth, rect.top(), estimateWidth, rect.height());
        out.coinRect = QRect(out.estimateRect.left() - gap - coinWidth, rect.top(), coinWidth, rect.height());
    } else {
        // Drop the optional estimate before truncating any coin amount.
        if (coinWidth > rect.width()) {
            out.coin = primary.elidedText(coin, Qt::ElideMiddle, qMax(0, rect.width()));
            coinWidth = primary.width(out.coin);
        }
        out.coinRect = QRect(rect.right() + 1 - coinWidth, rect.top(), coinWidth, rect.height());
    }
    return out;
}
inline QColor muted(const QColor& text, const QColor& background)
{
    return QColor((text.red()*7 + background.red()*3)/10,
        (text.green()*7 + background.green()*3)/10, (text.blue()*7 + background.blue()*3)/10);
}
inline Layout paintAmount(QPainter *painter, const QRect& rect, const QFont& font,
    const QString& coin, const QString& estimate, const QColor& primary, const QColor& secondary)
{
    const Layout positions = layout(rect, font, coin, estimate, painter->device());
    painter->save();
    painter->setClipRect(rect, Qt::IntersectClip);
    painter->setFont(font);
    painter->setPen(primary);
    painter->drawText(positions.coinRect, Qt::AlignRight | Qt::AlignVCenter, positions.coin);
    if (!positions.estimate.isEmpty()) {
        painter->setFont(positions.estimateFont);
        painter->setPen(secondary);
        painter->drawText(positions.estimateRect, Qt::AlignRight | Qt::AlignVCenter, positions.estimate);
    }
    painter->restore();
    return positions;
}
inline void paintRecent(QPainter *painter, const QRect& content, const QFont& font, const QPalette& palette,
    const QString& coin, const QString& estimate, const QString& date, const QString& address,
    const QColor& amountColor, const QColor& addressColor, const QIcon& watchIcon = QIcon())
{
    const int half = content.height()/2;
    const QRect amountRect(content.left(),content.top(),content.width(),half);
    const QRect infoRect(content.left(),content.top()+half,content.width(),content.height()-half);
    paintAmount(painter, amountRect, font, coin, estimate, amountColor,
        muted(palette.color(QPalette::Text), palette.color(QPalette::Base)));
    // Keep the two-line row compact: amount/estimate above, date and label below.
    painter->save();
    painter->setClipRect(infoRect,Qt::IntersectClip);
    painter->setFont(font);
    const QFontMetrics metrics(font,painter->device());
    const int dateWidth = qMin(metrics.width(date)+2, infoRect.width());
    const QRect dateRect(infoRect.left(),infoRect.top(),dateWidth,infoRect.height());
    painter->setPen(palette.color(QPalette::Text));
    painter->drawText(dateRect,Qt::AlignLeft|Qt::AlignVCenter,metrics.elidedText(date,Qt::ElideRight,dateWidth));
    QRect addressRect(infoRect.left()+dateWidth+12,infoRect.top(),qMax(0,infoRect.width()-dateWidth-12),infoRect.height());
    if (!watchIcon.isNull() && addressRect.width()>21) {
        watchIcon.paint(painter,QRect(addressRect.left(),addressRect.top(),16,addressRect.height()));
        addressRect.adjust(21,0,0,0);
    }
    painter->setPen(addressColor);
    painter->drawText(addressRect,Qt::AlignRight|Qt::AlignVCenter,
        metrics.elidedText(address,Qt::ElideMiddle,qMax(0,addressRect.width())));
    painter->restore();
}
class AmountDelegate : public QStyledItemDelegate {
    const int coinRole, estimateRole;
public:
    AmountDelegate(int coin, int estimate, QObject *parent) : QStyledItemDelegate(parent),coinRole(coin),estimateRole(estimate) {}
    void paint(QPainter *painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QStyleOptionViewItem styled(option);
        initStyleOption(&styled,index);
        const QString coin = index.data(coinRole).toString();
        const QString estimate = index.data(estimateRole).toString();
        styled.text.clear();
        const QStyle *style = styled.widget ? styled.widget->style() : QApplication::style();
        style->drawControl(QStyle::CE_ItemViewItem,&styled,painter,styled.widget);
        // Amount cells have no decoration. A style may collapse its text rectangle
        // after the default text is cleared, so retain the actual cell bounds.
        const QRect rect = styled.rect.adjusted(4,0,-4,0);
        const bool selected = styled.state & QStyle::State_Selected;
        const QColor primary = styled.palette.color(selected ? QPalette::HighlightedText : QPalette::Text);
        const QColor secondary = selected ? primary : muted(primary,styled.palette.color(QPalette::Base));
        paintAmount(painter,rect,styled.font,coin,estimate,primary,secondary);
    }
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option,index);
        QFont smaller(option.font);
        if (smaller.pointSizeF()>0) smaller.setPointSizeF(smaller.pointSizeF()*0.9);
        const QString estimate = index.data(estimateRole).toString();
        const int width = QFontMetrics(option.font).width(index.data(coinRole).toString()) +
            (estimate.isEmpty()?0:6+QFontMetrics(smaller).width(estimate))+8;
        size.setWidth(qMax(size.width(),width));
        return size;
    }
};
}
#endif
