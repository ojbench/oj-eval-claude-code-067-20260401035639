#include "refcell.h"
#include <iostream>

int main() {
    std::cout << "Testing DestructionError..." << std::endl;

    try {
        RefCell<int> cell(42);
        auto ref = cell.borrow();
        // cell goes out of scope with ref still alive - should throw
    } catch (const DestructionError& e) {
        std::cout << "Caught DestructionError: " << e.what() << std::endl;
        std::cout << "Test PASSED" << std::endl;
        return 0;
    }

    std::cout << "Test FAILED - Should have thrown DestructionError" << std::endl;
    return 1;
}
