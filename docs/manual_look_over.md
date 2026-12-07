# Manual look-over

This file documents the comparison of the actual code with the README file.

## Findings

- Initialization looks correct.
- `last_count_log_ms` is not, while `event_id` is marked as static inside `main` while they are local variables, not clear why not both or none of them (`main` only gets called once?).
- Sensing looks correct.
- In the main loop, if we sense an object but it is `ambiguous`, then the respective `decide_tick` and `actuate_tick` calls get skipped over by the `continue`.
- `decide_route` doesn't account for the length of the passing object.
- `decide_schedule` immediately rejects everything that is not `PASS_THROUGH`.
- In `decide_tick`, the check `best_i > 0` is erroneous, operator should be other way around.
- Color counters increment wrong fields.
