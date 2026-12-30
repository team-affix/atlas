#ifndef PNS_TABLE_READS_FRAME_HUB_HPP
#define PNS_TABLE_READS_FRAME_HUB_HPP


// Pushes a frame on the turn's stores, then on the goals' table reads; pops them in reverse.
template<typename IPushTurnFrame, typename IPopTurnFrame, typename IPushTableReadsFrame,
         typename IPopTableReadsFrame>
struct pns_table_reads_frame_hub {
    pns_table_reads_frame_hub(IPushTurnFrame& push_turn_frame,
                              IPopTurnFrame& pop_turn_frame,
                              IPushTableReadsFrame& push_table_reads_frame,
                              IPopTableReadsFrame& pop_table_reads_frame);
    void push_frame();
    void pop_frame();

private:
    IPushTurnFrame& push_turn_frame_;
    IPopTurnFrame& pop_turn_frame_;
    IPushTableReadsFrame& push_table_reads_frame_;
    IPopTableReadsFrame& pop_table_reads_frame_;
};

#define PNS_TABLE_READS_FRAME_HUB_TEMPLATE \
    template<typename IPushTurnFrame, typename IPopTurnFrame, typename IPushTableReadsFrame, \
             typename IPopTableReadsFrame>
#define PNS_TABLE_READS_FRAME_HUB \
    pns_table_reads_frame_hub<IPushTurnFrame, IPopTurnFrame, IPushTableReadsFrame, IPopTableReadsFrame>

PNS_TABLE_READS_FRAME_HUB_TEMPLATE
PNS_TABLE_READS_FRAME_HUB::pns_table_reads_frame_hub(IPushTurnFrame& push_turn_frame,
                                                     IPopTurnFrame& pop_turn_frame,
                                                     IPushTableReadsFrame& push_table_reads_frame,
                                                     IPopTableReadsFrame& pop_table_reads_frame)
    : push_turn_frame_(push_turn_frame)
    , pop_turn_frame_(pop_turn_frame)
    , push_table_reads_frame_(push_table_reads_frame)
    , pop_table_reads_frame_(pop_table_reads_frame) {}

PNS_TABLE_READS_FRAME_HUB_TEMPLATE
void PNS_TABLE_READS_FRAME_HUB::push_frame() {
    push_turn_frame_.push_frame();
    push_table_reads_frame_.push_frame();
}

PNS_TABLE_READS_FRAME_HUB_TEMPLATE
void PNS_TABLE_READS_FRAME_HUB::pop_frame() {
    pop_table_reads_frame_.pop_frame();
    pop_turn_frame_.pop_frame();
}

#undef PNS_TABLE_READS_FRAME_HUB
#undef PNS_TABLE_READS_FRAME_HUB_TEMPLATE

#endif
