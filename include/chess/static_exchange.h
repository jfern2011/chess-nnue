/**
 *  \file   static_exchange.h
 *  \author Jason Fernandez
 *  \date   01/14/2023
 */

#ifndef CHESS_STATIC_EXCHANGE_H_
#define CHESS_STATIC_EXCHANGE_H_

#include <cstdint>

#include "chess/attacks.h"
#include "chess/chess.h"
#include "chess/data_tables.h"
#include "chess/position.h"
#include "chess/util.h"

namespace chess {
namespace detail {
/**
 * @brief Select the next piece that can perform a capture
 *
 * @tparam P The player whose turn it is to capture
 *
 * @param position[in]   The position from which to compute SEE
 * @param target[in]     The square over which to play out the capture sequence
 * @param attackers[out] The candidate pieces that can perform the next capture
 * @param defenders[out] The set of defenders belonging to the opponent
 *
 * @return The piece that should perform the next capture
 */
template <Player P>
inline Piece NextPiece(const Position& position,
                       Square target,
                       std::uint64_t* attackers,
                       std::uint64_t* defenders) noexcept {
    constexpr Player O = util::opponent<P>();

    const std::uint64_t occupied = position.Occupied();

    std::uint64_t temp_attackers = *attackers;

    const auto& player = position.GetPlayerInfo<P>();

    std::uint64_t attacking_pieces = player.Pawns() & temp_attackers;

    if (attacking_pieces != 0u) {
        const auto src = static_cast<Square>(util::Msb(attacking_pieces));

        // Need to factor in RaySegment to get a ray whose origin is at src
        // and not target. When masked with attacks_from, this ensures we don't
        // pick up a bishop/queen/pawn between src and target since we are
        // not updating the occupied squares; we don't want to pick up the same
        // attacker/defender twice along the line of attack

        const std::uint64_t ray = data_tables::kRay[target][src] ^
                                  data_tables::kRaySegment[target][src];

        const std::uint64_t attacks_from =
            ray & AttacksFrom<Piece::BISHOP>(src, occupied);

        const std::uint64_t next_attacker =
            attacks_from & (player.Bishops() | player.Queens());

        if (next_attacker != 0u) {
            temp_attackers |= next_attacker;
        } else {
            const auto& opponent = position.GetPlayerInfo<O>();
            const std::uint64_t next_defender =
                attacks_from & (opponent.Bishops() | opponent.Queens());

            *defenders |= next_defender;
        }

        temp_attackers &= data_tables::kClearMask[src];
        *attackers = temp_attackers;

        return Piece::PAWN;
    }

    attacking_pieces = player.Knights() & temp_attackers;

    if (attacking_pieces != 0u) {
        const auto src = static_cast<Square>(util::Msb(attacking_pieces));

        *attackers &= data_tables::kClearMask[src];
        return Piece::KNIGHT;
    }

    attacking_pieces = player.Bishops() & temp_attackers;

    if (attacking_pieces != 0u) {
        const auto src = static_cast<Square>(util::Msb(attacking_pieces));

        // Need to factor in RaySegment to get a ray whose origin is at src
        // and not target. When masked with attacks_from, this ensures we don't
        // pick up a bishop/queen/pawn between src and target since we are
        // not updating the occupied squares; we don't want to pick up the same
        // attacker/defender twice along the line of attack

        const std::uint64_t ray = data_tables::kRay[target][src] ^
                                  data_tables::kRaySegment[target][src];

        const std::uint64_t attacks_from =
            ray & AttacksFrom<Piece::BISHOP>(src, occupied);

        const std::uint64_t next_attacker =
            attacks_from & (player.Bishops() | player.Queens());

        if (next_attacker != 0u) {
            temp_attackers |= next_attacker;
        } else {
            const auto& opponent = position.GetPlayerInfo<O>();
            const std::uint64_t next_defender =
                attacks_from & (opponent.Bishops() | opponent.Queens());

            *defenders |= next_defender;
        }

        temp_attackers &= data_tables::kClearMask[src];
        *attackers = temp_attackers;

        return Piece::BISHOP;
    }

    attacking_pieces = player.Rooks() & temp_attackers;

    if (attacking_pieces != 0u) {
        const auto src = static_cast<Square>(util::Msb(attacking_pieces));

        // Need to factor in RaySegment to get a ray whose origin is at src
        // and not target. When masked with attacks_from, this ensures we don't
        // pick up a rook/queen between src and target since we are
        // not updating the occupied squares; we don't want to pick up the same
        // attacker/defender twice along the line of attack

        const std::uint64_t ray = data_tables::kRay[target][src] ^
                                  data_tables::kRaySegment[target][src];

        const std::uint64_t attacks_from =
            ray & AttacksFrom<Piece::ROOK>(src, occupied);

        const std::uint64_t next_attacker =
            attacks_from & (player.Rooks() | player.Queens());

        if (next_attacker != 0u) {
            temp_attackers |= next_attacker;
        } else {
            const auto& opponent = position.GetPlayerInfo<O>();
            const std::uint64_t next_defender =
                attacks_from & (opponent.Rooks() | opponent.Queens());

            *defenders |= next_defender;
        }

        temp_attackers &= data_tables::kClearMask[src];
        *attackers = temp_attackers;

        return Piece::ROOK;
    }

    attacking_pieces = player.Queens() & temp_attackers;

    if (attacking_pieces != 0u) {
        const auto src = static_cast<Square>(util::Msb(attacking_pieces));

        // Need to factor in RaySegment to get a ray whose origin is at src
        // and not target. When masked with attacks_from, this ensures we don't
        // pick up a sliding piece between src and target since we are
        // not updating the occupied squares; we don't want to pick up the same
        // attacker/defender twice along the line of attack

        const std::uint64_t ray = data_tables::kRay[target][src] ^
                                  data_tables::kRaySegment[target][src];

        const std::uint64_t attacks_from =
            ray & AttacksFrom<Piece::QUEEN>(src, occupied);

        const bool along_diag =
            data_tables::kDirections[target][src] == Direction::kAlongA1H8 ||
            data_tables::kDirections[target][src] == Direction::kAlongH1A8;

        std::uint64_t next_pieces =
            along_diag ? (player.Queens() | player.Bishops()) :
                         (player.Queens() | player.Rooks());

        const std::uint64_t next_attacker = attacks_from & next_pieces;

        if (next_attacker != 0u) {
            temp_attackers |= next_attacker;
        } else {
            const auto& opponent = position.GetPlayerInfo<O>();

            next_pieces =
                along_diag ? (opponent.Queens() | opponent.Bishops()) :
                             (opponent.Queens() | opponent.Rooks());

            const std::uint64_t next_defender = attacks_from & next_pieces;

            *defenders |= next_defender;
        }

        temp_attackers &= data_tables::kClearMask[src];
        *attackers = temp_attackers;

        return Piece::QUEEN;
    }

    attacking_pieces = player.King() & temp_attackers;

    if (attacking_pieces != 0u) {
        const auto src = static_cast<Square>(util::Msb(attacking_pieces));

        *attackers &= data_tables::kClearMask[src];
        return Piece::KING;
    }

    return Piece::EMPTY;
}

}  // namespace detail

/**
 * @brief Helper routine which recursively performs each capture and
 *        updates the SEE score
 *
 * @tparam P The player whose turn it is to capture next
 *
 * @param position The current position
 * @param target   The square over which to execute the capture sequence
 * @param captured The last piece that captured
 * @param attackers The set of attackers belonging this player
 * @param defenders The set of defenders belonging to the opponent
 *
 * @return The SEE score
 */
template <Player P>
std::int16_t StaticExchangeHelper(const Position& position,
                                  Square target,
                                  Piece captured,
                                  std::uint64_t* attackers,
                                  std::uint64_t* defenders) {
    if (*attackers == 0u) return 0;

    // doesn't have to capture, could "stand pat"

    const Piece next = detail::NextPiece<P>(position,
                                            target,
                                            attackers,
                                            defenders);

    return data_tables::kPieceValue[captured] -
            StaticExchangeHelper<util::opponent<P>()>(position, target,
                                                      next,
                                                      defenders,
                                                      attackers);
}

/**
 * @brief Compute the Static Exchange Evaluation (SEE) for a sequence of
 *        captures over the specified square
 *
 * @tparam P The player who will capture first
 *
 * @param position The current position
 * @param target   The square over which to execute the capture sequence
 *
 * @return The SEE score
 */
template <Player P>
inline std::int16_t StaticExchange(const Position& position,
                                   Square target) noexcept {
    constexpr Player O = util::opponent<P>();

    const std::uint64_t occupied = position.Occupied();

    std::uint64_t attackers = position.GetPlayerInfo<P>().AttacksTo(
                                target, occupied);
    if (attackers == 0u) return 0;

    std::uint64_t defenders = position.GetPlayerInfo<O>().AttacksTo(
                                target, occupied);

    const Piece next = detail::NextPiece<P>(position, target,
                                            attackers,
                                            defenders);

    //std::int16_t gain[32];

    const std::int16_t gain =
        data_tables::kPieceValue[position.PieceOn(target)];

    return gain - StaticExchangeHelper<O>(position, target, next,
                                          &defenders,
                                          &attackers);
}

}  // namespace chess

#endif  // CHESS_STATIC_EXCHANGE_H_
