#include <initializer_list>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "gtest/gtest.h"
#include "nlohmann/json.hpp"

#include "board.h"
#include "controller.h"

/*
    9x9 Board Reference

    0   1   2   3   4   5   6   7   8
    9   10  11  12  13  14  15  16  17
    18  19  20  21  22  23  24  25  26
    27  28  29  30  31  32  33  34  35
    36  37  38  39  40  41  42  43  44
    45  46  47  48  49  50  51  52  53
    54  55  56  57  58  59  60  61  62
    63  64  65  66  67  68  69  70  71
    72  73  74  75  76  77  78  79  80

*/

using Dead = std::set<std::size_t>;

// Readable MoveEvaluation names in gtest failure output (found by gtest via ADL)
inline void PrintTo(MoveEvaluation eval, std::ostream* os) {
    switch(eval) {
        case MoveEvaluation::OK:             *os << "OK"; return;
        case MoveEvaluation::FILLED:         *os << "FILLED"; return;
        case MoveEvaluation::SUICIDE:        *os << "SUICIDE"; return;
        case MoveEvaluation::KO:             *os << "KO"; return;
        case MoveEvaluation::INVALID_COLOUR: *os << "INVALID_COLOUR"; return;
        case MoveEvaluation::OUT_OF_BOUNDS:  *os << "OUT_OF_BOUNDS"; return;
    }
    *os << "MoveEvaluation(" << static_cast<int>(eval) << ")";
}

// Places setup stones; fails the test if any placement is rejected
static void place(Board& board, std::initializer_list<std::size_t> positions, Colour colour) {
    for(std::size_t pos : positions) {
        ASSERT_TRUE(board.placeStone(pos, colour)) << "setup stone at " << pos;
    }
}

// Evaluates and applies a move, as main.cpp does
static MoveResponse play(Board& board, std::size_t pos, Colour colour) {
    MoveResponse res = evalMove(board, pos, colour);
    evalUpdate(board, pos, colour, res);
    return res;
}

static const BoardSize allSizes[] = {BoardSize::NINE, BoardSize::THIRTEEN, BoardSize::NINETEEN};

/* ---------------------------------------------------------------------------------------------
    Board
--------------------------------------------------------------------------------------------- */

// set() is now private - placeStone/removeStone are the public mutators
TEST(placeStoneTest, Inputs) {
    Board board(BoardSize::NINE);
    bool a = board.placeStone(-1, Colour::BLACK);
    ASSERT_EQ(a, false);

    a = board.placeStone(81, Colour::BLACK);
    ASSERT_EQ(a, false);

    a = board.placeStone(0, Colour::OOB);
    ASSERT_EQ(a, false);

    a = board.placeStone(0, Colour::CLEAR);
    ASSERT_EQ(a, false);

    a = board.placeStone(0, static_cast<Colour>(4));
    ASSERT_EQ(a, false);

    a = board.placeStone(0, Colour::BLACK);
    ASSERT_EQ(a, true);

    // Occupied
    a = board.placeStone(0, Colour::WHITE);
    ASSERT_EQ(a, false);
    ASSERT_EQ(board.get(0), Colour::BLACK);
}

TEST(removeStoneTest, Inputs) {
    Board board(BoardSize::NINE);
    bool a = board.removeStone(-1);
    ASSERT_EQ(a, false);

    a = board.removeStone(81);
    ASSERT_EQ(a, false);

    board.placeStone(0, Colour::BLACK);
    a = board.removeStone(0);
    ASSERT_EQ(a, true);
    ASSERT_EQ(board.get(0), Colour::CLEAR);
}

TEST(getTest, OOBInputs) {
    Board board(BoardSize::NINE);
    Colour a = board.get(-1);
    ASSERT_EQ(a, Colour::OOB);

    a = board.get(81);
    ASSERT_EQ(a, Colour::OOB);
}

TEST(getTest, BoardUpdates) {
    Board board(BoardSize::NINE);
    Colour a = board.get(50);
    ASSERT_EQ(a, Colour::CLEAR);

    board.placeStone(30, Colour::BLACK);
    a = board.get(30);
    ASSERT_EQ(a, Colour::BLACK);

    board.removeStone(30);
    a = board.get(30);
    ASSERT_EQ(a, Colour::CLEAR);

    board.placeStone(30, Colour::WHITE);
    a = board.get(30);
    ASSERT_EQ(a, Colour::WHITE);
}

TEST(setBoardState, Set9x9) {
    // Happy path
    Board board(BoardSize::NINE);
    std::string input = "012201120210102211001221012112020101220110202011202210102120011221001202010212110";
    board.setBoardState(input);
    std::vector<Colour> newBoardState = board.getState();
    std::ostringstream oss("");
    for(auto& c : newBoardState) {
        oss << static_cast<int>(c);
    }
    ASSERT_EQ(input, oss.str());

    bool success = true;

    // OOB value, x = 3
    board.resetBoard();
    input = "012201120210102211001221012112320101220110202011202210102120011221001202010212110";
    success = board.setBoardState(input);
    ASSERT_EQ(success, false);

    // Erroneous value number, x > 2
    success = true;
    board.resetBoard();
    input = "012201120210102211001221012112020101220115202011202210102120011221001202010212110";
    success = board.setBoardState(input);
    ASSERT_EQ(success, false);

    // Erroneous value letter
    success = true;
    board.resetBoard();
    input = "01220112021010221100122101211202010122t110202011202210102120011221001202010212110";
    success = board.setBoardState(input);
    ASSERT_EQ(success, false);

    // Input too long
    success = true;
    board.resetBoard();
    input = "01220112021010221100122101211222010122011020201120221010212001122100120201021211012212";
    success = board.setBoardState(input);
    ASSERT_EQ(success, false);
}

/* ---------------------------------------------------------------------------------------------
    evalMove - input validation
--------------------------------------------------------------------------------------------- */

TEST(evalMoveTest, InvalidColour) {
    Board board(BoardSize::NINE);
    EXPECT_EQ(evalMove(board, 40, Colour::CLEAR).eval, MoveEvaluation::INVALID_COLOUR);
    EXPECT_EQ(evalMove(board, 40, Colour::OOB).eval, MoveEvaluation::INVALID_COLOUR);
    EXPECT_EQ(evalMove(board, 40, static_cast<Colour>(4)).eval, MoveEvaluation::INVALID_COLOUR);
}

TEST(evalMoveTest, OutOfBounds) {
    for(BoardSize size : allSizes) {
        std::size_t width = static_cast<std::size_t>(size);
        SCOPED_TRACE("width " + std::to_string(width));
        Board board(size);
        EXPECT_EQ(evalMove(board, width * width, Colour::BLACK).eval, MoveEvaluation::OUT_OF_BOUNDS);
        EXPECT_EQ(evalMove(board, -1, Colour::BLACK).eval, MoveEvaluation::OUT_OF_BOUNDS);
    }
}

// Colour is validated before position
TEST(evalMoveTest, InvalidColourCheckedFirst) {
    Board board(BoardSize::NINE);
    EXPECT_EQ(evalMove(board, 81, Colour::CLEAR).eval, MoveEvaluation::INVALID_COLOUR);
}

TEST(evalMoveTest, Filled) {
    Board board(BoardSize::NINE);
    place(board, {40}, Colour::BLACK);
    EXPECT_EQ(evalMove(board, 40, Colour::WHITE).eval, MoveEvaluation::FILLED);
    EXPECT_EQ(evalMove(board, 40, Colour::BLACK).eval, MoveEvaluation::FILLED);
}

/* ---------------------------------------------------------------------------------------------
    evalMove - plain placement
--------------------------------------------------------------------------------------------- */

TEST(evalMoveTest, EmptyBoardCornersEdgesCentre) {
    for(BoardSize size : allSizes) {
        std::size_t w = static_cast<std::size_t>(size);
        SCOPED_TRACE("width " + std::to_string(w));
        Board board(size);
        for(std::size_t pos : {std::size_t{0}, w - 1, w*w - w, w*w - 1,     // corners
                               w / 2, (w / 2) * w, (w / 2) * w + w - 1,     // top, left, right edge
                               w*w - w + w / 2,                             // bottom edge
                               (w / 2) * w + w / 2}) {                      // centre
            MoveResponse res = evalMove(board, pos, Colour::BLACK);
            EXPECT_EQ(res.eval, MoveEvaluation::OK) << "pos " << pos;
            EXPECT_EQ(res.dead, Dead{}) << "pos " << pos;
        }
    }
}

// evalMove works on a copy - neither the state nor the history may change
TEST(evalMoveTest, DoesNotModifyBoard) {
    Board board(BoardSize::NINE);
    place(board, {0, 1, 9, 10}, Colour::BLACK);
    place(board, {2, 11, 18}, Colour::WHITE);
    board.resetHistory();

    const Board::State state = board.getState();
    const Board::History history = board.getHistory();

    MoveResponse res = evalMove(board, 19, Colour::WHITE);
    ASSERT_EQ(res.eval, MoveEvaluation::OK);

    EXPECT_EQ(board.getState(), state);
    EXPECT_EQ(board.getHistory(), history);
}

/* ---------------------------------------------------------------------------------------------
    evalMove - captures
    These replace the old getNeighbours/getGroup tests: a capture only happens if the
    neighbours and group are computed correctly, including at corners and edges.
--------------------------------------------------------------------------------------------- */

// A stone in each corner, on every board size, is captured by its two neighbours.
// Catches wrap-around bugs: e.g. if w-1 wrongly had w as a "right" neighbour, the corner
// would keep a liberty and survive.
TEST(evalMoveTest, CornerCaptureAllSizes) {
    for(BoardSize size : allSizes) {
        std::size_t w = static_cast<std::size_t>(size);

        struct Corner { std::size_t pos, first, last; };
        const Corner corners[] = {
            {0,         1,             w},                  // top left
            {w - 1,     w - 2,         2*w - 1},            // top right
            {w*w - w,   w*w - 2*w,     w*w - w + 1},        // bottom left
            {w*w - 1,   w*w - 1 - w,   w*w - 2},            // bottom right
        };

        for(const Corner& c : corners) {
            SCOPED_TRACE("width " + std::to_string(w) + " corner " + std::to_string(c.pos));
            Board board(size);
            place(board, {c.pos}, Colour::BLACK);
            place(board, {c.first}, Colour::WHITE);
            board.resetHistory();

            MoveResponse res = evalMove(board, c.last, Colour::WHITE);
            EXPECT_EQ(res.eval, MoveEvaluation::OK);
            EXPECT_EQ(res.dead, Dead{c.pos});
        }
    }
}

// A stone in the middle of each edge, on every board size, is captured by its three neighbours.
TEST(evalMoveTest, EdgeCaptureAllSizes) {
    for(BoardSize size : allSizes) {
        std::size_t w = static_cast<std::size_t>(size);
        std::size_t m = w / 2;

        struct Edge { std::size_t pos, a, b, last; };
        const Edge edges[] = {
            {m,               m - 1,               m + 1,               m + w},              // top
            {m*w + w - 1,     m*w + w - 1 - w,     m*w + w - 1 + w,     m*w + w - 2},        // right
            {w*w - w + m,     w*w - w + m - 1,     w*w - w + m + 1,     w*w - 2*w + m},      // bottom
            {m*w,             m*w - w,             m*w + w,             m*w + 1},            // left
        };

        for(const Edge& e : edges) {
            SCOPED_TRACE("width " + std::to_string(w) + " edge " + std::to_string(e.pos));
            Board board(size);
            place(board, {e.pos}, Colour::BLACK);
            place(board, {e.a, e.b}, Colour::WHITE);
            board.resetHistory();

            MoveResponse res = evalMove(board, e.last, Colour::WHITE);
            EXPECT_EQ(res.eval, MoveEvaluation::OK);
            EXPECT_EQ(res.dead, Dead{e.pos});
        }
    }
}

TEST(evalMoveTest, CentreCapture) {
    Board board(BoardSize::NINE);
    place(board, {40}, Colour::BLACK);
    place(board, {31, 39, 41}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 49, Colour::WHITE);
    EXPECT_EQ(res.eval, MoveEvaluation::OK);
    EXPECT_EQ(res.dead, Dead{40});
}

TEST(evalMoveTest, CornerGroupCapture) {
    Board board(BoardSize::NINE);
    place(board, {0, 1, 9, 10}, Colour::BLACK);
    place(board, {2, 11, 18}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 19, Colour::WHITE);
    EXPECT_EQ(res.eval, MoveEvaluation::OK);
    EXPECT_EQ(res.dead, (Dead{0, 1, 9, 10}));
}

// White fills black's internal eye; the placed stone has no liberties but captures
TEST(evalMoveTest, EyeCapture) {
    Board board(BoardSize::NINE);
    place(board, {30, 31, 32, 39, 41, 48, 49, 50}, Colour::BLACK);
    place(board, {21, 22, 23, 29, 33, 38, 42, 47, 51, 57, 58, 59}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 40, Colour::WHITE);
    EXPECT_EQ(res.eval, MoveEvaluation::OK);
    EXPECT_EQ(res.dead, (Dead{30, 31, 32, 39, 41, 48, 49, 50}));
}

// One move captures two separate groups
TEST(evalMoveTest, MultiGroupCapture) {
    Board board(BoardSize::NINE);
    place(board, {20, 22, 28, 32, 38, 40}, Colour::BLACK);
    place(board, {29, 31}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 30, Colour::BLACK);
    EXPECT_EQ(res.eval, MoveEvaluation::OK);
    EXPECT_EQ(res.dead, (Dead{29, 31}));
}

// A capture with no liberties of its own is not suicide
TEST(evalMoveTest, CaptureWithNoLibertiesIsNotSuicide) {
    Board board(BoardSize::NINE);
    place(board, {0, 10, 18}, Colour::BLACK);
    place(board, {1}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 9, Colour::WHITE);
    EXPECT_EQ(res.eval, MoveEvaluation::OK);
    EXPECT_EQ(res.dead, Dead{0});
}

// Diagonal stones are not connected, so only the corner stone is captured
TEST(evalMoveTest, DiagonalStoneNotInGroup) {
    Board board(BoardSize::NINE);
    place(board, {0, 10}, Colour::BLACK);
    place(board, {1}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 9, Colour::WHITE);
    EXPECT_EQ(res.eval, MoveEvaluation::OK);
    EXPECT_EQ(res.dead, Dead{0});
}

TEST(evalMoveTest, StoneWithLibertyNotCaptured) {
    Board board(BoardSize::NINE);
    place(board, {40}, Colour::BLACK);
    place(board, {31, 39}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 41, Colour::WHITE);
    EXPECT_EQ(res.eval, MoveEvaluation::OK);
    EXPECT_EQ(res.dead, Dead{});
}

// The group's only liberty is at the far end from the move
TEST(evalMoveTest, GroupWithDistantLibertyNotCaptured) {
    Board board(BoardSize::NINE);
    place(board, {0, 1, 2}, Colour::BLACK);
    place(board, {9, 10}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 11, Colour::WHITE);
    EXPECT_EQ(res.eval, MoveEvaluation::OK);
    EXPECT_EQ(res.dead, Dead{});
}

/* ---------------------------------------------------------------------------------------------
    evalMove - suicide
--------------------------------------------------------------------------------------------- */

TEST(evalMoveTest, SingleStoneSuicide) {
    Board board(BoardSize::NINE);
    place(board, {1, 9}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 0, Colour::BLACK);
    EXPECT_EQ(res.eval, MoveEvaluation::SUICIDE);
    EXPECT_EQ(res.dead, Dead{});
}

// Black joins its own stone, and the combined group has no liberties
TEST(evalMoveTest, GroupSuicide) {
    Board board(BoardSize::NINE);
    place(board, {0}, Colour::BLACK);
    place(board, {1, 10, 18}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 9, Colour::BLACK);
    EXPECT_EQ(res.eval, MoveEvaluation::SUICIDE);
    EXPECT_EQ(res.dead, Dead{});
}

// As EyeCapture, but black keeps a liberty at 33, so white 40 captures nothing
TEST(evalMoveTest, EyeSuicide) {
    Board board(BoardSize::NINE);
    place(board, {30, 31, 32, 39, 41, 48, 49, 50}, Colour::BLACK);
    place(board, {21, 22, 23, 29, 38, 42, 47, 51, 57, 58, 59}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = evalMove(board, 40, Colour::WHITE);
    EXPECT_EQ(res.eval, MoveEvaluation::SUICIDE);
    EXPECT_EQ(res.dead, Dead{});
}

/* ---------------------------------------------------------------------------------------------
    evalMove - ko
    Played as a real sequence with evalUpdate, so the history is maintained as in main.cpp.
--------------------------------------------------------------------------------------------- */

// Black 30 is in atari; white 21 captures it, creating a ko
static std::string koPosition() {
    return std::string("000000000")
                     + "000100000"
                     + "001010000"
                     + "002120000"
                     + "000200000"
                     + "000000000"
                     + "000000000"
                     + "000000000"
                     + "000000000";
}

TEST(evalMoveTest, KoImmediateRetakeRejected) {
    Board board(BoardSize::NINE);
    ASSERT_TRUE(board.setBoardState(koPosition()));    // also resets history

    MoveResponse take = play(board, 21, Colour::WHITE);
    ASSERT_EQ(take.eval, MoveEvaluation::OK);
    ASSERT_EQ(take.dead, Dead{30});

    MoveResponse retake = evalMove(board, 30, Colour::BLACK);
    EXPECT_EQ(retake.eval, MoveEvaluation::KO);
    EXPECT_EQ(retake.dead, Dead{});
}

TEST(evalMoveTest, KoRetakeAllowedAfterOtherMoves) {
    Board board(BoardSize::NINE);
    ASSERT_TRUE(board.setBoardState(koPosition()));

    ASSERT_EQ(play(board, 21, Colour::WHITE).eval, MoveEvaluation::OK);
    ASSERT_EQ(play(board, 60, Colour::BLACK).eval, MoveEvaluation::OK);    // ko threat elsewhere
    ASSERT_EQ(play(board, 70, Colour::WHITE).eval, MoveEvaluation::OK);    // white answers

    MoveResponse retake = evalMove(board, 30, Colour::BLACK);
    EXPECT_EQ(retake.eval, MoveEvaluation::OK);
    EXPECT_EQ(retake.dead, Dead{21});
}

/* ---------------------------------------------------------------------------------------------
    evalUpdate
--------------------------------------------------------------------------------------------- */

TEST(evalUpdateTest, AppliesOkMove) {
    Board board(BoardSize::NINE);
    place(board, {0, 1, 9, 10}, Colour::BLACK);
    place(board, {2, 11, 18}, Colour::WHITE);
    board.resetHistory();

    MoveResponse res = play(board, 19, Colour::WHITE);
    ASSERT_EQ(res.eval, MoveEvaluation::OK);

    EXPECT_EQ(board.get(19), Colour::WHITE);
    for(std::size_t pos : {0, 1, 9, 10}) {
        EXPECT_EQ(board.get(pos), Colour::CLEAR) << "pos " << pos;
    }
    EXPECT_EQ(board.getHistory()[1], board.getState());     // move pushed to history
}

TEST(evalUpdateTest, IgnoresInvalidMove) {
    Board board(BoardSize::NINE);
    place(board, {1, 9}, Colour::WHITE);
    board.resetHistory();

    const Board::State state = board.getState();
    const Board::History history = board.getHistory();

    MoveResponse res = play(board, 0, Colour::BLACK);
    ASSERT_EQ(res.eval, MoveEvaluation::SUICIDE);

    EXPECT_EQ(board.getState(), state);
    EXPECT_EQ(board.getHistory(), history);
}

/* ---------------------------------------------------------------------------------------------
    evalResponse - protocol strings
--------------------------------------------------------------------------------------------- */

TEST(evalResponseTest, Formats) {
    EXPECT_EQ(evalResponse({MoveEvaluation::OK, {}}, 0, Colour::WHITE), "ok 0 2");
    EXPECT_EQ(evalResponse({MoveEvaluation::OK, {0, 1, 9, 10}}, 19, Colour::WHITE), "ok 19 2 dead 0 1 9 10");
    EXPECT_EQ(evalResponse({MoveEvaluation::FILLED, {}}, 5, Colour::BLACK), "invalid filled 5 1");
    EXPECT_EQ(evalResponse({MoveEvaluation::SUICIDE, {}}, 40, Colour::WHITE), "invalid suicide 40 2");
    EXPECT_EQ(evalResponse({MoveEvaluation::KO, {}}, 30, Colour::BLACK), "invalid ko 30 1");
    EXPECT_EQ(evalResponse({MoveEvaluation::INVALID_COLOUR, {}}, 5, Colour::CLEAR), "invalid colour 5 0");
    EXPECT_EQ(evalResponse({MoveEvaluation::OUT_OF_BOUNDS, {}}, 81, Colour::BLACK), "invalid oob 81 1");
}

/* ---------------------------------------------------------------------------------------------
    evalScore
--------------------------------------------------------------------------------------------- */

#include <fstream>
using namespace nlohmann;

#include <iostream>

TEST(evalScoreTest, TestSet) {
    std::ifstream f(TEST_DATA_DIR "/go_test_boards.json");
    ASSERT_TRUE(f.is_open()) << "could not open " TEST_DATA_DIR "/go_test_boards.json";
    
    json data = json::parse(f);

    for(const auto& d : data) {
        SCOPED_TRACE("id: " + d["id"].get<std::string>());

        Board board(static_cast<BoardSize>(d["size"].get<std::size_t>()));
        board.setBoardState(d["board"].get<std::string>());

        std::set<std::size_t> dead = d["dead"].get<std::set<std::size_t>>();

        EXPECT_EQ(
            evalScore(board, dead), 
            std::to_string(static_cast<int>(d["score"]["territory_scoring"]["black"])) + " " + 
            std::to_string(static_cast<int>(d["score"]["territory_scoring"]["white"]))
        ) << "got: " << evalScore(board, dead);
    };

}