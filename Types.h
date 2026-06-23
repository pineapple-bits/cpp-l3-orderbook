#pragma once
#include<cstdint>
#include<vector>

enum class OrderType{
    GTC,
    FAK,
    MARKET
};

enum class Side{
    BUY,
    SELL
};

using Price = std::int32_t;
using Quantity = std::uint32_t;
using OrderID = std::uint64_t;

struct LevelInfo {
    Price price_;
    Quantity quantity_;
};

using LevelInfos = std::vector<LevelInfo>;

class OrderbookLevelInfos {
public:
    OrderbookLevelInfos(const LevelInfos& asks, const LevelInfos& bids) : bids_{bids}, asks_{asks} { }
    const LevelInfos& GetBids() const { return bids_; }
    const LevelInfos& GetAsks() const { return asks_; }
private:
    LevelInfos bids_;
    LevelInfos asks_;
};

struct TradeInfo {
    OrderID orderID_;
    Price price_;
    Quantity quantity_;
    Quantity remainingQuantity_;
};

class Trade {
public:
    Trade(const TradeInfo& bidTrade, const TradeInfo& askTrade)
    : bidTrade_ { bidTrade }
    , askTrade_ { askTrade }
    { }
    const TradeInfo& GetBidTrade() const { return bidTrade_; }
    const TradeInfo& GetAskTrade() const { return askTrade_; }

private:
    TradeInfo bidTrade_;
    TradeInfo askTrade_;
};

using Trades = std::vector<Trade>;