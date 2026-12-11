#pragma once
#include <cstddef>
#include <iterator>
#include <memory>
#include <type_traits>
#include <vector>
#include "Module.h"

using ModuleContainer = std::vector<std::unique_ptr<Module>>;

// Итератор по модулям станции. 
template <typename BaseIt, typename Value>
class BasicStationIterator {
public:
    using iterator_category = std::forward_iterator_tag;
    using value_type = std::remove_const_t<Value>;
    using difference_type = std::ptrdiff_t;
    using pointer = Value*;
    using reference = Value&;

    BasicStationIterator() = default;
    BasicStationIterator(BaseIt current, BaseIt end) : current_(current), end_(end) {}

    reference operator*()  const { return **current_; }
    pointer   operator->() const { return current_->get(); }

    BasicStationIterator& operator++() {
        if (current_ != end_) ++current_;
        return *this;
    }
    BasicStationIterator operator++(int) {
        BasicStationIterator tmp = *this;
        ++(*this);
        return tmp;
    }

    bool operator==(const BasicStationIterator& o) const { return current_ == o.current_; }
    bool operator!=(const BasicStationIterator& o) const { return current_ != o.current_; }

    bool      hasNext() const { return current_ != end_; }
    reference current()  const { return **current_; }
    void      next() { ++(*this); }

    BaseIt base() const { return current_; }   

private:
    BaseIt current_{};
    BaseIt end_{};
};

using StationIterator = BasicStationIterator<ModuleContainer::iterator, Module>;
using ConstStationIterator = BasicStationIterator<ModuleContainer::const_iterator, const Module>;