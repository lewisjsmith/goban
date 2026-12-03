#include "controller.h"

#include <iostream>
#include <string>
#include <sstream>
#include <cstdlib>
#include <charconv>
#include <unordered_map>

#include <optional>

// Needs standardisation of invalid action std::cout
// Add echo 
// Enable the passing of a "debug" arg command to get automatic printing + more
namespace {
    std::optional<std::size_t> parseNumber(const std::string& str) {
        std::size_t value = 0;
        auto [ptr, ec] = std::from_chars(str.data(), str.data() + str.size(), value);
        if(ec != std::errc{} || ptr != str.data() + str.size()) return std::nullopt;
        return value;
    }

    void handlerPlay(Board& board, std::istringstream& iss) {
        std::string pos_str;
        std::string colour_str;
        iss >> pos_str >> colour_str;

        auto pos = parseNumber(pos_str);
        if(!pos) {
            std::cout << "invalid position" << std::endl;
            return;
        }

        auto colour_num = parseNumber(colour_str);
        if(!colour_num) {
            std::cout << "invalid colour" << std::endl;
            return;
        }
        if(*colour_num > 2) {
            std::cout << "invalid colour" << std::endl;
            return;
        }
        
        Colour colour = static_cast<Colour>(*colour_num);
        MoveResponse res = evalMove(board, *pos, colour);
        std::string res_str = evalResponse(res, *pos, colour);
        evalUpdate(board, *pos, colour, res);
        std::cout << res_str << std::endl;
    }

    void handlerReset(Board& board, std::istringstream&) {
        board.resetBoard();
        std::cout << "ok reset" << std::endl;
    }

    void handlerResize(Board& board, std::istringstream& iss) {
        std::string width_str;
        iss >> width_str;
        auto width = parseNumber(width_str);
        if(!width) {
            std::cout << "invalid resize " << std::endl;
            return;
        }

        if(board.setWidth(static_cast<BoardSize>(*width))) {
            std::cout << "ok resize " << *width << std::endl;
        }  else {
            std::cout << "invalid resize " << *width << std::endl;
        }
    }

    void handlerPrint(Board& board, std::istringstream&) {
        board.print();
    }

    void handlerLoad(Board& board, std::istringstream& iss) {
        std::string state;
        iss >> state;
        if(board.setBoardState(state)) {
            std::cout << "ok load " << Board::to_string(board.getState()) << std::endl;
        } else {
            std::cout << "invalid load" << std::endl;
        }
    }

    bool argSetup(int argc, char* argv[], Board& board) {
        if(argc == 1) return true;
        if(argc > 2) {
            std::cerr << "Usage: " << argv[0] << " [9|13|19]" << std::endl;
            return false;
        }

        std::string arg = argv[1];
        auto width = parseNumber(arg);
        if(!width || !board.setWidth(static_cast<BoardSize>(*width))) {
            std::cerr << "Invalid size: " << arg << " (expected 9, 13 or 19)" << std::endl;
            return false;
        }
        return true;
    }

    using Handler = void(*)(Board&, std::istringstream&);
    const std::unordered_map<std::string, Handler> handlers = {
        {"play",    handlerPlay},
        {"reset",   handlerReset},
        {"resize",  handlerResize},
        {"print",   handlerPrint},
        {"load",    handlerLoad},
    };
}

int main(int argc, char* argv[]) {
    Board board;
    std::string cmd;

    if(!argSetup(argc, argv, board)) return EXIT_FAILURE;

    while(std::getline(std::cin, cmd)) {
        
        std::istringstream iss(cmd);
        std::string action;
        iss >> action;

        if(action == "quit") break;
        auto it = handlers.find(action);
        if(it == handlers.end()) {
            std::cout << "invalid command" << std::endl;
            continue;
        }
        it->second(board, iss);
    }

    return 0;
}