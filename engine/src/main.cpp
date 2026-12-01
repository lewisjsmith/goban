#include <iostream>
#include <string>
#include <sstream>
#include <unordered_map>

#include "board.h"
#include "controller.h"

#include <memory>

// class Settings {
// public:
//     std::size_t size = 9;
//     std::vector<Colour> saved_board{size * size, Colour::CLEAR};

//     void resize(unsigned int newSize) {
//         size = newSize;
//         saved_board.assign(size * size, Colour::CLEAR);
//     }
// };

// bool boardInit(unsigned int& size, int argc, char* argv[]) {
    
//     if (argc > 2) {
//         return false;
//     }

//     if (argc == 2) {
//         std::istringstream iss(argv[1]);
//         if (!(iss >> size) || !iss.eof() || !Board::isValidBoardSize(size)) {
//             std::cerr << "Invalid size: " << argv[1] << '\n';
//             return false;
//         }
//     }

//     return true;
// }

void actionPlay(Board& board, std::size_t pos, Colour colour) {
    MoveResponse res = evalMove(board, pos, colour);
    std::string res_str = evalResponse(res, pos, colour);
    evalUpdate(board, pos, colour, res);
    std::cout << res_str << std::endl;
}

void actionReset(Board& board) {
    board.resetBoard();
    std::cout << "ok reset" << std::endl;
}

void actionResize(Board& board, std::size_t size) {
    if(board.setWidth(static_cast<BoardSize>(size))) {
        std::cout << "ok resize " << size << std::endl;
    } else {
        std::cout << "invalid resize " << size << std::endl;
    }
}

void argSetup(int argc, char* argv[], Board& board) {
    if(argc > 2) {
        std::cerr << "Invalid number of arguments, pass 1x or 0x size arguments" << std::endl;
    } 
    else if (argc == 2) {
        // Call board.setWidth() if valid input
    }
}

int main(int argc, char* argv[]) {    
    Board board;
    std::string cmd = "";

    while(std::getline(std::cin, cmd)) {
        
        std::istringstream iss(cmd);
        std::string action;
        iss >> action;

        if(action == "play") {
            std::string pos_str;
            std::string colour_str;
            iss >> pos_str >> colour_str;
            std::size_t pos = std::stoul(pos_str);
            Colour colour = static_cast<Colour>(std::stoul(colour_str));
            actionPlay(board, pos, colour);
        } 
        
        else if(action == "reset") {
            actionReset(board);
        }
        
        else if(action == "resize") {
            std::string size_str;
            iss >> size_str;
            std::size_t size = std::stoul(size_str);
            actionResize(board, size);
        }

        else if(action == "print") {
            board.print();
        }

        else if(action == "load") {
            std::string state;
            iss >> state;
            if(board.setBoardState(state)) {
                std::cout << "ok load " << \
                    Board::to_string(board.getState()) << std::endl;
            } else {
                std::cout << "invalid load " << state << std::endl;
            }
        }

        else if(action == "quit") {
            break;
        }
    }

    return 0;
}

// int main(int argc, char* argv[]) {

//     // Settings user_settings;

//     // if(!boardInit(user_settings.size, argc, argv)) return EXIT_FAILURE;

//     std::unique_ptr<Board> board = std::make_unique<Board>(BoardSize::NINE);

//     std::string cmd;
    
//     while(std::getline(std::cin, cmd)) {

//         std::istringstream iss(cmd);
//         std::string action;
//         iss >> action;

//         if(action == "play"){
//             std::string colour_str;
//             std::string move_str;
//             iss >> move_str >> colour_str;
//             int move = std::stoi(move_str);
//             int colour = std::stoi(colour_str);

//             if (Board::isValidColour(static_cast<Colour>(colour))) {
//                 if(board->placeStone(move, static_cast<Colour>(colour))){ 
//                     std::cout << evaluateBoard(*board, move, static_cast<Colour>(colour)) << std::endl;
//                 }
//                 else std::cout << evaluationResponse(MoveEvaluation::FILLED, move, static_cast<Colour>(colour), {}) << std::endl;
//             } else {
//                 std::cout << "invalid piece value" << std::endl;
//             }
//         }

//         // Needs a differentiator between new game and reset to previously loaded
//         if(action == "reset") {
//             board->resetBoard();
//             // Needs to output the new state
//             // Output turn number?
//         }

//         if(action == "resize") {
//             std::string newSize;
//             iss >> newSize;

//             std::size_t newSizeInt = std::stoul(newSize);
        
//             if(newSizeInt == 9 || newSizeInt == 13 || newSizeInt == 19) {
//                 board->setWidth(static_cast<BoardSize>(newSizeInt));
//                 std::cout << "ok resize " << newSizeInt << std::endl;

//             } else {
//                 std::cout << "invalid resize " << newSizeInt << std::endl;
//             }
//         }

//         if(action == "print") {
//             board->print();
//         }

//         if(action == "load") {
//             std::string board_state;
//             iss >> board_state;
//             if(board->setBoardState(board_state)) {
//                 std::cout << "ok load " << \
//                     board->to_string(board->getState()) << std::endl;
//                 board->pushHistory();
//                 board->pushHistory();
//             }
            
//         }

//         if(action == "quit") {
//             break;
//         }
//     }

//     return 0;
// }

