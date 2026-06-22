#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>

#include "lexer/lexer.h"
#include "parser/parser.h"
#include "compiler/compiler.h"
#include "vm/vm.h"

using namespace miniscript;

static std::string readFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file '" << path << "'" << std::endl;
        std::exit(1);
    }
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

static void runFile(const std::string& path, bool debug) {
    std::string source = readFile(path);

    try {
        Lexer lexer(source);
        auto tokens = lexer.tokenize();

        for (const auto& tok : tokens) {
            if (tok.type == TokenType::ERROR) {
                std::cerr << "[Line " << tok.line << "] Lexical error: " << tok.lexeme << std::endl;
                std::exit(1);
            }
        }

        Parser parser(tokens);
        Program program = parser.parse();

        Compiler compiler;
        auto mainFn = compiler.compile(program);

        VM vm;
        vm.interpret(mainFn, debug);

    } catch (const ParseError& e) {
        std::cerr << "[Line " << e.line() << "] Parse error: " << e.what() << std::endl;
        std::exit(1);
    } catch (const CompileError& e) {
        std::cerr << "Compile error: " << e.what() << std::endl;
        std::exit(1);
    } catch (const RuntimeError& e) {
        std::cerr << "Runtime error: " << e.what() << std::endl;
        std::exit(1);
    }
}

static void printUsage(const char* progName) {
    std::cerr << "Usage: " << progName << " run [--debug] <file.ms>" << std::endl;
    std::cerr << "       " << progName << " --help" << std::endl;
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    std::string cmd = argv[1];

    if (cmd == "--help" || cmd == "-h") {
        printUsage(argv[0]);
        std::cout << "\nMiniScript - A simple scripting language with closures\n" << std::endl;
        std::cout << "Commands:" << std::endl;
        std::cout << "  run [--debug] <file.ms>    Execute a MiniScript file" << std::endl;
        std::cout << "\nOptions:" << std::endl;
        std::cout << "  --debug    Enable debug mode (print bytecode execution trace)" << std::endl;
        return 0;
    }

    if (cmd == "run") {
        if (argc < 3) {
            std::cerr << "Error: Missing filename" << std::endl;
            printUsage(argv[0]);
            return 1;
        }

        bool debug = false;
        std::string filename;

        if (std::string(argv[2]) == "--debug") {
            if (argc < 4) {
                std::cerr << "Error: Missing filename" << std::endl;
                printUsage(argv[0]);
                return 1;
            }
            debug = true;
            filename = argv[3];
        } else {
            filename = argv[2];
        }

        runFile(filename, debug);
        return 0;
    }

    std::cerr << "Error: Unknown command '" << cmd << "'" << std::endl;
    printUsage(argv[0]);
    return 1;
}
