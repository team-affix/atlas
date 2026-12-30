#ifndef PNS_TABLE_READ_RECORDING_CLASH_GETTER_HPP
#define PNS_TABLE_READ_RECORDING_CLASH_GETTER_HPP

#include <vector>
#include "value_objects/lineage.hpp"
#include "value_objects/pns_clash.hpp"
#include "value_objects/pns_table_read.hpp"

// Fills conflict analysis's slot for a goal's clashes, which it asks for once for each goal it blames: gets them and,
// if the goal was called, adds its table read to those of the conflict being analyzed.
template<typename IGetClashes, typename IFindTableRead, typename IAddTableRead>
struct pns_table_read_recording_clash_getter {
    pns_table_read_recording_clash_getter(const IGetClashes& get_clashes_of_goal,
                                          const IFindTableRead& find_table_read,
                                          IAddTableRead& add_table_read);
    const std::vector<pns_clash>& get_clashes(const goal_lineage* gl);

private:
    const IGetClashes& get_clashes_of_goal_;
    const IFindTableRead& find_table_read_;
    IAddTableRead& add_table_read_;
};

#define PNS_TABLE_READ_RECORDING_CLASH_GETTER_TEMPLATE \
    template<typename IGetClashes, typename IFindTableRead, typename IAddTableRead>
#define PNS_TABLE_READ_RECORDING_CLASH_GETTER \
    pns_table_read_recording_clash_getter<IGetClashes, IFindTableRead, IAddTableRead>

PNS_TABLE_READ_RECORDING_CLASH_GETTER_TEMPLATE
PNS_TABLE_READ_RECORDING_CLASH_GETTER::pns_table_read_recording_clash_getter(
    const IGetClashes& get_clashes_of_goal,
    const IFindTableRead& find_table_read,
    IAddTableRead& add_table_read)
    : get_clashes_of_goal_(get_clashes_of_goal)
    , find_table_read_(find_table_read)
    , add_table_read_(add_table_read) {}

PNS_TABLE_READ_RECORDING_CLASH_GETTER_TEMPLATE
const std::vector<pns_clash>& PNS_TABLE_READ_RECORDING_CLASH_GETTER::get_clashes(const goal_lineage* gl) {
    const pns_table_read* read = find_table_read_.find_table_read(gl);
    if (read != nullptr)
        add_table_read_.add_table_read(*read);
    return get_clashes_of_goal_.get_clashes(gl);
}

#undef PNS_TABLE_READ_RECORDING_CLASH_GETTER
#undef PNS_TABLE_READ_RECORDING_CLASH_GETTER_TEMPLATE

#endif
