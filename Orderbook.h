#pragma once
#include<map>
#include<unordered_map>
#include<algorithm>
#include"Types.h"
#include"Order.h"
#include"Limit.h"

class Orderbook {
private:
    std::map<Price, Limit*, std::greater<Price>> bids_;
    std::map<Price, Limit*, std::less<Price>> asks_;
    std::unordered_map<OrderID, Order*> orders_;

    bool CanMatch(Side side, Price price){
        if (side == Side::BUY) {
            if (asks_.empty()) return false;
            
            const auto& [bestAsk, _] = *asks_.begin();
            return price >= bestAsk;
        } else {
            if (bids_.empty()) return false;
            const auto& [bestBid, _] = *bids_.begin();
            return price <= bestBid;
        }
    }

    Trades MatchOrders() {
        Trades trades;
        trades.reserve(orders_.size());

        while (true) {
            if (bids_.empty() || asks_.empty()) break;

            auto& [bidPrice, bids] = *bids_.begin();
            auto& [askPrice, asks] = *asks_.begin();
            
            if (bidPrice < askPrice) break;

            while(bids->GetHeadOrder() != nullptr && asks->GetHeadOrder() != nullptr) {
                Order* bid = bids->GetHeadOrder();
                Order* ask = asks->GetHeadOrder();
                Quantity quantity = std::min(bid->GetRemainingQuantity(), ask->GetRemainingQuantity());
                bid->Fill(quantity);
                ask->Fill(quantity);
                bids->SubVolume(quantity);
                asks->SubVolume(quantity);

                Price executionPrice;
                if (bid->GetOrderType() == OrderType::MARKET || bid->GetOrderType() == OrderType::FAK) {
                    executionPrice = ask->GetPrice();
                } else if (ask->GetOrderType() == OrderType::MARKET || ask->GetOrderType() == OrderType::FAK) {
                    executionPrice = bid->GetPrice();
                } else {
                    executionPrice = bid->GetOrderID() < ask->GetOrderID() ? bid->GetPrice() : ask->GetPrice();
                }

                trades.push_back( Trade{
                    TradeInfo{bid->GetOrderID(), executionPrice, quantity, bid->GetRemainingQuantity()},
                    TradeInfo{ask->GetOrderID(), executionPrice, quantity, ask->GetRemainingQuantity()}
                });

                if (bid->IsFilled()) {
                    bids->RemoveOrder(bid);
                    orders_.erase(bid->GetOrderID());
                    delete bid;
                }
                if (ask->IsFilled()) {
                    asks->RemoveOrder(ask);
                    orders_.erase(ask->GetOrderID());
                    delete ask;
                }
            }
            if (bids->GetHeadOrder() == nullptr){
                delete bids;
                bids_.erase(bidPrice);
            } 
            if (asks->GetHeadOrder() == nullptr){
                delete asks;
                asks_.erase(askPrice);
            }
        }
        if (!bids_.empty()) {
            auto& [_, bids] = *bids_.begin();
            Order* order = bids->GetHeadOrder();
            if (order->GetOrderType() == OrderType::FAK || order->GetOrderType() == OrderType::MARKET) CancelOrder(order->GetOrderID());
        }
        if (!asks_.empty()) {
            auto& [_, asks] = *asks_.begin();
            Order* order = asks->GetHeadOrder();
            if (order->GetOrderType() == OrderType::FAK || order->GetOrderType() == OrderType::MARKET) CancelOrder(order->GetOrderID());
        }
        return trades;
    }

    Limit* GetLimit(Side side, Price price) {
        if (side == Side::BUY) {
            auto it = bids_.find(price);
            if (it != bids_.end()) return it->second;
        
            Limit* limit = new Limit(price);
            bids_[price] = limit;
            return limit;
        } else {
            auto it = asks_.find(price);
            if (it != asks_.end()) return it->second;
        
            Limit* limit = new Limit(price);
            asks_[price] = limit;
            return limit;
        }
    }
public:
    Trades AddOrder(Order* order){
        if (orders_.find(order->GetOrderID()) != orders_.end()) return Trades{};

        if (order->GetOrderType() == OrderType::MARKET) {
            if (order->GetSide() == Side::BUY) {
                order->SetPrice(std::numeric_limits<Price>::max());
            } else {
                order->SetPrice(0);
            }
        }

        bool isAggressive = (order->GetOrderType() == OrderType::FAK || order->GetOrderType() == OrderType::MARKET);

        if (isAggressive && !CanMatch(order->GetSide(), order->GetPrice())) {
            delete order;
            return Trades{};
        }
        
        Limit* limit = GetLimit(order->GetSide(), order->GetPrice());
        limit->AddOrder(order);

        orders_[order->GetOrderID()] = order;

        return MatchOrders();
    }
    void CancelOrder(OrderID orderId) {
    
        auto it = orders_.find(orderId);
        if (it == orders_.end()) return;

    
        Order* order = it->second;
        orders_.erase(it);

        if (order->GetSide() == Side::SELL) {
            Price price = order->GetPrice();
            Limit* limit = asks_.at(price);
        
            limit->RemoveOrder(order);
        
            if (limit->GetHeadOrder() == nullptr) {
                delete limit;       
                asks_.erase(price); 
            }
        } else {
            Price price = order->GetPrice();
            Limit* limit = bids_.at(price);
        
            limit->RemoveOrder(order);
        
            if (limit->GetHeadOrder() == nullptr) {
                delete limit;       
                bids_.erase(price);
            }
        } 
    delete order; 
    }
    Trades ModifyOrder(OrderModify order) {
        auto it = orders_.find(order.GetOrderID());
        if (it == orders_.end()) {
            return Trades{};
        }

        Order* existingOrder = it->second;
        OrderType type = existingOrder->GetOrderType();

        CancelOrder(order.GetOrderID());

        Order* newOrder = new Order(
            type, 
            order.GetOrderID(), 
            order.GetSide(), 
            order.GetPrice(), 
            order.GetQuantity(), 
            nullptr,
            nullptr 
        );

        return AddOrder(newOrder);
    }
    OrderbookLevelInfos GetOrderInfos() const {
        LevelInfos bidInfos, askInfos;
        
        bidInfos.reserve(bids_.size());
        askInfos.reserve(asks_.size());

        for (const auto& [price, limit] : bids_) {
            bidInfos.push_back(LevelInfo{ price, limit->GetTotalVolume() });
        }

        for (const auto& [price, limit] : asks_) {
            askInfos.push_back(LevelInfo{ price, limit->GetTotalVolume() });
        }

        return OrderbookLevelInfos{ askInfos, bidInfos };
    }
    std::vector<double> get_observation_vector(int depths) {
        std::vector<double> obs(24, 0.0); 

        if (bids_.empty() || asks_.empty()) {
            return obs; 
        }

        double best_bid = bids_.begin()->first; 
        double best_ask = asks_.begin()->first;
        double bid_vol = bids_.begin()->second->GetTotalVolume();
        double ask_vol = asks_.begin()->second->GetTotalVolume();

        double mid_price = (best_bid + best_ask) / 2.0;
        double total_vol = bid_vol + ask_vol;

        obs[0] = (total_vol > 0) ? (bid_vol - ask_vol) / total_vol : 0.0;
        obs[1] = best_ask - best_bid;
        double micro_price = (total_vol > 0) ? ((best_bid * ask_vol) + (best_ask * bid_vol)) / total_vol : mid_price;
        obs[2] = micro_price - mid_price;
        obs[3] = 0.0; 

        int idx = 4;
        for (auto it = bids_.begin(); it != bids_.end() && idx < 4 + (depths * 2); ++it) {
            obs[idx++] = it->first - mid_price;
            obs[idx++] = it->second->GetTotalVolume() / 100000.0;
        }

        idx = 14;
        for (auto it = asks_.begin(); it != asks_.end() && idx < 14 + (depths * 2); ++it) {
            obs[idx++] = it->first - mid_price;
            obs[idx++] = it->second->GetTotalVolume() / 100000.0;
        }

        return obs;
    }
    Price GetBestBidPrice() const {
        return bids_.empty() ? 0 : bids_.begin()->first;
    }

    Price GetBestAskPrice() const {
        return asks_.empty() ? 0 : asks_.begin()->first;
    }

    double GetMidPrice() const {
        if (bids_.empty() && asks_.empty()) return 1000000.0; // Failsafe fallback (e.g. $100.00 in ticks)
        if (bids_.empty()) return asks_.begin()->first;
        if (asks_.empty()) return bids_.begin()->first;
        return (bids_.begin()->first + asks_.begin()->first) / 2.0;
    }
    
};