#include "controller.h"

#include <vector>
#include <unordered_set>
#include <unordered_map>
#include <set>
#include <queue> 
#include <sstream>
#include <string>
#include <algorithm>

#include "board.h"

namespace {

    // getPositionsAroundStone
    std::vector<std::size_t> getNeighbours(std::size_t width, std::size_t pos) {

        std::size_t size = width*width;

        if(pos >= size) return {};
        
        std::vector<std::size_t> neighbours;

        std::size_t min = 0;
        std::size_t max = size - 1;
        
        // Left
        if(pos > min) if(pos%width != 0) neighbours.push_back(pos - 1);
        // Right 
        if(pos < max) if(pos%width != width - 1) neighbours.push_back(pos + 1);
        // Up
        if(pos >= width) neighbours.push_back(pos - width);
        // Down 
        if(pos <= max - width) neighbours.push_back(pos + width);

        return neighbours;
    }

    // getGroupGivenSingleStone
    std::vector<std::size_t> getGroup(const Board& board, std::size_t pos, Colour colour) {

        // Impossible player group
        if(colour == Colour::CLEAR || colour == Colour::OOB) return {};
        // Mismatched call
        if(board.get(pos) != colour) return {};

        std::vector<std::size_t> group;
        std::unordered_set<std::size_t> seen = {pos};
        std::queue<std::size_t> queue;

        queue.push(pos);

        while(!queue.empty()){
            std::size_t curr = queue.front();
            queue.pop();
            group.push_back(curr);

            std::vector<std::size_t> neighbours = getNeighbours(board.getWidth(), curr);
            
            for(auto& n : neighbours){
                if(seen.count(n) != 0) continue;
                Colour neighbour_colour = board.get(n);
                if(neighbour_colour == colour) queue.push(n);
                seen.insert(n);
            }
        }

        return group;
    }   

    // getGroupNeighboursGivenGroup
    std::vector<std::size_t> getGroupNeighbours(const Board& board, const std::vector<std::size_t>& group, Colour colour) {
        if(group.empty()) return {};

        std::vector<std::size_t> groupNeighbours;
        std::unordered_set<std::size_t> seen;

        for(auto& s : group){
            std::vector<std::size_t> neighbours = getNeighbours(board.getWidth(), s);
            for(auto& n : neighbours){
                if(seen.count(n) != 0) continue;
                if(board.get(n) != colour) groupNeighbours.push_back(n);
                seen.insert(n);
            }
        }

        return groupNeighbours;
    }

    // getLibertiesFromNeighbourList - filters out liberties
    std::vector<std::size_t> getLiberties(const Board& board, const std::vector<std::size_t>& groupNeighbours) {
        if(groupNeighbours.empty()) return {};

        std::vector<std::size_t> liberties;
        
        for(auto& n : groupNeighbours) {
            if(board.get(n) == Colour::CLEAR){
                liberties.push_back(n);
            }
        }

        return liberties;
    }

    // Filters out empty spaces from neighbours to just opposite colour stones
    std::vector<std::size_t> getOppositeColourNeighbours(const Board& board, const std::vector<std::size_t>& groupNeighbours) {
        if(groupNeighbours.empty()) return {};

        std::vector<std::size_t> oppositeColourNeighbours;
        
        for(auto& n : groupNeighbours) {
            if(board.get(n) != Colour::CLEAR){
                oppositeColourNeighbours.push_back(n);
            }
        }

        return oppositeColourNeighbours;
    }

    // History is per-ply: history_[0] must be the position before the opponent's last move.
    // If passing is added, a pass must also call board.pushHistory(), otherwise this
    // comparison falls one ply out of step and ko is detected against the wrong position.
    bool isKoRepetition(const Board& board) {
        const Board::History& board_history = board.getHistory();
        if(board_history[0] != board.getState()) return false;
        return true;
    }

};

// No longer mutates board
MoveResponse evalMove(const Board& board, std::size_t pos, Colour colour) {
    Board next = board;
    if(!next.placeStone(pos, colour)) return MoveResponse{MoveEvaluation::FILLED, {}};

    std::vector<std::size_t> group = getGroup(next, pos, colour);
    std::vector<std::size_t> groupNeighbours = getGroupNeighbours(next, group, colour);
    std::vector<std::size_t> oppositeColourNeighbours = getOppositeColourNeighbours(next, groupNeighbours);
    std::vector<std::size_t> liberties = getLiberties(next, groupNeighbours);
    
    std::set<std::size_t> deadStones;

    if(oppositeColourNeighbours.empty()){
        return MoveResponse{
            MoveEvaluation::OK,
            deadStones
        };
    }
    
    Colour oppositeColour = next.get(oppositeColourNeighbours.at(0));
    for(auto& n : oppositeColourNeighbours) {
        if(deadStones.count(n)) continue;
        std::vector<std::size_t> oppositeGroup = getGroup(next, n, oppositeColour);
        std::vector<std::size_t> oppositeGroupNeighbours = getGroupNeighbours(next, oppositeGroup, oppositeColour);
        std::vector<std::size_t> oppositeGroupLiberties = getLiberties(next, oppositeGroupNeighbours);

        if(oppositeGroupLiberties.empty()) {
            // std::sort(oppositeGroup.begin(), oppositeGroup.end());
            for(auto& stone : oppositeGroup) {
                next.removeStone(stone);
                deadStones.insert(stone);
            }
        }
    }

    if (deadStones.empty() && liberties.empty()) {
        return MoveResponse {
            MoveEvaluation::SUICIDE,
            deadStones
        };
    }

    if(isKoRepetition(next)) {
        return MoveResponse{
            MoveEvaluation::KO,
            {}
        };
    }

    return MoveResponse {
        MoveEvaluation::OK,
        deadStones
    };
}

std::string evalResponse(const MoveResponse& response, std::size_t pos, Colour colour) {
    std::ostringstream res;
    std::ostringstream dead;

    bool first = true;
    for(const auto& s : response.dead) {
        if(!first) dead << ' ';
        dead << s;
        first = false;
    }

    if(response.eval == MoveEvaluation::OK) {
        res << "ok " << pos << " " << static_cast<int>(colour);
        if(!response.dead.empty()) res << " dead " << dead.str();
        return res.str(); 
    } else {
        res << "invalid";
        switch(response.eval) {
        case MoveEvaluation::FILLED:
            res << " filled";
            break;
        case MoveEvaluation::SUICIDE:
            res << " suicide";
            break;
        case MoveEvaluation::KO:
            res << " ko";
            break;
        default:
            return "error evaluation";
        }
        res << " " << pos << " " << static_cast<int>(colour);
        return res.str();
    }
}

// Should the placement of the stone be done on a copy of board to evaluate? Or evaluate the one true board and revert?
void evalUpdate(Board& board, std::size_t pos, Colour colour, const MoveResponse& res) {
    if(res.eval == MoveEvaluation::OK) {
        for(auto& d : res.dead) {
            board.removeStone(d);
        }
        board.placeStone(pos, colour);
        board.pushHistory();
    }
};

// std::string evaluationResponse(MoveEvaluation eval, std::size_t latestPos, Colour latestColour, const std::set<std::size_t>& deadStones) {
//     switch(eval) {
//         case MoveEvaluation::OK:
//         {
//             std::ostringstream oss("");
//             for(auto start = deadStones.begin(); start != deadStones.end(); start++) {
//                 oss << " ";
//                 oss << static_cast<int>(*start);
//             }
//             if(deadStones.empty()) return std::string("ok") + " " + std::to_string(latestPos) + " " + std::to_string(static_cast<int>(latestColour));
//             return std::string("ok") + " " + std::to_string(latestPos) + " " + std::to_string(static_cast<int>(latestColour)) + " " + "dead" + oss.str();
//         }
//         case MoveEvaluation::FILLED:
//         {
//             return std::string("invalid filled") + " " + std::to_string(latestPos);
//         }
//         case MoveEvaluation::SUICIDE:
//         {
//             return std::string("invalid suicide") + " " + std::to_string(latestPos) + " " + std::to_string(static_cast<int>(latestColour));
//         }
//         case MoveEvaluation::KO:
//         {
//             return std::string("invalid ko") + " " + std::to_string(latestPos) + " " + std::to_string(static_cast<int>(latestColour));
//         }
//     }
//     return "evaluation error";
// }

// std::string evaluateBoard(Board& board, std::size_t latestPos, Colour latestColour) {
//     std::vector<std::size_t> group = getGroup(board, latestPos, latestColour);
//     std::vector<std::size_t> groupNeighbours = getGroupNeighbours(board, group, latestColour);
//     std::vector<std::size_t> oppositeColourNeighbours = getOppositeColourNeighbours(board, groupNeighbours);
//     std::vector<std::size_t> liberties = getLiberties(board, groupNeighbours);

//     std::set<std::size_t> deadStones;

//     if(oppositeColourNeighbours.empty()){
//         if(!isKoRepetition(board)) {
//             board.pushHistory();
//             return evaluationResponse(MoveEvaluation::OK, latestPos, latestColour, deadStones);
//         }
//         else {
//             board.revertHistory();
//             return evaluationResponse(MoveEvaluation::KO, latestPos, latestColour, deadStones);
//         }
//     } 

//     Colour oppositeColour = board.get(oppositeColourNeighbours[0]);
//     for(auto& n : oppositeColourNeighbours) {
//         if(deadStones.count(n) == 1) continue;
//         std::vector<std::size_t> oppositeGroup = getGroup(board, n, oppositeColour);
//         std::vector<std::size_t> oppositeGroupNeighbours = getGroupNeighbours(board, oppositeGroup, oppositeColour);
//         std::vector<std::size_t> oppositeGroupLiberties = getLiberties(board, oppositeGroupNeighbours);

//         if(oppositeGroupLiberties.empty()) {
//             std::sort(oppositeGroup.begin(), oppositeGroup.end());
//             for(auto& stone : oppositeGroup) {
//                 board.removeStone(stone);
//                 deadStones.insert(stone);
//             }
//         }
//     }

//     if (deadStones.empty() && liberties.empty()) {
//         board.revertHistory();
//         return evaluationResponse(MoveEvaluation::SUICIDE, latestPos, latestColour, deadStones);
//     }

//     if(!isKoRepetition(board)) {
//         board.pushHistory();
//         return evaluationResponse(MoveEvaluation::OK, latestPos, latestColour, deadStones);
//     }
//     else {
//         board.revertHistory();
//         return evaluationResponse(MoveEvaluation::KO, latestPos, latestColour, deadStones);
//     }
// }
