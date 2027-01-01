# Solvers

## Horizon

Uses **CGW (Cumulative Grounded Weight)** as the MCTS reward — a value in `[0, 1]` representing how much of the proof tree has been grounded against facts in the current sim. Higher is better.

See [resolution.md § Goal weights and CGW](resolution.md#goal-weights-and-cgw) for how CGW is computed.

## Ridge

Certainty-based search. Has no notion of "closeness to a solution." Treats all remaining candidate paths fairly and focuses on finding and eliminating **shallow conflicts** first.

**Reward:** `-(number of decisions made so far in this sim)` — the total number of resolutions chosen, not just the leaf count. This is deliberately **not** the negative of the decision *lemma* size (which counts only leaves).

**Reasoning:** A conflict discovered after many decisions is deep in the search tree. The learned lemma, while valid, covers a very narrow slice of the space and will rarely fire again. A conflict discovered after *few* decisions (small decision set, reward closer to zero) generalises broadly and prunes a large portion of the search space. Ridge therefore steers MCTS toward decisions that tend to produce early, high-value conflicts.

## Ridge-bt

Same ridge reward and MCTS stack as `ridge`. CDCL is `bt_cdcl_elimination_generator` instead of `cdcl_elimination_generator`. See [cdcl-bt.md](cdcl-bt.md).

## dbuct-ridge-bt

Same delayed-backtracking ridge stack as `dbuct-ridge`. CDCL is `dbuct_bt_cdcl_elimination_generator` instead of `dbuct_cdcl_elimination_generator`. See [cdcl-bt.md](cdcl-bt.md).

## Quell

MCTS-guided search that rewards **minimizing remaining work** rather than raw active-goal count.

**Reward:** `-remaining_work`, where

```
remaining_work = Σ_{active goals g} f(depth(g))
f(l) = 1 + exp(-K * (l - J))
```

- `l` is the goal’s lineage depth (initial goals are depth `0`; each child is parent depth `+ 1`).
- `K` and `J` are configurable hyperparameters (`--work-decay-k`, `--work-decay-j`; defaults `0.2` and `10`).
- At midpoint depth `J`, `f(J) = 2`. Shallow goals contribute more work; deep goals approach `1` from above.

**Reasoning:** Minimizing only the number of active goals encourages early termination (few initial goals, little work done). Weighting each goal by `f(depth)` approximates work still left in the proof, so sims that expand shallow obligations are preferred over sims that stall near the root.

**Variants:** `quell`, `quell-fc`, `dbuct-quell`, `dbuct-quell-fc`.

## Phoenix

Same ridge reward (`-decision_count`) as `ridge`. Dual **chooser**, not dual reward: UCB1 over ridge-backed values for goal-selection nodes, uniform random for rule-selection nodes (no UCB1). Rollout is uniform random for both kinds.

**Variants:** `phoenix`, `phoenix-fc` (fewer-candidate rollout), `dbuct-phoenix` (camping), `dbuct-phoenix-fc` (camping + fewer-candidate rollout). Camping uses `--exploration-constant` (default `15`) and `--grant-k` (default `0.1`). FC dual-chooser is policy-tree only; rollout stays fewer-candidate goals + uniform rules.

## dbuct-pns-gallium

The first prefix-nogood solver: the most constrained goal first (fewest candidates left by head unification, over one
plus the goals sharing its representatives), failed path prefixes as nogoods, backjumping through conflict sets, and a
per-episode budget on new path nodes (`--budget`). See [prefix-nogood-solvers.md](prefix-nogood-solvers.md).

**Reward:** on a conflict, `-(decisions in the learned nogood's prefix)`; on an exhausted budget,
`-(decisions on the path)`; on a solution, `0`. `--exploration-constant` defaults to `--budget`.

## dbuct-pns-uranium

Gallium's search, with everything kept below each learned nogood erased when the search retracts: path nodes, their
goal choices and nogoods, and DBUCT tree nodes with their visits and values. Same options and reward as Gallium. Each
progress line adds how many nogoods were trimmed below and how many path and tree nodes that erased. See
[prefix-nogood-solvers.md](prefix-nogood-solvers.md#trimming-uranium).

## dbuct-pns-plutonium

Uranium's search, with path nodes (and their goal choices and turn tree nodes) and the DBUCT tree kept as records in a
file under `--cache-dir` (default `/var/tmp`, unlinked once made). While the process's resident memory is over
`--memory-budget-mb` (default 4096), the least recently touched 1 MB chunks of that file are paged out after each
episode. Same options, reward and progress lines as Uranium. See
[prefix-nogood-solvers.md](prefix-nogood-solvers.md#paging-plutonium).

## dbuct-pns-curium

Gallium's search with tabling. `--table NAME` (repeatable) tables a predicate and `--table-all` tables every one; with
neither, nothing is tabled. Goals that make the same call to a tabled predicate share one table of answers, so recursion
through it ends once its answers run out, and a repeated subproblem is solved once. A relation with endless answers is
better left untabled: its table never completes, so a query that reads it is never refuted. Same other options as
Gallium. See [prefix-nogood-solvers.md](prefix-nogood-solvers.md#tabling-curium).

**Reward:** Gallium's, except that a solution of a table's task earns `-(answers the table holds)`.

## dbuct-pns-berkelium

Gallium's search with guide files and a weighted choice of which goal to take next. `--guide PATH`, which can be
repeated, reads a file that says which goals to take first. `--functions PATH`, which can be repeated too, reads a file
of functions that the guards of guides call. The goal taken next is the oldest unit goal, the guides' goal, the
heuristic's goal or any goal at random, picked by `--unit-goal-weight`, `--guided-goal-weight`,
`--heuristic-goal-weight` and `--random-goal-weight`, so that no goal waits forever. Same other options and reward as
Gallium. See [prefix-nogood-solvers.md](prefix-nogood-solvers.md#guides-berkelium).

## Genius *(ridge + horizon)*

Dual reward: horizon CGW at rule-scope nodes, ridge decision-count otherwise. See the genius manifests.

## Ridge-Horizon *(planned)*

Combines the strengths of both: certainty-based pruning from `ridge` with the progress-aware heuristic of `horizon`.
