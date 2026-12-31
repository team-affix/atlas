#include "infrastructure/function_store.hpp"

#include <variant>

function_store::function_store()
    : cases_()
    , no_cases_() {}

void function_store::push(const function_case& pushed) {
    const expr::functor& head = std::get<expr::functor>(pushed.head->content);
    cases_[{head.id, head.args.size()}].push_back(pushed);
}

const std::vector<function_case>& function_store::list_cases(uint32_t functor_id, size_t arg_count) const {
    const auto found = cases_.find({functor_id, arg_count});
    if (found == cases_.end())
        return no_cases_;
    return found->second;
}
