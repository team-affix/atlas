#ifndef GUIDE_DEFINITION_MAKER_HPP
#define GUIDE_DEFINITION_MAKER_HPP

#include <optional>
#include <vector>
#include "value_objects/guide_definition.hpp"

// Makes the definition of a guide written as a struct: a default constructor, and
//   std::optional<const goal_lineage*> try_choose_goal(const solver_view& view);
//   std::optional<rule_id> try_choose_candidate(const solver_view& view, const goal_lineage* gl,
//                                               const std::vector<rule_id>& candidates);
template<typename IGuide>
struct guide_definition_maker {
    guide_definition make() const;

private:
    static void* create();
    static void destroy(void* guide);
    static std::optional<const goal_lineage*> try_choose_goal(void* guide, const solver_view& view);
    static std::optional<rule_id> try_choose_candidate(void* guide, const solver_view& view, const goal_lineage* gl,
                                                       const std::vector<rule_id>& candidates);
};

#define GUIDE_DEFINITION_MAKER_TEMPLATE template<typename IGuide>
#define GUIDE_DEFINITION_MAKER          guide_definition_maker<IGuide>

GUIDE_DEFINITION_MAKER_TEMPLATE
guide_definition GUIDE_DEFINITION_MAKER::make() const {
    return guide_definition{
        .version = k_guide_version,
        .create = &create,
        .destroy = &destroy,
        .try_choose_goal = &try_choose_goal,
        .try_choose_candidate = &try_choose_candidate};
}

GUIDE_DEFINITION_MAKER_TEMPLATE
void* GUIDE_DEFINITION_MAKER::create() {
    return new IGuide();
}

GUIDE_DEFINITION_MAKER_TEMPLATE
void GUIDE_DEFINITION_MAKER::destroy(void* guide) {
    delete static_cast<IGuide*>(guide);
}

GUIDE_DEFINITION_MAKER_TEMPLATE
std::optional<const goal_lineage*> GUIDE_DEFINITION_MAKER::try_choose_goal(void* guide, const solver_view& view) {
    return static_cast<IGuide*>(guide)->try_choose_goal(view);
}

GUIDE_DEFINITION_MAKER_TEMPLATE
std::optional<rule_id> GUIDE_DEFINITION_MAKER::try_choose_candidate(void* guide, const solver_view& view,
                                                                    const goal_lineage* gl,
                                                                    const std::vector<rule_id>& candidates) {
    return static_cast<IGuide*>(guide)->try_choose_candidate(view, gl, candidates);
}

#undef GUIDE_DEFINITION_MAKER
#undef GUIDE_DEFINITION_MAKER_TEMPLATE

// Makes a shared library a guide. Use it once, at file scope, with the guide's type.
#define ATLAS_GUIDE(guide_type)                                                                \
    extern "C" const guide_definition* atlas_guide_definition() {                              \
        static const guide_definition definition = guide_definition_maker<guide_type>{}.make(); \
        return &definition;                                                                    \
    }

#endif
