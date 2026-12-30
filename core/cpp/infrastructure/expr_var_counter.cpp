#include "infrastructure/expr_var_counter.hpp"
#include <algorithm>
#include <variant>

uint32_t expr_var_counter::count_vars(const expr* e) const {
    if (const expr::var* var = std::get_if<expr::var>(&e->content))
        return var->index + 1;
    uint32_t count = 0;
    for (const expr* arg : std::get<expr::functor>(e->content).args)
        count = std::max(count, count_vars(arg));
    return count;
}
