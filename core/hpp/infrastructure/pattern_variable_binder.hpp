#ifndef PATTERN_VARIABLE_BINDER_HPP
#define PATTERN_VARIABLE_BINDER_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
#include "value_objects/framed_expr.hpp"
#include "debug_assert.hpp"

// The frames of guides and functions start here, far above the frames of the search, so the variables of a line are
// never variables of the search.
inline constexpr uint32_t k_first_guide_frame_offset = uint32_t{1} << 31;

// Binds the variables of a line of a guide or function file, in the line's frame, to what they matched. It only
// binds: the matching is done before. Nothing else binds for guides, so a variable of the search is never bound.
template<typename IGlobalize, typename IBind>
struct pattern_variable_binder {
    pattern_variable_binder(const IGlobalize& globalize, IBind& bind);
    void bind_pattern_variables(uint32_t frame_offset, const std::vector<std::optional<framed_expr>>& matched);

private:
    const IGlobalize& globalize_;
    IBind& bind_;
};

#define PATTERN_VARIABLE_BINDER_TEMPLATE template<typename IGlobalize, typename IBind>
#define PATTERN_VARIABLE_BINDER          pattern_variable_binder<IGlobalize, IBind>

PATTERN_VARIABLE_BINDER_TEMPLATE
PATTERN_VARIABLE_BINDER::pattern_variable_binder(const IGlobalize& globalize, IBind& bind)
    : globalize_(globalize)
    , bind_(bind) {}

PATTERN_VARIABLE_BINDER_TEMPLATE
void PATTERN_VARIABLE_BINDER::bind_pattern_variables(uint32_t frame_offset,
                                                     const std::vector<std::optional<framed_expr>>& matched) {
    DEBUG_ASSERT(frame_offset >= k_first_guide_frame_offset);
    for (size_t index = 0; index < matched.size(); ++index) {
        if (!matched[index].has_value())
            continue;
        bind_.bind(globalize_.globalize(frame_offset, static_cast<uint32_t>(index)), matched[index].value());
    }
}

#undef PATTERN_VARIABLE_BINDER
#undef PATTERN_VARIABLE_BINDER_TEMPLATE

#endif
