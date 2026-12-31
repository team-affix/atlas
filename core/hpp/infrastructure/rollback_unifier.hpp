#ifndef ROLLBACK_UNIFIER_HPP
#define ROLLBACK_UNIFIER_HPP

#include <cstddef>
#include "value_objects/framed_expr.hpp"

// Unifies two exprs to the end. A unification that fails may have bound some variables before it found the clash, so
// those bindings are taken back and a failed one leaves nothing behind.
template<typename IUnify, typename ICountBindings, typename ITrimBindings>
struct rollback_unifier {
    rollback_unifier(IUnify& unify, const ICountBindings& count_bindings, ITrimBindings& trim_bindings);
    bool try_unify(framed_expr lhs, framed_expr rhs);

private:
    IUnify& unify_;
    const ICountBindings& count_bindings_;
    ITrimBindings& trim_bindings_;
};

#define ROLLBACK_UNIFIER_TEMPLATE template<typename IUnify, typename ICountBindings, typename ITrimBindings>
#define ROLLBACK_UNIFIER          rollback_unifier<IUnify, ICountBindings, ITrimBindings>

ROLLBACK_UNIFIER_TEMPLATE
ROLLBACK_UNIFIER::rollback_unifier(IUnify& unify, const ICountBindings& count_bindings,
                                   ITrimBindings& trim_bindings)
    : unify_(unify)
    , count_bindings_(count_bindings)
    , trim_bindings_(trim_bindings) {}

ROLLBACK_UNIFIER_TEMPLATE
bool ROLLBACK_UNIFIER::try_unify(framed_expr lhs, framed_expr rhs) {
    const size_t binding_count_before = count_bindings_.count_bindings();
    auto unification = unify_.unify(lhs, rhs);
    while (!unification.done()) {
        unification.resume();
        if (unification.has_yield())
            unification.consume_yield();
    }
    if (unification.result())
        return true;
    trim_bindings_.trim_bindings(binding_count_before);
    return false;
}

#undef ROLLBACK_UNIFIER
#undef ROLLBACK_UNIFIER_TEMPLATE

#endif
