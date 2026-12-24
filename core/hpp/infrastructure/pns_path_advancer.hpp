#ifndef PNS_PATH_ADVANCER_HPP
#define PNS_PATH_ADVANCER_HPP

#include "value_objects/lineage.hpp"
#include "value_objects/pns_path.hpp"

// Moves the current path one resolution forward. A child path not interned yet is new territory: it is interned and
// charged to the budget.
template<typename IGetCurrentPath, typename IFindPath, typename IInternPath, typename ISpendBudget,
         typename IMoveToPath>
struct pns_path_advancer {
    pns_path_advancer(IGetCurrentPath& get_current_path,
                      IFindPath& find_path,
                      IInternPath& intern_path,
                      ISpendBudget& spend_budget,
                      IMoveToPath& move_to_path);
    const pns_path* advance(const resolution_lineage* rl);

private:
    IGetCurrentPath& get_current_path_;
    IFindPath& find_path_;
    IInternPath& intern_path_;
    ISpendBudget& spend_budget_;
    IMoveToPath& move_to_path_;
};

#define PNS_PATH_ADVANCER_TEMPLATE                                                               \
    template<typename IGetCurrentPath, typename IFindPath, typename IInternPath, typename ISpendBudget, \
             typename IMoveToPath>
#define PNS_PATH_ADVANCER pns_path_advancer<IGetCurrentPath, IFindPath, IInternPath, ISpendBudget, IMoveToPath>

PNS_PATH_ADVANCER_TEMPLATE
PNS_PATH_ADVANCER::pns_path_advancer(IGetCurrentPath& get_current_path,
                                     IFindPath& find_path,
                                     IInternPath& intern_path,
                                     ISpendBudget& spend_budget,
                                     IMoveToPath& move_to_path)
    : get_current_path_(get_current_path)
    , find_path_(find_path)
    , intern_path_(intern_path)
    , spend_budget_(spend_budget)
    , move_to_path_(move_to_path) {}

PNS_PATH_ADVANCER_TEMPLATE
const pns_path* PNS_PATH_ADVANCER::advance(const resolution_lineage* rl) {
    const pns_path* parent = get_current_path_.current();
    const pns_path* child = find_path_.find_path(parent, rl);
    if (child == nullptr) {
        child = intern_path_.intern_path(parent, rl);
        spend_budget_.spend();
    }
    move_to_path_.move_to(child);
    return child;
}

#undef PNS_PATH_ADVANCER
#undef PNS_PATH_ADVANCER_TEMPLATE

#endif
