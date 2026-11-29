#pragma once

#include <type_traits>
#include <utility>


template <typename F, bool Compressable = std::is_empty_v<F> && !std::is_final_v<F>>
class First;

template <typename F>
class First<F, true> : public F {
public:
    First() = default;
    First(const F& first) : F(first) {
    }
    First(F&& first) noexcept : F(std::move(first)) {
    }
    F& GetFirst() {
        return static_cast<F&>(*this);
    }
    const F& GetFirst() const {
        return static_cast<const F&>(*this);
    }
};

template <typename F>
class First<F, false> {
    F first_;

public:
    First() = default;
    First(const F& first) : first_(first) {
    }
    First(F&& first) noexcept : first_(std::move(first)) {
    }
    F& GetFirst() {
        return first_;
    }
    const F& GetFirst() const {
        return first_;
    }
};

template <typename S, bool Compressable = std::is_empty_v<S> && !std::is_final_v<S>>
class Second;

template <typename S>
class Second<S, true> : public S {
public:
    Second() = default;
    Second(const S& second) : S(second) {
    }
    Second(S&& second) noexcept : S(std::move(second)) {
    }
    S& GetSecond() {
        return static_cast<S&>(*this);
    }
    const S& GetSecond() const {
        return static_cast<const S&>(*this);
    }
};

template <typename S>
class Second<S, false> {
    S second_;

public:
    Second() = default;
    Second(const S& second) : second_(second) {
    }
    Second(S&& second) noexcept : second_(std::move(second)) {
    }
    S& GetSecond() {
        return second_;
    }
    const S& GetSecond() const {
        return second_;
    }
};

template <typename F, typename S>
class CompressedPair : public First<F>, public Second<S> {
public:
    CompressedPair() : First<F>(), Second<S>() {
    }
    template <typename FF, typename SS>
    CompressedPair(FF&& first, SS&& second)
        : First<F>(std::forward<FF>(first)), Second<S>(std::forward<SS>(second)) {
    }
};