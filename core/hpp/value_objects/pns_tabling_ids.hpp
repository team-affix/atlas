#ifndef PNS_TABLING_IDS_HPP
#define PNS_TABLING_IDS_HPP

#include <cstdint>
#include <limits>
#include "value_objects/lineage.hpp"

// The functor of the root goal of a tabling search, whose candidates are the search's tasks. Parsers count functor
// ids up from zero, so no program uses it.
inline constexpr uint32_t k_task_functor_id = std::numeric_limits<uint32_t>::max();

// Rules made during a search (tasks and answers) are numbered from here, above every program rule.
inline constexpr rule_id k_first_generated_rule_id = rule_id{1} << 32;

// Stands, among a turn's options, for the answers its goal's table does not hold yet.
inline constexpr rule_id k_awaited_rule_id = std::numeric_limits<rule_id>::max();

#endif
