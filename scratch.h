#pragma once

#include <cstddef> // for std::nullptr_t
#include <utility> // for std::exchange / std::swap


class SimpleCounter {
public:
    size_t IncRef() {
        ++count_;
        return count_;
    }
    size_t DecRef() {
        if (count_ > 0) {
            --count_;
            return count_;
        }
        return 0;
    }
    size_t RefCount() const {
        return (count_ > 0 ? count_ : 0); 
    }

private:
    size_t count_ = 0;
};

struct DefaultDelete {
    template <typename T>
    static void Destroy(T* object) {
        delete object;
    }
};

template <typename Derived, typename Counter, typename Deleter>
class RefCounted {
public:
    // Increase reference counter.
    void IncRef() {
        counter_.IncRef();
    }

    // Decrease reference counter.
    // Destroy object using Deleter when the last instance dies.
    void DecRef() {
        if (!counter_.DecRef()) {
            Deleter::Destroy(static_cast<Derived*>(this));
        }
    }

    // Get current counter value (the number of strong references).
    size_t RefCount() const {
        return counter_.RefCount();
    }

private:
    Counter counter_;
};

template <typename Derived, typename D = DefaultDelete>
using SimpleRefCounted = RefCounted<Derived, SimpleCounter, D>;

template <typename T>
class IntrusivePtr {
    template <typename Y>
    friend class IntrusivePtr;
    T* ptr_;
public:
    // Constructors
    IntrusivePtr() : ptr_(nullptr) { }
    IntrusivePtr(std::nullptr_t) : IntrusivePtr() { }
    IntrusivePtr(T* ptr) : ptr_(ptr) { 
        if (ptr_) {
            ptr_->IncRef();
        }
    }

    IntrusivePtr(const IntrusivePtr& other) : ptr_(other.ptr_) {
        if (ptr_){
            ptr_->IncRef();
        }
    }
    template <typename Y> requires (!std::is_same_v<T, Y> && std::is_convertible_v<Y*, T*>)
    IntrusivePtr(const IntrusivePtr<Y>& other) : ptr_(static_cast<T*>(other.ptr_)) {
        if (ptr_){
            ptr_->IncRef();
        }
    }

    IntrusivePtr(IntrusivePtr&& other) : ptr_(std::move(other.ptr_)) {
        other.ptr_ = nullptr;
    }
    template <typename Y> requires (!std::is_same_v<T, Y> && std::is_convertible_v<Y*, T*>)
    IntrusivePtr(IntrusivePtr<Y>&& other) noexcept : ptr_(static_cast<T*>(std::move(other.ptr_))) { 
        other.ptr_ = nullptr;
    }

    // `operator=`-s
    IntrusivePtr& operator=(const IntrusivePtr& other) {
        if (this == &other) { 
            return *this;
        }
        if (ptr_) {
            ptr_->DecRef();
        }
        ptr_ = other.ptr_;
        if (ptr_) {
            ptr_->IncRef();
        }
        return *this;
    }
    template<typename Y> requires (std::is_convertible_v<Y*, T*>)
    IntrusivePtr& operator=(const IntrusivePtr<Y>& other) { 
        if (this == other) {
            return *this;
        }
        if (ptr_) {
            ptr_->DecRef();
        }
        ptr_ = static_cast<T*>(other.ptr_);
        if (ptr_) {
            ptr_->IncRef();
        }
        return *this;
    }

    IntrusivePtr& operator=(IntrusivePtr&& other) noexcept { 
        if (this == &other) { 
            return *this;
        }
        if (ptr_) {
            ptr_->DecRef();
        }
        ptr_ = std::exchange(other.ptr_, nullptr);
        return *this;
    }
    template<typename Y> requires (std::is_convertible_v<Y*, T*>)
    IntrusivePtr& operator=(IntrusivePtr<Y>&& other) noexcept { 
        // if (this == &other) { 
        //     return *this;
        // }
        if (ptr_) {
            ptr_->DecRef();
        }
        ptr_ = static_cast<T*>(std::exchange(other.ptr_, nullptr));
        return *this;
    }

    // Destructor
    ~IntrusivePtr() {
        T* old = std::exchange(ptr_, nullptr);
        if (old) {
            old->DecRef();
        }
    }

    // Modifiers
    void Reset() {
        T* old = std::exchange(ptr_, nullptr);
        if (old) {
            old->DecRef();
        }
    }
    
    void Reset(T* ptr) {
        if (ptr_ == ptr) {
            return;
        }

        if (ptr) {
            ptr->IncRef();
        }

        T* old = std::exchange(ptr_, ptr);

        if (old) {
            old->DecRef();
        }
    }
    void Swap(IntrusivePtr& other) {
        std::swap(ptr_, other.ptr_);
    }

    // Observers
    T* Get() const {
        if (!ptr_) {
            return nullptr;
        }
        return ptr_;
    }
    T& operator*() const {
        return *ptr_;
    }
    T* operator->() const {
        return this->Get();
    }
    size_t UseCount() const {
        if (ptr_) {
            return ptr_->RefCount();
        }
        return 0;
    }
    explicit operator bool() const {
        return (ptr_);
    }
};

template <typename T, typename ...Args>
IntrusivePtr<T> MakeIntrusive(Args&& ...args) {
    return IntrusivePtr<T>(new T(std::forward<Args>(args)...));
}
