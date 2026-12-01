/*
    TODO(split): planned controller.h / controller.cpp split

    controller.h (public - included by main.cpp)
        - MoveEvaluation enum
        - evaluateBoard, evaluationResponse declarations
        - #include "board.h" only; other std includes move to the .cpp

    controller_internal.h (internal - included by controller.cpp and tests only)
        - declarations of getNeighbours, getGroup, getGroupNeighbours, getLiberties,
          getOppositeColourNeighbours, isKoRepetition
        - NOT static / anonymous namespace: tests call these directly, so they need
          external linkage. Being absent from controller.h is what keeps them internal.

    controller.cpp
        - definitions of everything above
        - truly file-local helpers (not tested directly) go in an anonymous namespace

    CMakeLists.txt
        - add src/controller.cpp to add_library(game_lib ...)
        - removes the need for `inline` (one definition, compiled once into game_lib)
*/

#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "board.h"

#include <set>

enum class MoveEvaluation {
    OK,
    FILLED,
    SUICIDE,
    KO
    // WRONG: invalid colour or position
};

struct MoveResponse {
    MoveEvaluation          eval;
    std::set<std::size_t>   dead;
};

MoveResponse    evalMove(const Board& board, std::size_t pos, Colour colour);
std::string     evalResponse(const MoveResponse& response, std::size_t pos, Colour colour);
void            evalUpdate(Board& board, std::size_t pos, Colour colour, const MoveResponse& res);

#endif 