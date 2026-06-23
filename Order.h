#pragma once
#include"Types.h"
#include<stdexcept>
#include<format>
#include<limits>

class Order{
public:
    Order(OrderType orderType, OrderID orderID, Side side, Price price, Quantity quantity, Order* nextOrder, Order* prevOrder)
    : orderType_{ orderType }
    , orderID_{ orderID }
    , side_{ side }
    , price_{ price }
    , initialQuantity_{ quantity }
    , remainingQuantity_{ quantity }
    , nextOrder_{ nextOrder }
    , prevOrder_{ prevOrder }
    { }
    OrderType GetOrderType() const { return orderType_; }
    OrderID GetOrderID() const { return orderID_; }
    Side GetSide() const { return side_; }
    Price GetPrice() const { return price_; }
    Quantity GetInitialQuantity() const { return initialQuantity_; }
    Quantity GetRemainingQuantity() const { return remainingQuantity_; }
    Quantity GetFilledQuantity() const { return GetInitialQuantity() - GetRemainingQuantity(); }
    bool IsFilled() const { return GetRemainingQuantity() == 0; }
    Order* GetNextOrder() const { return nextOrder_; }
    Order* GetPrevOrder() const { return prevOrder_; }
    
    void SetNextOrder(Order* nextOrder) { nextOrder_ = nextOrder; }
    void SetPrevOrder(Order* prevOrder) { prevOrder_ = prevOrder; }
    void SetPrice(Price price) { price_ = price; }
    
    void Fill(Quantity quantity) { 
        if (quantity > GetRemainingQuantity()){
            throw std::logic_error(std::format("Order ({}) cannot be filled for more than its remaining quantity", GetOrderID()));
        }
        remainingQuantity_ -= quantity;
    }
private:
    OrderType orderType_;
    OrderID orderID_;
    Side side_;
    Price price_;
    Quantity initialQuantity_;
    Quantity remainingQuantity_;
    Order* nextOrder_;
    Order* prevOrder_;
};

class OrderModify {
public:
    OrderModify(OrderID orderID, Side side, Price price, Quantity quantity)
        : orderID_{ orderID }
        , side_{ side }
        , price_{ price }
        , quantity_{ quantity }
    { }

    OrderID GetOrderID() const { return orderID_; }
    Side GetSide() const { return side_; }
    Price GetPrice() const { return price_; }
    Quantity GetQuantity() const { return quantity_; }

private:
    OrderID orderID_;
    Side side_;
    Price price_;
    Quantity quantity_;
};