from setuptools import setup
from pybind11.setup_helpers import Pybind11Extension, build_ext

ext_modules = [
    Pybind11Extension(
        "orderbook_engine",
        ["bindings.cpp"], # Your translator file
        cxx_std=20,       # Force C++20 for high-performance features
    ),
]

setup(
    name="orderbook_engine",
    version="1.0",
    description="L3 Matching Engine via Pybind11",
    ext_modules=ext_modules,
    cmdclass={"build_ext": build_ext},
)