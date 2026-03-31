#include "refcell.h"
#include <iostream>
#include <string>
#include <cassert>

void test_basic_borrow() {
    std::cout << "Test 1: Basic immutable borrow" << std::endl;
    RefCell<int> cell(42);
    {
        auto ref1 = cell.borrow();
        std::cout << "Value: " << *ref1 << std::endl;
        assert(*ref1 == 42);

        // Multiple immutable borrows should work
        auto ref2 = cell.borrow();
        std::cout << "Value: " << *ref2 << std::endl;
        assert(*ref2 == 42);
    }
    std::cout << "Test 1: PASSED\n" << std::endl;
}

void test_mutable_borrow() {
    std::cout << "Test 2: Mutable borrow" << std::endl;
    RefCell<int> cell(42);
    {
        auto ref_mut = cell.borrow_mut();
        *ref_mut = 100;
        std::cout << "Modified value: " << *ref_mut << std::endl;
        assert(*ref_mut == 100);
    }
    // After mutable borrow is dropped, we should be able to borrow again
    {
        auto ref1 = cell.borrow();
        std::cout << "Value after mut: " << *ref1 << std::endl;
        assert(*ref1 == 100);
    }
    std::cout << "Test 2: PASSED\n" << std::endl;
}

void test_borrow_error() {
    std::cout << "Test 3: BorrowError (immutable while mutable exists)" << std::endl;
    RefCell<int> cell(42);
    auto ref_mut = cell.borrow_mut();

    try {
        auto ref1 = cell.borrow();  // Should throw BorrowError
        std::cout << "Test 3: FAILED - Should have thrown BorrowError" << std::endl;
    } catch (const BorrowError& e) {
        std::cout << "Caught BorrowError: " << e.what() << std::endl;
        std::cout << "Test 3: PASSED\n" << std::endl;
    }
}

void test_borrow_mut_error() {
    std::cout << "Test 4: BorrowMutError (mutable while immutable exists)" << std::endl;
    RefCell<int> cell(42);
    auto ref1 = cell.borrow();

    try {
        auto ref_mut = cell.borrow_mut();  // Should throw BorrowMutError
        std::cout << "Test 4: FAILED - Should have thrown BorrowMutError" << std::endl;
    } catch (const BorrowMutError& e) {
        std::cout << "Caught BorrowMutError: " << e.what() << std::endl;
        std::cout << "Test 4: PASSED\n" << std::endl;
    }
}

void test_try_borrow() {
    std::cout << "Test 5: try_borrow with mutable borrow" << std::endl;
    RefCell<int> cell(42);
    auto ref_mut = cell.borrow_mut();

    auto opt_ref = cell.try_borrow();
    if (!opt_ref.has_value()) {
        std::cout << "try_borrow correctly returned nullopt" << std::endl;
        std::cout << "Test 5: PASSED\n" << std::endl;
    } else {
        std::cout << "Test 5: FAILED - Should have returned nullopt" << std::endl;
    }
}

void test_try_borrow_mut() {
    std::cout << "Test 6: try_borrow_mut with immutable borrow" << std::endl;
    RefCell<int> cell(42);
    auto ref1 = cell.borrow();

    auto opt_ref_mut = cell.try_borrow_mut();
    if (!opt_ref_mut.has_value()) {
        std::cout << "try_borrow_mut correctly returned nullopt" << std::endl;
        std::cout << "Test 6: PASSED\n" << std::endl;
    } else {
        std::cout << "Test 6: FAILED - Should have returned nullopt" << std::endl;
    }
}

void test_ref_copy() {
    std::cout << "Test 7: Ref copy constructor" << std::endl;
    RefCell<int> cell(42);
    auto ref1 = cell.borrow();
    auto ref2 = ref1;  // Copy
    std::cout << "ref1: " << *ref1 << ", ref2: " << *ref2 << std::endl;
    assert(*ref1 == 42 && *ref2 == 42);
    std::cout << "Test 7: PASSED\n" << std::endl;
}

void test_ref_move() {
    std::cout << "Test 8: Ref move constructor" << std::endl;
    RefCell<int> cell(42);
    auto ref1 = cell.borrow();
    auto ref2 = std::move(ref1);  // Move
    std::cout << "ref2: " << *ref2 << std::endl;
    assert(*ref2 == 42);
    std::cout << "Test 8: PASSED\n" << std::endl;
}

void test_refmut_move() {
    std::cout << "Test 9: RefMut move constructor" << std::endl;
    RefCell<int> cell(42);
    auto ref_mut1 = cell.borrow_mut();
    auto ref_mut2 = std::move(ref_mut1);  // Move
    *ref_mut2 = 100;
    std::cout << "ref_mut2: " << *ref_mut2 << std::endl;
    assert(*ref_mut2 == 100);
    std::cout << "Test 9: PASSED\n" << std::endl;
}

int main() {
    std::cout << "=== Testing RefCell Implementation ===" << std::endl;
    std::cout << std::endl;

    test_basic_borrow();
    test_mutable_borrow();
    test_borrow_error();
    test_borrow_mut_error();
    test_try_borrow();
    test_try_borrow_mut();
    test_ref_copy();
    test_ref_move();
    test_refmut_move();

    std::cout << "=== All tests passed! ===" << std::endl;

    return 0;
}
