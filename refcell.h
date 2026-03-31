#ifndef REFCELL_H
#define REFCELL_H

#include <iostream>
#include <optional>
#include <stdexcept>
#include <memory>

class RefCellError : public std::runtime_error {
public:
    explicit RefCellError(const std::string& message) : std::runtime_error(message) {}
    virtual ~RefCellError() = default;
};

// invalidly call an immutable borrow
class BorrowError : public RefCellError {
public:
    explicit BorrowError(const std::string& message) : RefCellError(message) {}
};

// invalidly call a mutable borrow
class BorrowMutError : public RefCellError {
public:
    explicit BorrowMutError(const std::string& message) : RefCellError(message) {}
};

// still has refs when destructed
class DestructionError : public RefCellError {
public:
    explicit DestructionError(const std::string& message) : RefCellError(message) {}
};

template <typename T>
class RefCell {
private:
    T value;

    // Borrow state tracking
    struct BorrowState {
        int immutable_borrows = 0;  // Count of immutable borrows
        bool mutable_borrowed = false;  // Whether mutably borrowed
    };

    // Use shared_ptr for shared borrow state management
    std::shared_ptr<BorrowState> borrow_state;

public:
    // Forward declarations
    class Ref;
    class RefMut;

    // Constructor
    explicit RefCell(const T& initial_value)
        : value(initial_value), borrow_state(std::make_shared<BorrowState>()) {
    }

    explicit RefCell(T&& initial_value)
        : value(std::move(initial_value)), borrow_state(std::make_shared<BorrowState>()) {
    }

    // Disable copying and moving for simplicity
    RefCell(const RefCell&) = delete;
    RefCell& operator=(const RefCell&) = delete;
    RefCell(RefCell&&) = delete;
    RefCell& operator=(RefCell&&) = delete;

    // Borrow methods
    Ref borrow() const {
        if (borrow_state->mutable_borrowed) {
            throw BorrowError("Cannot borrow immutably while mutably borrowed");
        }
        return Ref(const_cast<T*>(&value), borrow_state);
    }

    std::optional<Ref> try_borrow() const {
        if (borrow_state->mutable_borrowed) {
            return std::nullopt;
        }
        return Ref(const_cast<T*>(&value), borrow_state);
    }

    RefMut borrow_mut() {
        if (borrow_state->mutable_borrowed || borrow_state->immutable_borrows > 0) {
            throw BorrowMutError("Cannot borrow mutably while already borrowed");
        }
        return RefMut(&value, borrow_state);
    }

    std::optional<RefMut> try_borrow_mut() {
        if (borrow_state->mutable_borrowed || borrow_state->immutable_borrows > 0) {
            return std::nullopt;
        }
        return RefMut(&value, borrow_state);
    }

    // Inner classes for borrows
    class Ref {
    private:
        T* ptr;
        std::shared_ptr<BorrowState> state;

    public:
        Ref(T* p, std::shared_ptr<BorrowState> s) : ptr(p), state(s) {
            if (state) {
                state->immutable_borrows++;
            }
        }

        ~Ref() {
            if (state && ptr) {
                state->immutable_borrows--;
            }
        }

        const T& operator*() const {
            return *ptr;
        }

        const T* operator->() const {
            return ptr;
        }

        // Allow copying
        Ref(const Ref& other) : ptr(other.ptr), state(other.state) {
            if (state) {
                state->immutable_borrows++;
            }
        }

        Ref& operator=(const Ref& other) {
            if (this != &other) {
                // Decrease old reference count
                if (state && ptr) {
                    state->immutable_borrows--;
                }
                // Copy new values
                ptr = other.ptr;
                state = other.state;
                // Increase new reference count
                if (state) {
                    state->immutable_borrows++;
                }
            }
            return *this;
        }

        // Allow moving
        Ref(Ref&& other) noexcept : ptr(other.ptr), state(std::move(other.state)) {
            other.ptr = nullptr;
        }

        Ref& operator=(Ref&& other) noexcept {
            if (this != &other) {
                // Decrease old reference count
                if (state && ptr) {
                    state->immutable_borrows--;
                }
                // Move new values
                ptr = other.ptr;
                state = std::move(other.state);
                other.ptr = nullptr;
            }
            return *this;
        }
    };

    class RefMut {
    private:
        T* ptr;
        std::shared_ptr<BorrowState> state;

    public:
        RefMut(T* p, std::shared_ptr<BorrowState> s) : ptr(p), state(s) {
            if (state) {
                state->mutable_borrowed = true;
            }
        }

        ~RefMut() {
            if (state && ptr) {
                state->mutable_borrowed = false;
            }
        }

        T& operator*() {
            return *ptr;
        }

        T* operator->() {
            return ptr;
        }

        // Disable copying to ensure correct borrow rules
        RefMut(const RefMut&) = delete;
        RefMut& operator=(const RefMut&) = delete;

        // Allow moving
        RefMut(RefMut&& other) noexcept : ptr(other.ptr), state(std::move(other.state)) {
            other.ptr = nullptr;
        }

        RefMut& operator=(RefMut&& other) noexcept {
            if (this != &other) {
                // Reset old mutable borrow
                if (state && ptr) {
                    state->mutable_borrowed = false;
                }
                // Move new values
                ptr = other.ptr;
                state = std::move(other.state);
                other.ptr = nullptr;
            }
            return *this;
        }
    };

    // Destructor
    ~RefCell() noexcept(false) {
        if (borrow_state->immutable_borrows > 0 || borrow_state->mutable_borrowed) {
            throw DestructionError("RefCell destroyed while still borrowed");
        }
    }
};

#endif // REFCELL_H
