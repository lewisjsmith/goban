#ifndef  BOARD_H
#define  BOARD_H

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <string>

enum class Colour : uint8_t {
    CLEAR = 0,
    BLACK = 1,
    WHITE = 2,
    OOB = 3
};

enum class BoardSize : std::size_t {
    NINE = 9,
    THIRTEEN = 13,
    NINETEEN = 19
};

class Board {
public:
    using State     = std::vector<Colour>;
    using History   = std::array<State, 2>;

// ---- Construction ----------------------------------------------------
    Board();
    explicit Board(BoardSize width);

// ---- Queries ---------------------------------------------------------
    Colour get(std::size_t pos) const;
    std::size_t getWidth() const;
    const State& getState() const;
    const History& getHistory() const;

// ---- Mutation --------------------------------------------------------
    bool setWidth(BoardSize width);
    bool setBoardState(const std::string& state);
    bool placeStone(std::size_t pos, Colour colour);
    bool removeStone(std::size_t pos);
    void resetBoard();

// ---- History / ko ----------------------------------------------------
    void pushHistory();
    void resetHistory();
    void revertHistory();

// ---- Utilities -------------------------------------------------------
    void print() const;
    static bool isValidColour(Colour colour);
    static std::string to_string(const State& state);

private:
    bool set(std::size_t pos, Colour colour);

    std::size_t width_;
    State       state_;
    History     history_;
};

#endif