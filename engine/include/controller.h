#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "board.h"

#include <string>
#include <set>
#include <utility>

enum class MoveEvaluation {
    OK,
    FILLED,
    SUICIDE,
    KO,
    INVALID_COLOUR,
    OUT_OF_BOUNDS
};

struct MoveResponse {
    MoveEvaluation          eval;
    std::set<std::size_t>   dead;
};

MoveResponse        evalMove(const Board& board, std::size_t pos, Colour colour);
std::string         evalResponse(const MoveResponse& response, std::size_t pos, Colour colour);
void                evalUpdate(Board& board, std::size_t pos, Colour colour, const MoveResponse& res);
std::pair<int, int> evalScore(const Board& board, const std::set<std::size_t>& dead);

#endif