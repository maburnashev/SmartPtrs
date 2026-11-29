#pragma once

#include "compressed_pair.h"

#include <cstddef>  // std::nullptr_t
#include <type_traits>

template <typename B, typename D>
concept IsConvertible = std::is_convertible_v<B*, D*>;

template <typename D>
struct DefaultDeleter {
    DefaultDeleter() = default;

    template <typename B>
        requires IsConvertible<B, D>
    DefaultDeleter(const DefaultDeleter<B>&) noexcept {
    }

    template <typename B>
        requires IsConvertible<B, D>
    DefaultDeleter(DefaultDeleter<B>&&) noexcept {
    }

    template <class B>
        requires IsConvertible<B, D>
    DefaultDeleter& operator=(DefaultDeleter<B>&&) noexcept {
        return *this;
    }
 
    template <class B>
        requires IsConvertible<B, D>
    DefaultDeleter& operator=(const DefaultDeleter<B>& other) noexcept {
        return *this;
    }

    void operator()(D* ptr = nullptr) const noexcept {
        delete ptr;
    }
};

template <class D>
struct DefaultDeleter<D[]> {
    void operator()(D* ptr) const noexcept {
        delete[] ptr;
    }
};

template <typename T, typename Deleter = DefaultDeleter<T>>
class UniquePtr {
    CompressedPair<T*, Deleter> pair_ = {nullptr, Deleter{}};

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructor

    explicit UniquePtr(T* ptr = nullptr) : pair_(ptr, Deleter{}) {
    }
    UniquePtr(T* ptr, Deleter deleter) : pair_(ptr, std::move(deleter)) {
    }

    UniquePtr(const UniquePtr& other) = delete;

    UniquePtr(UniquePtr&& other) noexcept {
        pair_.GetSecond() = std::move(other.GetDeleter());
        pair_.GetFirst() = std::move(other.Release());
    }

    template <typename B, typename Deleter_B = DefaultDeleter<B>>
        requires(std::is_convertible_v<B*, T*>)
    UniquePtr(UniquePtr<B, Deleter_B>&& other) noexcept {
        pair_.GetSecond() = std::move(other.GetDeleter());
        pair_.GetFirst() = std::move(other.Release());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(const UniquePtr& other) = delete;

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (other.Get() == Get()) {
            return *this;
        }
        GetDeleter()(Get());
        pair_.GetSecond() = std::move(other.GetDeleter());
        pair_.GetFirst() = std::move(other.Release());
        return *this;
    }

    template <typename B, typename Deleter_B = DefaultDeleter<B>>
        requires(std::is_convertible_v<B*, T*>)
    UniquePtr& operator=(UniquePtr<B, Deleter_B>&& other) noexcept {
        if (other.Get() == Get()) {
            return *this;
        }
        GetDeleter()(Get());
        pair_.GetSecond() = std::move(other.GetDeleter());
        pair_.GetFirst() = std::move(other.Release());
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) {
        GetDeleter()(Get());
        pair_.GetFirst() = nullptr;
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        if (Get()) {
            GetDeleter()(Get());
        }
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        T* tmp = Get();
        pair_.GetFirst() = nullptr;
        return tmp;
    }
    void Reset(T* ptr = nullptr) {
        T* old = Get();
        if (old == ptr) {
            return;
        }
        pair_.GetFirst() = ptr;
        if (old) {
            GetDeleter()(old);
        }
    }
    void Swap(UniquePtr& other) {
        std::swap(pair_.GetFirst(), other.pair_.GetFirst());
        std::swap(pair_.GetSecond(), other.pair_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const {
        return pair_.GetFirst();
    }
    Deleter& GetDeleter() {
        return pair_.GetSecond();
    }
    const Deleter& GetDeleter() const {
        return pair_.GetSecond();
    }
    explicit operator bool() const {
        return (Get() != nullptr);
    }

    template <class U = T>
    U& operator*() const
        requires(!std::is_void_v<U>)
    {
        return *Get();
    }

    T* operator->() const {
        return this->Get();
    }
};

// Specialization for arrays
template <typename T, typename Deleter>
class UniquePtr<T[], Deleter> {
    CompressedPair<T*, Deleter> pair_ = {nullptr, Deleter{}};

public:
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Constructor

    explicit UniquePtr(T* ptr = nullptr) : pair_(ptr, Deleter{}) {
    }
    UniquePtr(T* ptr, Deleter deleter) : pair_(ptr, std::move(deleter)) {
    }

    UniquePtr(const UniquePtr& other) = delete;

    UniquePtr(UniquePtr&& other) noexcept {
        pair_.GetSecond() = std::move(other.GetDeleter());
        pair_.GetFirst() = std::move(other.Release());
    }

    template <typename B, typename Deleter_B = DefaultDeleter<B>>
    UniquePtr(UniquePtr<B, Deleter_B>&& other) noexcept {
        pair_.GetSecond() = std::move(other.GetDeleter());
        pair_.GetFirst() = std::move(other.Release());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // `operator=`-s

    UniquePtr& operator=(const UniquePtr& other) = delete;

    UniquePtr& operator=(UniquePtr&& other) noexcept {
        if (other.Get() == Get()) {
            return *this;
        }
        GetDeleter()(Get());
        pair_.GetSecond() = std::move(other.GetDeleter());
        pair_.GetFirst() = std::move(other.Release());
        return *this;
    }

    template <typename B, typename Deleter_B = DefaultDeleter<B>>
    UniquePtr& operator=(UniquePtr<B, Deleter_B>&& other) noexcept {
        if (other.Get() == Get()) {
            return *this;
        }
        GetDeleter()(Get());
        pair_.GetSecond() = std::move(other.GetDeleter());
        pair_.GetFirst() = std::move(other.Release());
        return *this;
    }

    UniquePtr& operator=(std::nullptr_t) {
        pair_ = {nullptr, Deleter{}};
        return *this;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Destructor

    ~UniquePtr() {
        if (Get()) {
            GetDeleter()(Get());
        }
    }
    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Modifiers

    T* Release() {
        T* tmp = Get();
        pair_.GetFirst() = nullptr;
        return tmp;
    }
    void Reset(T* ptr = nullptr) {
        T* old = Get();
        if (old == ptr) {
            return;
        }
        pair_.GetFirst() = ptr;
        if (old) {
            GetDeleter()(old);
        }
    }
    void Swap(UniquePtr& other) {
        std::swap(pair_.GetFirst(), other.pair_.GetFirst());
        std::swap(pair_.GetSecond(), other.pair_.GetSecond());
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////
    // Observers

    T* Get() const {
        return pair_.GetFirst();
    }
    Deleter& GetDeleter() {
        return pair_.GetSecond();
    }
    const Deleter& GetDeleter() const {
        return pair_.GetSecond();
    }
    explicit operator bool() const {
        return (Get() != nullptr);
    }

    T& operator[](size_t i) {
        return *(this->Get() + i);
    }
};
