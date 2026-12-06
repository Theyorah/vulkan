#include "program.hpp"
#include <iostream>
#include <cstdlib>
#include <stdexcept>

int main(int argc, char ** argv) {

    try {
		if (argc == 2) {

		} else {
			throw std::runtime_error("Must give one obj file");
		}
        Program program;
        program.run();
    } catch (std::exception const & e) {
        std::cerr << e.what() << std::endl;
        return (EXIT_FAILURE);
    }

    return (EXIT_SUCCESS);
}
