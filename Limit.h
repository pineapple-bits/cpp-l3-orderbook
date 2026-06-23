#pragma once
#include"Types.h"
#include"Order.h"

class Limit {
public:
    Limit(Price price) 
        : price_{ price }
        , totalVolume_{ 0 }
        , headOrder_{ nullptr }
        , tailOrder_{ nullptr } 
    {}

    Price GetPrice() const { return price_; }
    Quantity GetTotalVolume() const { return totalVolume_; }
    Order* GetHeadOrder() const { return headOrder_; }
    Order* GetTailOrder() const { return tailOrder_; }

    void SetHeadOrder(Order* order) { headOrder_ = order; }
    void SetTailOrder(Order* order) { tailOrder_ = order; }
    
    void RemoveOrder(Order* order) {
        if (order->GetPrevOrder() != nullptr) {
            order->GetPrevOrder()->SetNextOrder(order->GetNextOrder());
        } else {
            headOrder_ = order->GetNextOrder();
        }

        if (order->GetNextOrder() != nullptr) {
            order->GetNextOrder()->SetPrevOrder(order->GetPrevOrder());
        } else {
            tailOrder_ = order->GetPrevOrder();
        }

        totalVolume_ -= order->GetRemainingQuantity();

        order->SetNextOrder(nullptr);
        order->SetPrevOrder(nullptr);
    }
    void AddOrder(Order* order) {
        if (headOrder_ == nullptr){
            headOrder_ = order;
            tailOrder_ = order;
        } else {
            tailOrder_->SetNextOrder(order);
            order->SetPrevOrder(tailOrder_);
            tailOrder_ = order;
        }
        totalVolume_ += order->GetRemainingQuantity();
    }

    void AddVolume(Quantity quantity) { totalVolume_ += quantity; }
    void SubVolume(Quantity quantity) { totalVolume_ -= quantity; }

private:
    Price price_;
    Quantity totalVolume_;
    Order* headOrder_;
    Order* tailOrder_;
};