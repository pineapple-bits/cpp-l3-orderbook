#include <pybind11/pybind11.h>
#include <pybind11/stl.h> 
#include "Orderbook.h"

namespace py = pybind11;

PYBIND11_MODULE(orderbook_engine, m) {
    m.doc() = "High-Performance C++ L3 Orderbook Engine";

    py::enum_<OrderType>(m, "OrderType")
        .value("GTC", OrderType::GTC)
        .value("FAK", OrderType::FAK)
        .value("MARKET", OrderType::MARKET)
        .export_values();

    py::enum_<Side>(m, "Side")
        .value("BUY", Side::BUY)
        .value("SELL", Side::SELL)
        .export_values();

    py::class_<LevelInfo>(m, "LevelInfo")
        .def_readonly("price", &LevelInfo::price_)
        .def_readonly("quantity", &LevelInfo::quantity_);

    py::class_<TradeInfo>(m, "TradeInfo")
        .def_readonly("order_id", &TradeInfo::orderID_)
        .def_readonly("price", &TradeInfo::price_)
        .def_readonly("quantity", &TradeInfo::quantity_)
        .def_readonly("quantity_remaining", &TradeInfo::remainingQuantity_); // <-- Exposed to Python

    py::class_<Trade>(m, "Trade")
        .def("get_bid_trade", &Trade::GetBidTrade)
        .def("get_ask_trade", &Trade::GetAskTrade);

    py::class_<OrderbookLevelInfos>(m, "OrderbookLevelInfos")
        .def("get_bids", &OrderbookLevelInfos::GetBids)
        .def("get_asks", &OrderbookLevelInfos::GetAsks);

    py::class_<OrderModify>(m, "OrderModify")
        .def(py::init<OrderID, Side, Price, Quantity>());

    py::class_<Orderbook>(m, "Orderbook")
        .def(py::init<>())
        .def("add_order", [](Orderbook& ob, OrderType type, OrderID id, Side side, Price price, Quantity qty) {
            return ob.AddOrder(new Order(type, id, side, price, qty, nullptr, nullptr));
        })
        .def("cancel_order", &Orderbook::CancelOrder)
        .def("modify_order", &Orderbook::ModifyOrder)
        .def("get_order_infos", &Orderbook::GetOrderInfos)
        .def("get_observation_vector", &Orderbook::get_observation_vector)
        .def("get_best_bid", &Orderbook::GetBestBidPrice)
        .def("get_best_ask", &Orderbook::GetBestAskPrice)
        .def("get_mid_price", &Orderbook::GetMidPrice);
}