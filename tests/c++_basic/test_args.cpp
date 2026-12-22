#include <iostream>

int main(int argc, char** argv) {
    std::cout << "argc: " << argc << " argv:" << std::endl;
    for (int argp = 0; argp < argc; argp++) {
        std::cout << argp << ": " << argv[argp] << std::endl;
    }
}