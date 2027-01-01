# Prefix-nogood solvers (PNS)

**Status:** design. `dbuct-pns-gallium` is the first member of the family. `dbuct-pns-uranium` is Gallium with
memory trimmed below each nogood (see [Trimming](#trimming-uranium)). `dbuct-pns-plutonium` is Uranium with its path
nodes and DBUCT tree kept in a file and paged out over a memory budget (see [Paging](#paging-plutonium)).
`dbuct-pns-curium` is Gallium with tables of answers shared between goals (see [Tabling](#tabling-curium)).
`dbuct-pns-berkelium` is Gallium with guide files, which say which goals to take first, and a weighted choice of the
goal taken next (see [Guides](#guides-berkelium)).

PNS is a class of sim-based solvers. Each member is a `<name>_manifest` + `<name>_runtime` and a CLI subcommand, like
the other sim solvers. Shared infrastructure uses the `pns_` prefix. Glue to DBUCT uses `dbuct_pns_`. Gallium's own
parts use `dbuct_pns_gallium_`, Uranium's use `dbuct_pns_uranium_`, and Plutonium's use `dbuct_pns_plutonium_`. Curium's
manifest and runtime use `dbuct_pns_curium_`, and Berkelium's use `dbuct_pns_berkelium_`; their other parts are shared
infrastructure.

Passages marked **(unconfirmed)** are my inferences and wait for review.

## Why

Earlier solvers had conjunctive fairness: at each step the solver chooses which goal to resolve, and that choice can
differ between episodes on the same path. This is what degraded them, so PNS removes it. Since a nogood's decisions
could come up in any order, each nogood was a set tracked with two watched resolutions. The store gains one nogood per
episode, so each episode had to track more of these sets than the last, and episodes kept getting more expensive the
longer the solver ran.

PNS uses no watched resolutions. The goal chosen at each step depends only on the path that leads there, which fixes
the order on every path, and nogoods are stored as failed path prefixes.

## Terms

- **Unit propagation.** A goal whose other candidates were eliminated by unification with the current bindings is
  resolved immediately, as a forced resolution. That depends only on the path, so the order stays deterministic.
- **Turn.** When no unit propagation is pending, the chosen goal is resolved (see "Goal choice"). Its candidates whose
  child path is a nogood are eliminated first. A turn with two or more options left is a **decision**. A turn left
  with one option by nogoods is still a turn: it is never resolved early (see "Unit goals and resolution order").
- **Path.** The sequence of resolutions, unit propagations and turns alike, each at the position where it happened.
  Paths are hash-consed in an interning pool: each node is its parent's pointer plus one resolution, so equal paths
  always get the same pointer. The root, the empty path, is `nullptr`.
- **Nogood.** A failed path prefix, stored with the conflict set it was learned from. Checking whether a path has
  already been ruled out is a constant-time hash map lookup, however large the store grows.
- **Conflict set.** The decisions a conflict depends on.

## Unit goals and resolution order

Which goal is resolved next at a path is chosen once, the first time the search stands at that path, and stored for
it (`pns_goal_choice_cache`). Every later visit takes the stored choice, a unit goal or a turn alike, without
choosing again (`pns_cached_goal_chooser`). The choice made on a first visit cannot depend on anything learned beyond
the path, since nothing beyond it has been searched yet. Recomputing it on each visit would rely on every input to the
choice following from the path alone, and an input that does not would give the same resolutions a different order,
which path-keyed nogoods miss. That happened before the cache: pending unit goals were taken in the order they were
detected, which could differ between visits, so the same solution was reported more than once. On a first visit,
`pns_unit_first_goal_chooser` takes a pending unit goal if there is one, otherwise the goal choice's goal. A unit
goal resolved through a stored choice can still be pending, so pending unit goals that are no longer active are
passed over (`pns_active_unit_goal_popper`).

The cache is not optional. Every PNS solver must choose the goal it resolves next through `pns_cached_goal_chooser`,
whatever chooser it injects behind it. Without it, path-keyed nogoods stop repeated solutions and conflicts only if
every input to the goal choice follows from the path alone, which nothing checks.

A goal can become unit, with only one candidate left, in two ways, and the two are handled differently. If
unification with the current bindings eliminated its other candidates, that depends only on the path, so resolving it
immediately as a forced resolution keeps the order deterministic for that path. If a nogood eliminated its other
candidates, it must not be resolved early. The nogood store changes between episodes, so a goal that was a real choice
in one episode can look unit in the next. Letting it jump ahead would change the resolution order on that path, and
every prefix already interned for it would stop matching. So the goal waits until the goal choice picks it and
is still interned as a turn, just one with a single remaining option, so path keys stay identical across episodes.
Since nogoods are keyed on the interned prefix and eliminate candidates only for the goal selected at that node, this
case only arises for the goal whose turn it already is.

In conflict analysis, a one-option turn like this is blamed through the nogoods that removed its other options. Each
nogood therefore stores the conflict set it was learned from, and that set is added to the conflict set, not the
nogood's whole prefix. Otherwise, every conflict that passes through such a turn would blame the entire path, and
backjumping would stop skipping anything. Any goal left with zero candidates is a conflict immediately, whichever way
its candidates were eliminated.

## Goal choice

Which goal takes a turn must depend only on the path, or the same path could resolve its goals in a different order
in a later episode. So the goal choice reads only statistics that follow from the path. Gallium picks the most
constrained goal by two of them:

- **Fraction of candidates left.** Of the rules whose head has the goal's functor, the fraction that head unification
  has not eliminated. Only eliminations by unification count: when a candidate's head is added, and when a later binding
  rules it out. Nogood eliminations never count, because the nogood store changes between episodes.
- **Shared representatives.** Through the shared bindings, each of a goal's variables leads to unbound representative
  variables, at any depth inside the functors it is bound to. A goal's degree is, summed over its representatives, how
  many other active goals reach the same representative.

The chosen goal has the lowest fraction ÷ (1 + degree). **(unconfirmed)** This is close to the dom/deg rule of CSP
solving (smallest domain over degree), with the domain taken relative to its original size.

A tie goes to the goal listed first: the active goals (`pns_active_goals`) are listed by lineage address, and
Gallium's lineage pool (`pns_lineage_pool`) keeps every goal lineage for the whole run, so the same goals always list
in the same order and the choice still depends only on the path. Resolution lineages are not all kept: popping a frame
forgets the ones first made since it was pushed, unless an interned path node holds them
(`pns_lineage_pinning_path_interner` pins a node's resolution as it interns it). Most of them are candidates
eliminated at activation, so without this the pool would grow with every candidate ever activated.

Each statistic is kept by its own tracker, updated as the search goes rather than recomputed for each choice:
`pns_head_elimination_counts` counts each goal's candidates and survivors, and `pns_shared_representatives` keeps
each goal's representatives and each representative's goals. Small wrappers feed them from slots the kernel already
has: candidate activation and linking, the elimination router's deactivation, goal activation and deactivation, and
MHU's shared-binding slot. Both undo with the turn's frames. Two single-job types sit beside the index:
`pns_representative_collector` collects the representatives an expression reaches through the shared bindings, and
`pns_shared_degree_finder` sums a goal's degree from the index. The chooser (`pns_constrained_goal_chooser`) sees
them only through injected capabilities, so another member of the family can swap the chooser or its statistics.

## Conflict sets

The goal is to find which decisions actually caused a conflict, not just to blame the whole path.

- Each variable binding keeps a pointer to its reason: the resolution that made it. Bindings made before any decision
  have a `nullptr` reason.
- Each candidate eliminated by unification keeps a pointer to the bindings it clashed with. Each candidate eliminated
  by a nogood keeps that nogood.
- A clash (`pns_clash`) holds the goal and head that failed to unify, and the path node the search was at. Where only
  a resolution is at hand, `pns_resolution_unification_finder` finds its goal and head: the goal's expression and the
  rule's head at the candidate's frame offset.

Nothing is computed during search beyond storing these pointers, so the overhead is constant per binding. When a
conflict occurs, the solver walks the pointers backward to collect the responsible decisions. This costs only the
length of that causal chain.

The walk expands every reason that is not a decision until only decisions and root bindings (`nullptr`) are left:

- **Forced resolutions expand.** A unit propagation, or a turn left with one option, is not blamed itself. It expands
  to why its goal's other candidates were eliminated, plus the resolution that created its goal. Either of those may
  itself be forced and is expanded in turn. Each visited node is marked, so the walk stays linear in the causal chain.
- **Candidates eliminated by a nogood** add the conflict set that nogood was learned from.
- **Binding chains.** If unifying with a candidate's head dereferences through a chain, like X → Y → a, every binding
  along that chain helped cause the clash, and all of their reasons go in, not just the last one.

So conflict sets contain only decisions, and every backjump lands on a decision. The result is sound but not guaranteed
minimal; finding the minimal set is NP-hard and not needed.

This is intelligent backtracking for logic programs. The main reference is Bruynooghe and Pereira, "Deduction revision
by intelligent backtracking," in J.A. Campbell (ed.), *Implementations of Prolog*, 1984. Related work includes Pereira
and Porto's "Selective Backtracking for Logic Programs" and Bruynooghe's "Intelligent Backtracking Revisited"
(Computational Logic: Essays in Honor of Alan Robinson, 1991).

**(unconfirmed)** A clash's bindings are found by unifying the eliminated candidate's goal and head again during
analysis, over a scratch map layered on the shared bindings, and recording every shared binding the unification
reads. Within an episode the shared bindings only grow, so the clash still holds then. The shared bindings are kept
in two places, each for one job: search resolves variables through `dbuct_bind_map`, which path-compresses, and
`pns_binding_log` keeps every binding exactly as it was made, so analysis can still read the chain X → Y → a link by
link. `pns_shared_binder` makes each shared binding in both.

**(unconfirmed)** Two details keep that re-unification sound:

- **Horizon.** Each clash records the path node it happened at, and each path node records its depth. When a clash is
  explained again, any shared binding whose owner is deeper than the clash's node is hidden. That binding was made
  after the clash, so it is not one of the clash's causes. Owners and clash nodes are always on the current path, so
  comparing depths is an ancestry check.
- **A resolution's own reads.** Unification commits a binding already dereferenced: a decision on `d(X)` with head
  `d(Z)` binds Z straight to X's value `a`. Blaming Z's owner alone would lose the decision that bound X. So every path
  node the walk visits, decision or not, also has its own unification explained again. Its goal and head are
  re-unified over the bindings made before the node, and the owners of every shared binding that unification read are
  added to the walk. Each resolution records its goal and head (`pns_resolution_unifications`) so this can be done.

## Backjumping, combined with DBUCT

On a conflict, the solver computes the conflict set. Once every alternative at a decision has failed, it merges their
conflict sets, removes that decision, and the newest remaining decision is conflict analysis's jump target.

DBUCT has its own depth it wants to return to. The solver jumps to whichever of the two depths is shallower; either one
can be the shallower. Jumping shallower than the conflict target is safe. Stopping deeper is wasted work, because
everything below the target is already known to fail, and finding that out again means re-searching every combination
of the decisions in between.

Whichever depth wins, the solver always records the nogood from conflict analysis: the prefix up to and including the
jump-target decision.

**(unconfirmed)** The details of one conflict:

1. Let x be the newest decision in the conflict set C. Record the prefix through x as a nogood, with C.
2. If every other option at x is already a nogood, C becomes C, plus those nogoods' conflict sets, plus why x's goal
   had no other options (its eliminated candidates and the resolution that created it), minus x. Go back to step 1.
3. When some option at x is still open, x is the jump target: the solver returns to the point just before x.

If C becomes empty, the goal set is refuted.

**DBUCT reward.** The reward is based on the length of the learned nogood (the number of decisions in the prefix), not
the depth at which the conflict appeared. Shorter nogoods get higher reward. A conflict can surface deep in the tree
and still be blamed on a decision near the root. The resulting short nogood cuts off far more of the search space than
the conflict's depth suggests. A goal about to fail may wait behind other goals, so its conflict surfaces later and
deeper than it would have under conjunctive fairness. Its nogood still blames the early decision, so a reward based on
nogood length credits the right place. Conflict analysis already produces this length, so the reward costs nothing
extra.

Gallium's reward is −(decisions in the learned nogood's prefix) for a conflict and 0 for a solution.
**(unconfirmed)** It is −(decisions on the path) when the budget runs out.

Gallium's exploration constant defaults to its budget k.

## Resolution budget, exhaustion and refutation

This differs from the existing solvers.

- **The budget counts only new territory.** Each episode gets a budget of k resolutions, and only resolutions past the
  known frontier count against it. Both kinds count: unit resolutions and turns. While an episode follows a path that
  is already interned, its resolutions cost nothing. Once it leaves the interned tree, every resolution it makes,
  forced or chosen, uses up the budget, and every one is interned, so the next episode can walk that stretch for free.
- **Every episode makes progress.** An episode either finds a solution, hits a conflict, or spends its k resolutions
  extending the interned tree. Because the tree it ends on is bigger than the one it started with, the next episode
  can't repeat it exactly. Over repeated visits, a deep path gets pushed further each time. No per-path depth limit or
  counter is stored.
- **Choosing k.** k controls how far the frontier advances per episode, so it should not be small. A small k advances
  the frontier a little at a time across many paths. That makes the search behave much like iterative deepening, with
  DBUCT only deciding where the small steps go. It also adds overhead: every episode walks back down from the root to
  add only a few resolutions, so building a path of depth d costs roughly d²/k. A large k, around 1,000, lets the
  search commit to a path and get deep quickly. The cost is that DBUCT only redirects the search between episodes, so
  a bad branch can use up to k resolutions before anything steers away from it.
- **Exhaustion never produces a nogood.** A nogood claims there is no solution anywhere under a prefix. Running out of
  budget only means no solution has been found yet, and one could sit just past where the episode stopped. Recording a
  nogood there would cut it off permanently and break completeness. Exhaustion feeds only DBUCT's statistics for that
  path.
- **Refutation is reported only when the root is refuted.** The existing solvers report "refuted" once every path has
  been exhausted. That is wrong: exhausting every path only means the answer is unknown so far. A PNS solver reports a
  goal set refuted only when conflict analysis produces an empty conflict set, meaning a conflict that depends on no
  decision at all, so every option at the root is ruled out by nogoods. Until then, it keeps running episodes, and each
  one extends the tree.

## Solutions

After a solution is reported, the solver records the full solution path as a nogood whose conflict set is every
decision on it. Since the goal resolved next at each path is fixed, the same resolutions are always reached by the same
path, so the next solution found uses a different set of resolutions. `REFUTED` then means there are no more.

## Allocation

Gallium's per-turn state is undone frame by frame, so anything that allocates on each frame costs time on every turn.
Its own stores keep one flat undo log each, marked at every push, rather than a container per frame. The shared
multi-head unification (`dbuct_mhu_elimination_generator`) does the same: one flat undo log, and small lists in place
of per-frame lists and nested hash sets. Conflict sets are sorted vectors, and the conflict-set finder reuses its work
lists between searches.

The allocator matters more. On the Pythagorean example over 50,000 episodes, running under jemalloc or mimalloc
instead of glibc's allocator made each unit of work about a third cheaper. Atlas links neither.

## Trimming (Uranium)

`dbuct-pns-uranium` runs Gallium's search unchanged: the same goal choice, nogoods, backjumping and reward. It adds one
thing: whenever the search retracts, it erases everything kept below each nogood learned since the last retraction.

Gallium keeps everything it ever builds. On the Pythagorean example, the path pool and the goal-choice cache were most
of its memory. By 100,000 episodes, 99.8% of path nodes and goal-choice entries, and 97.9% of nogoods, lay strictly
below some nogood.

**Why nothing trimmed is needed again.** A nogood is a turn's path node. The turn's nogood filter never enters a child
that is a nogood, and the goal-choice cache fixes which goal takes each turn, so no later episode reaches a path node
strictly below a nogood. Conflict sets name only ancestor decisions. After retracting, the path cursor and DBUCT's
frames stand above every nogood just learned, so the search holds nothing that is erased.

**What is erased**, for each nogood:

- Path nodes strictly below it, with each one's goal choice, nogood, and the DBUCT tree node its turn reached
  (`dbuct_pns_path_trimmer`). The nogood itself is kept: the filter reads it.
- DBUCT tree nodes strictly below the nogood's tree node, with their visits and values
  (`dbuct_pns_tree_trimmer`). The nogood's tree node keeps its own visits and value.

`dbuct_pns_nogood_trimmer` calls both.

**Counting is kept apart from trimming.** The trimmers count nothing. Uranium puts a counter in three slots, and each
counter forwards the call and then adds one to `dbuct_pns_trim_tally`:

- `dbuct_pns_path_erase_counter`, in the path trimmer's erase-path slot, which is called once per erased path node.
- `dbuct_pns_tree_node_erase_counter`, in the tree trimmer's erase-visits slot, which is called once per erased tree
  node.
- `dbuct_pns_nogood_trim_counter`, in the trimming retractor's trim-below slot, which is called once per nogood.

A solver that trims without counting leaves the three counters out.

**Cost.** Neither trimmer walks down from the root. The path pool links each path node to its children, and the DBUCT
tree walker already holds each tree node's children, so a trim visits only what it erases. Each node is created once
and erased at most once, so trimming over a whole run costs no more than building those nodes did.

**How the parts fit.** Each is a wrapper in an existing slot:

- `pns_untrimmed_nogood_recorder` fills the learner's insert slot. It stores each nogood and remembers it as untrimmed.
- `pns_trimming_retractor` fills the solver's retract slot. It retracts, then trims below each untrimmed nogood.
- `dbuct_pns_turn_tree_node_recorder` fills the turn taker's record slot. It records which DBUCT tree node each turn
  reached: the last node DBUCT walked to while choosing (`last_walk_recorder`). A turn taken in a rollout walks nowhere
  and has no tree node.
- `trimmable_dbuct_manifest` is `dbuct_manifest` with a tree walker that lists and erases a node's children, and
  visits and value tables that erase entries.

**Output.** Each progress line adds `trims N (P paths, T tree nodes)`: how many nogoods were trimmed below since the
previous line, and how many path nodes and DBUCT tree nodes that erased. A drop in sims/s that comes with large
counts there is time spent trimming.

## Paging (Plutonium)

`dbuct-pns-plutonium` runs Uranium's search unchanged, trimming included. It changes where the path nodes and the DBUCT
tree are kept, so that memory stays under a budget however long the search runs.

Uranium trims only below nogoods. Path nodes and DBUCT tree nodes that are not below any nogood are kept for the whole
run. On the `aml` problem (`chc/simple.chc` and `chc/simple_prims.chc` from the `aml` repository, budget 15,
exploration constant 15, grant k 10) Uranium grew about 1.6 KB per episode, and a run reached 22.6 GB at 14.1M sims.
Over 500,000 episodes, path nodes, goal choices and the DBUCT tree were about 95% of that growth, estimated from
each structure's entry count and entry size; nogoods and lineages were the rest.

**What is paged.** Two stores keep those parts as fixed-size records in one file-backed region:

- `pns_paged_path_store` keeps a path node, its first child and next sibling, the goal chosen there and the tree node
  its turn reached, in one 64-byte record (`pns_paged_path_record`). The node is the record's first member, so the
  `const pns_path*` the kernel holds is the record's address. It fills every slot that Uranium fills with
  `pns_linked_path_pool`, `pns_erasable_goal_choice_cache` and `dbuct_pns_turn_tree_nodes`. A node is found by
  scanning its parent's children, so there is no hash table. The root's children and goal choice live in a record of
  the root's own. Erasing a node clears its record and releases it to be handed out again.
- `paged_mcts_tree` keeps a DBUCT tree node, its visits, value, first child, next sibling and the choice leading to it,
  in one 48-byte record (`paged_mcts_tree_record`). A node's id is its record's address. It fills the walker, visits
  and value slots that Uranium fills with `trimmable_tree_walker`, `erasable_visits_table` and
  `erasable_value_table`. Erasing a node's children unlinks them and leaves their records unused, so ids are never
  reused, as with `trimmable_tree_walker`.

Nogoods, lineages and per-episode state stay in ordinary memory.

**The region.** `pns_mapped_region` makes a file under `--cache-dir` (default `/var/tmp`) and unlinks it at once, so
nothing is left behind when the process ends. It reserves 1 TB of addresses once and grows the file inside them, so
an address never moves, and hands the file out in 1 MB chunks. Each chunk's disk space is allocated
(`posix_fallocate`) when the chunk is carved, so a full disk stops the run with an error message. Without that, the
first write to a page with no disk space behind it killed the process with a bus error. `pns_record_slab` cuts records of one size from the
chunks it is given; each chunk holds one record size, and a record never crosses a chunk's end. Released records are
handed out again, most recently released first, before a new one is cut. `injected_tree_dbuct_manifest` is
`trimmable_dbuct_manifest` with the walker and tables injected, so one `paged_mcts_tree` fills them all.

**Which chunks are paged out.** Both stores touch a record's chunk on every read and write (`pns_chunk_clock`), and
the clock remembers the episode of each chunk's latest touch. After every episode, `pns_residency_retractor` (in the
solver's retract slot, around Uranium's trimming retractor) measures the process's resident memory from
`/proc/self/statm`. Over `--memory-budget-mb` (default 4096), `pns_residency_trimmer` pages out chunks, least recently
touched first, until resident memory is at most 7/8 of the budget. A chunk not touched since it was paged out is
skipped. The budget is for the whole process, so the parts kept in ordinary memory count against it too.

A chunk is paged out with `madvise(MADV_PAGEOUT)`, or `MADV_DONTNEED` where that is refused. On the kernel this was
built on (Linux 6.18, ext4), `MADV_PAGEOUT` on 512 MB of written pages dropped the process's resident memory at once,
while the pages stayed in the page cache, where the kernel writes them to the file and frees them when memory is
needed. A page read again comes back from the page cache, or from the file once it has been freed.

**Measured.** On the `aml` problem above, 60 seconds each, one run at a time:

| Solver | sims/s | peak RSS |
|---|---|---|
| Uranium | 1,237–1,268 | 144 MB |
| Plutonium, `--memory-budget-mb 4096` | 1,381–1,420 | 78 MB |
| Plutonium, `--memory-budget-mb 40` | 1,315–1,342 | 39 MB |

300 seconds each, the two run side by side on a 4-core machine:

| Solver | sims in 300 s | peak RSS | RSS at the end |
|---|---|---|---|
| Uranium | 350,000 by 274 s | 662 MB | 662 MB |
| Plutonium, `--memory-budget-mb 256` | 400,000 by 299 s | 255 MB | 228 MB |

## Tabling (Curium)

`dbuct-pns-curium` adds tables to Gallium's search. It does not trim: a nogood learned from a table can expire, so what
lies below it may be needed again.

**One search, many tasks.** There is one kernel and no search inside another. The root goal carries the query's
variables, and its options are the search's tasks. The first task is the query. Each table adds one: a rule whose body
is the table's call. DBUCT picks the task as it picks any other option (`pns_query_opener`, `pns_table_opener`).

**Calls and tables.** A goal's call is its expression under the current bindings, with its variables numbered in the
order they first occur (`pns_goal_call_finder`). Calls are interned, so goals that differ only in variable names share
one table.

- A goal of a tabled functor takes its turn through its table (`pns_answer_turn_taker`): its options are the table's
  answers, which are generated facts.
- A task's own goals are resolved through the program's rules, whatever their functor. This is what fills a table: each
  solution of its task becomes an answer unless the table has it (`pns_answer_recorder`).
- A tabled goal's rule candidates stay linked until its turn, so a goal that no rule matches is still an early conflict.
- A tabled goal is resolved as a unit goal only when the one rule left is a fact (`pns_tabling_unit_goal_detector`).

**Nogoods that expire.** A path can fail only because a table does not hold an answer yet. So each nogood keeps the
table reads it rests on, each a table and how many answers it held (`pns_nogood_table_reads`). A nogood stands while
every one of those tables still holds that many; after that `pns_current_nogood_finder` passes over it, and its path is
searched again. The reads are gathered during conflict analysis by wrappers in the slots it already has.
A called goal blames every binding its call was made from.

**A solution stays blocked.** A solution blocks its decisions, and also each turn that was left with one option by a
nogood that rests on a table (`pns_solution_steps_collector`). Otherwise that nogood's table growing would let the same
solution be found again.

**When the query is refuted.** The query is complete when its task has failed, every table that failure rests on has
a failed task, and so on through their reads (`pns_query_completion_detector`). In such a set a new answer to any table
would need a new answer from another first, so none can come. This is what ends left and mutual recursion.

**Fairness.** An endless table would otherwise starve the rest of the search. Two parts prevent that:

- `pns_sweeping_option_chooser`: every other visit to a turn on a table offers one option, sweeping from the oldest in
  ever longer sweeps, so an open option is offered again and again however many follow it.
- `pns_table_growth_reward`: a table's solution earns minus the number of answers the table holds, so a table that
  keeps growing loses priority.

**Limits.** A table solves its call without the rest of the query, so tabling a relation with endless answers, such as
`nat(X)`, gives up the pruning the other goals would have done, and the query is never refuted. A table keeps each
answer once however many proofs it has, so the number of times a query is solved can be lower than without tables.

## Guides (Berkelium)

`dbuct-pns-berkelium` runs Gallium's search with guide files. A guide says which goal to take next in some situation. It
never says how to resolve it: rules are chosen by DBUCT and the rollout as in Gallium. Every goal has to be solved
sooner or later, so guides change how long the search takes but not its answers. Without guides the answers are
Gallium's, but the goals are not taken in Gallium's order: see "Which goal is taken" below.

**Guide files.** Each line is one guide: the goal to take, then optionally the goals that must be there too, each
after an `&`, then optionally a bar and a guard that must hold.

```
lt(X, suc(_)).                        % take an lt whose bound is known
lt(X, suc(_)) & mul(X, _, _).         % the same, but only while a mul is waiting for X
lt(X, N) & mul(X, _, _) | ground(N).  % the same, but only if the bound has no unbound variable in it
```

`--guide PATH` reads a file, and can be repeated. The files are joined in the order given into one list, and in guides,
unlike in rules, order matters. `cli/examples/arithmetic/arithmetic.guide` is an example. Guide files share the grammar
of `.chc` files (`CHC.g4`, rule `guides`).

**Which goal is taken.** There are four ways to choose the goal resolved next, each with a weight
(`pns_goal_chooser_weights`):

- the oldest unit goal (`pns_unit_goal_chooser` over `pns_unit_goal_age_index`), 0.80;
- the guides' goal (`pns_guided_goal_chooser`): all the guide files count as one way. The first guide that matches
  any goal decides (`guided_goal_lister`); the goals it matches go on a shortlist (`pns_goal_shortlist`), and the most
  constrained of those takes the turn, 0.15;
- the heuristic's goal, the most constrained of all the goals (`pns_constrained_goal_chooser`), 0.04;
- any active goal at random, each equally likely (`pns_random_turn_goal_chooser`), 0.01.

`pns_weighted_goal_chooser` first asks all four ways for their goal, at every path whose goal is not yet cached. A way
may have no goal to give: no unit goal is pending, or no guide matches. Then one sample picks among the ways that gave
a goal, in proportion to their weights. The weights are flat: they are not nested one inside the other, and need not
sum to one. A way of weight zero is never picked that way; its goal is taken, the first such in the order above, only
when no way with a weight gave a goal, so weights of 1, 0, 0, 0 give the strict order unit goal, guides, heuristic.

Berkelium keeps its unit goals in `pns_unit_goal_age_index`, a store and not a queue: it holds the goals that are unit
goals right now, by how long each has been one, and `oldest()` gives the one held longest without taking it out. A
goal leaves it when it is resolved, whichever way that is: `pns_unit_active_goal_eraser` sits where a resolved goal is
erased from the active goals, and erases it from the index too. So a unit goal that is not picked stays one, and the
index never holds a goal that is no longer active. The index undoes its pushes and erases when a frame is popped, and
a goal whose erase is undone has the age it had. The other PNS solvers keep their own unit goal list.

The weights are `--unit-goal-weight`, `--guided-goal-weight`, `--heuristic-goal-weight` and `--random-goal-weight`.
A goal taken by any way but the first takes a turn, even if it is a pending unit goal.

No way is always obeyed, so that no goal waits forever. A chain of unit goals without end, or a guide that names a goal
which gives itself again without end, would otherwise keep a goal that ends the search from ever being taken. The pick
is made under the goal choice cache like any other, once per path, so the goal at a path stays fixed.

**When a guide matches** (`guide_matcher`, `pattern_matcher`, `identical_expr_checker`).

- Matching is one way and under the current bindings: only the guide's variables are filled in. `add(suc(X), Y, Z)` does
  not match an `add` whose first number is still unknown.
- A variable used twice must stand for the same expr in both places. Two different unbound variables are not the same.
- Each companion needs an active goal of its own, other than the goal to take.
- A predicate that the problem does not have matches nothing, without an error.
- If the guide has a guard, it must hold for the goals that were matched. If it does not, other goals are tried for
  the companions.

**Writing one.** A goal that no guide matches waits until no guide matches anything. So list what is worth doing early,
and leave out what should wait: `add(X, Y, Z).` would take every `add`, also one with nothing known yet, before all the
goals that are not listed. A goal that only one rule fits needs no guide, since unit propagation takes it already.
Companions are what a guide has over unit propagation, which looks at one goal at a time: they make the choice depend on
what else is waiting. Each companion is looked for among all the active goals, so guides with several companions
cost more when many goals are active.

### Functions

A guard is a list of conditions about the exprs the guide matched, and all of them must hold. Four conditions are
built in. Any other condition is a call of a function from a function file. A function is a relation: a call holds
or does not, and it hands something back by unifying its arguments.

| Condition | Holds if |
|---|---|
| `?X` | X is an unbound variable right now |
| `!C` | the condition C does not hold |
| `A = B` | A and B unify |
| `T =.. [F \| Args]` | T is a functor, and the list unifies with its name followed by its arguments |
| `T =.. [f, A, B]` | T is unbound, and the list is a name followed by arguments: T is bound to `f(A, B)` |
| `name(...)` | the call of the function holds |

**Unifying.** `=` and `=..` unify as the search does, occurs check included, and so they bind variables, also
variables of the search and variables a caller passed in. The bindings are kept in a store of the guides' own
(`guide_bind_map`): the search's bindings are read and never changed.

- What a condition bound is seen by the conditions after it, and by the caller of the function it is in. That is how
  a call hands something back.
- What a list of conditions bound is taken back if the list does not hold as a whole: a guard that fails, a body
  that fails, a guide's guard before another goal is tried for a companion.
- What a `!C` bound is taken back after it, whether C held or not. So `!!C` asks whether C holds and keeps nothing.
- Everything is taken back once the guide has been asked.

`guide_bind_map` keeps its bindings in layers. A list of conditions and a `!C` each open a layer before they are
evaluated. If the list does not hold, and after a `!C` either way, the layers are dropped down to where they were,
and what was bound since goes with them. If the list holds, its layer stays under whatever is opened next. A
unification that fails halfway needs nothing of its own: it is always inside a list or a `!C`. A layer is not a frame
of the search, and nothing of the search opens or drops one.

**Function files.** `--functions PATH` reads a file, and can be repeated. Each line is one case of a function: a head,
then optionally a bar and a guard, then optionally `=>` and a body (`CHC.g4`, rule `functions`). A guard and a body
are lists of the conditions above. `cli/examples/arithmetic/terms.fn` is an example, and
`cli/examples/arithmetic/guarded.guide` has guides that call it.

```
known(T) | !?T.

less(zero, suc(_)).
less(suc(X), suc(Y)) => less(X, Y).

min(X, Y, M) | less(X, Y) => M = X.
min(_, Y, M) => M = Y.

plus(zero, Y, Z) => Z = Y.
plus(suc(X), Y, Z) => plus(X, Y, R), Z = suc(R).

times(zero, _, Z) => Z = zero.
times(suc(X), Y, Z) => times(X, Y, P), plus(Y, P, Z).
```

**How a call is decided** (`function_evaluator`). The cases of the function are tried in the order they were read. The
first case whose head matches the call and whose guard holds decides it, and no later case is tried. The call holds
if that case's body does.

| Part | Means |
|---|---|
| `head` | what the call is matched against |
| `\| guard` | whether this case decides the call; if it does not hold, the next case is tried |
| `=> body` | what must hold for the call to hold, once the case decides it |

- A head is matched like a guide's goal: one way, under the current bindings, and a variable used twice must stand
  for the same expr. An unbound variable does not match `suc(_)`, and matching a head binds nothing but the
  variables of its own case.
- So what a function hands back is written as a variable in the head and unified in the body, as Z is in `plus`.
  A head `plus(suc(X), Y, suc(R))` would not match a call whose third argument is still unbound.
- The arguments of a call are exprs as they are written. A call is never written inside another expr.
- A call no case decides does not hold. That includes a function nobody wrote, and a call with another number of
  arguments.
- A variable asked about with `?` must have been written before: in the head (in a guide, in the goal or a
  companion) or in an earlier condition. Otherwise the file is refused when it is read. A variable that is first
  written under a `!` is forgotten after the `!`.
- A `=..` with an unbound left side builds: the first element of the list must stand for a name (a functor without
  arguments) and the list must end, or the `=..` does not hold. So `T =.. [F | Args]` does not hold for an unbound
  T, and `T =.. [s, N]` binds an unbound T to `s(N)`. A function that only means to look at T, and calls itself on
  N, never ends on an unbound T unless its guard starts with `!?T`.
- Nothing stops a function that never ends.
- `terms.fn` has `unified(A, B, R)`: R is what A and B become when they are made the same, and it does not hold if
  they cannot be. Unlike `=` it leaves A and B as they are: `unify` finds the bindings as a list, and `resolve` puts
  them into an expr.

A line like `less(zero, suc(_)).` is a fact in a `.chc` file and a guide in a guide file. The file it is in says which.
A function is never used to solve a goal, and a rule is never called by a guard, so a problem and a function file can
both use a name.

**What evaluating touches.** Each case that is tried, and each guide whose guard is evaluated, gets a frame of its own,
as a rule does when it is resolved with. These frames, the bindings of their variables (`pattern_variable_binder`), and
the lists and functors `=..` makes are kept in stores of the guides' own: a `frame_bump_allocator` that starts far
above the search's frames, a `guide_bind_map` laid over the search's binding log, and an `expr_pool`. No frame is
dropped when a call returns: the frames and bindings are all dropped after each guide is asked. The search's own
stores are only read.
