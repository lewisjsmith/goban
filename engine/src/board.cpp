#include "board.h"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

    bool isStone(Colour colour) {
        return colour == Colour::BLACK || colour == Colour::WHITE;
    }

    bool isValidBoardSize(BoardSize size) {
        switch(size) {
            case BoardSize::NINE:
            case BoardSize::THIRTEEN:
            case BoardSize::NINETEEN:
                return true;
        }
        return false;
    }

    Board::State emptyState(std::size_t width) {
        return Board::State(width*width, Colour::CLEAR);
    }

}

// ---- Construction ----------------------------------------------------

Board::Board() : Board(BoardSize::NINE) {}

Board::Board(BoardSize width) {
    if(!setWidth(width)) throw std::invalid_argument("Invalid board size");
}

// ---- Queries ---------------------------------------------------------

Colour Board::get(std::size_t pos) const {
    if(pos >= state_.size()) return Colour::OOB;
    return state_[pos];
}

std::size_t Board::getWidth() const {
    return width_;
}

const Board::State& Board::getState() const {
    return state_;
}

const Board::History& Board::getHistory() const {
    return history_;
}

// ---- Mutation --------------------------------------------------------

// Rejects values static_cast into BoardSize that aren't 9, 13 or 19
bool Board::setWidth(BoardSize width) {
    if(!isValidBoardSize(width)) return false;
    width_ = static_cast<std::size_t>(width);
    state_ = emptyState(width_);
    resetHistory();
    return true;
}

// Resets history_ to the loaded state
bool Board::setBoardState(const std::string& state) {
    if(state.size() != state_.size()) return false;

    State new_state;
    new_state.reserve(state.size());

    for(char c : state) {
        if(c < '0' || c > '2') return false;
        new_state.push_back(static_cast<Colour>(c - '0'));
    }

    state_ = std::move(new_state);
    resetHistory();
    return true;
}

bool Board::placeStone(std::size_t pos, Colour colour) {
    if(get(pos) == Colour::CLEAR && isStone(colour)) {
        return set(pos, colour);
    }
    return false;
}

bool Board::removeStone(std::size_t pos) {
    return set(pos, Colour::CLEAR);
}

void Board::resetBoard() {
    state_ = emptyState(width_);
    resetHistory();
}

// ---- History / ko ----------------------------------------------------

void Board::pushHistory() {
    history_[0] = history_[1];
    history_[1] = state_;
}

void Board::resetHistory() {
    history_[0] = state_;
    history_[1] = state_;
}

void Board::revertHistory() {
    state_ = history_[1];
}

// ---- Utilities -------------------------------------------------------

// Helper functions, separate header?
void Board::print() const {
    const std::string cells = to_string(state_);
    std::ostringstream out;
    for(std::size_t i = 0; i < cells.size(); i++) {
        out << cells[i] << " ";
        if((i+1)%width_ == 0) {
            out << "\n";
        }
    }
    std::cout << out.str() << std::endl;
}

// Possibly refactor
bool Board::isValidColour(Colour colour) {
    return colour == Colour::BLACK ||
        colour == Colour::WHITE ||
        colour == Colour::CLEAR;
}

std::string Board::to_string(const State& state) {
    std::ostringstream oss;
    for(auto& c : state) {
        oss << static_cast<int>(c);
    }
    return oss.str();
}

// ---- Private ---------------------------------------------------------

bool Board::set(std::size_t pos, Colour colour) {
    if(pos >= state_.size()) return false;
    state_[pos] = colour;
    return true;
}
